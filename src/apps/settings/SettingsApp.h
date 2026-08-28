#pragma once
// SettingsApp.h: screen, colours, Wi-Fi, SD card and facts about the board. Changes are saved when a
// page is left.

#include "src/apps/App.h"
#include "src/ui/Dialog.h"
#include "src/ui/Menu.h"

class SettingsApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void onExit() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _page != Page::Main || _dialog.isOpen(); }

private:
    enum class Page : uint8_t { Main, Screen, Colours, Wifi, Storage, About };

    void open(Page page);
    void build();                       // fills the list of the current page
    void select(uint8_t row);
    void confirmed();                   // the answer to the dialog was yes
    void drawAbout(TFT_eSPI& tft);

    Page     _page = Page::Main;
    Page     _returnTo = Page::Main;    // where to go on after the setup by phone
    uint8_t  _mainRow = 0;              // to come back to the same row
    Menu     _menu;
    Dialog   _dialog;
    uint32_t _tick = 0;
    static const AppInfo _info;
};
