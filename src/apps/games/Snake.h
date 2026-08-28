#pragma once
#include "src/apps/games/Game.h"

class Snake : public Game {
public:
    const char* name() const override { return "Snake"; }
    const char* help() const override { return "UP and DOWN steer.\nWhile you move up or\ndown, UP goes left\nand DOWN goes right."; }
    void start() override;
    void tick(const Pad& pad) override;
    void draw(TFT_eSPI& tft) override;
    bool isOver() const override { return _over; }
    bool isWon() const override { return _length == COLUMNS * ROWS; }
    uint32_t score() const override { return _length - 3; }

private:
    static constexpr int COLUMNS = 21, ROWS = 19, CELL = 6;
    struct Cell { int8_t x, y; };

    Cell& body(int i) { return _body[(_tail + i) % (COLUMNS * ROWS)]; }     // 0 is the end of the tail
    void  turn(bool down);
    void  step();
    void  placeApple();

    Cell     _body[COLUMNS * ROWS];
    bool     _taken[ROWS][COLUMNS];
    int      _tail, _length;
    Cell     _direction, _turns[2];     // turns wait here, so two quick presses both count
    int      _turnCount;
    Cell     _apple;
    uint32_t _waited;
    bool     _over;
};
