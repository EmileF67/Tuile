#ifndef THEME_H
#define THEME_H

#include "Engine/ColorManager/Themes/UiTheme.h"
#include "Engine/ColorManager/Themes/FileManagerTheme.h"
#include "Engine/ColorManager/Themes/SystemUsageTheme.h"


struct Theme {
    UiTheme ui;
    FileManagerTheme file_manager;
    SystemUsageTheme system_usage;
};


#endif // THEME_H