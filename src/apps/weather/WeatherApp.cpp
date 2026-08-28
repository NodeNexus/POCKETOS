#include "src/apps/weather/WeatherApp.h"
#include "src/apps/AppIcons.h"
#include "src/apps/setup/SetupApp.h"
#include "src/core/AppManager.h"
#include "src/core/SettingsManager.h"
#include "src/core/WeatherService.h"
#include "src/ui/StatusBar.h"
#include "src/ui/TextUtils.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

const AppInfo WeatherApp::_info = { "Weather", ICON_WEATHER };

// Runs all the time, because the clock takes its time zone from the weather service.
void WeatherApp::background() { WeatherService::instance().update(); }

void WeatherApp::handleInput(AppEvent event) {
    if (event != AppEvent::BTN_SELECT_SHORT) return;
    if (WeatherService::instance().getState() == WeatherState::NoPlace) AppManager::instance().launchApp(&SetupApp::instance());
    else WeatherService::instance().refresh();
}

void WeatherApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    WeatherService& service = WeatherService::instance();
    const WeatherState state = service.getState();

    StatusBar::render(tft);
    const String place = toPlainText(SettingsManager::instance().getPlace().name.c_str());
    Widgets::drawHeader(tft, place.isEmpty() ? "Weather" : place.c_str());

    if (state == WeatherState::NoPlace) return Widgets::drawMessage(tft, "No city yet.\nPress SELECT to\nset one by phone.", c.textMuted);
    if (state == WeatherState::Offline) return Widgets::drawMessage(tft, "Not connected\nto Wi-Fi.", c.textMuted);
    if (state == WeatherState::Loading) return Widgets::drawMessage(tft, "Asking for\nthe weather...", c.textMuted);
    if (state == WeatherState::Failed) return Widgets::drawMessage(tft, (String(service.getError()) + ".\n\nSELECT tries again").c_str(), c.textMuted);

    const Weather& w = service.getWeather();
    Widgets::drawWeather(tft, 27, BODY_TOP + 22, w.code, w.daylight, 2);
    tft.setTextColor(c.text);
    const String degrees = String(lroundf(w.temperature));
    tft.drawString(degrees, 62, BODY_TOP + 4, 4);
    const int16_t right = 62 + tft.textWidth(degrees, 4);
    tft.drawCircle(right + 3, BODY_TOP + 7, 2, c.text);
    tft.drawString("C", right + 8, BODY_TOP + 4, 2);
    tft.setTextColor(c.textMuted);
    tft.drawString(fitText(WeatherService::describe(w.code), SCREEN_WIDTH - 56), 56, BODY_TOP + 29, 1);
    tft.drawString(String(w.wind, 0) + " km/h " + String(w.humidity) + "%", 56, BODY_TOP + 40, 1);

    static const char* const names[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    tft.drawFastHLine(6, BODY_TOP + 52, SCREEN_WIDTH - 12, c.border);
    for (uint8_t i = 0; i < w.dayCount; i++) {
        const WeatherDay& day = w.days[i];
        const int16_t cx = 22 + i * 42;
        const char*   name = i ? names[day.weekday] : "Today";
        tft.setTextColor(c.textMuted);
        tft.drawString(name, cx - tft.textWidth(name, 1) / 2, BODY_TOP + 56, 1);
        Widgets::drawWeather(tft, cx, BODY_TOP + 76, day.code, true, 1);
        const String range = String(day.high) + "/" + String(day.low);
        tft.setTextColor(c.text);
        tft.drawString(range, cx - range.length() * 3, BODY_TOP + 89, 1);
    }
}
