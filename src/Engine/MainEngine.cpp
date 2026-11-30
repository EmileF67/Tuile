#include "Engine/MainEngine.h"
#include "Engine/AppManager/AppFactory.h"
#include "Engine/AppManager/LaunchConfigs.h"
#include "Engine/WorkspaceManager/WorkspaceManager.h"
#include "Apps/Bar/BarComponents/DateTime.h"
#include "Apps/Bar/BarComponents/SystemUsage.h"
#include "Apps/AppLauncher/AppLauncher.h"
#include <algorithm>
#include <ncurses.h>
#include <stdexcept>
#include <utility>

#define MAX_DISPLAYED_WINDOWS 10

MainEngine::MainEngine(
    WINDOW* stdscr_,
    bool is_linux_console_,
    std::filesystem::path start_path_)
    : stdscr(stdscr_),
      is_linux_console(is_linux_console_),
      rows(0),
      cols(0),
      display_bar(true),
      popup_type(PopupType::None),
      start_path(std::move(start_path_)),
      command_mode(false),
      app_factory(std::make_unique<AppFactory>(*this, is_linux_console_)),
      workspace_manager(std::make_unique<WorkspaceManager>(*this, *app_factory))
{
    getmaxyx(stdscr, rows, cols);

    if (display_bar) {
        this->load_bar_modules(stdscr_);
    }
    workspace_manager->create_workspace();
}

MainEngine::~MainEngine() = default;


void MainEngine::load_bar_modules(WINDOW* stdscr)
{
    bar = std::make_unique<Bar>(stdscr, is_linux_console);
        

    // DateHeure
    std::unique_ptr<DateTime> dt = std::make_unique<DateTime>(DrawType::DateTime);
    bar->ajout_module(std::move(dt), BarArea::Left);

    // ---

    // Cpu
    std::unique_ptr<SystemUsage> su = std::make_unique<SystemUsage>(DataType::Cpu);
    bar->ajout_module(std::move(su), BarArea::Right);

    // Gpu
    std::unique_ptr<SystemUsage> su1 = std::make_unique<SystemUsage>(DataType::Gpu);
    bar->ajout_module(std::move(su1), BarArea::Right);

    // Swap
    std::unique_ptr<SystemUsage> su2 = std::make_unique<SystemUsage>(DataType::Ram);
    bar->ajout_module(std::move(su2), BarArea::Right);

    // Ram
    std::unique_ptr<SystemUsage> su3 = std::make_unique<SystemUsage>(DataType::Swap);
    bar->ajout_module(std::move(su3), BarArea::Right);
}

// WINDOW* MainEngine::new_window(const std::string& name)
// {
//     if (windows.size() >= MAX_DISPLAYED_WINDOWS)
//         return nullptr;

//     // Mise à jour layout AVANT création
//     update_layout();

//     int h = rows;
//     int w = cols;
//     int y = 0;
//     int x = 0;

//     // [TODO] Diviser par windows.size()+1 pour répartir la taille équitablement
//     // if (windows.size() == 1) {
//     //     w = cols / 2;
//     //     x = cols / 2;
//     // }

//     int num_windows = static_cast<int>(windows.size());
//     w = (num_windows == 0) ? cols : cols / num_windows;
//     x = (num_windows == 0) ? 0    : (cols / num_windows) * num_windows;

//     if (display_bar) {
//         h -= 3;
//         y += 3;
//     }
    
    
//     WINDOW* win = newwin(h, w, y, x);
//     windows.push_back(win);
//     window_names.push_back(name);
    
//     // Recalcul complet après ajout
//     update_layout();

//     return win;
// }

WINDOW* MainEngine::new_window()
{
    getmaxyx(stdscr, rows, cols);

    int h = std::max(1, rows - (display_bar ? 3 : 0));
    int w = cols;
    int y = display_bar ? 3 : 0;
    int x = 0;
    
    WINDOW* win = newwin(h, w, y, x);

    return win;
}

// void MainEngine::update_layout()
// {
//     if (display_bar) {
//         this->load_bar_modules(stdscr);
//     }

//     if (windows.empty())
//         return;

//     getmaxyx(stdscr, rows, cols);

//     // Si je met pas ça, c'est pas beau, allez savoir...
//     if (cols % 2 == 1) {
//         cols -= 1;
//     }

//     for (size_t i = 0; i < windows.size(); ++i) {
//         int new_h = rows;
//         int new_w = cols;
//         int new_y = 0;
//         int new_x = 0;

//         // if (windows.size() == 2) {
//         //     new_w = cols / 2;
//         //     new_x = (i == 0) ? 0 : cols / 2;
//         // }
        
//         int num_windows = static_cast<int>(windows.size());
//         // new_w = cols / num_windows - 1;
//         // new_x = (cols / num_windows) * i;
//         new_w = (num_windows == 0) ? cols : cols / num_windows;
//         new_x = (num_windows == 0) ? 0    : (cols / num_windows) * i;

//         if (display_bar) {
//             new_h -= 3;
//             new_y += 3;
//         }

//         wresize(windows[i], new_h, new_w);
//         mvwin(windows[i], new_y, new_x);
//         werase(windows[i]);
//     }

//     if (popup_type != PopupType::None) {
//         switch (popup_type) {
//             case PopupType::Info : {
//                 this->popup_info = std::make_unique<PopupInfo>(
//                     stdscr,
//                     popup_info->label,
//                     is_linux_console
//                 );
//                 break;
//             }
    
//             case PopupType::InputText : {
//                 std::string old_text = popup_input_text->get_text();
//                 this->popup_input_text = std::make_unique<PopupInputText>(
//                     stdscr,
//                     popup_input_text->label,
//                     is_linux_console
//                 );
//                 popup_input_text->get_input()->set_text(old_text);
//                 break;
//             }
    
//             case PopupType::DoubleChoices : {
//                 short old_indice = popup_double_choices->get_selected();
//                 this->popup_double_choices = std::make_unique<PopupDoubleChoices>(
//                     stdscr,
//                     popup_double_choices->label,
//                     popup_double_choices->get_choices(),
//                     is_linux_console
//                 );
//                 popup_double_choices->set_selected(old_indice);
//                 break;
//             }
    
//             default :
//                 break;
//         }
//     }
// }

void MainEngine::refresh_all_and_update()
{
    werase(stdscr);
    wnoutrefresh(stdscr);
    if (workspace_manager)
        workspace_manager->draw_current();

    if (display_bar) {
        draw_bar();
        wnoutrefresh(bar->get_win());
    }

    draw_popup();
    switch (this->popup_type) {
        case PopupType::None :
            break;

        case PopupType::Info :
            wnoutrefresh(this->popup_info->get_win());
            break;

        case PopupType::InputText :
            wnoutrefresh(this->popup_input_text->get_win());
            break;

        case PopupType::DoubleChoices :
            wnoutrefresh(this->popup_double_choices->get_win());
            break;

        default :
            break;
    }
    

    doupdate();
}

bool MainEngine::detect_resizing()
{
    int old_rows = rows;
    int old_cols = cols;

    // OBLIGATOIRE avec ncurses
    resize_term(0, 0);
    getmaxyx(stdscr, rows, cols);

    if (rows != old_rows || cols != old_cols) {
        if (display_bar)
            load_bar_modules(stdscr);
        workspace_manager->relayout_current(
            std::max(1, rows - (display_bar ? 3 : 0)),
            std::max(1, cols)
        );
        return true;
    }
    return false;
}


bool MainEngine::global_handle_key(int key)
{
    bool res = false;

    switch (this->popup_type) {
        case PopupType::Info :
            this->popup_info->handle_key(key);
            res = true;
            break;

        case PopupType::InputText :
            this->popup_input_text->handle_key(key);
            res = true;
            break;

        case PopupType::DoubleChoices :
            this->popup_double_choices->handle_key(key);
            res = true;
            break;

        default :
            break;
    }

    return res;
}

void MainEngine::handle_key(int key)
{
    if (popup_type != PopupType::None) {
        global_handle_key(key);
        if (is_popup_done())
            workspace_manager->handle_key(key);
        return;
    }

    if (launcher_app_id) {
        workspace_manager->handle_key(key);
        resolve_launcher_result();
        return;
    }

    if (command_mode) {
        command_mode = false;
        handle_command_key(key);
        return;
    }

    if (key == 0) {
        command_mode = true;
        return;
    }

    workspace_manager->handle_key(key);
}

void MainEngine::handle_command_key(int key)
{
    switch (key) {
        case KEY_UP:
        case KEY_DOWN:
        case KEY_LEFT:
        case KEY_RIGHT:
            workspace_manager->focus_direction(key);
            break;

        case 'q':
            workspace_manager->close_focused_app();
            break;

        case 's':
        case 'l': {
            auto launcher = std::make_unique<AppLauncher>(*this, nullptr, is_linux_console);
            const AppId id = workspace_manager->launch(std::move(launcher));
            if (id < 0)
                throw std::runtime_error("Impossible de démarrer l'AppLauncher");
            launcher_app_id = id;
            break;
        }

        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case '0': {
            const WorkspaceId workspace_id = key == '0' ? 9 : key - '1';
            workspace_manager->switch_to(workspace_id);
            break;
        }

        case 27:
        default:
            break;
    }
}

void MainEngine::resolve_launcher_result()
{
    if (!launcher_app_id)
        return;

    App* app = workspace_manager->find_current_app(*launcher_app_id);
    auto* launcher = dynamic_cast<AppLauncher*>(app);
    if (launcher == nullptr) {
        launcher_app_id.reset();
        return;
    }

    const auto result = launcher->take_result();
    if (!result)
        return;

    const AppId launcher_id = *launcher_app_id;
    launcher_app_id.reset();

    if (result->kind == AppLauncherResultKind::Cancelled) {
        if (!workspace_manager->remove_current_app(launcher_id))
            throw std::runtime_error("Impossible d'annuler l'AppLauncher");
        return;
    }

    if (result->app == Apps::FileManager) {
        const FileManagerLaunchConfig config{start_path, true, false};
        const LaunchRequest request{Apps::FileManager, config, nullptr};
        if (!workspace_manager->replace_current_app(launcher_id, request))
            throw std::runtime_error("Impossible de remplacer l'AppLauncher par le FileManager");
    } else {
        const TerminalLaunchConfig config{"/bin/zsh"};
        const LaunchRequest request{Apps::Terminal, config, nullptr};
        if (!workspace_manager->replace_current_app(launcher_id, request))
            throw std::runtime_error("Impossible de remplacer l'AppLauncher par le Terminal");
    }
}

void MainEngine::poll()
{
    workspace_manager->poll_all();
}


void MainEngine::draw_popup()
{
    switch (this->popup_type) {
        case PopupType::Info :
            this->popup_info->draw();
            break;

        case PopupType::InputText :
            this->popup_input_text->draw();
            break;

        case PopupType::DoubleChoices :
            this->popup_double_choices->draw();
            break;

        default :
            break;
    }
}


void MainEngine::draw_bar()
{
    if (bar) {
        bar->draw();
    }
}


void MainEngine::create_info_popup(std::string label)
{
    // On ne fait rien si un popup existe déjà
    if (this->popup_type == PopupType::None) {
        // On indique qu'un popup d'information est en cours
        this->popup_type = PopupType::Info;

        // On créer notre instance de popup
        this->popup_info = std::make_unique<PopupInfo>(stdscr, label, this->is_linux_console);
    };
}


void MainEngine::create_input_popup(std::string label)
{
    if (this->popup_type == PopupType::None) {
        this->popup_type = PopupType::InputText;

        this->popup_input_text = std::make_unique<PopupInputText>(stdscr, label, this->is_linux_console);
    }
}


void MainEngine::create_double_choices_popup(std::string label, Choices choices)
{
    if (this->popup_type == PopupType::None) {
        this->popup_type = PopupType::DoubleChoices;

        this->popup_double_choices = std::make_unique<PopupDoubleChoices>(stdscr, label, choices, this->is_linux_console);
    }
}


void MainEngine::reset_popups()
{
    this->popup_info.reset();
    this->popup_input_text.reset();
    this->popup_double_choices.reset();

    this->popup_type = PopupType::None;
}




bool MainEngine::is_popup_done() const {
    switch(this->popup_type) {
        case PopupType::InputText:
            return this->popup_input_text->is_entered();

        case PopupType::DoubleChoices:
            return this->popup_double_choices->is_entered();

        case PopupType::Info:
            return this->popup_info->is_entered();

        default:
            return false;
    }
}

std::string MainEngine::get_input_popup_value() const {
    if (this->popup_input_text)
        return this->popup_input_text->get_text();
    return "";
}

short MainEngine::get_double_choices_popup_value() const {
    if (this->popup_double_choices)
        return this->popup_double_choices->get_selected();
    return -1;
}
