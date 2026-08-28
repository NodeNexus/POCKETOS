#include "src/apps/setup/SetupApp.h"
#include "src/board_config.h"
#include "src/core/SetupPortal.h"
#include "src/system_config.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

static constexpr int16_t SQUARE = 3;                                    // pixels per square of the code
static constexpr int16_t PAPER  = (QrCode::SIZE + 8) * SQUARE;          // with the white edge scanners need

const AppInfo SetupApp::_info = { "Setup", nullptr };

SetupApp& SetupApp::instance() {
    static SetupApp inst;
    return inst;
}

void SetupApp::onEnter() {
    SetupPortal& portal = SetupPortal::instance();
    portal.start();
    _asText = !_code.encode((String("WIFI:T:WPA;S:" SETUP_AP_NAME ";P:") + portal.getPassword() + ";;").c_str());
}

void SetupApp::onExit() { SetupPortal::instance().stop(); }

void SetupApp::update(uint32_t) {
    SetupPortal::instance().update();
    if (SetupPortal::instance().isDone()) requestExit = true;
}

void SetupApp::handleInput(AppEvent event) {
    if (isUp(event) || isDown(event) || event == AppEvent::BTN_SELECT_SHORT) _asText = !_asText;
}

void SetupApp::render(TFT_eSPI& tft) {
    tft.fillScreen(Theme::instance().colors().background);
    if (_asText || SetupPortal::instance().isPhoneConnected()) drawText(tft);
    else drawCode(tft);
}

void SetupApp::drawCode(TFT_eSPI& tft) {
    tft.setTextColor(Theme::instance().colors().text);
    Widgets::drawCentered(tft, "Scan with your phone", 4, 1);

    const int16_t left = (SCREEN_WIDTH - PAPER) / 2, top = SCREEN_HEIGHT - PAPER - 1;
    tft.fillRect(left, top, PAPER, PAPER, TFT_WHITE);
    for (int y = 0; y < QrCode::SIZE; y++)
        for (int x = 0; x < QrCode::SIZE; x++)
            if (_code.dark(x, y)) tft.fillRect(left + (x + 4) * SQUARE, top + (y + 4) * SQUARE, SQUARE, SQUARE, TFT_BLACK);
}

void SetupApp::drawText(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const bool here = SetupPortal::instance().isPhoneConnected();

    tft.setTextColor(c.primary);
    Widgets::drawCentered(tft, here ? "Phone connected" : "Set up by phone", 6, 2);
    tft.drawFastHLine(8, 26, SCREEN_WIDTH - 16, c.border);

    const char* rows[][2] = {
        { "1. Join this Wi-Fi", SETUP_AP_NAME },
        { "2. Password", SetupPortal::instance().getPassword() },
        { "3. Open in a browser", "192.168.4.1" },
    };
    int16_t y = 32;
    for (auto& row : rows) {
        tft.setTextColor(c.textMuted);
        tft.drawString(row[0], 4, y, 1);
        tft.setTextColor(c.text);
        tft.drawString(row[1], 4, y + 9, 2);
        y += 28;
    }
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, "Hold SELECT to stop", 118, 1);
}
