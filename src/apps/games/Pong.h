#pragma once
#include "src/apps/games/Game.h"

class Pong : public Game {
public:
    const char* name() const override { return "Pong"; }
    const char* help() const override { return "Hold UP or DOWN to\nmove your bat on the\nleft. 5 points win."; }
    const char* scoreName() const override { return "Rally"; }
    void start() override;
    void tick(const Pad& pad) override;
    void draw(TFT_eSPI& tft) override;
    bool isOver() const override { return _points[0] == GOAL || _points[1] == GOAL; }
    bool isWon() const override { return _points[0] == GOAL; }
    uint32_t score() const override { return _bestRally; }

private:
    static constexpr int GOAL = 5, BAT_H = 22, BAT_W = 3, BALL = 4, MARGIN = 4;

    void serve(int toPlayer);
    void bounce(int player);

    float    _bat[2];                   // top edge: 0 is you, 1 the computer
    float    _x, _y, _vx, _vy, _speed;
    float    _aim;                      // where on its bat the computer wants the ball
    int      _points[2];
    int      _rally;                    // hits by you since the last point
    uint32_t _bestRally;
    int      _pause;                    // ticks before the ball moves
};
