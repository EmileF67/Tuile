#ifndef LAUNCHREQUEST_H
#define LAUNCHREQUEST_H

#include "Apps/AppLauncher/Apps.h"
#include "Engine/AppManager/LaunchConfigs.h"
#include <ncurses.h>
#include <variant>

struct LaunchRequest {
    Apps type;
    std::variant<TerminalLaunchConfig, FileManagerLaunchConfig> config;
    WINDOW* win;
};


#endif // LAUNCHREQUEST_H