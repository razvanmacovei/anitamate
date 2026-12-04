#ifndef MQTTPLUGIN_H
#define MQTTPLUGIN_H
#include "../core/Plugin.h"
#include <MQTT.h>
#include <WiFi.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <mutex>

// The device discovery config is the largest message (about 4 KB). Buffers over 4 KB are allocated in PSRAM.
constexpr int MQTT_READ_BUFFER_SIZE = 512;
constexpr int MQTT_WRITE_BUFFER_SIZE = 6144;
constexpr int MQTT_KEEP_ALIVE_S = 10;
constexpr int MQTT_TIMEOUT_MS = 2000;
constexpr unsigned long MQTT_RECONNECT_MIN_MS = 2000;
constexpr unsigned long MQTT_RECONNECT_MAX_MS = 60000;
constexpr unsigned long MQTT_STABLE_CONNECTION_MS = 30000; // a connection up this long resets the reconnect backoff
constexpr unsigned long MQTT_STATE_INTERVAL_MS = 1000; // readings go out at most once per interval, on change
constexpr unsigned long MQTT_STATE_DELAY_MS = 1000;    // gives HA time to create the entities after discovery
constexpr unsigned long MQTT_STATE_REFRESH_MS = 60000; // every state is re-sent this often, for entities HA set up late
constexpr int MQTT_COMMAND_QUEUE_LENGTH = 8;

// Home Assistant MQTT device discovery. The broker connection runs in its own task so a dead broker never blocks
// the main loop. Readings are gathered and commands executed on the main loop, like the other plugins.
class MQTTPlugin : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    struct State {
        float temperature = 0.0f;
        float targetTemperature = 0.0f;
        float pressure = 0.0f;
        float flow = 0.0f;
        float weight = 0.0f;
        int mode = -1;
        bool brewing = false;
        bool scaleConnected = false;
        int waterLow = -1; // -1 while the level is unknown
        // Capabilities: a change re-publishes discovery.
        bool hasPressure = false;
        bool hasFlow = false;
        bool hasWaterLevel = false;
        bool dualBoiler = false;
    };
    enum class CommandType : uint8_t { STANDBY, MODE, TARGET_TEMPERATURE, BREW_START, BREW_STOP };
    struct Command {
        CommandType type;
        float value;
    };

    static void loopTask(void *arg);
    void taskLoop();
    bool connect();
    void onMessage(String &topic, String &payload);
    void handleCommand(const Command &command);
    State readState() const;
    State getSharedState(String *hardwareOut = nullptr);
    void publishDiscovery(const State &state, const String &hardware);
    void publishState(const State &state, bool force);
    bool publish(const String &topic, const char *payload, bool retained = false);
    String topic(const char *suffix) const { return baseTopic + suffix; }

    Controller *controller = nullptr;
    MQTTClient client{MQTT_READ_BUFFER_SIZE, MQTT_WRITE_BUFFER_SIZE};
    WiFiClient net;
    TaskHandle_t taskHandle = nullptr;
    QueueHandle_t commandQueue = nullptr;

    String mac;         // AA_BB_CC_DD_EE_FF, scopes the device id and every unique_id
    String baseTopic;   // gaggimate/<mac>/, kept for compatibility
    String statusTopic; // <discovery prefix>/status, Home Assistant's birth message

    // Main loop -> MQTT task
    std::mutex stateMutex;
    State sharedState;
    String sharedHardware;
    std::atomic<bool> systemInfoChanged{false};
    std::atomic<bool> wifiConnected{false};
    std::atomic<bool> reconnectNow{false};
    std::atomic<bool> discoveryPending{false};
    std::atomic<float> weight{0.0f};

    // MQTT task only
    bool brokerConnected = false;
    unsigned long nextConnectAt = 0;
    unsigned long reconnectDelay = MQTT_RECONNECT_MIN_MS;
    unsigned long connectedAt = 0;
    bool statePending = false;
    unsigned long stateDueAt = 0;
    unsigned long lastStatePublish = 0;
    unsigned long stateRefreshAt = 0;
    State published;
};

#endif // MQTTPLUGIN_H
