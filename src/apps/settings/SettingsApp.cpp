#include "src/apps/settings/SettingsApp.h"
#include "src/apps/AppIcons.h"
#include "src/apps/setup/SetupApp.h"
#include "src/board_config.h"
#include "src/core/AppManager.h"
#include "src/core/DisplayManager.h"
#include "src/core/NotificationManager.h"
#include "src/core/SettingsManager.h"
#include "src/core/StorageManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/system_config.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

const AppInfo SettingsApp::_info = { "Setup", ICON_SETUP };

static const uint8_t BRIGHTNESS[] = { 60, 110, 180, 255 };
static const struct { uint32_t ms; const char* name; } SLEEP[] = {
    { 30000, "30 s" }, { 60000, "1 min" }, { 300000, "5 min" }, { 0, "never" },
};

void SettingsApp::onEnter() {
    open(_returnTo);
    _returnTo = Page::Main;
}

void SettingsApp::onExit() {
    _dialog = Dialog();
    SettingsManager::instance().save();
}

void SettingsApp::open(Page page) {
    SettingsManager::instance().save();
    _page = page;
    _menu.clear();
    build();
    if (page == Page::Main) _menu.setSelected(_mainRow);
}

void SettingsApp::build() {
    SettingsManager& s = SettingsManager::instance();
    StorageManager&  card = StorageManager::instance();
    static const char* const wifiStates[] = { "off", "waiting", "connecting", "connected", "setup" };
    _menu.rebuild();

    switch (_page) {
        case Page::Main:
            for (const char* name : { "Screen", "Colours", "Wi-Fi", "Storage", "About" }) _menu.addItem(name, ">");
            break;

        case Page::Screen: {
            const char* sleep = "custom";
            for (auto& option : SLEEP) if (option.ms == s.getSleepTimeout()) sleep = option.name;
            _menu.addItem("Brightness", String((s.getBrightness() * 100 + 127) / 255) + " %");
            _menu.addItem("Screen off", sleep);
            _menu.addItem("Turn picture", String(s.getRotation() * 90) + " deg");
            break;
        }
        case Page::Colours: {
            const char* names[] = { "Dark", "Light", "Cyber" };
            for (int i = 0; i < 3; i++) _menu.addItem(names[i], s.getTheme() == (ThemeId)i ? "in use" : "");
            break;
        }
        case Page::Wifi:
            _menu.addItem("Wi-Fi", s.getWifiEnabled() ? "on" : "off");
            _menu.addItem(s.getWifiSSID().isEmpty() ? String("No network yet") : s.getWifiSSID(),
                          s.getWifiSSID().isEmpty() ? "" : wifiStates[(int)SysNetworkManager::instance().getState()]);
            _menu.addItem("Set up by phone", ">");
            if (!s.getWifiSSID().isEmpty()) _menu.addItem("Forget network");
            break;

        case Page::Storage:
            _menu.addItem("SD card", card.isAvailable() ? String(card.cardSizeMB()) + " MB" : String("none"));
            if (card.isAvailable()) {
                _menu.addItem("Used", String(card.usedMB()) + " MB");
                _menu.addItem("Free", String(card.freeMB()) + " MB");
            }
            _menu.addItem("Look for a card");
            break;

        case Page::About: break;
    }
}

void SettingsApp::select(uint8_t row) {
    SettingsManager& s = SettingsManager::instance();
    switch (_page) {
        case Page::Main:
            _mainRow = row;
            open((Page)(row + 1));
            return;

        case Page::Screen:
            if (row == 0) {
                uint8_t next = BRIGHTNESS[0];
                for (uint8_t value : BRIGHTNESS) if (value > s.getBrightness()) { next = value; break; }
                s.setBrightness(next);
                DisplayManager::instance().setBrightness(next);
            } else if (row == 1) {
                size_t i = 0;
                while (i < 4 && SLEEP[i].ms != s.getSleepTimeout()) i++;
                s.setSleepTimeout(SLEEP[(i + 1) % 4].ms);
            } else {
                s.setRotation((s.getRotation() + 1) % 4);
                DisplayManager::instance().setRotation(s.getRotation());
            }
            break;

        case Page::Colours:
            s.setTheme((ThemeId)row);
            Theme::instance().setTheme((ThemeId)row);
            break;

        case Page::Wifi:
            if (row == 0) {
                s.setWifiEnabled(!s.getWifiEnabled());
                SysNetworkManager::instance().apply();
            } else if (row == 2) {
                _returnTo = Page::Wifi;
                AppManager::instance().launchApp(&SetupApp::instance());
                return;
            } else if (row == 3) {
                _dialog.ask("Forget it?", "Network and password", "Forget");
            }
            break;

        case Page::Storage:
            if (row == _menu.getCount() - 1) {
                NotificationManager::instance().push(StorageManager::instance().remount() ? "SD card found" : "No SD card found");
                _menu.clear();
            }
            break;

        case Page::About:
            _dialog.ask("Reset all?", "Settings and Wi-Fi", "Reset");
            break;
    }
    build();
}

void SettingsApp::confirmed() {
    SettingsManager& s = SettingsManager::instance();
    if (_page == Page::Wifi) {
        s.setWifiCredentials("", "");
        NotificationManager::instance().push("Network forgotten");
    } else {
        s.resetToDefaults();
        Theme::instance().setTheme(s.getTheme());
        DisplayManager::instance().setRotation(s.getRotation());
        DisplayManager::instance().setBrightness(s.getBrightness());
        NotificationManager::instance().push("Settings reset");
    }
    s.save();
    SysNetworkManager::instance().apply();
    build();
}

void SettingsApp::update(uint32_t deltaMs) {
    _tick += deltaMs;
    if (_tick < 500) return;
    _tick = 0;
    if (_page == Page::Wifi) build();           // the state of the connection changes by itself
}

void SettingsApp::handleInput(AppEvent event) {
    if (_dialog.isOpen()) {
        if (_dialog.handle(event)) confirmed();
    } else if (event == AppEvent::BTN_SELECT_LONG) {
        open(Page::Main);
    } else if (_page == Page::About) {
        if (event == AppEvent::BTN_SELECT_SHORT) select(0);
    } else if (!_menu.handle(event) && event == AppEvent::BTN_SELECT_SHORT) {
        select(_menu.getSelected());
    }
}

void SettingsApp::render(TFT_eSPI& tft) {
    static const char* const titles[] = { "Setup", "Screen", "Colours", "Wi-Fi", "Storage", "About" };
    StatusBar::render(tft);
    Widgets::drawHeader(tft, titles[(int)_page]);
    if (_page == Page::About) drawAbout(tft);
    else _menu.render(tft);
    _dialog.render(tft);
}

void SettingsApp::drawAbout(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const uint32_t minutes = millis() / 60000;
    const String rows[][2] = {
        { "PocketOS", POCKETOS_VERSION },
        { "Chip", String(ESP.getChipModel()) },
        { "Speed", String(ESP.getCpuFreqMHz()) + " MHz" },
        { "Free memory", String(ESP.getFreeHeap() / 1024) + " KB" },
        { "Flash", String(ESP.getFlashChipSize() / 1048576) + " MB" },
        { "Running for", minutes < 60 ? String(minutes) + " min" : String(minutes / 60) + " h " + String(minutes % 60) + " min" },
    };
    int16_t y = BODY_TOP + 5;
    for (auto& row : rows) {
        tft.setTextColor(c.textMuted);
        tft.drawString(row[0], 6, y, 1);
        tft.setTextColor(c.text);
        tft.drawString(row[1], SCREEN_WIDTH - 6 - row[1].length() * 6, y, 1);
        y += 12;
    }
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, "SELECT: reset all", SCREEN_HEIGHT - 12, 1);
}
