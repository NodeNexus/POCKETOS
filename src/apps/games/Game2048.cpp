#include "src/apps/games/Game2048.h"
#include "src/core/NotificationManager.h"

void Game2048::start() {
    memset(_tiles, 0, sizeof(_tiles));
    _sideways = _over = _told = false;
    _score = 0;
    addTile();
    addTile();
}

void Game2048::addTile() {
    int empty = 0;
    for (auto& row : _tiles) for (uint8_t tile : row) empty += tile == 0;
    int skip = random(empty);
    for (auto& row : _tiles)
        for (uint8_t& tile : row)
            if (tile == 0 && skip-- == 0) { tile = random(10) ? 1 : 2; return; }    // a 4 one time in ten
}

void Game2048::tick(const Pad& pad) {
    if (!pad.upPressed && !pad.downPressed) return;
    const int way = pad.downPressed ? 1 : -1;
    if (!push(_sideways ? way : 0, _sideways ? 0 : way)) return;
    addTile();
    if (!_told) {
        for (auto& row : _tiles) for (uint8_t tile : row) if (tile == 11) _told = true;
        if (_told) NotificationManager::instance().push("2048! Go on?");
    }
    _over = !canMove();
}

// Pushes every line towards (dx, dy). Two equal tiles become one; a new tile does not merge again.
bool Game2048::push(int dx, int dy) {
    bool moved = false;
    for (int line = 0; line < 4; line++) {
        uint8_t* cells[4];              // the line, starting at the side the tiles move to
        for (int i = 0; i < 4; i++) {
            const int along = dx + dy > 0 ? 3 - i : i;
            cells[i] = dx ? &_tiles[line][along] : &_tiles[along][line];
        }
        int  target = 0;
        bool mayMerge = false;
        for (int i = 0; i < 4; i++) {
            const uint8_t tile = *cells[i];
            if (!tile) continue;
            *cells[i] = 0;
            if (mayMerge && *cells[target - 1] == tile) {
                (*cells[target - 1])++;
                _score  += 1UL << (tile + 1);
                mayMerge = false;
                moved    = true;
            } else {
                *cells[target] = tile;
                moved   |= target != i;
                mayMerge = true;
                target++;
            }
        }
    }
    return moved;
}

bool Game2048::canMove() const {
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++) {
            if (!_tiles[y][x]) return true;
            if (x < 3 && _tiles[y][x] == _tiles[y][x + 1]) return true;
            if (y < 3 && _tiles[y][x] == _tiles[y + 1][x]) return true;
        }
    return false;
}

void Game2048::draw(TFT_eSPI& tft) {
    static const uint16_t COLORS[] = {
        RGB565(238, 228, 218), RGB565(237, 224, 200), RGB565(242, 177, 121), RGB565(245, 149, 99),
        RGB565(246, 124, 95), RGB565(246, 94, 59), RGB565(237, 207, 114), RGB565(237, 204, 97),
        RGB565(237, 200, 80), RGB565(237, 197, 63), RGB565(237, 194, 46), RGB565(90, 70, 160),
    };
    constexpr int SIZE = 26, STEP = SIZE + 2, LEFT = (SCREEN_WIDTH - 4 * STEP + 2) / 2, BOARD = TOP + 3;
    const ThemeColors& c = Theme::instance().colors();
    drawFrame(tft, "", String(_score));

    // Two arrows show which way UP and DOWN push.
    for (int side = -1; side <= 1; side += 2) {
        if (_sideways) tft.fillTriangle(16 + side * 9, 5, 16 + side * 3, 2, 16 + side * 3, 8, c.primary);
        else tft.fillTriangle(16 + side * 6, side < 0 ? 2 : 8, 13 + side * 6, side < 0 ? 7 : 3, 19 + side * 6, side < 0 ? 7 : 3, c.primary);
    }
    tft.setTextColor(c.statusBarText);
    tft.drawString(_sideways ? "left/right" : "up/down", 32, 2, 1);

    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            const uint8_t tile = _tiles[y][x];
            const int     left = LEFT + x * STEP, top = BOARD + y * STEP;
            tft.fillRoundRect(left, top, SIZE, SIZE, 3, tile ? COLORS[min<int>(tile, 12) - 1] : c.surfaceVariant);
            if (!tile) continue;
            const String number(1UL << tile);
            const uint8_t font = number.length() > 3 ? 1 : 2;
            tft.setTextColor(tile < 3 ? RGB565(90, 80, 70) : tile > 11 ? TFT_WHITE : RGB565(40, 24, 12));
            tft.drawString(number, left + (SIZE - tft.textWidth(number, font)) / 2 + 1, top + (font == 1 ? 9 : 5), font);
        }
    }
}
