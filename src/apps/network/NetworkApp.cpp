#include "src/apps/network/NetworkApp.h"
#include "src/apps/AppIcons.h"
#include "src/apps/setup/SetupApp.h"
#include "src/core/AppManager.h"
#include "src/core/SettingsManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

const AppInfo NetworkApp::_info = { "Network", ICON_NETWORK };

enum { ROW_NAME, ROW_ADDRESS, ROW_SIGNAL, ROW_SCAN, ROW_SETUP };

void NetworkApp::onEnter() {
    _page  = Page::Main;
    _count = 0;
    _menu.clear();
    buildMain();
}

void NetworkApp::buildMain() {
    SysNetworkManager& net = SysNetworkManager::instance();
    const String ssid = SettingsManager::instance().getWifiSSID();
    static const char* const states[] = { "off", "waiting", "connecting", "", "setup" };

    _menu.rebuild();
    _menu.addItem(ssid.isEmpty() ? String("No network yet") : ssid, states[(int)net.getState()]);
    _menu.addItem("IP", net.isConnected() ? net.getLocalIPStr() : String("-"));
    _menu.addItem("Signal", net.isConnected() ? String(net.getRSSI()) + " dBm" : String("-"));
    _menu.addItem("Look around", ">");
    _menu.addItem("Set up by phone", ">");
}

void NetworkApp::readScan() {
    const int found = SysNetworkManager::instance().scanResult();
    if (found == WIFI_SCAN_RUNNING) return;
    _scanning = false;
    _menu.clear();
    for (int i = 0; i < found && i < MENU_MAX_ITEMS; i++) {
        const String name = WiFi.SSID(i);
        _menu.addItem(name.isEmpty() ? String("(hidden)") : name, String(WiFi.RSSI(i)));
    }
    WiFi.scanDelete();
}

void NetworkApp::update(uint32_t deltaMs) {
    if (_scanning) readScan();
    _tick += deltaMs;
    if (_tick < 1000) return;
    _tick = 0;
    if (_page == Page::Main) buildMain();
    if (!SysNetworkManager::instance().isConnected()) return;
    if (_count == SAMPLES) memmove(_signal, _signal + 1, --_count * sizeof(_signal[0]));
    _signal[_count++] = SysNetworkManager::instance().getRSSI();
}

void NetworkApp::handleInput(AppEvent event) {
    if (event == AppEvent::BTN_SELECT_LONG || (_page == Page::Signal && event == AppEvent::BTN_SELECT_SHORT)) {
        _page     = Page::Main;
        _scanning = false;
        _menu.clear();
        buildMain();
        return;
    }
    if (_page == Page::Signal || _menu.handle(event) || event != AppEvent::BTN_SELECT_SHORT) return;

    const uint8_t row = _menu.getSelected();
    if (_page == Page::Scan || row == ROW_SCAN) {
        if (_scanning || !SettingsManager::instance().getWifiEnabled()) { _page = Page::Scan; return; }
        _page     = Page::Scan;
        _scanning = true;
        _menu.clear();
        SysNetworkManager::instance().startScan();
    } else if (row == ROW_SETUP) {
        AppManager::instance().launchApp(&SetupApp::instance());
    } else if (row == ROW_SIGNAL && SysNetworkManager::instance().isConnected()) {
        _page = Page::Signal;
    }
}

void NetworkApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    StatusBar::render(tft);

    if (_page == Page::Signal) {
        const int now = SysNetworkManager::instance().getRSSI();
        Widgets::drawHeader(tft, "Signal");
        tft.setTextColor(c.primary);
        tft.drawString(now ? String(now) + " dBm" : String("lost"), 8, BODY_TOP + 5, 2);
        tft.setTextColor(c.textMuted);
        const char* words = !now ? "" : now >= -55 ? "excellent" : now >= -65 ? "good" : now >= -75 ? "weak" : "very weak";
        tft.drawString(words, SCREEN_WIDTH - 8 - tft.textWidth(words, 1), BODY_TOP + 10, 1);
        Widgets::drawChart(tft, 8, BODY_TOP + 26, SCREEN_WIDTH - 16, 52, _signal, _count, -95, -35, c.primary);
        tft.setTextColor(c.textMuted);
        Widgets::drawCentered(tft, "last minute", SCREEN_HEIGHT - 11, 1);
        return;
    }

    Widgets::drawHeader(tft, _page == Page::Scan ? "Networks" : "Network");
    if (_page == Page::Scan && !SettingsManager::instance().getWifiEnabled()) Widgets::drawMessage(tft, "Wi-Fi is off.\nTurn it on in\nSetup > Wi-Fi", c.textMuted);
    else if (_scanning) Widgets::drawMessage(tft, "Looking around...", c.textMuted);
    else if (!_menu.getCount()) Widgets::drawMessage(tft, "Nothing found.\nSELECT looks again.", c.textMuted);
    else _menu.render(tft);
}
