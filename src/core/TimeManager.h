#pragma once
// TimeManager.h: the clock.
//
// The chip has no clock that runs without power, so the time comes from the internet each time Wi-Fi
// connects. The offset from UTC belongs to the place chosen in the setup and arrives with the weather.

#include <Arduino.h>
#include <time.h>

class TimeManager {
public:
    static TimeManager& instance();

    void   startSync();                             // call after Wi-Fi has connected
    time_t now() const;                             // UTC, or 0 while the time is unknown
    bool   isSynced() const { return now() != 0; }
    bool   getLocal(struct tm& out) const;          // false while the time is unknown

    void getTimeString(char* buf, size_t len) const;   // "14:35" or "--:--"
    void getDateString(char* buf, size_t len) const;   // "Sat 26 Dec" or ""

private:
    TimeManager() = default;
};
