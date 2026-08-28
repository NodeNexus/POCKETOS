#pragma once
// Menu.h: a scrolling list. Each row has a name on the left and, if wanted, a value on the right.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/apps/App.h"

static constexpr uint8_t MENU_MAX_ITEMS = 33;       // 32 files and a "back" row
static constexpr int16_t MENU_ROW_H     = 18;

class Menu {
public:
    void clear();                       // removes all rows and goes back to the top
    void rebuild();                     // removes all rows but keeps the place in the list
    void addItem(const String& label, const String& value = "");

    // Moves the selection for UP and DOWN. Returns false for any other event.
    bool    handle(AppEvent event);
    uint8_t getSelected() const { return _selected; }
    void    setSelected(uint8_t index) { _selected = index; }
    uint8_t getCount() const { return _count; }

    // Draws below the title bar of the app.
    void render(TFT_eSPI& tft);

private:
    struct Item { char label[40]; char value[14]; };

    Item    _items[MENU_MAX_ITEMS];
    uint8_t _count    = 0;
    uint8_t _selected = 0;
    uint8_t _top      = 0;              // first visible row
};
