#ifndef EVENTLOGPLUGIN_H
#define EVENTLOGPLUGIN_H

#include <display/core/Plugin.h>

class Controller;
class PluginManager;

// Feeds the event log (core/EventLog.h) from the plugin events and a few polled states, and writes it out.
// The UI adds what only it knows (the popups and warnings it shows).
class EventLogPlugin : public Plugin {
  public:
    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override;

  private:
    void pollProcess();
    void pollScale();
    void pollHeap();

    Controller *controller = nullptr;
    bool wasActive = false;
    int activeType = -1;
    bool scaleWasConnected = false;
    bool heapLow = false;
    unsigned long lastPoll = 0;
};

#endif // EVENTLOGPLUGIN_H
