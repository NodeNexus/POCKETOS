#pragma once
#include "src/apps/games/Game.h"

class Game2048 : public Game {
public:
    const char* name() const override { return "2048"; }
    const char* help() const override { return "UP and DOWN push all\ntiles. SELECT changes\nbetween up/down and\nleft/right."; }
    void start() override;
    void tick(const Pad& pad) override;
    void draw(TFT_eSPI& tft) override;
    bool select() override { _sideways = !_sideways; return true; }
    bool isOver() const override { return _over; }
    uint32_t score() const override { return _score; }

private:
    bool push(int dx, int dy);
    void addTile();
    bool canMove() const;

    uint8_t  _tiles[4][4];              // 0 is empty, 1 is 2, 2 is 4, 3 is 8, ...
    bool     _sideways;
    bool     _over;
    bool     _told;                     // the message about 2048 was shown
    uint32_t _score;
};
