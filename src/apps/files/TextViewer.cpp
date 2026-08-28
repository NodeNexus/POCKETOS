#include "src/apps/files/TextViewer.h"
#include "src/core/StorageManager.h"
#include "src/ui/TextUtils.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

bool TextViewer::open(const char* path) {
    close();
    _file = StorageManager::instance().openFile(path);
    if (!_file || !findRows()) { close(); return false; }
    const char* slash = strrchr(path, '/');
    _title = toPlainText(slash ? slash + 1 : path);
    _top   = 0;
    readPage();
    return true;
}

void TextViewer::close() {
    if (_file) _file.close();
    _file = File();
    _rows.clear();
    _rows.shrink_to_fit();
}

// Goes through the file once and notes where each row begins.
bool TextViewer::findRows() {
    uint8_t  buffer[256];
    uint32_t offset = 0, afterSpace = 0;                    // afterSpace: 0 means no space in this row yet
    int      column = 0, columnAfterSpace = 0;

    _rows.push_back(0);
    while (int count = _file.read(buffer, sizeof(buffer))) {
        if (count < 0) break;
        for (int i = 0; i < count; i++, offset++) {
            const uint8_t c = buffer[i];
            if (c == 0) return false;                       // not a text file
            if (_rows.size() >= MAX_ROWS) return true;
            if (c == '\r' || (c & 0xC0) == 0x80) continue;  // the later bytes of a letter like "é"
            if (c == '\n') {
                _rows.push_back(offset + 1);
                column = 0;
                afterSpace = 0;
                continue;
            }
            if (++column > COLUMNS && c != ' ') {
                if (afterSpace) { _rows.push_back(afterSpace); column -= columnAfterSpace; }
                else { _rows.push_back(offset); column = 1; }
                afterSpace = 0;
            }
            if (c == ' ' || c == '\t') { afterSpace = offset + 1; columnAfterSpace = column; }
        }
    }
    if (_rows.size() > 1 && _rows.back() == offset) _rows.pop_back();       // the file ends with a new line
    return true;
}

void TextViewer::readPage() {
    for (int i = 0; i < ROWS; i++) {
        _page[i] = "";
        const size_t row = _top + i;
        if (row >= _rows.size()) continue;
        const uint32_t start = _rows[row];
        const uint32_t end   = row + 1 < _rows.size() ? _rows[row + 1] : _file.size();
        char   raw[COLUMNS * 4 + 4];
        size_t length = min<size_t>(end - start, sizeof(raw) - 1);
        _file.seek(start);
        length = _file.read((uint8_t*)raw, length);
        raw[length] = '\0';
        for (char* p = raw; *p; p++) {
            if (*p == '\n' || *p == '\r') { *p = '\0'; break; }
            if (*p == '\t') *p = ' ';
        }
        _page[i] = toPlainText(raw);
    }
}

void TextViewer::handle(AppEvent event) {
    const size_t before = _top;
    if (isDown(event) && _top + ROWS < _rows.size()) _top += ROWS;
    if (isUp(event)) _top = _top > (size_t)ROWS ? _top - ROWS : 0;
    if (_top != before) readPage();
}

void TextViewer::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    Widgets::drawHeader(tft, "");
    const String pages = String(_top / ROWS + 1) + "/" + String((_rows.size() + ROWS - 1) / ROWS);
    tft.setTextColor(c.text);
    tft.drawString(fitText(_title, SCREEN_WIDTH - 14 - pages.length() * 6), 4, STATUS_BAR_HEIGHT + 5, 1);
    tft.setTextColor(c.textMuted);
    tft.drawString(pages, SCREEN_WIDTH - 4 - pages.length() * 6, STATUS_BAR_HEIGHT + 5, 1);

    tft.setTextColor(c.text);
    for (int i = 0; i < ROWS; i++) tft.drawString(_page[i], 2, BODY_TOP + 3 + i * 9, 1);
}
