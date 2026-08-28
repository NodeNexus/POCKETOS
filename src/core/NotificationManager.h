#pragma once
// NotificationManager.h: short messages that slide in at the bottom, over any app.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/system_config.h"
#include "src/board_config.h"

class NotificationManager {
public:
    static NotificationManager& instance();

    void push(const char* message, uint32_t durationMs = NOTIFICATION_TOAST_MS);

    // draw() paints the message on the canvas and remembers what was below. restore() puts that back
    // after the picture was shown, so apps do not have to draw themselves again.
    void draw(TFT_eSPI& tft);
    void restore();

private:
    struct Notification { char message[24]; uint32_t durationMs; };

    static constexpr int16_t W = SCREEN_WIDTH - 8;
    static constexpr int16_t H = 18;
    static constexpr int16_t X = 4;

    NotificationManager() = default;

    Notification _queue[NOTIFICATION_MAX_QUEUE];
    uint8_t      _head = 0, _count = 0;
    uint32_t     _shownAt = 0;
    int16_t      _coveredY = -1;                // -1: nothing to restore
    uint16_t     _covered[W * H];
};
