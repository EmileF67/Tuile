#ifndef APPLAUNCHER_H
#define APPLAUNCHER_H

#include <optional>
#include <string>
#include <vector>
#include <ncurses.h>
#include <algorithm>
#include "Apps/AppLauncher/Apps.h"
#include "Engine/Components/Cadre.h"
#include "Apps/App.h"


#define COLOR_UNSELECTED 5
#define COLOR_SELECTED 2

enum class AppLauncherResultKind {
    Cancelled,
    Selected
};

struct AppLauncherResult {
    AppLauncherResultKind kind;
    Apps app;
};

class AppLauncher : public App {
    private :
        std::size_t i_selected;
        std::size_t scroll_offset;
        std::vector<Apps> apps;
        Cadre cadre;
        std::optional<AppLauncherResult> result;

    public :
        AppLauncher(MainEngine& main_engine, WINDOW* win_, bool is_linux_console_);
        void draw() override;
        void handle_key(int key) override;
        void resize(int rows, int cols) override;
        std::optional<AppLauncherResult> take_result();
};



#endif // APPLAUNCHER_H