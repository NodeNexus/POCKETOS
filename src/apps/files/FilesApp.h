#pragma once
// FilesApp.h: walks through the SD card, reads text files and shows photos.

#include "src/apps/App.h"
#include "src/apps/files/TextViewer.h"
#include "src/core/StorageManager.h"
#include "src/ui/Menu.h"

class FilesApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void onExit() override { _viewer.close(); }
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _page != Page::List || _path != "/"; }

private:
    enum class Page : uint8_t { List, Text, Photo };

    void   openFolder(const String& path, const char* select = nullptr);
    void   openSelected();
    void   back();
    String pathOf(const char* name) const { return (_path == "/" ? "/" : _path + "/") + name; }

    Page       _page = Page::List;
    String     _path = "/";
    FileInfo   _files[32];
    uint16_t   _count = 0;
    Menu       _menu;
    TextViewer _viewer;
    static const AppInfo _info;
};
