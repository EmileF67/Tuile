#ifndef MAINENGINE_H
#define MAINENGINE_H

#include "Engine/Components/Popup2.h"
#include "Engine/AppManager/AppManager.h"
#include "Engine/ColorManager/ColorManager.h"
#include "Apps/Bar/Bar.h"
#include <ncurses.h>
#include <string>
#include <vector>
#include <queue>
#include <memory>
#include <filesystem>
#include <optional>

//                            Logo        Label
using Choice  = std::pair<std::string, std::string>;
using Choices = std::pair<Choice, Choice>;

class AppFactory;
class WorkspaceManager;



typedef struct CursorRequest {
    WINDOW* window;
    int y;
    int x;
} CursorRequest ;


class MainEngine {
    private:
        WINDOW* stdscr;
        bool is_linux_console;
        ColorManager color_manager;

        // ORDRE GARANTI
        // std::vector<WINDOW*> windows;
        // std::vector<std::string> window_names;

        int rows;
        int cols;

        bool display_bar;

        // Type actuel du popup, None si aucun
        PopupType popup_type;

        // Les différents popups
        std::unique_ptr<PopupInfo> popup_info;
        std::unique_ptr<PopupInputText> popup_input_text;
        std::unique_ptr<PopupDoubleChoices> popup_double_choices;

        // La barre
        std::unique_ptr<Bar> bar;

        std::filesystem::path start_path;
        bool command_mode;
        std::optional<AppId> launcher_app_id;

        // App Factory
        const std::unique_ptr<AppFactory> app_factory;

        void handle_command_key(int key);
        void resolve_launcher_result();

        // Requête d'update de position du curseur
        std::optional<CursorRequest> cursor_request;

    public :
        // Workspace Manager
        std::unique_ptr<WorkspaceManager> workspace_manager;


    public:
        explicit MainEngine(
            WINDOW* stdscr_,
            bool is_linux_console_,
            std::filesystem::path start_path_ = std::filesystem::current_path()
        );
        ~MainEngine();

        // Permet au WorkspaceManager d'attribuer une nouvelle fenêtre à un nouveau Workspace
        WINDOW* new_window();

        void refresh_all_and_update();

        bool detect_resizing();

        bool global_handle_key(int key);
        void handle_key(int key);
        void poll();

        void load_bar_modules(WINDOW* stdscr);

        void request_cursor(WINDOW* window, int y, int x);
        void update_cursor();

        // $==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==
        // $ Popups 
        // $==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==-==

        // Créer un popup d'information
        void create_info_popup(std::string label);

        // Créer un popup d'entrée de valeur
        void create_input_popup(std::string label);

        // Créer un popup de choix double
        void create_double_choices_popup(std::string label, Choices choices);

        // Vérifie si un popup est terminé et récupère la valeur
        bool is_popup_done() const;

        // Vérifie s'il y a un popup actif
        bool has_active_popup() const { return popup_type != PopupType::None; };

        // Récupérer la valeur selon le type de popup
        std::string get_input_popup_value() const;
        short get_double_choices_popup_value() const;

        // Permet d'afficher le popup actuel s'il y en a un
        void draw_popup();

        // Dessine la barre
        void draw_bar();

        // Permet de remettre à 0 les status de popup
        void reset_popups();

        ColorManager& get_color_manager();
};





#endif // MAINENGINE_H
