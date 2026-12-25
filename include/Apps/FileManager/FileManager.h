#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <utility>
#include <ncurses.h>
#include <vector>
#include <string>
#include <filesystem>
#include <memory>
#include <unordered_set>
#include "Engine/Components/MessageBox.h"
#include "Engine/ColorManager/ColorStyle.h"
#include "Engine/MainEngine.h"
#include "Apps/App.h"

struct EntryDisplay {
    std::string icon;
    std::string size;
    ColorStyle style;
    ColorStyle selected_style;
    ColorStyle icon_style;
    ColorStyle selected_icon_style;
    std::string permissions;
};


// Déclaration du clipboard
enum class ClipboardMode {
    None,
    Copy,
    Cut
};

struct ClipboardItem {
    std::filesystem::path path;
};

struct Clipboard {
    ClipboardMode mode = ClipboardMode::None;

    // Nouveau : set rapide
    std::unordered_set<std::filesystem::path> items;

    // Vide le set et remet le mode à None
    void clear() { 
        items.clear(); 
        mode = ClipboardMode::None;
    }

    // Vérifie si le clipboard est vide
    bool empty() const { 
        return items.empty(); 
    }

    // Vérifie si un élément est sélectionné
    bool contains(const std::filesystem::path& item) const {
        return items.find(item) != items.end();
    }

    // Toggle : ajoute si absent, retire si présent
    void toggle(const std::filesystem::path& item) {
        auto it = items.find(item);
        if (it != items.end())
            items.erase(it);
        else
            items.insert(item);
    }
};

class MainEngine; // forward declaration

class FileManager : public App {
    private:
        // NEW
        int inner_top;
        int inner_left;
        int inner_bottom;
        int inner_right;

        std::string start_path;
        bool display_size;
        bool display_dotfiles;

        // State
        bool editing_path;
        std::string path_input;
        std::string cwd;
        std::vector<std::string> entries;

        int selected;
        int scroll_offset;

        // Interactive flags / helpers
        bool input_new;
        int nouveau;
        bool input_new_name;
        std::string new_name;
        bool remove_element;
        bool rename_element;
        std::string new_rename;
        bool copying;
        std::string copy_mode;
        std::string path_to_copy;
        std::string editor;
        std::unique_ptr<MessageBox> msgbox;
        bool aSpace;
        bool display_icons;
        bool display_perms;

        Clipboard clipboard;

        // Coos curseur
        int top_curseur;
        int left_curseur;

        // Compteur de boucle principale
        int loop_counter;

    public:
        // Constructeur
        FileManager(MainEngine& main_engine_, WINDOW* win_, bool is_linux_console_, const std::string& start_path_, bool display_size_, bool display_dotfiles_);

        // Destructeur
        ~FileManager();

        // Affiche l'application
        void draw() override;

        // Gère la navigation clavier
        void handle_key(int key) override;

        // Gère l'actualisation même sans input
        void poll() override;

        // Permet de redéfinir les dimenssions de l'app
        void resize(int rows, int cols) override;
        bool wants_cursor() const noexcept override { return editing_path; }

        // Génération de la liste des entrée du cwd
        void refresh_entries();

        // Obtenir le cwd
        std::string get_cwd() { return cwd; };

        // Obtenir la fenêtre
        // WINDOW* get_win() { return win; };

        // Savoir si on est entrain d'éditer le chemin à la main
        bool is_editing_path() { return editing_path; };

        // Permet de changer le statut de focus
        void toggle_focus();

        // Permet de définir explicitement le focus
        void set_focused(bool focused_state);

        // Place le curseur dans le cas où on est entrain d'éditer le chemin à la main
        void place_cursor();
        

    private:
        // Copie un élément d'un endroit vers un autre (récursif)
        void copy_to_path();

        // Tri alphabétique d'abord des dossiers, puis fichiers
        std::vector<std::string> tri_dossiers_fichiers(const std::vector<std::string>& lst);

        // Retourne un nombre de bits sous format plus lisible par l'entier (Donc Mo, Go, etc.....)
        std::string human_readable_size(long long size);

        // Affiche les éléments principaux du filemanager
        void draw_header(int top, int left, int bottom, int right, std::string* display_text);

        // Affiche toutes les entrées qui sont visibles (en fonction du scroll)
        void draw_entries(int top, int left, int bottom, int right);

        // Affiche les popups si existants
        void draw_popups();

        // Affiche la messagebox
        void draw_messagebox();

        // Renvoie les détails d'affichage d'une entrée
        EntryDisplay get_entry_display_info(std::string entry);
        
        // Calculer la zone interne NEW
        void compute_inner_area(int& top, int& left, int& bottom, int& right);


};


#endif // FILEMANAGER_H
