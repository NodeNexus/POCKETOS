#pragma once
// Dialog.h: asks a yes-or-no question on top of the current screen. "No" is chosen at first.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/apps/App.h"

class Dialog {
public:
    void ask(const char* title, const char* message, const char* yes);
    bool isOpen() const { return _open; }

    // Returns true when the answer is yes. The dialog closes with any answer.
    bool handle(AppEvent event);
    void render(TFT_eSPI& tft);

private:
    bool        _open = false, _yesChosen = false;
    const char *_title = "", *_message = "", *_yes = "";
};
