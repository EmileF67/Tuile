#ifndef COLORSTYLE_H
#define COLORSTYLE_H


#include "Engine/ColorManager/ColorDefinition.h"


struct ColorStyle {
    ColorDefinition foreground;
    ColorDefinition background;
    bool bold = false;
};


#endif // COLORSTYLE_H