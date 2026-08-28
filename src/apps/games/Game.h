#pragma once
// Game.h: what every game has in common. GamesApp does the start screen, the pause and the best score.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/board_config.h"
#include "src/ui/Theme.h"

// The buttons at this moment. Games look here instead of waiting for events, because a short press
// only becomes an event when the button is released, and that is too late for a game.
struct Pad {
    bool up = false, down = false;              // held down
    bool upPressed = false, downPressed = false;  // went down since the last tick
};

class Game {
public:
    static constexpr uint32_t TICK_MS = 16;

    virtual ~Game() = default;
    virtual const char* name() const = 0;
    virtual const char* help() const = 0;       // for the start screen, up to 4 short lines
    virtual const char* scoreName() const { return "Score"; }

    virtual void start() = 0;
    virtual void tick(const Pad& pad) = 0;      // moves the game on by TICK_MS
    virtual void draw(TFT_eSPI& tft) = 0;       // the whole screen
    virtual bool select() { return false; }     // SELECT was pressed; false lets GamesApp pause

    virtual bool     isOver() const = 0;
    virtual bool     isWon() const { return false; }
    virtual uint32_t score() const = 0;

protected:
    static constexpr int16_t TOP = 12;          // below the score line

    // Empties the screen and writes the line at the top.
    static void drawFrame(TFT_eSPI& tft, const String& left, const String& right) {
        const ThemeColors& c = Theme::instance().colors();
        tft.fillScreen(c.background);
        tft.fillRect(0, 0, SCREEN_WIDTH, TOP - 1, c.statusBar);
        tft.drawFastHLine(0, TOP - 1, SCREEN_WIDTH, c.border);
        tft.setTextColor(c.statusBarText);
        tft.drawString(left, 3, 2, 1);
        tft.drawString(right, SCREEN_WIDTH - 3 - right.length() * 6, 2, 1);
    }
};
