#include "src/core/NotificationManager.h"
#include "src/core/DisplayManager.h"
#include "src/ui/Theme.h"

static constexpr uint32_t SLIDE_MS = 150;

NotificationManager& NotificationManager::instance() {
    static NotificationManager inst;
    return inst;
}

void NotificationManager::push(const char* message, uint32_t durationMs) {
    if (_count >= NOTIFICATION_MAX_QUEUE) return;
    Notification& n = _queue[(_head + _count) % NOTIFICATION_MAX_QUEUE];
    strlcpy(n.message, message, sizeof(n.message));
    n.durationMs = durationMs;
    if (_count++ == 0) _shownAt = millis();
}

void NotificationManager::draw(TFT_eSPI& tft) {
    if (!_count) return;
    const Notification& n = _queue[_head];
    const uint32_t age = millis() - _shownAt;
    if (age >= n.durationMs + 2 * SLIDE_MS) {
        _head = (_head + 1) % NOTIFICATION_MAX_QUEUE;
        _count--;
        _shownAt = millis();
        return;
    }

    // How far it has slid in: 0 is hidden, 1 is in place.
    float in = 1;
    if (age < SLIDE_MS) in = (float)age / SLIDE_MS;
    else if (age > n.durationMs + SLIDE_MS) in = 1 - (float)(age - n.durationMs - SLIDE_MS) / SLIDE_MS;
    const int16_t y = SCREEN_HEIGHT - (int16_t)(in * (H + 4));

    if (const uint16_t* pixels = DisplayManager::instance().pixels()) {
        _coveredY = y;
        for (int16_t row = 0; row < H && y + row < SCREEN_HEIGHT; row++)
            memcpy(_covered + row * W, pixels + (y + row) * SCREEN_WIDTH + X, W * sizeof(uint16_t));
    }

    const ThemeColors& c = Theme::instance().colors();
    tft.fillRoundRect(X, y, W, H, 4, c.surfaceVariant);
    tft.drawRoundRect(X, y, W, H, 4, c.primary);
    tft.setTextColor(c.text);
    tft.drawString(n.message, (SCREEN_WIDTH - tft.textWidth(n.message, 1)) / 2, y + 5, 1);
}

void NotificationManager::restore() {
    uint16_t* pixels = DisplayManager::instance().pixels();
    if (_coveredY < 0 || !pixels) return;
    for (int16_t row = 0; row < H && _coveredY + row < SCREEN_HEIGHT; row++)
        memcpy(pixels + (_coveredY + row) * SCREEN_WIDTH + X, _covered + row * W, W * sizeof(uint16_t));
    _coveredY = -1;
}
