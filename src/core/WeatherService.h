#pragma once
// WeatherService.h: looks up the chosen place and keeps its weather up to date.
//
// Source: open-meteo.com, free and without a key. It also tells how far the place is from UTC, which
// sets the clock.

#include <Arduino.h>
#include "src/core/HttpFetch.h"

struct WeatherDay {
    uint8_t weekday;                    // 0 is Sunday
    int     code, high, low;
};

struct Weather {
    float      temperature;             // °C
    int        humidity;                // %
    float      wind;                    // km/h
    int        code;                    // WMO weather code
    bool       daylight;
    uint8_t    dayCount;
    WeatherDay days[3];
};

enum class WeatherState : uint8_t { NoPlace, Offline, Loading, Ready, Failed };

class WeatherService {
public:
    static WeatherService& instance();

    void update();                      // call in every loop
    void refresh() { _nextTry = 0; _forced = true; }

    WeatherState   getState() const;
    const Weather& getWeather() const { return _weather; }
    const char*    getError() const { return _error; }
    bool           isBusy() const { return _fetch.busy(); }

    static const char* describe(int code);          // "Light rain", 12 letters at most

private:
    WeatherService() = default;
    void readPlace();
    void readForecast();
    void fail(const char* why);

    HttpFetch   _fetch;
    Weather     _weather  = {};
    bool        _ready    = false;
    bool        _forced   = false;
    bool        _locating = false;
    const char* _error    = nullptr;
    uint32_t    _nextTry  = 0;
    String      _place;                 // the place the values belong to
};
