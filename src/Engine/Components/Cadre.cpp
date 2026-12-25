#include "Engine/Components/Cadre.h"
#include <string>
#include <stdexcept>


// Helper local function: répète une chaîne UTF-8 'n' fois
static std::string repeatUtf8(const std::string& s, int n) {
    std::string out;
    out.reserve(s.size() * (n > 0 ? n : 0));
    for (int i = 0; i < n; ++i) out += s;
    return out;
}



// --------- Classe Cadre ---------
 // Constructeur par défaut
Cadre::Cadre()
    : win(nullptr),
      x({0, 0}),
      y({0, 0}),
      is_linux_console(false),
      color_manager(nullptr)
{
}

 // Affiche un cadre avec pour coordonnées x le coin haut gauche et y le coin bas droite.
Cadre::Cadre(WINDOW* stdscr, std::pair<int,int> x_, std::pair<int,int> y_, bool is_linux_console_, ColorManager& color_manager_)
    : win(stdscr),
      x(x_), 
      y(y_),
      is_linux_console(is_linux_console_),
      color_manager(&color_manager_)
{
}

attr_t Cadre::get_color_attr() const
{
    if (color_manager == nullptr)
        throw std::logic_error("Le cadre n'a pas de ColorManager");
    return color_manager->get_pair_attr(color_manager->get_theme().ui.border);
}

// --- Méthode draw() ---
 // Dessine le cadre en lui-même.
void Cadre::draw() {
    int r1 = x.first;
    int c1 = x.second;
    int r2 = y.first;
    int c2 = y.second;

    if (r2 - r1 < 1) throw std::runtime_error("Taille verticale trop petite");
    if (c2 - c1 < 2) throw std::runtime_error("Taille horizontale trop petite (>=2)");

    int inner = c2 - c1 - 2; // nombre de '─' à dessiner entre les coins
    std::string horiz = repeatUtf8(u8"─", inner);

    std::string top;
    std::string bot;

    if (is_linux_console) {
        top = std::string(u8"┌") + horiz + std::string(u8"┐");
        bot = std::string(u8"└") + horiz + std::string(u8"┘");
    } else {
        top = std::string(u8"╭") + horiz + std::string(u8"╮");
        bot = std::string(u8"╰") + horiz + std::string(u8"╯");
    }

    const attr_t color = get_color_attr();
    wattron(win, color);
    mvwaddstr(win, r1, c1, top.c_str());
    mvwaddstr(win, r2, c1, bot.c_str());

    // Colonnes verticales
    for (int r = r1 + 1; r < r2; ++r) {
        mvwaddstr(win, r, c1, u8"│");
        mvwaddstr(win, r, c2 - 1, u8"│");
    }
    wattroff(win, color);
}

// --- Méthode sep() ---
 // Ajoute une déparation à l'orizontale à l'arrache.
 // row est défini par rapport à la taille totale du terminal et pas par rapport aux coordonées du cadre.
void Cadre::cut_horizontal(int row) {
    int inner = y.second - x.second - 2;
    if (inner < 0) return;
    std::string line = std::string(u8"├") + repeatUtf8(u8"─", inner) + std::string(u8"┤");
    const attr_t color = get_color_attr();
    wattron(win, color);
    mvwaddstr(win, row, x.second, line.c_str());
    wattroff(win, color);
}




void Cadre::cut_vertical(int col) {
    int height = y.first - x.first;
    if (height < 1) return;
    const attr_t color = get_color_attr();
    wattron(win, color);

    // Top
    mvwaddstr(win, x.first, col, u8"┬");

    // Inner vertical segment (draw every row between top and bottom)
    for (int r = x.first + 1; r < y.first; ++r) {
        mvwaddstr(win, r, col, u8"│");
    }

    // Bottom
    mvwaddstr(win, y.first, col, u8"┴");

    wattroff(win, color);
}




// ---------- Fin Classe Cadre ---------

// Cadre sharp | Cadre arrondi
// ┌─┐ ╭─╮
// │ │ │ │
// └─┘ ╰─╯