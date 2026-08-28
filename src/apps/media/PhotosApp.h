#pragma once
// PhotosApp.h: the JPG photos in /PocketOS/photos, one by one or as a slideshow.

#include "src/apps/App.h"
#include "src/core/StorageManager.h"
#include "src/ui/Menu.h"

class PhotosApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _viewing; }
    bool keepsScreenOn() const override { return _viewing && _slideshow; }

private:
    void show(int index);

    FileInfo _photos[32];
    uint16_t _count     = 0;
    Menu     _menu;
    bool     _viewing   = false;
    bool     _slideshow = false;
    bool     _drawn     = false;        // the current photo is on the canvas
    uint32_t _waited    = 0;
    static const AppInfo _info;
};
