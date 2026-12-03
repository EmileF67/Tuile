#ifndef TERMINAL_H
#define TERMINAL_H

#include "Engine/MainEngine.h"
#include "Apps/Terminal/Pty.h"
#include "Apps/Terminal/TermBuffer.h"
#include "Apps/Terminal/VtParser.h"
#include <string>
#include "Apps/App.h"
#include "Engine/Components/Cadre.h"

class Terminal : public App {
    private:
        int rows;
        int cols;
        int row_offset;
        int col_offset;
        Cadre cadre;
        // bool focused;
        std::unique_ptr<Pty> pty;
        std::unique_ptr<TermBuffer> buf;
        std::unique_ptr<VtParser> parser;

    public:
        Terminal(MainEngine& main_engine_, WINDOW* win_, bool is_linux_console_, const std::string& shell = "/bin/zsh");
        void poll() override;
        void draw() override;
        void handle_key(int key) override;
        void resize(int rows, int cols) override;
        bool wants_cursor() const noexcept override {
            return buf != nullptr && buf->is_cursor_visible();
        }
        // void toggle_focus();
        // WINDOW* get_win() const;
};



#endif // TERMINAL_H