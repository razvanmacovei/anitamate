// Desktop simulator entry point. Runs the real display Controller on a single
// cooperative loop on the main thread (LVGL/SDL must stay on the main thread on
// macOS), driving the firmware's loop methods directly since the FreeRTOS tasks
// are no-ops in the simulator.
#include "AnitaPreview.h"
#include "ESPAsyncWebServer.h"
#include "SdlDriver.h"
#include <Arduino.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <display/core/Controller.h>
#include <display/plugins/ShotHistoryPlugin.h>
#include <display/ui/DisplayUI.h>
#include <SDL.h>
#include <vector>

// The generated UI event handlers reference this global (see main.h on device).
Controller controller;

namespace {

// Scripted input for screenshots: `--tap X,Y@MS` (touch) and `--button N@MS` (controller board button
// 0 = brew, 1 = steam), each pressed for 120 ms starting MS after launch.
struct ScriptedInput {
    bool tap;
    int x, y; // tap position, or button index in x
    unsigned long at;
    int stage; // 0 pending, 1 pressed, 2 done
};

void pumpScriptedInput(std::vector<ScriptedInput> &inputs, unsigned long elapsed) {
    constexpr unsigned long HOLD_MS = 120;
    for (ScriptedInput &in : inputs) {
        const bool press = in.stage == 0 && elapsed >= in.at;
        const bool release = in.stage == 1 && elapsed >= in.at + HOLD_MS;
        if (!press && !release)
            continue;
        in.stage++;
        if (!in.tap) {
            controller.getClientController()->simulateButton(in.x, press);
            continue;
        }
        SDL_Event e{};
        e.type = press ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = in.x;
        e.button.y = in.y;
        SDL_PushEvent(&e);
    }
}

} // namespace

int main(int argc, char **argv) {
    // Optional: `--screenshot <path> [delayMs]` renders for a bit, saves a BMP, exits.
    const char *shotPath = nullptr;
    unsigned long shotDelayMs = 4000;
    bool apMode = false; // `--ap`: no Wi-Fi credentials, so setupWifi() falls back to the access point
    const char *previewState = nullptr; // `--screen <state>`: freeze the Anita UI on a fixed state (see README)
    std::vector<ScriptedInput> inputs;
    for (int i = 1; i < argc; i++) {
        int x = 0, y = 0;
        unsigned long at = 0;
        if (strcmp(argv[i], "--tap") == 0 && i + 1 < argc && sscanf(argv[i + 1], "%d,%d@%lu", &x, &y, &at) == 3) {
            inputs.push_back({true, x, y, at, 0});
            i++;
            continue;
        }
        if (strcmp(argv[i], "--button") == 0 && i + 1 < argc && sscanf(argv[i + 1], "%d@%lu", &x, &at) == 2) {
            inputs.push_back({false, x, 0, at, 0});
            i++;
            continue;
        }
        if (strcmp(argv[i], "--ap") == 0)
            apMode = true;
        if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            shotPath = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-')
                shotDelayMs = strtoul(argv[++i], nullptr, 10);
        }
        if (strcmp(argv[i], "--screen") == 0 && i + 1 < argc)
            previewState = argv[++i];
        if (strcmp(argv[i], "--list-screens") == 0) {
#ifndef ANITA_LEGACY_UI
            anita_preview::list();
            return 0;
#else
            fprintf(stderr, "--list-screens needs the Anita UI (env display-sim)\n");
            return 2;
#endif
        }
    }

    controller.setup(); // builds the UI, installs the SDL driver, marks screen ready

    // The sim has a real network (the WebUI is reachable), so present as Wi-Fi
    // connected: seeding credentials sends setupWifi() down the STA path, and the
    // WiFi shim's begin() reports WL_CONNECTED. This makes the standby screen show
    // the clock and Wi-Fi icon (and avoids captive-portal AP mode). Seed only once.
    Settings &settings = controller.getSettings();
    if (apMode) {
        settings.setWifiSsid(""); // also drops credentials saved by an earlier run; the next normal run re-seeds
        settings.setWifiPassword("");
    } else {
        if (settings.getWifiSsid().isEmpty())
            settings.setWifiSsid("AnitaMate-Sim");
        if (settings.getWifiPassword().isEmpty())
            settings.setWifiPassword("simulator");
    }

    SdlDriver *drv = SdlDriver::getInstance();
    DisplayUI *ui = controller.getUI();
    if (previewState != nullptr) {
#ifndef ANITA_LEGACY_UI
        if (!anita_preview::apply(ui, previewState)) {
            fprintf(stderr, "Unknown --screen state '%s'. Known states:\n", previewState);
            anita_preview::list();
            return 2;
        }
#else
        fprintf(stderr, "--screen needs the Anita UI (env display-sim)\n");
        return 2;
#endif
    }
    const unsigned long start = millis();
    bool shotTaken = false;

    while (!drv->shouldQuit()) {
        controller.loop();      // connection lifecycle, comms pump, plugins
        controller.loopLogic(); // process + control logic (normally a FreeRTOS task)

        // Shot history sampling normally runs in its own FreeRTOS task (a no-op in
        // the sim), so drive record() here at its native cadence.
        {
            static unsigned long lastShotSample = 0;
            if (millis() - lastShotSample >= SHOT_LOG_SAMPLE_INTERVAL_MS) {
                lastShotSample = millis();
                ShotHistory.record();
            }
        }

        if (ui) {
            ui->loop();
            ui->loopProfiles();
        }
        gm_web_pump(); // service the embedded WebUI HTTP/WS server

        // Delete-all runs on its own task on the device (a no-op in the sim), so run it here
        if (ShotHistory.isDeleteAllInProgress()) {
            ShotHistory.runDeleteAll();
        }

        // Settings persistence normally runs in a deferred save task (a no-op in the
        // sim), so flush dirty settings to NVS periodically. save(true) is a cheap
        // no-op when nothing changed.
        {
            static unsigned long lastSave = 0;
            if (millis() - lastSave >= 2000) {
                lastSave = millis();
                controller.getSettings().save(true);
            }
        }

        // Simulated Bluetooth scale: feed the weight chosen with keys 0/3/4/5/6 into the controller like a
        // real scale would, settling over a few readings.
        {
            static unsigned long lastScale = 0;
            static float scaleWeight = 0.0f;
            if (g_simScaleTarget >= 0.0f && millis() - lastScale >= 100) {
                lastScale = millis();
                const float net = g_simScaleTarget - g_simScaleOffset; // what the scale displays after its last tare
                scaleWeight += (net - scaleWeight) * 0.35f;
                if (fabsf(net - scaleWeight) < 0.05f)
                    scaleWeight = net;
                controller.onVolumetricMeasurement(scaleWeight, VolumetricMeasurementSource::BLUETOOTH);
            }
        }

        pumpScriptedInput(inputs, millis() - start);
        drv->pumpAndRender();

        if (shotPath && !shotTaken && millis() - start >= shotDelayMs) {
            drv->screenshot(shotPath);
            shotTaken = true;
            break;
        }
        delay(5);
    }
    return 0;
}
