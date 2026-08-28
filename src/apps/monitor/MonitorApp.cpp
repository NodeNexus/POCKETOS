#include "src/apps/monitor/MonitorApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/SettingsManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/ui/StatusBar.h"
#include "src/ui/TextUtils.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"
#include <ArduinoJson.h>

static constexpr uint32_t REFRESH_MS = 5000, RETRY_MS = 10000;

const AppInfo MonitorApp::_info = { "Monitor", ICON_MONITOR };

void MonitorApp::onEnter() {
    _ready   = false;
    _error   = nullptr;
    _count   = 0;
    _nextTry = millis();
}

void MonitorApp::update(uint32_t) {
    if (_fetch.finished()) {
        read();
        _fetch.body = "";
        _nextTry = millis() + (_error ? RETRY_MS : REFRESH_MS);
    }
    const String address = SettingsManager::instance().getMonitorAddress();
    if (address.isEmpty() || _fetch.busy() || (int32_t)(millis() - _nextTry) < 0) return;
    if (!SysNetworkManager::instance().isConnected()) return;
    _fetch.start("http://" + address + "/status");
}

void MonitorApp::read() {
    JsonDocument doc;
    _error = nullptr;
    if (_fetch.status < 0) _error = "No answer from";
    else if (_fetch.status != 200 || deserializeJson(doc, _fetch.body) || !doc["cpu"].is<float>()) _error = "Unclear answer from";
    if (_error) { _ready = false; return; }

    _name        = toPlainText(doc["name"] | "Raspberry Pi");
    _cpu         = doc["cpu"];
    _ram         = doc["ram"] | 0.0f;
    _ramTotal    = doc["ram_total"] | 0.0f;
    _temperature = doc["temp"] | NAN;           // not every computer has a sensor
    _ready       = true;

    if (_count == SAMPLES) memmove(_history, _history + 1, --_count * sizeof(_history[0]));
    _history[_count++] = (int16_t)lroundf(_cpu);
}

void MonitorApp::handleInput(AppEvent event) {
    if (event == AppEvent::BTN_SELECT_SHORT) _nextTry = millis();
}

void MonitorApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const String address = SettingsManager::instance().getMonitorAddress();
    StatusBar::render(tft);
    Widgets::drawHeader(tft, _ready ? _name.c_str() : "Monitor");

    if (address.isEmpty()) return Widgets::drawMessage(tft, "No Raspberry Pi yet.\nAdd its address in\nSetup > Wi-Fi", c.textMuted);
    if (!_ready && !SysNetworkManager::instance().isConnected()) return Widgets::drawMessage(tft, "Not connected\nto Wi-Fi.", c.textMuted);
    if (_error) return Widgets::drawMessage(tft, (String(_error) + "\n" + fitText(address, SCREEN_WIDTH) + "\n\nSELECT tries again").c_str(), c.textMuted);
    if (!_ready) return Widgets::drawMessage(tft, "Asking the Pi...", c.textMuted);

    const auto row = [&](int16_t y, const char* label, const String& value, int percent, uint16_t color) {
        tft.setTextColor(c.textMuted);
        tft.drawString(label, 6, y, 1);
        tft.setTextColor(c.text);
        tft.drawString(value, SCREEN_WIDTH - 6 - value.length() * 6, y, 1);
        Widgets::drawBar(tft, 6, y + 10, SCREEN_WIDTH - 12, 4, percent, color);
    };
    const auto level = [&](float value, float warn, float bad) { return value >= bad ? c.error : value >= warn ? c.warning : c.success; };

    row(BODY_TOP + 4, "Processor", String(_cpu, 0) + " %", _cpu, level(_cpu, 70, 90));
    if (_ramTotal > 0) row(BODY_TOP + 22, "Memory", String(_ram / 1024, 1) + "/" + String(_ramTotal / 1024, 1) + " GB", 100 * _ram / _ramTotal, level(100 * _ram / _ramTotal, 75, 90));
    else row(BODY_TOP + 22, "Memory", String(_ram, 0) + " MB", 0, c.success);
    if (isnan(_temperature)) row(BODY_TOP + 40, "Temperature", "unknown", 0, c.success);
    else row(BODY_TOP + 40, "Temperature", String(_temperature, 1) + " C", _temperature, level(_temperature, 65, 80));
    Widgets::drawChart(tft, 6, BODY_TOP + 60, SCREEN_WIDTH - 12, 34, _history, _count, 0, 100, c.primary);
}
