#ifndef COLORDEFINITION_H
#define COLORDEFINITION_H


#include <ncurses.h>
#include "Engine/ColorManager/RGB.h"


struct ColorDefinition {
    RGB truecolor;
    short palette256;
    short ansi16;
    short ansi8;
    attr_t monochrome = A_NORMAL;
};

enum class TerminalColorKind {
    Indexed,
    RGB
};

struct TerminalColor {
    TerminalColorKind kind = TerminalColorKind::Indexed;
    int index = 0;
    RGB rgb{0, 0, 0};

    static constexpr TerminalColor indexed(int index_)
    {
        return {TerminalColorKind::Indexed, index_, RGB{0, 0, 0}};
    }

    static constexpr TerminalColor direct(RGB rgb_)
    {
        return {TerminalColorKind::RGB, 0, rgb_};
    }
};

struct TerminalPairAttributes {
    int pair;
    attr_t attributes;
};

#endif // COLORDEFINITION_H