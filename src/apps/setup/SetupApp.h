#pragma once
// SetupApp.h: the screen that goes with the setup page. Opened from Settings, Network and Weather.

#include "src/apps/App.h"
#include "src/ui/QrCode.h"

class SetupApp : public App {
public:
    static SetupApp& instance();

    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void onExit() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool keepsScreenOn() const override { return true; }

private:
    void drawCode(TFT_eSPI& tft);
    void drawText(TFT_eSPI& tft);

    QrCode _code;
    bool   _asText = false;
    static const AppInfo _info;
};
