#include "src/apps/games/Pong.h"

static float randomFloat(float low, float high) { return low + (high - low) * random(1001) / 1000.0f; }

void Pong::start() {
    _points[0] = _points[1] = 0;
    _bat[0] = _bat[1] = (SCREEN_HEIGHT + TOP - BAT_H) / 2;
    _bestRally = 0;
    serve(0);
}

void Pong::serve(int toPlayer) {
    _x     = (SCREEN_WIDTH - BALL) / 2;
    _y     = randomFloat(TOP + 30, SCREEN_HEIGHT - 30);
    _speed = 1.1f;
    _vx    = toPlayer ? _speed : -_speed;
    _vy    = randomFloat(-0.7f, 0.7f);
    _aim   = randomFloat(4, BAT_H - 4);
    _rally = 0;
    _pause = 45;
}

void Pong::bounce(int player) {
    // The further from the middle of the bat, the steeper the ball leaves.
    const float offset = (_y + BALL / 2.0f - _bat[player] - BAT_H / 2.0f) / (BAT_H / 2.0f);
    _speed = min(2.6f, _speed * 1.06f);
    _vx    = player ? -_speed : _speed;
    _vy    = constrain(offset, -1.0f, 1.0f) * _speed * 0.9f + randomFloat(-0.1f, 0.1f);
    if (player == 0) {
        _bestRally = max<uint32_t>(_bestRally, ++_rally);
        _aim       = randomFloat(-3, BAT_H + 3);        // now and then the computer aims wrong
    }
}

void Pong::tick(const Pad& pad) {
    const float lowest = SCREEN_HEIGHT - BAT_H;
    _bat[0] = constrain(_bat[0] + (pad.down - pad.up) * 2.0f, (float)TOP, lowest);

    // The computer follows the ball only while it comes closer, and not faster than this.
    const float wanted = (_vx > 0 ? _y + BALL / 2.0f - _aim : (SCREEN_HEIGHT + TOP - BAT_H) / 2.0f);
    _bat[1] = constrain(_bat[1] + constrain(wanted - _bat[1], -1.05f, 1.05f), (float)TOP, lowest);

    if (_pause) { _pause--; return; }
    _x += _vx;
    _y += _vy;
    if (_y < TOP) { _y = TOP; _vy = fabsf(_vy); }
    if (_y > SCREEN_HEIGHT - BALL) { _y = SCREEN_HEIGHT - BALL; _vy = -fabsf(_vy); }

    const auto touches = [&](int player) { return _y + BALL > _bat[player] && _y < _bat[player] + BAT_H; };
    constexpr float FACE_LEFT = MARGIN + BAT_W, FACE_RIGHT = SCREEN_WIDTH - MARGIN - BAT_W - BALL;
    if (_vx < 0 && _x <= FACE_LEFT && _x > FACE_LEFT - 4 && touches(0)) { _x = FACE_LEFT; bounce(0); }
    if (_vx > 0 && _x >= FACE_RIGHT && _x < FACE_RIGHT + 4 && touches(1)) { _x = FACE_RIGHT; bounce(1); }

    if (_x < -BALL) { _points[1]++; serve(0); }
    if (_x > SCREEN_WIDTH) { _points[0]++; serve(1); }
}

void Pong::draw(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    drawFrame(tft, "You " + String(_points[0]), String(_points[1]) + " PC");
    for (int y = TOP + 2; y < SCREEN_HEIGHT; y += 8) tft.drawFastVLine(SCREEN_WIDTH / 2, y, 4, c.border);
    tft.fillRect(MARGIN, (int)_bat[0], BAT_W, BAT_H, c.primary);
    tft.fillRect(SCREEN_WIDTH - MARGIN - BAT_W, (int)_bat[1], BAT_W, BAT_H, c.textMuted);
    if (_pause % 16 < 10) tft.fillRect((int)_x, (int)_y, BALL, BALL, c.text);
}
