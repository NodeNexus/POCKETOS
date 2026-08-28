#include "src/apps/media/PhotosApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/NotificationManager.h"
#include "src/system_config.h"
#include "src/ui/PhotoView.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

static constexpr uint32_t SLIDE_TIME_MS = 4000;

const AppInfo PhotosApp::_info = { "Photos", ICON_PHOTOS };

void PhotosApp::onEnter() {
    _viewing = _slideshow = false;
    _menu.clear();

    const uint16_t found = StorageManager::instance().listDir(SD_PHOTOS_DIR, _photos, 32);
    _count = 0;
    for (uint16_t i = 0; i < found; i++) {                  // keep only the photos
        if (_photos[i].isDirectory || !isPhoto(_photos[i].name)) continue;
        _photos[_count] = _photos[i];
        _menu.addItem(_photos[_count++].name);
    }
}

void PhotosApp::show(int index) {
    _menu.setSelected((index + _count) % _count);
    _viewing = true;
    _drawn   = false;
    _waited  = 0;
}

void PhotosApp::update(uint32_t deltaMs) {
    if (!_viewing || !_slideshow || !_drawn) return;
    _waited += deltaMs;
    if (_waited >= SLIDE_TIME_MS) show(_menu.getSelected() + 1);
}

void PhotosApp::handleInput(AppEvent event) {
    if (!_viewing) {
        if (!_menu.handle(event) && event == AppEvent::BTN_SELECT_SHORT && _count) show(_menu.getSelected());
        return;
    }
    if (isUp(event)) show(_menu.getSelected() - 1);
    else if (isDown(event)) show(_menu.getSelected() + 1);
    else if (event == AppEvent::BTN_SELECT_LONG) _viewing = _slideshow = false;
    else if (event == AppEvent::BTN_SELECT_SHORT) {
        _slideshow = !_slideshow;
        _waited    = 0;
        NotificationManager::instance().push(_slideshow ? "Slideshow" : "Slideshow stopped", 1200);
    }
}

void PhotosApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    if (!_viewing) {
        StatusBar::render(tft);
        Widgets::drawHeader(tft, "Photos");
        if (!StorageManager::instance().isAvailable()) Widgets::drawMessage(tft, "No SD card.", c.textMuted);
        else if (!_count) Widgets::drawMessage(tft, "Put JPG photos into\n/PocketOS/photos\non the SD card.", c.textMuted);
        else _menu.render(tft);
        return;
    }
    if (_drawn) return;
    _drawn = true;
    const char* name = _photos[_menu.getSelected()].name;
    if (!drawPhoto((String(SD_PHOTOS_DIR "/") + name).c_str())) {
        tft.fillScreen(c.background);
        Widgets::drawMessage(tft, "This photo cannot\nbe shown. Save it as\na normal JPG file.", c.text);
    }
}
