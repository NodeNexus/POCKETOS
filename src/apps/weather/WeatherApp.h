#pragma once
// WeatherApp.h: weather now and for three days. WeatherService does the work.

#include "src/apps/App.h"

class WeatherApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void background() override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;

private:
    static const AppInfo _info;
};
