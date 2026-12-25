#ifndef CELL_H
#define CELL_H

#include "Engine/ColorManager/ColorDefinition.h"

struct Cell {
    wchar_t ch;
    TerminalColor fg;
    TerminalColor bg;
    bool bold;
    bool dirty;
};

#endif // CELL_H