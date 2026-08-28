#include "src/apps/games/Breakout.h"

void Breakout::start() {
    _lives = 3;
    _level = 0;
    _score = 0;
    _bat   = (SCREEN_WIDTH - BAT_W) / 2;
    newLevel();
}

void Breakout::newLevel() {
    _level++;
    memset(_wall, 0xFF, sizeof(_wall));
    holdBall();
}

void Breakout::holdBall() {
    _held = true;
    _vx = _vy = 0;
}

bool Breakout::select() {
    if (!_held) return false;           // the game pauses instead
    const float speed = min(2.4f, 1.15f + 0.15f * _level);
    _held = false;
    _vx   = speed * (random(2) ? 0.5f : -0.5f);
    _vy   = -speed;
    return true;
}

void Breakout::tick(const Pad& pad) {
    _bat = constrain(_bat + (pad.down - pad.up) * 2.4f, 0.0f, (float)(SCREEN_WIDTH - BAT_W));
    if (_held) {
        _x = _bat + (BAT_W - BALL) / 2.0f;
        _y = BAT_Y - BALL;
        return;
    }
    // Two half steps, so that the ball never jumps over a corner.
    for (int i = 0; i < 2 && !_held; i++) moveBall();
}

void Breakout::moveBall() {
    _x += _vx / 2;
    if (_x < 0) { _x = 0; _vx = fabsf(_vx); }
    if (_x > SCREEN_WIDTH - BALL) { _x = SCREEN_WIDTH - BALL; _vx = -fabsf(_vx); }
    if (hitBrick()) { _x -= _vx / 2; _vx = -_vx; }

    _y += _vy / 2;
    if (_y < TOP) { _y = TOP; _vy = fabsf(_vy); }
    if (hitBrick()) { _y -= _vy / 2; _vy = -_vy; }

    if (_vy > 0 && _y + BALL >= BAT_Y && _y < BAT_Y + BAT_H && _x + BALL > _bat && _x < _bat + BAT_W) {
        // The place on the bat decides the direction; the speed stays the same.
        const float speed  = min(2.4f, 1.15f + 0.15f * _level);
        const float offset = (_x + BALL / 2.0f - _bat - BAT_W / 2.0f) / (BAT_W / 2.0f);
        _vx = constrain(offset, -1.0f, 1.0f) * speed * 1.1f;
        _vy = -speed;
        _y  = BAT_Y - BALL;
    }
    if (_y > SCREEN_HEIGHT) {
        if (--_lives) holdBall();
    } else if (!(_wall[0] | _wall[1] | _wall[2] | _wall[3] | _wall[4])) {
        newLevel();
    }
}

// Removes the brick that a corner of the ball touches.
bool Breakout::hitBrick() {
    for (int corner = 0; corner < 4; corner++) {
        const int x = (int)(_x + (corner & 1 ? BALL - 1 : 0)), y = (int)(_y + (corner & 2 ? BALL - 1 : 0));
        if (y < WALL_TOP) continue;
        const int row = (y - WALL_TOP) / BRICK_H, column = x / BRICK_W;
        if (row >= ROWS || column < 0 || column >= COLUMNS || !(_wall[row] >> column & 1)) continue;
        _wall[row] &= ~(1 << column);
        _score += 10 * (ROWS - row);    // the upper rows are worth more
        return true;
    }
    return false;
}

void Breakout::draw(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const uint16_t colors[ROWS] = { c.error, c.warning, c.success, c.primary, c.textMuted };
    drawFrame(tft, "Level " + String(_level), String(_score));
    for (int i = 0; i < _lives; i++) tft.fillRect(56 + i * 7, 4, 4, 4, c.primary);

    for (int row = 0; row < ROWS; row++)
        for (int column = 0; column < COLUMNS; column++)
            if (_wall[row] >> column & 1) tft.fillRect(column * BRICK_W, WALL_TOP + row * BRICK_H, BRICK_W - 1, BRICK_H - 1, colors[row]);

    tft.fillRect((int)_bat, BAT_Y, BAT_W, BAT_H, c.primary);
    tft.fillRect((int)_x, (int)_y, BALL, BALL, c.text);
    if (_held) {
        tft.setTextColor(c.textMuted);
        tft.drawString("SELECT", (SCREEN_WIDTH - 36) / 2, 84, 1);
    }
}
