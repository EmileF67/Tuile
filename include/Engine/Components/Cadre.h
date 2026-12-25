#ifndef CADRE_H
#define CADRE_H

#include <utility>
#include <ncurses.h>
#include "Engine/ColorManager/ColorManager.h"


class Cadre {
    private:
        WINDOW* win;
        std::pair<int,int> x; // {row1, col1}
        std::pair<int,int> y; // {row2, col2}

        bool is_linux_console;
        ColorManager* color_manager;

    public:
        Cadre();
        Cadre(WINDOW* stdscr, std::pair<int,int> x_, std::pair<int,int> y_, bool is_linux_console_, ColorManager& color_manager_);
        void draw();
        void cut_horizontal(int row);
        void cut_vertical(int col);

    private:
        attr_t get_color_attr() const;

};


#endif // CADRE_H
