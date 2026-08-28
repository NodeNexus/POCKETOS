#include "src/apps/files/FilesApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/NotificationManager.h"
#include "src/system_config.h"
#include "src/ui/PhotoView.h"
#include "src/ui/StatusBar.h"
#include "src/ui/TextUtils.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

const AppInfo FilesApp::_info = { "Files", ICON_FILES };

void FilesApp::onEnter() {
    _page = Page::List;
    openFolder(StorageManager::instance().fileExists(SD_POCKETOS_DIR) ? SD_POCKETOS_DIR : "/");
}

static String sizeText(uint32_t bytes) {
    if (bytes < 1024) return String(bytes) + " B";
    if (bytes < 1024 * 1024) return String(bytes / 1024) + " KB";
    return String(bytes / 1048576.0, 1) + " MB";
}

void FilesApp::openFolder(const String& path, const char* select) {
    _path  = path;
    _count = StorageManager::instance().listDir(path.c_str(), _files, 32);
    _menu.clear();
    for (uint16_t i = 0; i < _count; i++) {
        _menu.addItem(_files[i].name, _files[i].isDirectory ? String(">") : sizeText(_files[i].size));
        if (select && !strcmp(select, _files[i].name)) _menu.setSelected(i);
    }
    if (_count == 32) _menu.addItem("Only 32 are shown");
}

void FilesApp::openSelected() {
    const uint8_t i = _menu.getSelected();
    if (i >= _count) return;
    const String path = pathOf(_files[i].name);
    if (_files[i].isDirectory) return openFolder(path);
    if (isPhoto(_files[i].name)) {
        if (drawPhoto(path.c_str())) _page = Page::Photo;
        else NotificationManager::instance().push("Cannot read photo");
    } else if (_viewer.open(path.c_str())) {
        _page = Page::Text;
    } else {
        NotificationManager::instance().push("Not a text file");
    }
}

void FilesApp::back() {
    if (_page != Page::List) {
        _viewer.close();
        _page = Page::List;
        return;
    }
    const int slash = _path.lastIndexOf('/');
    const String folder = _path.substring(slash + 1);
    openFolder(slash > 0 ? _path.substring(0, slash) : String("/"), folder.c_str());
}

void FilesApp::handleInput(AppEvent event) {
    if (event == AppEvent::BTN_SELECT_LONG) return back();
    if (_page == Page::Text) {
        if (event == AppEvent::BTN_SELECT_SHORT) back();
        else _viewer.handle(event);
    } else if (_page == Page::Photo) {
        if (event == AppEvent::BTN_SELECT_SHORT) back();
    } else if (!_menu.handle(event) && event == AppEvent::BTN_SELECT_SHORT) {
        openSelected();
    }
}

void FilesApp::render(TFT_eSPI& tft) {
    if (_page == Page::Photo) return;                       // the photo is already on the canvas
    StatusBar::render(tft);
    if (_page == Page::Text) return _viewer.render(tft);

    const ThemeColors& c = Theme::instance().colors();
    const String folder = toPlainText(_path.substring(_path.lastIndexOf('/') + 1).c_str());
    Widgets::drawHeader(tft, folder.isEmpty() ? "SD card" : folder.c_str());
    if (!StorageManager::instance().isAvailable()) Widgets::drawMessage(tft, "No SD card.\nPut one in, then\nSetup > Storage", c.textMuted);
    else if (!_count) Widgets::drawMessage(tft, "This folder\nis empty.", c.textMuted);
    else _menu.render(tft);
}
