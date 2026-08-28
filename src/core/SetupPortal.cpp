#include "src/core/SetupPortal.h"
#include "src/core/SetupPage.h"
#include "src/core/SettingsManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/debug.h"
#include "src/system_config.h"
#include <ArduinoJson.h>
#include <WiFi.h>

static constexpr uint32_t GOODBYE_MS = 1500;        // time for the phone to receive the last answer

SetupPortal& SetupPortal::instance() {
    static SetupPortal inst;
    return inst;
}

void SetupPortal::start() {
    _savedAt = 0;
    snprintf(_password, sizeof(_password), "%08lu", (unsigned long)(esp_random() % 100000000UL));

    SysNetworkManager::instance().enterSetup();
    WiFi.softAP(SETUP_AP_NAME, _password);
    WiFi.scanNetworks(true);
    _dns.start();                                   // sends every address to this board, so the page opens by itself

    if (!_routesReady) {
        _routesReady = true;
        _server.on("/", HTTP_GET, [this] { _server.send(200, "text/html; charset=utf-8", SETUP_PAGE); });
        _server.on("/api/state", HTTP_GET, [this] { sendState(); });
        _server.on("/api/save", HTTP_POST, [this] { save(); });
        _server.onNotFound([this] {
            _server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
            _server.send(302, "text/plain", "");
        });
    }
    _server.begin();
    LOG_INFO("Setup page open at %s", WiFi.softAPIP().toString().c_str());
}

void SetupPortal::stop() {
    _server.stop();
    _dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.scanDelete();
    SysNetworkManager::instance().apply();
}

void SetupPortal::update() {
    _server.handleClient();
}

bool SetupPortal::isPhoneConnected() const { return WiFi.softAPgetStationNum() > 0; }
bool SetupPortal::isDone() const { return _savedAt && millis() - _savedAt > GOODBYE_MS; }

void SetupPortal::sendState() {
    SettingsManager& s = SettingsManager::instance();
    JsonDocument doc;
    doc["ssid"]    = s.getWifiSSID();
    doc["place"]   = s.getPlace().name;
    doc["monitor"] = s.getMonitorAddress();

    const int found = WiFi.scanComplete();
    doc["scanning"] = found == WIFI_SCAN_RUNNING;
    JsonArray networks = doc["networks"].to<JsonArray>();
    for (int i = 0; i < found && i < 20; i++) {
        const String name = WiFi.SSID(i);
        if (name.isEmpty()) continue;               // hidden
        JsonObject network = networks.add<JsonObject>();
        network["name"]   = name;
        network["signal"] = WiFi.RSSI(i);
        network["open"]   = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    }

    String out;
    serializeJson(doc, out);
    _server.sendHeader("Cache-Control", "no-store");
    _server.send(200, "application/json", out);
}

void SetupPortal::save() {
    String ssid = _server.arg("ssid"), password = _server.arg("password");
    String place = _server.arg("place"), monitor = _server.arg("monitor");
    place.trim();
    monitor.trim();
    if (monitor.startsWith("http://")) monitor = monitor.substring(7);
    while (monitor.endsWith("/")) monitor = monitor.substring(0, monitor.length() - 1);

    SettingsManager& s = SettingsManager::instance();
    const bool keepsPassword = password.isEmpty() && ssid == s.getWifiSSID() && !s.getWifiPassword().isEmpty();

    const char* problem = nullptr;
    if (ssid.isEmpty() || ssid.length() > 32) problem = "Choose a network.";
    else if (!password.isEmpty() && password.length() < 8) problem = "A Wi-Fi password has at least 8 characters.";
    else if (password.length() > 63) problem = "That password is too long.";
    else if (place.length() > 60 || monitor.length() > 60) problem = "That entry is too long.";
    if (problem) { _server.send(400, "text/plain; charset=utf-8", problem); return; }

    s.setWifiCredentials(ssid, keepsPassword ? s.getWifiPassword() : password);
    s.setWifiEnabled(true);
    if (place != s.getPlace().name) {
        Place chosen;
        chosen.name = place;
        s.setPlace(chosen);
    }
    s.setMonitorAddress(monitor);
    s.save();

    _server.send(200, "text/plain; charset=utf-8", "Saved.");
    _savedAt = millis() | 1;                        // never 0
}
