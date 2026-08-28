#include "src/ui/Theme.h"

Theme& Theme::instance() {
    static Theme inst;
    return inst;
}

void Theme::setTheme(ThemeId id) {
    switch (id) {
        case ThemeId::LIGHT: _colors = Themes::LIGHT; break;
        case ThemeId::CYBER: _colors = Themes::CYBER; break;
        default:             _colors = Themes::DARK;  break;
    }
}
