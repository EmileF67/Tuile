#ifndef UITHEME_H
#define UITHEME_H


#include "Engine/ColorManager/ColorStyle.h"


struct UiTheme {
    ColorStyle border;
    ColorStyle title;
    ColorStyle text;
    ColorStyle muted_text;
    ColorStyle selected_text;
};


#endif // UITHEME_H