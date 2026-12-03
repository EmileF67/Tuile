#ifndef APP_H
#define APP_H

#include <ncurses.h>

class MainEngine;

class App {
    protected:
        MainEngine& main_engine;
        WINDOW* win;
        bool is_linux_console;

    public:
        App(MainEngine& main_engine_, WINDOW* win_, bool is_linux_console_) 
            : main_engine(main_engine_), win(win_), is_linux_console(is_linux_console_) {}
            
        virtual ~App() = default;

        virtual void draw() = 0;
        virtual void handle_key(int key) = 0;
        virtual void poll() {}
        virtual void resize(int rows, int cols) = 0;
        virtual bool wants_cursor() const noexcept { return false; }

        void set_window(WINDOW* win_) noexcept { win = win_; }
        WINDOW* get_window() const noexcept { return win; }
};

#endif // APP_H