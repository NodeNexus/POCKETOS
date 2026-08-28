#include "src/core/SettingsManager.h"
#include "src/board_config.h"
#include "src/debug.h"

SettingsManager& SettingsManager::instance() {
    static SettingsManager inst;
    return inst;
}

void SettingsManager::init() {
    load();
    LOG_INFO("Settings loaded: theme %d, brightness %d, Wi-Fi %s", (int)_theme, _brightness, _wifiEnabled ? "on" : "off");
}

// Keys can have 15 characters at most.
void SettingsManager::load() {
    _prefs.begin(NVS_NAMESPACE, false);
    _brightness   = _prefs.getUChar("brightness", BL_DEFAULT_BRIGHTNESS);
    _rotation     = _prefs.getUChar("rotation", 0) % 4;
    _theme        = (ThemeId)_prefs.getUChar("theme", (uint8_t)ThemeId::DARK);
    _sleepTimeout = _prefs.getULong("sleep_ms", POWER_SLEEP_TIMEOUT_MS);
    _wifiEnabled  = _prefs.getBool("wifi_en", false);
    _wifiSSID     = _prefs.getString("wifi_ssid", "");
    _wifiPassword = _prefs.getString("wifi_pass", "");
    _place.name      = _prefs.getString("place", "");
    _place.latitude  = _prefs.getFloat("lat", 0);
    _place.longitude = _prefs.getFloat("lon", 0);
    _place.located   = _prefs.getBool("located", false);
    _place.utcOffset = _prefs.getLong("utc_offset", 0);
    _monitor         = _prefs.getString("monitor", "");
    _prefs.end();

    if (_theme >= ThemeId::THEME_COUNT) _theme = ThemeId::DARK;
    if (_brightness < 20) _brightness = BL_DEFAULT_BRIGHTNESS;     // never start with a black screen
    _dirty = false;
}

void SettingsManager::save() {
    if (!_dirty) return;
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.putUChar("brightness", _brightness);
    _prefs.putUChar("rotation", _rotation);
    _prefs.putUChar("theme", (uint8_t)_theme);
    _prefs.putULong("sleep_ms", _sleepTimeout);
    _prefs.putBool("wifi_en", _wifiEnabled);
    _prefs.putString("wifi_ssid", _wifiSSID);
    _prefs.putString("wifi_pass", _wifiPassword);
    _prefs.putString("place", _place.name);
    _prefs.putFloat("lat", _place.latitude);
    _prefs.putFloat("lon", _place.longitude);
    _prefs.putBool("located", _place.located);
    _prefs.putLong("utc_offset", _place.utcOffset);
    _prefs.putString("monitor", _monitor);
    _prefs.end();
    _dirty = false;
    LOG_INFO("Settings saved");
}

void SettingsManager::resetToDefaults() {
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.clear();
    _prefs.end();
    load();
    LOG_WARN("Settings reset");
}

void SettingsManager::setWifiCredentials(const String& ssid, const String& password) {
    change(_wifiSSID, ssid);
    change(_wifiPassword, password);
}

void SettingsManager::setPlace(const Place& place) {
    _place = place;
    _dirty = true;
}
