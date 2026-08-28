#pragma once
#include "src/apps/games/Game.h"

class Breakout : public Game {
public:
    const char* name() const override { return "Breakout"; }
    const char* help() const override { return "SELECT starts the\nball. Hold UP for\nleft and DOWN for\nright."; }
    void start() override;
    void tick(const Pad& pad) override;
    void draw(TFT_eSPI& tft) override;
    bool select() override;
    bool isOver() const override { return _lives == 0; }
    uint32_t score() const override { return _score; }

private:
    static constexpr int COLUMNS = 8, ROWS = 5, BRICK_W = 16, BRICK_H = 7, WALL_TOP = TOP + 8;
    static constexpr int BAT_W = 26, BAT_H = 3, BAT_Y = SCREEN_HEIGHT - 6, BALL = 3;

    void newLevel();
    void holdBall();
    bool hitBrick();
    void moveBall();

    uint8_t  _wall[ROWS];               // one bit per brick
    float    _bat, _x, _y, _vx, _vy;
    bool     _held;                     // the ball lies on the bat
    int      _lives, _level;
    uint32_t _score;
};
