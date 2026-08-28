#pragma once
// TextViewer.h: reads a text file page by page. Long lines are wrapped between words.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <FS.h>
#include <vector>
#include "src/apps/App.h"
#include "src/board_config.h"

class TextViewer {
public:
    bool open(const char* path);        // false when the file is missing or is not text
    void close();
    void handle(AppEvent event);        // UP and DOWN turn the page
    void render(TFT_eSPI& tft);

private:
    static constexpr int    COLUMNS  = (SCREEN_WIDTH - 4) / 6;
    static constexpr int    ROWS     = BODY_HEIGHT / 9;
    static constexpr size_t MAX_ROWS = 4000;                // about 80,000 letters

    bool findRows();
    void readPage();

    File                  _file;
    String                _title;
    std::vector<uint32_t> _rows;        // where each row on the screen starts in the file
    size_t                _top = 0;     // first row of the page
    String                _page[ROWS];
};
