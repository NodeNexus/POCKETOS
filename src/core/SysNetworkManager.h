#ifndef SYS_NETWORK_MANAGER_H
#define SYS_NETWORK_MANAGER_H
// SysNetworkManager.h: keeps Wi-Fi connected without ever making the buttons wait.

#include <Arduino.h>
#include <WiFi.h>

enum class WifiState : uint8_t {
    Off,
    Idle,           // no network saved, or waiting before the next try
    Connecting,
    Connected,
    Setup           // the board is a hotspot for the setup page
};

class SysNetworkManager {
public:
    static SysNetworkManager& instance();

    void apply();                       // starts, stops or connects, as the settings say
    void update();                      // call in every loop
    void enterSetup();                  // hands Wi-Fi over to the setup page; apply() takes it back

    WifiState getState()    const { return _state; }
    bool      isConnected() const { return _state == WifiState::Connected; }

    String  getLocalIPStr() const { return isConnected() ? WiFi.localIP().toString() : String(); }
    int32_t getRSSI()       const { return isConnected() ? WiFi.RSSI() : 0; }
    uint8_t getBars()       const;      // 0 to 4

    void startScan();
    int  scanResult() const { return WiFi.scanComplete(); }     // -1 still looking, -2 failed

private:
    SysNetworkManager() = default;
    void connect();

    WifiState _state      = WifiState::Off;
    uint32_t  _since      = 0;
    bool      _toldFailed = false;
};

#endif
