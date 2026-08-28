#include "src/ui/TextUtils.h"
#include <stdlib.h>
#include <string.h>

// Letters U+00C0 to U+017F, each as its closest plain letter.
static const char PLAIN[] =
    "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTs" "aaaaaaaceeeeiiiidnooooo/ouuuuyty"
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGg" "GgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlL"
    "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSs" "SsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";

String toPlainText(const char* utf8) {
    String out;
    const uint8_t* p = (const uint8_t*)utf8;
    while (*p) {
        if (*p < 0x80) { out += (char)*p++; continue; }
        // Read one UTF-8 letter of 2 to 4 bytes.
        const int more = *p >= 0xF0 ? 3 : *p >= 0xE0 ? 2 : 1;
        uint32_t code = *p++ & (0x3F >> more);
        for (int i = 0; i < more && (*p & 0xC0) == 0x80; i++) code = code << 6 | (*p++ & 0x3F);

        if (code >= 0xC0 && code < 0x180) out += PLAIN[code - 0xC0];
        else if (code == 0x2018 || code == 0x2019) out += '\'';
        else if (code == 0x201C || code == 0x201D) out += '"';
        else if (code == 0x2013 || code == 0x2014) out += '-';
        else if (code == 0x2026) out += "...";
        else if (code == 0xA0) out += ' ';
        else if (code >= 0x300 && code < 0x370) continue;       // an accent on the letter before
        else out += '?';
    }
    return out;
}

String fitText(const String& text, int16_t width) {
    const int letters = width / 6;
    if ((int)text.length() <= letters) return text;
    return letters > 2 ? text.substring(0, letters - 2) + ".." : text.substring(0, letters);
}

String urlEncode(const String& text) {
    String out;
    for (size_t i = 0; i < text.length(); i++) {
        const char c = text[i];
        if (isalnum((unsigned char)c) || strchr("-_.~", c)) { out += c; continue; }
        char hex[4];
        snprintf(hex, sizeof(hex), "%%%02X", (unsigned char)c);
        out += hex;
    }
    return out;
}

uint8_t weekdayOf(const char* date) {
    int y = atoi(date), m = strlen(date) >= 7 ? atoi(date + 5) : 1, d = strlen(date) >= 10 ? atoi(date + 8) : 1;
    static const uint8_t shift[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };      // Sakamoto's method
    if (m < 1 || m > 12) return 0;
    if (m < 3) y--;
    return (y + y / 4 - y / 100 + y / 400 + shift[m - 1] + d) % 7;
}
