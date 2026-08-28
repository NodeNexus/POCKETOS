#include "src/apps/pet/PetApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/StorageManager.h"
#include "src/core/TimeManager.h"
#include "src/system_config.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"
#include <ArduinoJson.h>
#include <Preferences.h>

static constexpr uint32_t AGE_MS       = 10000;     // one point less every 10 s while you watch
static constexpr int      AWAY_SECONDS = 600;       // and every 10 min while you are away
static constexpr uint32_t ACTION_MS    = 1800;
static const char* const  SAVE_FILE    = SD_SAVES_DIR "/pet.json";
static const char* const  ACTIONS[]    = { "Feed", "Play", "Sleep" };

const AppInfo PetApp::_info = { "Pet", ICON_PET };

void PetApp::onEnter() {
    _action  = 0;
    _playing = -1;
    load();
}

void PetApp::load() {
    String text;
    if (!StorageManager::instance().readFile(SAVE_FILE, text)) {
        Preferences store;
        store.begin("pet", false);
        text = store.getString("state", "");
        store.end();
    }
    JsonDocument doc;
    if (text.isEmpty() || deserializeJson(doc, text)) return;
    _food = constrain(doc["hunger"] | 60, 0, 100);      // the names of the first version of the file
    _fun  = constrain(doc["happiness"] | 60, 0, 100);
    _rest = constrain(doc["sleep"] | 60, 0, 100);

    const int64_t seen = doc["seen"] | (int64_t)0, now = TimeManager::instance().now();
    if (seen && now > seen) age(min<int64_t>((now - seen) / AWAY_SECONDS, 50));
}

void PetApp::save() {
    JsonDocument doc;
    doc["hunger"]    = _food;
    doc["happiness"] = _fun;
    doc["sleep"]     = _rest;
    doc["seen"]      = (int64_t)TimeManager::instance().now();
    String text;
    serializeJson(doc, text);
    if (StorageManager::instance().writeFile(SAVE_FILE, text)) return;
    Preferences store;
    store.begin("pet", false);
    store.putString("state", text);
    store.end();
}

void PetApp::age(int points) {
    _food = max(0, _food - points);
    _fun  = max(0, _fun - points);
    _rest = max(0, _rest - points);
}

void PetApp::update(uint32_t deltaMs) {
    _ageTimer += deltaMs;
    if (_ageTimer >= AGE_MS) { _ageTimer = 0; age(1); }
    if (_playing >= 0 && millis() - _actionAt > ACTION_MS) _playing = -1;
}

void PetApp::handleInput(AppEvent event) {
    if (isUp(event)) _action = (_action + 2) % 3;
    else if (isDown(event)) _action = (_action + 1) % 3;
    else if (event == AppEvent::BTN_SELECT_SHORT && _playing < 0) {
        if (_action == 0) {
            _food = min(100, _food + 20);
        } else if (_action == 1) {
            _fun  = min(100, _fun + 20);
            _food = max(0, _food - 10);
            _rest = max(0, _rest - 10);
        } else {
            _rest = 100;
            _food = max(0, _food - 20);
        }
        _playing  = _action;
        _actionAt = millis();
        save();
    }
}

void PetApp::drawPet(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const uint32_t t = millis();
    const bool asleep = _playing == 2;
    const int  hop    = _playing == 1 ? abs((int)(t / 25 % 24) - 12) : 0;
    const int  breath = asleep ? 0 : t / 500 % 2;
    const int  cx = 64, cy = 45 - hop, r = 17;

    tft.fillEllipse(cx, 65, 15 - hop / 2, 2, c.surfaceVariant);                 // shadow
    tft.fillTriangle(cx - 15, cy - 8, cx - 11, cy - 23, cx - 3, cy - 15, c.primary);    // ears
    tft.fillTriangle(cx + 15, cy - 8, cx + 11, cy - 23, cx + 3, cy - 15, c.primary);
    tft.fillEllipse(cx, cy + breath, r + 1, r - breath, c.primary);

    const uint16_t ink = c.background;
    const bool closed = asleep || _rest < 20 || t % 3700 < 130;                 // tired, or a blink
    for (int side = -1; side <= 1; side += 2) {
        if (closed) tft.fillRect(cx + side * 7 - 3, cy - 3, 6, 2, ink);
        else {
            tft.fillCircle(cx + side * 7, cy - 3, 3, ink);
            tft.drawPixel(cx + side * 7 + 1, cy - 4, c.text);
        }
    }
    if (_playing == 0) {                                                        // chewing
        tft.fillCircle(cx, cy + 7, t / 200 % 2 ? 3 : 1, ink);
        tft.fillCircle(cx + 24 - min(20, (int)(t - _actionAt) / 40), cy + 7, 3, c.warning);
    } else if (_fun >= 40 && _food >= 20) {
        for (int i = 0; i < 2; i++) tft.drawLine(cx - 4, cy + 5 + i, cx, cy + 8 + i, ink), tft.drawLine(cx, cy + 8 + i, cx + 4, cy + 5 + i, ink);
    } else {
        for (int i = 0; i < 2; i++) tft.drawLine(cx - 4, cy + 9 + i, cx, cy + 6 + i, ink), tft.drawLine(cx, cy + 6 + i, cx + 4, cy + 9 + i, ink);
    }
    if (asleep) {
        tft.setTextColor(c.textMuted);
        tft.drawString("z", cx + 20, cy - 10 - t / 300 % 3, 1);
        tft.drawString("Z", cx + 27, cy - 20 - t / 300 % 3, 1);
    }
}

void PetApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    StatusBar::render(tft);
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, CONTENT_HEIGHT, c.background);
    drawPet(tft);

    const char* mood = _food < 20 ? "I am hungry" : _rest < 20 ? "I am tired" : _fun < 20 ? "I am bored" : nullptr;
    if (mood && _playing < 0) {
        tft.setTextColor(c.warning);
        Widgets::drawCentered(tft, mood, 14, 1);
    }

    const char* labels[] = { "Food", "Fun", "Rest" };
    const int   values[] = { _food, _fun, _rest };
    for (int i = 0; i < 3; i++) {
        const int16_t y = 73 + i * 11;
        tft.setTextColor(c.textMuted);
        tft.drawString(labels[i], 8, y, 1);
        Widgets::drawBar(tft, 38, y + 1, 82, 6, values[i], values[i] < 20 ? c.error : values[i] < 40 ? c.warning : c.success);
    }
    for (int i = 0; i < 3; i++) {
        const int16_t x = 2 + i * 42;
        const bool chosen = i == _action;
        tft.fillRoundRect(x, 109, 40, 17, 3, chosen ? c.selection : c.surface);
        tft.drawRoundRect(x, 109, 40, 17, 3, chosen ? c.selectionBorder : c.border);
        tft.setTextColor(chosen ? c.text : c.textMuted);
        tft.drawString(ACTIONS[i], x + (40 - tft.textWidth(ACTIONS[i], 1)) / 2, 114, 1);
    }
}
