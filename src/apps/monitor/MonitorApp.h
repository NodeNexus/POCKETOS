#pragma once
// MonitorApp.h: load, memory and temperature of a Raspberry Pi on the same network.
//
// The Pi runs tools/pi_status.py from this repository. Its address comes from the setup page.

#include "src/apps/App.h"
#include "src/core/HttpFetch.h"

class MonitorApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool keepsScreenOn() const override { return _ready; }

private:
    static constexpr int SAMPLES = 40;
    void read();

    HttpFetch   _fetch;
    uint32_t    _nextTry = 0;
    bool        _ready   = false;
    const char* _error   = nullptr;

    String  _name;
    float   _cpu = 0, _ram = 0, _ramTotal = 0, _temperature = 0;
    int16_t _history[SAMPLES];
    int     _count = 0;
    static const AppInfo _info;
};
