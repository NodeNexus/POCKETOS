#pragma once
// NetworkApp.h: the current connection, its signal over the last minute, and the networks around.

#include "src/apps/App.h"
#include "src/ui/Menu.h"

class NetworkApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _page != Page::Main; }
    bool keepsScreenOn() const override { return _page == Page::Signal; }

private:
    enum class Page : uint8_t { Main, Signal, Scan };
    static constexpr int SAMPLES = 60;

    void buildMain();
    void readScan();

    Page     _page     = Page::Main;
    Menu     _menu;
    bool     _scanning = false;
    int16_t  _signal[SAMPLES];
    int      _count = 0;
    uint32_t _tick  = 0;
    static const AppInfo _info;
};
