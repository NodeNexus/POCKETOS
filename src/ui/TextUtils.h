#pragma once
// TextUtils.h: small helpers for text.

#include <Arduino.h>

// The display fonts only know plain English letters. This turns "Zürich" into "Zurich" and signs it
// does not know into "?".
String toPlainText(const char* utf8);

// Cuts a text for the small font (6 pixels per letter) so that it fits into `width` pixels.
String fitText(const String& text, int16_t width);

// For use in a web address: "New York" becomes "New%20York".
String urlEncode(const String& text);

// Weekday of a date like "2026-12-26"; 0 is Sunday.
uint8_t weekdayOf(const char* date);
