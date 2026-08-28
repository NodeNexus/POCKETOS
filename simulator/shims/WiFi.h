#pragma once
// WiFi.h of the simulator: the networks come from the page or test that runs the board.
#include <Arduino.h>

enum wifi_mode_t { WIFI_OFF, WIFI_STA, WIFI_AP, WIFI_AP_STA };
enum wl_status_t { WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_DISCONNECTED = 6 };
enum wifi_auth_mode_t { WIFI_AUTH_OPEN, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK };
#define WIFI_SCAN_RUNNING (-1)
#define WIFI_SCAN_FAILED  (-2)

struct IPAddress {
    uint8_t part[4];
    String toString() const {
        char out[16];
        snprintf(out, sizeof(out), "%u.%u.%u.%u", part[0], part[1], part[2], part[3]);
        return String(out);
    }
};

class WiFiClient {};

class WiFiClass {
public:
    bool        mode(wifi_mode_t mode);
    void        setAutoReconnect(bool) {}
    void        begin(const char* ssid, const char* password = nullptr);
    bool        disconnect(bool = false, bool = false);
    wl_status_t status();
    IPAddress   localIP();
    int32_t     RSSI();
    String      SSID();

    int16_t          scanNetworks(bool background = false);
    int16_t          scanComplete();
    void             scanDelete();
    String           SSID(uint8_t i);
    int32_t          RSSI(uint8_t i);
    wifi_auth_mode_t encryptionType(uint8_t i);

    bool      softAP(const char* ssid, const char* password = nullptr);
    bool      softAPdisconnect(bool = false);
    IPAddress softAPIP() { return { { 192, 168, 4, 1 } }; }
    uint8_t   softAPgetStationNum();
};
extern WiFiClass WiFi;
