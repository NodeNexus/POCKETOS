// PocketOS: a small operating system for a handheld with a 128 x 128 display and three buttons.
//
// Board:     Tools > Board > esp32 > Waveshare ESP32-S3-Zero
// Libraries: TFT_eSPI, TJpg_Decoder and ArduinoJson, from the Library Manager
//
// The display is set up in tft_setup.h, the buttons and the SD card in src/board_config.h.

#include "src/board_config.h"
#include "src/system_config.h"
#include "src/debug.h"

#include "src/core/AppManager.h"
#include "src/core/DisplayManager.h"
#include "src/core/InputManager.h"
#include "src/core/NotificationManager.h"
#include "src/core/PowerManager.h"
#include "src/core/SettingsManager.h"
#include "src/core/StorageManager.h"
#include "src/core/SysNetworkManager.h"
#include "src/ui/Launcher.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

#include "src/apps/files/FilesApp.h"
#include "src/apps/games/GamesApp.h"
#include "src/apps/media/PhotosApp.h"
#include "src/apps/monitor/MonitorApp.h"
#include "src/apps/network/NetworkApp.h"
#include "src/apps/pet/PetApp.h"
#include "src/apps/settings/SettingsApp.h"
#include "src/apps/tools/ToolsApp.h"
#include "src/apps/weather/WeatherApp.h"

static Launcher    launcher;
static GamesApp    gamesApp;
static WeatherApp  weatherApp;
static ToolsApp    toolsApp;
static FilesApp    filesApp;
static NetworkApp  networkApp;
static MonitorApp  monitorApp;
static PhotosApp   photosApp;
static PetApp      petApp;
static SettingsApp settingsApp;

// ---- Start screen ----------------------------------------------------------

static void drawBoot(int16_t rise, const char* step, int percent) {
    DisplayManager&    display = DisplayManager::instance();
    TFT_eSPI&          tft = display.canvas();
    const ThemeColors& c = Theme::instance().colors();

    tft.fillScreen(c.background);
    tft.setTextColor(c.primary);
    Widgets::drawCentered(tft, "POCKET", 26 + rise, 4);
    tft.setTextColor(c.text);
    Widgets::drawCentered(tft, "OS", 54 + rise, 2);
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, "version " POCKETOS_VERSION, 74 + rise, 1);
    if (step) {
        Widgets::drawCentered(tft, step, 96, 1);
        Widgets::drawBar(tft, 14, 110, SCREEN_WIDTH - 28, 4, percent, c.primary);
    }
    display.present();
}

static void bootStep(const char* step, int percent) {
    drawBoot(0, step, percent);
    delay(BOOT_STEP_DELAY_MS);
}

void setup() {
    Serial.begin(115200);
    LOG_INFO("PocketOS %s", POCKETOS_VERSION);

    DisplayManager& display = DisplayManager::instance();
    display.init();
    InputManager::instance().init();

    SettingsManager& settings = SettingsManager::instance();
    settings.init();
    Theme::instance().setTheme(settings.getTheme());
    display.setRotation(settings.getRotation());

    // The name slides into place while the backlight comes on.
    display.fadeTo(settings.getBrightness(), 500);
    for (int16_t rise = 24; rise >= 0; rise--) {
        drawBoot(rise, nullptr, 0);
        display.update();
        delay(12);
    }
    display.setBrightness(settings.getBrightness());

    bootStep("Looking for a card", 33);
    const bool card = StorageManager::instance().init();
    bootStep("Starting Wi-Fi", 66);
    SysNetworkManager::instance().apply();
    bootStep("Ready", 100);
    delay(BOOT_FINISH_PAUSE_MS);

    for (App* app : { (App*)&gamesApp, (App*)&weatherApp, (App*)&toolsApp,
                      (App*)&filesApp, (App*)&networkApp, (App*)&photosApp,
                      (App*)&petApp,   (App*)&monitorApp, (App*)&settingsApp }) launcher.registerApp(app);
    AppManager::instance().init(&launcher);
    display.slide(+1);

    PowerManager::instance().reportActivity();
    if (!card) NotificationManager::instance().push("No SD card");
    LOG_INFO("Ready after %lu ms", (unsigned long)millis());
}

// ---- Main loop -------------------------------------------------------------
//
// Nothing in here waits. Each part looks at the clock and does the small piece that is due.

void loop() {
    static uint32_t lastLoop = millis(), lastFrame = 0, lastSave = 0;
    const uint32_t now = millis(), delta = now - lastLoop;
    lastLoop = now;

    DisplayManager&      display = DisplayManager::instance();
    PowerManager&        power   = PowerManager::instance();
    NotificationManager& toasts  = NotificationManager::instance();
    AppManager&          apps    = AppManager::instance();

    InputManager::instance().update();
    power.update();                     // before the apps, because the press that wakes the screen is not for them
    apps.update(delta);
    if (apps.currentApp()->keepsScreenOn()) power.reportActivity();
    launcher.runBackground();
    SysNetworkManager::instance().update();
    display.update();

    if (!power.isSleeping() && now - lastFrame >= DISPLAY_FRAME_MS) {
        lastFrame = now;
        apps.currentApp()->render(display.canvas());
        toasts.draw(display.canvas());
        display.present();
        toasts.restore();
    }

    if (now - lastSave > 30000) {       // does nothing when nothing changed
        lastSave = now;
        SettingsManager::instance().save();
    }
    delay(power.isSleeping() ? 20 : 1);
}
