#pragma once
// Calculator.h: a plain calculator that works from left to right, like a pocket calculator.
//
// UP moves to the next row of keys, DOWN to the next column, SELECT presses the key.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/apps/App.h"

class Calculator {
public:
    void clear();
    void handle(AppEvent event);
    void press(char key);               // 0-9 . + - * / = % C, '<' deletes one digit, 'n' changes the sign
    void render(TFT_eSPI& tft);

private:
    void calculate();
    void show(double value);

    char   _entry[13] = "0";            // what is on the display
    double _value     = 0;              // the same with all its digits, so that 1/3*3 is 1
    double _stored    = 0;              // the first number while a second one is typed
    char   _operator  = 0;              // waiting for the second number
    bool   _fresh     = true;           // the next digit starts a new number
    bool   _error     = false;
    int8_t _row = 1, _column = 0;
};
