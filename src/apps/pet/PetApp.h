#pragma once
// PetApp.h: a small pet that wants food, fun and sleep.
//
// Its needs are saved on the SD card, or in the chip when there is no card. While the clock runs it
// also gets hungry when you are away.

#include "src/apps/App.h"

class PetApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void onExit() override { save(); }
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;

private:
    void load();
    void save();
    void age(int points);               // lowers all three values
    void drawPet(TFT_eSPI& tft);

    int      _food = 60, _fun = 60, _rest = 60;     // 0 to 100
    int      _action    = 0;                        // chosen button: feed, play, sleep
    int      _playing   = -1;                       // action on the screen at the moment, or -1
    uint32_t _actionAt  = 0;
    uint32_t _ageTimer  = 0;
    static const AppInfo _info;
};
