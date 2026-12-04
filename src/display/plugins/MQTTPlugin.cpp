#include "MQTTPlugin.h"
#include "../core/Controller.h"
#include "BLEScalePlugin.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <display/util/PsramAllocator.h>
#include <esp_log.h>
#include <version.h>

const String LOG_TAG = F("MQTTPlugin");

namespace {
constexpr const char *MODE_NAMES[] = {"Standby", "Brew", "Steam", "Water", "Grind"};
constexpr int MODE_COUNT = sizeof(MODE_NAMES) / sizeof(MODE_NAMES[0]);

const char *modeName(int mode) { return mode >= 0 && mode < MODE_COUNT ? MODE_NAMES[mode] : "Unknown"; }

// Command topics under the base topic, all handled in onMessage().
constexpr const char *COMMAND_TOPICS[] = {"controller/standby/set", "controller/mode/set", "controller/brew/set",
                                          "boilers/0/targetTemperature/set"};

int modeFromName(const String &name) {
    for (int i = 0; i < MODE_COUNT; i++) {
        if (name.equalsIgnoreCase(MODE_NAMES[i]))
            return i;
    }
    return -1;
}

bool changed(float a, float b, float epsilon) { return std::fabs(a - b) >= epsilon; }

// Wrap-safe "now is at or past deadline" for millis() values.
bool reached(unsigned long now, unsigned long deadline) { return static_cast<long>(now - deadline) >= 0; }
} // namespace

void MQTTPlugin::setup(Controller *controller, PluginManager *pluginManager) {
    this->controller = controller;

    pluginManager->on("controller:wifi:connect", [this](Event const &event) {
        if (event.getInt("AP"))
            return; // no broker reachable from our own access point
        if (taskHandle == nullptr) {
            mac = WiFi.macAddress();
            mac.replace(":", "_");
            baseTopic = "gaggimate/" + mac + "/";
            if (commandQueue == nullptr)
                commandQueue = xQueueCreate(MQTT_COMMAND_QUEUE_LENGTH, sizeof(Command));
            if (commandQueue == nullptr) {
                ESP_LOGE(LOG_TAG.c_str(), "Failed to create the command queue");
                return;
            }
            client.onMessage([this](String &topic, String &payload) { onMessage(topic, payload); });
            // Core 0 like AsyncTCP: LWIP is driven from the WiFi core (see platformio.ini).
            if (xTaskCreatePinnedToCore(loopTask, "MQTTPlugin::loop", configMINIMAL_STACK_SIZE * 8, this, 1, &taskHandle, 0) !=
                pdPASS) {
                taskHandle = nullptr;
                ESP_LOGE(LOG_TAG.c_str(), "Failed to create the MQTT task");
                return;
            }
        }
        wifiConnected = true;
        reconnectNow = true;
    });
    pluginManager->on("controller:wifi:disconnect", [this](Event const &) { wifiConnected = false; });
    // Capabilities and the controller hardware name are known once the controller reports in.
    pluginManager->on("controller:ready", [this](Event const &) { systemInfoChanged = true; });
    pluginManager->on("controller:volumetric-measurement:active:change",
                      [this](Event const &event) { weight = event.getFloat("value"); });
}

// Main loop: run queued commands and hand a fresh snapshot of the readings to the MQTT task.
void MQTTPlugin::loop() {
    if (taskHandle == nullptr)
        return;
    Command command;
    while (xQueueReceive(commandQueue, &command, 0) == pdTRUE) {
        handleCommand(command);
    }
    const State state = readState();
    std::lock_guard<std::mutex> lock(stateMutex);
    const bool capabilitiesChanged = state.hasPressure != sharedState.hasPressure || state.hasFlow != sharedState.hasFlow ||
                                     state.hasWaterLevel != sharedState.hasWaterLevel ||
                                     state.dualBoiler != sharedState.dualBoiler;
    if (systemInfoChanged.exchange(false) || capabilitiesChanged) {
        sharedHardware = controller->getSystemInfo().hardware;
        discoveryPending = true;
    }
    sharedState = state;
}

MQTTPlugin::State MQTTPlugin::readState() const {
    const auto &caps = controller->getSystemInfo().capabilities;
    State state;
    state.temperature = controller->getCurrentTemp();
    state.targetTemperature = controller->getTargetTemp();
    state.pressure = controller->getCurrentPressure();
    state.flow = controller->getCurrentPumpFlow();
    state.weight = weight;
    state.mode = controller->getMode();
    state.brewing = controller->isBrewActive();
    state.scaleConnected = BLEScales.isConnected();
    state.hasPressure = caps.pressure;
    state.hasFlow = caps.dimming;
    state.hasWaterLevel = caps.tof || controller->hasTankLevel();
    if (controller->hasTankLevel())
        state.waterLow = controller->hasTankLevelReading() ? !controller->isTankLevelOK() : -1; // as the WS "tlo" key
    else
        state.waterLow = caps.tof && controller->isLowWaterLevel();
    state.dualBoiler = caps.dualBoiler;
    return state;
}

MQTTPlugin::State MQTTPlugin::getSharedState(String *hardwareOut) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (hardwareOut != nullptr)
        *hardwareOut = sharedHardware;
    return sharedState;
}

// Same gates as the WebSocket req:* handlers. Runs on the main loop.
void MQTTPlugin::handleCommand(const Command &command) {
    const bool ready = controller->getSystemState() == SYSTEM_READY;
    switch (command.type) {
    case CommandType::STANDBY:
        if (command.value > 0.5f) {
            if (controller->getMode() != MODE_STANDBY)
                controller->activateStandby();
        } else if (ready && controller->getMode() == MODE_STANDBY) {
            controller->deactivateStandby();
        }
        break;
    case CommandType::MODE: {
        const int mode = static_cast<int>(command.value);
        if (ready && mode != controller->getMode()) {
            controller->deactivate();
            controller->clear();
            controller->setMode(mode);
        }
        break;
    }
    case CommandType::TARGET_TEMPERATURE:
        if (ready && controller->getMode() != MODE_STANDBY)
            controller->setTargetTemp(constrain(command.value, static_cast<float>(MIN_TEMP), static_cast<float>(MAX_TEMP)));
        break;
    case CommandType::BREW_START:
        if (ready && controller->getMode() == MODE_BREW)
            controller->activate();
        break;
    case CommandType::BREW_STOP:
        if (controller->isBrewActive()) {
            controller->deactivate();
            controller->clear();
        }
        break;
    }
}

void MQTTPlugin::loopTask(void *arg) {
    auto *plugin = static_cast<MQTTPlugin *>(arg);
    while (true) {
        plugin->taskLoop();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void MQTTPlugin::taskLoop() {
    const unsigned long now = millis();
    if (reconnectNow.exchange(false)) {
        nextConnectAt = now;
        reconnectDelay = MQTT_RECONNECT_MIN_MS;
    }
    if (!client.connected()) {
        if (brokerConnected) {
            brokerConnected = false;
            ESP_LOGW(LOG_TAG.c_str(), "Connection lost (error %d)", client.lastError());
            net.stop();
            // Back off here too, so a broker that accepts and then drops us is not hammered with reconnects.
            if (reached(now, connectedAt + MQTT_STABLE_CONNECTION_MS))
                reconnectDelay = MQTT_RECONNECT_MIN_MS;
            nextConnectAt = now + reconnectDelay;
            reconnectDelay = std::min(reconnectDelay * 2, MQTT_RECONNECT_MAX_MS);
        }
        if (!wifiConnected || !reached(now, nextConnectAt))
            return;
        if (!connect()) {
            nextConnectAt = millis() + reconnectDelay;
            reconnectDelay = std::min(reconnectDelay * 2, MQTT_RECONNECT_MAX_MS);
            return;
        }
        brokerConnected = true;
        connectedAt = millis();
        discoveryPending = true;
    }
    client.loop();

    if (discoveryPending.exchange(false)) {
        String hardware;
        const State state = getSharedState(&hardware);
        if (state.mode < 0) {
            discoveryPending = true; // no snapshot from the main loop yet
            return;
        }
        publishDiscovery(state, hardware);
        statePending = true;
        stateDueAt = millis() + MQTT_STATE_DELAY_MS;
    }
    if (statePending && !reached(millis(), stateDueAt))
        return;
    const bool force = statePending || reached(millis(), stateRefreshAt);
    publishState(getSharedState(), force);
    if (force)
        stateRefreshAt = millis() + MQTT_STATE_REFRESH_MS;
    statePending = false;
}

bool MQTTPlugin::connect() {
    const Settings &settings = controller->getSettings();
    const String host = settings.getHomeAssistantIP();
    const int port = settings.getHomeAssistantPort();
    const String user = settings.getHomeAssistantUser();
    const String password = settings.getHomeAssistantPassword();
    if (host.isEmpty())
        return false;
    statusTopic = settings.getHomeAssistantTopic() + "/status";
    const String clientId = "anitamate-" + mac;
    const String availabilityTopic = topic("availability");

    client.begin(host.c_str(), port, net);
    client.setOptions(MQTT_KEEP_ALIVE_S, true, MQTT_TIMEOUT_MS);
    client.setWill(availabilityTopic.c_str(), "offline", true, 1);
    ESP_LOGI(LOG_TAG.c_str(), "Connecting to %s:%d", host.c_str(), port);
    if (!client.connect(clientId.c_str(), user.isEmpty() ? nullptr : user.c_str(), user.isEmpty() ? nullptr : password.c_str())) {
        ESP_LOGW(LOG_TAG.c_str(), "Connection failed (error %d, return code %d), retrying in %lu ms", client.lastError(),
                 client.returnCode(), reconnectDelay);
        return false;
    }
    ESP_LOGI(LOG_TAG.c_str(), "Connected");
    publish(availabilityTopic, "online", true);
    // Clear any retained command (for example from mosquitto_pub -r), or the broker would replay it on every
    // reconnect and start a brew or wake the machine unattended.
    for (const char *command : COMMAND_TOPICS)
        publish(topic(command), "", true);
    client.subscribe(statusTopic);
    for (const char *command : COMMAND_TOPICS)
        client.subscribe(topic(command));
    return true;
}

// MQTT task, inside client.loop(): only queue work here, the library does not allow publishing from the callback.
void MQTTPlugin::onMessage(String &topic, String &payload) {
    ESP_LOGD(LOG_TAG.c_str(), "Received %s: %s", topic.c_str(), payload.c_str());
    if (topic == statusTopic) {
        if (payload == "online")
            discoveryPending = true; // Home Assistant (re)started
        return;
    }
    if (!topic.startsWith(baseTopic))
        return;
    const String command = topic.substring(baseTopic.length());
    Command cmd{};
    if (command == "controller/standby/set") {
        if (payload != "ON" && payload != "OFF")
            return;
        cmd = {CommandType::STANDBY, payload == "ON" ? 1.0f : 0.0f};
    } else if (command == "controller/mode/set") {
        const int mode = modeFromName(payload);
        if (mode < 0)
            return;
        cmd = {CommandType::MODE, static_cast<float>(mode)};
    } else if (command == "controller/brew/set") {
        if (payload == "START")
            cmd = {CommandType::BREW_START, 0.0f};
        else if (payload == "STOP")
            cmd = {CommandType::BREW_STOP, 0.0f};
        else
            return;
    } else if (command == "boilers/0/targetTemperature/set") {
        payload.trim();
        char *end = nullptr;
        const float value = std::strtof(payload.c_str(), &end);
        if (end == payload.c_str() || *end != '\0' || !std::isfinite(value))
            return;
        cmd = {CommandType::TARGET_TEMPERATURE, value};
    } else {
        return;
    }
    if (xQueueSend(commandQueue, &cmd, 0) != pdTRUE)
        ESP_LOGW(LOG_TAG.c_str(), "Command queue full, dropped %s", command.c_str());
}

void MQTTPlugin::publishDiscovery(const State &state, const String &hardware) {
    JsonDocument doc(&psramAllocator);

    JsonObject device = doc["dev"].to<JsonObject>();
    device["ids"] = mac;
    device["name"] = "AnitaMate";
    device["mf"] = "AnitaMate";
    device["mdl"] = "AnitaMate";
    device["sn"] = mac;
    device["sw"] = BUILD_GIT_VERSION;
    if (!hardware.isEmpty())
        device["hw"] = hardware;
    device["cu"] = String("http://" + WiFi.localIP().toString() + "/");

    JsonObject origin = doc["o"].to<JsonObject>();
    origin["name"] = "AnitaMate";
    origin["sw"] = BUILD_GIT_VERSION;
    origin["url"] = "https://github.com/razvanmacovei/anitamate";

    // Shared by every component: all entities go unavailable with the LWT.
    doc["avty_t"] = topic("availability");

    JsonObject cmps = doc["cmps"].to<JsonObject>();
    auto add = [&](const char *id, const char *platform, const char *name) {
        JsonObject c = cmps[id].to<JsonObject>();
        c["p"] = platform;
        c["name"] = name;
        c["uniq_id"] = String(mac + "_" + id);
        return c;
    };
    auto addReading = [&](const char *id, const char *name, const char *stateTopic, const char *key, const char *deviceClass,
                          const char *unit) {
        JsonObject c = add(id, "sensor", name);
        if (deviceClass)
            c["dev_cla"] = deviceClass;
        c["unit_of_meas"] = unit;
        c["stat_cla"] = "measurement";
        c["sug_dsp_prc"] = 1;
        c["stat_t"] = topic(stateTopic);
        c["val_tpl"] = String("{{ value_json.") + key + " }}";
        return c;
    };
    auto addBinary = [&](const char *id, const char *name, const char *stateTopic, const char *condition,
                         const char *deviceClass) {
        JsonObject c = add(id, "binary_sensor", name);
        c["dev_cla"] = deviceClass;
        c["stat_t"] = topic(stateTopic);
        c["val_tpl"] = String("{{ 'ON' if ") + condition + " else 'OFF' }}";
        return c;
    };

    addReading("boiler_temperature", "Boiler Temperature", "boilers/0/temperature", "temperature", "temperature", "°C");
    if (state.hasPressure)
        addReading("pressure", "Pressure", "controller/pressure", "pressure", "pressure", "bar");
    if (state.hasFlow)
        addReading("flow", "Pump Flow", "controller/flow", "flow", nullptr, "mL/s");
    addReading("weight", "Weight", "scale/weight", "weight", "weight", "g");

    JsonObject mode = add("mode", "sensor", "Mode");
    mode["stat_t"] = topic("controller/mode");
    mode["val_tpl"] = "{{ value_json.mode_str }}";
    mode["ic"] = "mdi:coffee-maker";

    addBinary("brewing", "Brewing", "controller/brew/state", "value_json.state == 'brewing'", "running");
    addBinary("scale_connected", "Scale Connected", "scale/connected", "value_json.connected", "connectivity")["ent_cat"] =
        "diagnostic";
    if (state.hasWaterLevel)
        addBinary("water_low", "Water Level Low", "controller/water", "value_json.low", "problem");

    JsonObject standby = add("standby", "switch", "Standby");
    standby["stat_t"] = topic("controller/mode");
    standby["val_tpl"] = String("{{ 'ON' if value_json.mode == ") + MODE_STANDBY + " else 'OFF' }}";
    standby["cmd_t"] = topic("controller/standby/set");
    standby["ic"] = "mdi:power-sleep";

    JsonObject target = add("target_temperature", "number", "Target Temperature");
    target["dev_cla"] = "temperature";
    target["unit_of_meas"] = "°C";
    target["min"] = MIN_TEMP;
    target["max"] = MAX_TEMP;
    target["step"] = 1;
    target["mode"] = "box";
    target["stat_t"] = topic("boilers/0/targetTemperature");
    target["val_tpl"] = "{{ value_json.temperature }}";
    target["cmd_t"] = topic("boilers/0/targetTemperature/set");

    JsonObject modeSelect = add("mode_select", "select", "Mode Control");
    modeSelect["stat_t"] = topic("controller/mode");
    modeSelect["val_tpl"] = "{{ value_json.mode_str }}";
    modeSelect["cmd_t"] = topic("controller/mode/set");
    JsonArray options = modeSelect["ops"].to<JsonArray>();
    for (int i = 0; i < MODE_COUNT; i++) {
        // Dual boiler machines have no separate steam or water mode, setMode() maps them to brew.
        if (state.dualBoiler && (i == MODE_STEAM || i == MODE_WATER))
            continue;
        options.add(MODE_NAMES[i]);
    }

    JsonObject brewStart = add("brew_start", "button", "Start Brew");
    brewStart["cmd_t"] = topic("controller/brew/set");
    brewStart["pl_prs"] = "START";
    brewStart["ic"] = "mdi:play";

    JsonObject brewStop = add("brew_stop", "button", "Stop Brew");
    brewStop["cmd_t"] = topic("controller/brew/set");
    brewStop["pl_prs"] = "STOP";
    brewStop["ic"] = "mdi:stop";

    const String discoveryTopic = controller->getSettings().getHomeAssistantTopic() + "/device/" + mac + "/config";
    String payload;
    serializeJson(doc, payload);
    ESP_LOGI(LOG_TAG.c_str(), "Publishing discovery %s (%u bytes)", discoveryTopic.c_str(), payload.length());
    if (!publish(discoveryTopic, payload.c_str(), true))
        ESP_LOGE(LOG_TAG.c_str(), "Discovery publish failed (error %d)", client.lastError());
}

// Discrete states go out as soon as they change, readings at most once per MQTT_STATE_INTERVAL_MS.
void MQTTPlugin::publishState(const State &state, bool force) {
    char json[100];
    if (force || state.mode != published.mode) {
        snprintf(json, sizeof(json), R"({"mode":%d,"mode_str":"%s"})", state.mode, modeName(state.mode));
        publish(topic("controller/mode"), json);
        published.mode = state.mode;
    }
    if (force || state.brewing != published.brewing) {
        snprintf(json, sizeof(json), R"({"state":"%s","timestamp":%ld})", state.brewing ? "brewing" : "not brewing",
                 static_cast<long>(std::time(nullptr)));
        publish(topic("controller/brew/state"), json);
        published.brewing = state.brewing;
    }
    if (force || state.scaleConnected != published.scaleConnected) {
        snprintf(json, sizeof(json), R"({"connected":%s})", state.scaleConnected ? "true" : "false");
        publish(topic("scale/connected"), json);
        published.scaleConnected = state.scaleConnected;
    }
    if (state.hasWaterLevel && (force || state.waterLow != published.waterLow)) {
        if (state.waterLow >= 0) { // nothing while the level is unknown, HA keeps the last value
            snprintf(json, sizeof(json), R"({"low":%s})", state.waterLow ? "true" : "false");
            publish(topic("controller/water"), json);
        }
        published.waterLow = state.waterLow;
    }

    const unsigned long now = millis();
    if (!force && now - lastStatePublish < MQTT_STATE_INTERVAL_MS)
        return;
    lastStatePublish = now;
    if (force || changed(state.temperature, published.temperature, 0.1f)) {
        snprintf(json, sizeof(json), R"({"temperature":%.2f})", state.temperature);
        publish(topic("boilers/0/temperature"), json);
        published.temperature = state.temperature;
    }
    if (force || changed(state.targetTemperature, published.targetTemperature, 0.1f)) {
        snprintf(json, sizeof(json), R"({"temperature":%.2f})", state.targetTemperature);
        publish(topic("boilers/0/targetTemperature"), json);
        published.targetTemperature = state.targetTemperature;
    }
    if (state.hasPressure && (force || changed(state.pressure, published.pressure, 0.05f))) {
        snprintf(json, sizeof(json), R"({"pressure":%.2f})", state.pressure);
        publish(topic("controller/pressure"), json);
        published.pressure = state.pressure;
    }
    if (state.hasFlow && (force || changed(state.flow, published.flow, 0.05f))) {
        snprintf(json, sizeof(json), R"({"flow":%.2f})", state.flow);
        publish(topic("controller/flow"), json);
        published.flow = state.flow;
    }
    if (force || changed(state.weight, published.weight, 0.1f)) {
        snprintf(json, sizeof(json), R"({"weight":%.1f})", state.weight);
        publish(topic("scale/weight"), json);
        published.weight = state.weight;
    }
}

bool MQTTPlugin::publish(const String &topic, const char *payload, bool retained) {
    if (!client.connected())
        return false;
    ESP_LOGD(LOG_TAG.c_str(), "Publishing %s: %s", topic.c_str(), payload);
    return client.publish(topic.c_str(), payload, retained, retained ? 1 : 0);
}
