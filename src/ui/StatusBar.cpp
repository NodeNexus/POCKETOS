#include "src/ui/StatusBar.h"
#include "src/board_config.h"
#include "src/core/StorageManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/core/TimeManager.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

void StatusBar::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    tft.fillRect(0, 0, SCREEN_WIDTH, STATUS_BAR_HEIGHT - 1, c.statusBar);
    tft.drawFastHLine(0, STATUS_BAR_HEIGHT - 1, SCREEN_WIDTH, c.border);

    char time[8];
    TimeManager::instance().getTimeString(time, sizeof(time));
    tft.setTextColor(c.statusBarText);
    tft.drawString(time, 3, 2, 1);

    // SD card: a small card, dim when there is none
    const bool     card  = StorageManager::instance().isAvailable();
    const uint16_t color = card ? c.success : c.textDisabled;
    const int16_t  x     = SCREEN_WIDTH - 10;
    tft.drawFastHLine(x + 2, 1, 5, color);
    tft.drawLine(x, 3, x + 2, 1, color);
    tft.drawFastVLine(x, 3, 6, color);
    tft.drawFastVLine(x + 6, 1, 8, color);
    tft.drawFastHLine(x, 9, 7, color);
    if (card) tft.fillRect(x + 2, 5, 3, 3, color);

    // Wi-Fi: nothing while it is off, blinking bars while it connects
    const WifiState state = SysNetworkManager::instance().getState();
    if (state == WifiState::Off) return;
    uint8_t bars = SysNetworkManager::instance().getBars();
    if (state == WifiState::Connecting) bars = millis() / 300 % 5;
    Widgets::drawSignalBars(tft, SCREEN_WIDTH - 28, 1, bars, c.primary, c.textDisabled);
}
