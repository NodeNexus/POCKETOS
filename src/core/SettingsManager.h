#pragma once
// SettingsManager.h: what PocketOS remembers without power.
//
// The values live in the chip's flash (Preferences). They are read once at the start and written by
// save(), which does nothing when nothing changed. The Wi-Fi password is stored as plain text, as
// most small devices do: whoever holds the board can read it.

#include <Arduino.h>
#include <Preferences.h>
#include "src/ui/Theme.h"
#include "src/system_config.h"

struct Place {
    String  name;                       // as typed, or as the weather service spells it
    float   latitude  = 0;
    float   longitude = 0;
    bool    located   = false;          // latitude and longitude are known
    int32_t utcOffset = 0;              // seconds east of UTC, sets the clock
};

class SettingsManager {
public:
    static SettingsManager& instance();

    void init();
    void save();
    void resetToDefaults();

    uint8_t getBrightness() const { return _brightness; }
    void    setBrightness(uint8_t v) { change(_brightness, v); }

    uint8_t getRotation() const { return _rotation; }
    void    setRotation(uint8_t v) { change(_rotation, v); }

    ThemeId getTheme() const { return _theme; }
    void    setTheme(ThemeId v) { change(_theme, v); }

    uint32_t getSleepTimeout() const { return _sleepTimeout; }      // ms, 0 means never
    void     setSleepTimeout(uint32_t v) { change(_sleepTimeout, v); }

    bool   getWifiEnabled() const { return _wifiEnabled; }
    void   setWifiEnabled(bool v) { change(_wifiEnabled, v); }
    String getWifiSSID() const { return _wifiSSID; }
    String getWifiPassword() const { return _wifiPassword; }
    void   setWifiCredentials(const String& ssid, const String& password);

    const Place& getPlace() const { return _place; }
    void         setPlace(const Place& place);

    String getMonitorAddress() const { return _monitor; }           // for example 192.168.1.50:5000
    void   setMonitorAddress(const String& v) { change(_monitor, v); }

private:
    SettingsManager() = default;
    void load();
    template <typename T> void change(T& field, const T& value) {
        if (field == value) return;
        field  = value;
        _dirty = true;
    }

    Preferences _prefs;
    uint8_t     _brightness;
    uint8_t     _rotation;
    ThemeId     _theme;
    uint32_t    _sleepTimeout;
    bool        _wifiEnabled;
    String      _wifiSSID;
    String      _wifiPassword;
    Place       _place;
    String      _monitor;
    bool        _dirty = false;
};
