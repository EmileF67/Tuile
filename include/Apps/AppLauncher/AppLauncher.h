#ifndef APPLAUNCHER_H
#define APPLAUNCHER_H

#include <string>
#include <vector>
#include <ncurses.h>
#include <algorithm>
#include "Apps/AppLauncher/Apps.h"
#include "Engine/Components/Cadre.h"
#include "Apps/App.h"


#define COLOR_UNSELECTED 5
#define COLOR_SELECTED 2


class AppLauncher : public App {
    private :
        WINDOW* win;
        bool is_linux_console;
        std::size_t i_selected;
        std::size_t scroll_offset;
        std::vector<Apps> apps;
        Cadre cadre;

    public :
        AppLauncher(WINDOW* win_, bool is_linux_console_);
        void draw() override;
        void handle_key(int key) override;
        void launch(Apps app);
};



#endif // APPLAUNCHER_H