#include "src/core/SysNetworkManager.h"
#include "src/core/NotificationManager.h"
#include "src/core/SettingsManager.h"
#include "src/core/TimeManager.h"
#include "src/debug.h"
#include "src/system_config.h"

SysNetworkManager& SysNetworkManager::instance() {
    static SysNetworkManager inst;
    return inst;
}

void SysNetworkManager::apply() {
    _toldFailed = false;
    if (!SettingsManager::instance().getWifiEnabled()) {
        WiFi.disconnect();
        WiFi.mode(WIFI_OFF);
        _state = WifiState::Off;
        return;
    }
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);       // update() decides when to try again
    WiFi.disconnect();
    connect();
}

void SysNetworkManager::connect() {
    const String ssid = SettingsManager::instance().getWifiSSID();
    _since = millis();
    if (ssid.isEmpty()) { _state = WifiState::Idle; return; }
    LOG_INFO("Connecting to %s", ssid.c_str());
    WiFi.begin(ssid.c_str(), SettingsManager::instance().getWifiPassword().c_str());
    _state = WifiState::Connecting;
}

void SysNetworkManager::update() {
    const uint32_t waited = millis() - _since;
    switch (_state) {
        case WifiState::Connecting:
            if (WiFi.status() == WL_CONNECTED) {
                _state      = WifiState::Connected;
                _toldFailed = false;
                LOG_INFO("Connected, address %s", WiFi.localIP().toString().c_str());
                NotificationManager::instance().push("Wi-Fi connected", 1500);
                TimeManager::instance().startSync();
            } else if (waited > WIFI_CONNECT_TIMEOUT_MS) {
                WiFi.disconnect();
                _state = WifiState::Idle;
                _since = millis();
                LOG_WARN("No Wi-Fi connection");
                if (!_toldFailed) NotificationManager::instance().push("No Wi-Fi connection");
                _toldFailed = true;
            }
            break;

        case WifiState::Connected:
            if (WiFi.status() != WL_CONNECTED) {
                LOG_WARN("Wi-Fi connection lost");
                connect();
            }
            break;

        case WifiState::Idle:
            if (waited > WIFI_RETRY_MS && !SettingsManager::instance().getWifiSSID().isEmpty()) connect();
            break;

        default: break;
    }
}

void SysNetworkManager::enterSetup() {
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA);
    _state = WifiState::Setup;
}

void SysNetworkManager::startScan() {
    if (_state == WifiState::Connecting) {      // the chip cannot do both at once
        WiFi.disconnect();
        _state = WifiState::Idle;
        _since = millis();
    }
    WiFi.scanDelete();
    WiFi.scanNetworks(true);                    // true: in the background
}

uint8_t SysNetworkManager::getBars() const {
    if (!isConnected()) return 0;
    const int32_t rssi = WiFi.RSSI();
    return rssi >= -55 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : 1;
}
