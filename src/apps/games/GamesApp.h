#pragma once
// GamesApp.h: the list of games, their start screens, the pause and the best scores.

#include "src/apps/App.h"
#include "src/apps/games/Breakout.h"
#include "src/apps/games/Game2048.h"
#include "src/apps/games/Pong.h"
#include "src/apps/games/Snake.h"
#include "src/ui/Menu.h"

class GamesApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void onExit() override;
    void update(uint32_t deltaMs) override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _page != Page::List; }
    bool keepsScreenOn() const override { return _page == Page::Playing; }

private:
    enum class Page : uint8_t { List, Ready, Playing, Paused, Over };
    static constexpr int GAMES = 4;

    Game& game() { return *_games[_current]; }
    void  play();
    void  finish();                     // keeps the score if it is the best so far
    void  drawPanel(TFT_eSPI& tft, const char* title, const String& first, const String& second, const char* hint);

    Snake    _snake;
    Pong     _pong;
    Breakout _breakout;
    Game2048 _2048;
    Game*    _games[GAMES] = { &_snake, &_pong, &_breakout, &_2048 };

    Page     _page    = Page::List;
    int      _current = 0;
    Menu     _menu;
    Pad      _pad;
    uint32_t _time    = 0;              // not yet played milliseconds
    uint32_t _overAt  = 0;
    uint32_t _best[GAMES] = {};
    bool     _record  = false;
    static const AppInfo _info;
};
