#include "Apps/AppLauncher/AppLauncher.h"
#include "Engine/MainEngine.h"


AppLauncher::AppLauncher(MainEngine& main_engine_, WINDOW* win_, bool is_linux_console_)
    : App(main_engine_, win_, is_linux_console_),
    i_selected(0),
    scroll_offset(0)
{
    // On remplis la liste des apps
    apps.push_back(Apps::FileManager);
    apps.push_back(Apps::Terminal);

    if (win != nullptr) {
        int rows = 0;
        int cols = 0;
        getmaxyx(win, rows, cols);
        if (rows > 0 && cols > 0)
            cadre = Cadre(win, {0, 0}, {rows - 1, cols - 1}, is_linux_console, main_engine.get_color_manager());
    }
}




void AppLauncher::draw() {
    if (win == nullptr)
        return;

    werase(win);

    cadre.draw();

    // Afficher le titre de la fenêtre
    std::string text = "Choisissez une application à lancer :";
    wattrset(win, main_engine.get_color_manager().get_pair_attr(
        main_engine.get_color_manager().get_theme().ui.title
    ));
    mvwaddstr(win, 2, 2, text.c_str());

    // Les choix
    std::size_t y = 4;
    const auto& theme = main_engine.get_color_manager().get_theme().ui;
    for (std::size_t i = 0; i < apps.size(); i++) {

        std::string line = "  " + static_cast<std::string>(toIcon(apps[i])) + " " + static_cast<std::string>(toString(apps[i]));
        const ColorStyle& selected_style = theme.selected_text;
        const ColorStyle& text_style = theme.text;
        attr_t color = main_engine.get_color_manager().get_pair_attr(text_style);
        if (i == i_selected) {
            color = main_engine.get_color_manager().get_pair_attr(selected_style);
            line = "→ " + static_cast<std::string>(toIcon(apps[i])) + "  " + static_cast<std::string>(toString(apps[i]));
        }
        
        wattrset(win, color);
        mvwaddstr(win, y, 2, line.c_str());
        wattroff(win, color);
        y++;
    }
}



void AppLauncher::resize(int rows, int cols) {
    if (win == nullptr || rows <= 0 || cols <= 0)
        return;

    wresize(win, rows, cols);
    cadre = Cadre(win, {0, 0}, {rows - 1, cols - 1}, is_linux_console, main_engine.get_color_manager());
}



void AppLauncher::handle_key(int key) {
    if (result)
        return;

    if (key == KEY_UP) {
        i_selected = static_cast<std::size_t>(std::max(0, static_cast<int>(i_selected) - 1));
    }

    else if (key == KEY_DOWN) {
        i_selected = static_cast<std::size_t>(std::min(static_cast<int>(apps.size()) - 1, static_cast<int>(i_selected) + 1));
    }

    else if (key == KEY_ENTER || key == 10 || key == 13) {
        result = AppLauncherResult{AppLauncherResultKind::Selected, apps[i_selected]};
    } else if (key == 27 || key == 'q') {
        result = AppLauncherResult{AppLauncherResultKind::Cancelled, Apps::FileManager};
    }
}

std::optional<AppLauncherResult> AppLauncher::take_result() {
    auto completed = result;
    result.reset();
    return completed;
}