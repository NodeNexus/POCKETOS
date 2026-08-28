#include "src/apps/games/Snake.h"

void Snake::start() {
    memset(_taken, 0, sizeof(_taken));
    _tail   = 0;
    _length = 3;
    for (int i = 0; i < _length; i++) {
        _body[i] = { (int8_t)(5 + i), ROWS / 2 };
        _taken[ROWS / 2][5 + i] = true;
    }
    _direction = { 1, 0 };
    _turnCount = 0;
    _waited    = 0;
    _over      = false;
    placeApple();
}

void Snake::turn(bool down) {
    if (_turnCount == 2) return;
    const Cell heading = _turnCount ? _turns[_turnCount - 1] : _direction;
    const int8_t way = down ? 1 : -1;
    _turns[_turnCount++] = heading.x ? Cell { 0, way } : Cell { way, 0 };
}

void Snake::tick(const Pad& pad) {
    if (pad.upPressed) turn(false);
    if (pad.downPressed) turn(true);

    _waited += TICK_MS;
    if (_waited < (uint32_t)max(90, 200 - 3 * _length)) return;     // faster with every apple
    _waited = 0;
    step();
}

void Snake::step() {
    if (_turnCount) {
        _direction = _turns[0];
        _turns[0]  = _turns[1];
        _turnCount--;
    }
    const Cell head = body(_length - 1);
    const Cell next = { (int8_t)(head.x + _direction.x), (int8_t)(head.y + _direction.y) };
    const bool eats = next.x == _apple.x && next.y == _apple.y;

    if (!eats) {                        // the end of the tail moves away first, so its cell is free
        const Cell end = body(0);
        _taken[end.y][end.x] = false;
        _tail = (_tail + 1) % (COLUMNS * ROWS);
        _length--;
    }
    const bool hitsWall = next.x < 0 || next.y < 0 || next.x >= COLUMNS || next.y >= ROWS;
    if (hitsWall || _taken[next.y][next.x]) {
        if (!eats) {                    // put the tail back, the score counts the length
            _tail = (_tail + COLUMNS * ROWS - 1) % (COLUMNS * ROWS);
            _length++;
        }
        _over = true;
        return;
    }
    _length++;
    body(_length - 1) = next;
    _taken[next.y][next.x] = true;
    if (isWon()) _over = true;
    else if (eats) placeApple();
}

// Every free cell has the same chance.
void Snake::placeApple() {
    int skip = random(COLUMNS * ROWS - _length);
    for (int8_t y = 0; y < ROWS; y++)
        for (int8_t x = 0; x < COLUMNS; x++)
            if (!_taken[y][x] && skip-- == 0) { _apple = { x, y }; return; }
}

void Snake::draw(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    drawFrame(tft, "Snake", String(score()));
    constexpr int LEFT = (SCREEN_WIDTH - COLUMNS * CELL) / 2;
    tft.drawRect(0, TOP, SCREEN_WIDTH, ROWS * CELL + 2, c.border);

    const auto cell = [&](Cell at, uint16_t color, int size) {
        const int inset = (CELL - size) / 2;
        tft.fillRect(LEFT + at.x * CELL + inset, TOP + 1 + at.y * CELL + inset, size, size, color);
    };
    for (int i = 0; i < _length; i++) {
        const Cell here = body(i);
        cell(here, i == _length - 1 ? c.primary : c.success, CELL - 1);
    }
    cell(_apple, c.error, CELL - 2);
}
