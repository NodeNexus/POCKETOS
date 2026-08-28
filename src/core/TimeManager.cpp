#include "src/core/TimeManager.h"
#include "src/core/SettingsManager.h"
#include "src/system_config.h"

TimeManager& TimeManager::instance() {
    static TimeManager inst;
    return inst;
}

void TimeManager::startSync() {
    configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
}

time_t TimeManager::now() const {
    const time_t t = time(nullptr);
    return t > 1700000000 ? t : 0;      // before the first answer the chip counts from 1970
}

bool TimeManager::getLocal(struct tm& out) const {
    time_t t = now();
    if (!t) return false;
    t += SettingsManager::instance().getPlace().utcOffset;
    gmtime_r(&t, &out);
    return true;
}

void TimeManager::getTimeString(char* buf, size_t len) const {
    struct tm t;
    if (getLocal(t)) strftime(buf, len, "%H:%M", &t);
    else strlcpy(buf, "--:--", len);
}

void TimeManager::getDateString(char* buf, size_t len) const {
    struct tm t;
    if (getLocal(t)) strftime(buf, len, "%a %d %b", &t);
    else buf[0] = '\0';
}
