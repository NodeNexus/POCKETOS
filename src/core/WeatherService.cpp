#include "src/core/WeatherService.h"
#include "src/core/SettingsManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/debug.h"
#include "src/ui/TextUtils.h"
#include <ArduinoJson.h>

static constexpr uint32_t REFRESH_MS = 15 * 60 * 1000UL;
static constexpr uint32_t RETRY_MS   = 60 * 1000UL;

WeatherService& WeatherService::instance() {
    static WeatherService inst;
    return inst;
}

void WeatherService::update() {
    const Place& place = SettingsManager::instance().getPlace();
    if (place.name != _place) {         // another place was chosen
        _place = place.name;
        _ready = false;
        _error = nullptr;
        refresh();
    }

    if (_fetch.finished()) {
        if (_fetch.status != 200) fail(_fetch.status < 0 ? "No answer" : "Service error");
        else if (_locating) readPlace();
        else readForecast();
        _fetch.body = "";
        return;
    }

    if (_place.isEmpty() || _fetch.busy() || !SysNetworkManager::instance().isConnected()) return;
    if (!_forced && (int32_t)(millis() - _nextTry) < 0) return;

    _forced   = false;
    _nextTry  = millis() + RETRY_MS;
    _locating = !place.located;
    if (_locating) {
        _fetch.start("http://geocoding-api.open-meteo.com/v1/search?count=1&language=en&name=" + urlEncode(place.name));
    } else {
        _fetch.start("http://api.open-meteo.com/v1/forecast?latitude=" + String(place.latitude, 4) +
                     "&longitude=" + String(place.longitude, 4) +
                     "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,is_day"
                     "&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=3");
    }
}

void WeatherService::readPlace() {
    JsonDocument doc;
    if (deserializeJson(doc, _fetch.body)) return fail("Unclear answer");
    JsonVariant hit = doc["results"][0];
    if (hit.isNull()) return fail("Place not found");

    Place place     = SettingsManager::instance().getPlace();
    place.name      = hit["name"].as<const char*>();
    place.latitude  = hit["latitude"];
    place.longitude = hit["longitude"];
    place.located   = true;
    _place          = place.name;
    SettingsManager::instance().setPlace(place);
    LOG_INFO("Place: %s, %.3f %.3f", place.name.c_str(), place.latitude, place.longitude);
    refresh();
}

void WeatherService::readForecast() {
    JsonDocument doc;
    if (deserializeJson(doc, _fetch.body) || doc["current"].isNull()) return fail("Unclear answer");

    JsonObject current   = doc["current"];
    _weather.temperature = current["temperature_2m"];
    _weather.humidity    = current["relative_humidity_2m"];
    _weather.wind        = current["wind_speed_10m"];
    _weather.code        = current["weather_code"];
    _weather.daylight    = current["is_day"].as<int>() != 0;

    JsonObject daily = doc["daily"];
    _weather.dayCount = 0;
    for (const char* date : daily["time"].as<JsonArray>()) {
        const uint8_t i = _weather.dayCount;
        if (i >= 3 || !date) break;
        _weather.days[i] = { weekdayOf(date), daily["weather_code"][i],
                             (int)lroundf(daily["temperature_2m_max"][i]), (int)lroundf(daily["temperature_2m_min"][i]) };
        _weather.dayCount++;
    }

    Place place = SettingsManager::instance().getPlace();
    const int32_t offset = doc["utc_offset_seconds"];
    if (place.utcOffset != offset) {
        place.utcOffset = offset;
        SettingsManager::instance().setPlace(place);
    }

    _ready   = true;
    _error   = nullptr;
    _nextTry = millis() + REFRESH_MS;
}

void WeatherService::fail(const char* why) {
    LOG_WARN("Weather: %s", why);
    _error   = why;
    _nextTry = millis() + RETRY_MS;
}

WeatherState WeatherService::getState() const {
    if (SettingsManager::instance().getPlace().name.isEmpty()) return WeatherState::NoPlace;
    if (_ready) return WeatherState::Ready;
    if (!SysNetworkManager::instance().isConnected()) return WeatherState::Offline;
    if (_error && !_fetch.busy()) return WeatherState::Failed;
    return WeatherState::Loading;
}

const char* WeatherService::describe(int code) {
    switch (code) {
        case 0:  return "Clear";
        case 1:  return "Mostly clear";
        case 2:  return "Some clouds";
        case 3:  return "Cloudy";
        case 45: case 48: return "Fog";
        case 51: case 53: case 55: return "Drizzle";
        case 56: case 57: return "Icy drizzle";
        case 61: return "Light rain";
        case 63: return "Rain";
        case 65: return "Heavy rain";
        case 66: case 67: return "Icy rain";
        case 71: return "Light snow";
        case 73: return "Snow";
        case 75: return "Heavy snow";
        case 77: return "Snow grains";
        case 80: case 81: return "Showers";
        case 82: return "Downpour";
        case 85: case 86: return "Snow showers";
        case 95: return "Thunderstorm";
        case 96: case 99: return "Hailstorm";
        default: return "Unknown";
    }
}
