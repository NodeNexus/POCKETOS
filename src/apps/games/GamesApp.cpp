#include "src/apps/games/GamesApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/InputManager.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Widgets.h"
#include <Preferences.h>

static constexpr uint32_t OVER_WAIT_MS = 700;       // so that a late press does not start a new game

const AppInfo GamesApp::_info = { "Games", ICON_GAMES };

void GamesApp::onEnter() {
    Preferences store;
    store.begin("games", false);
    for (int i = 0; i < GAMES; i++) _best[i] = store.getULong(_games[i]->name(), 0);
    store.end();

    _page = Page::List;
    _menu.rebuild();
    for (int i = 0; i < GAMES; i++) _menu.addItem(_games[i]->name(), _best[i] ? String(_best[i]) : String());
}

void GamesApp::onExit() {
    if (_page == Page::Playing || _page == Page::Paused) finish();
}

void GamesApp::play() {
    game().start();
    _pad  = Pad();
    _time = 0;
    _page = Page::Playing;
}

void GamesApp::finish() {
    _record = game().score() > _best[_current];
    _overAt = millis();
    _page   = Page::Over;
    if (!_record) return;
    _best[_current] = game().score();
    Preferences store;
    store.begin("games", false);
    store.putULong(game().name(), _best[_current]);
    store.end();
}

void GamesApp::update(uint32_t deltaMs) {
    if (_page != Page::Playing) return;
    const InputManager& input = InputManager::instance();
    const bool up = input.isUpPressed(), down = input.isDownPressed();
    _pad.upPressed   |= up && !_pad.up;
    _pad.downPressed |= down && !_pad.down;
    _pad.up   = up;
    _pad.down = down;

    _time = min<uint32_t>(_time + deltaMs, 100);    // after a hiccup the game does not jump
    while (_time >= Game::TICK_MS && !game().isOver()) {
        _time -= Game::TICK_MS;
        game().tick(_pad);
        _pad.upPressed = _pad.downPressed = false;
    }
    if (game().isOver()) finish();
}

void GamesApp::handleInput(AppEvent event) {
    const bool select = event == AppEvent::BTN_SELECT_SHORT;
    if (event == AppEvent::BTN_SELECT_LONG) {
        if (_page == Page::Playing || _page == Page::Paused) finish();
        onEnter();
        return;
    }
    switch (_page) {
        case Page::List:
            if (_menu.handle(event) || !select) break;
            _current = _menu.getSelected();
            _page    = Page::Ready;
            break;
        case Page::Ready:
            if (select) play();
            break;
        case Page::Playing:
            if (select && !game().select()) _page = Page::Paused;
            break;
        case Page::Paused:
            if (select) _page = Page::Playing;
            break;
        case Page::Over:
            if (select && millis() - _overAt > OVER_WAIT_MS) play();
            break;
    }
}

void GamesApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    if (_page == Page::List) {
        StatusBar::render(tft);
        Widgets::drawHeader(tft, "Games");
        _menu.render(tft);
        return;
    }
    if (_page == Page::Ready) {
        StatusBar::render(tft);
        Widgets::drawHeader(tft, game().name());
        Widgets::drawMessage(tft, game().help(), c.text);
        tft.setTextColor(c.primary);
        Widgets::drawCentered(tft, "SELECT: play", SCREEN_HEIGHT - 12, 1);
        return;
    }

    game().draw(tft);
    if (_page == Page::Paused) {
        drawPanel(tft, "Pause", "Hold SELECT", "for the list", "SELECT: go on");
    } else if (_page == Page::Over) {
        drawPanel(tft, game().isWon() ? "You win!" : "Game over",
                  String(game().scoreName()) + " " + String(game().score()),
                  _record ? String("New best!") : "Best " + String(_best[_current]), "SELECT: again");
    }
}

void GamesApp::drawPanel(TFT_eSPI& tft, const char* title, const String& first, const String& second, const char* hint) {
    const ThemeColors& c = Theme::instance().colors();
    tft.fillRoundRect(10, 34, SCREEN_WIDTH - 20, 68, 6, c.surface);
    tft.drawRoundRect(10, 34, SCREEN_WIDTH - 20, 68, 6, c.primary);
    tft.setTextColor(c.text);
    Widgets::drawCentered(tft, title, 39, 2);
    Widgets::drawCentered(tft, first, 59, 1);
    Widgets::drawCentered(tft, second, 70, 1);
    tft.setTextColor(c.primary);
    Widgets::drawCentered(tft, hint, 87, 1);
}
