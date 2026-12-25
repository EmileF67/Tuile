#include "Apps/Terminal/Terminal.h"
#include <algorithm>
#include <cstring>

namespace {
void send_sequence(Pty& pty, const char* sequence)
{
    pty.write_input(sequence, std::strlen(sequence));
}
}

Terminal::Terminal(MainEngine& main_engine_, WINDOW* win_, bool is_linux_console_, const std::string& shell)
    : App(main_engine_, win_, is_linux_console_),
      rows(1),
      cols(1),
      row_offset(0),
      col_offset(0),
      pty(std::make_unique<Pty>()),
      buf(std::make_unique<TermBuffer>(rows, cols)),
      parser(std::make_unique<VtParser>(*buf))
{
    int window_rows = 1;
    int window_cols = 1;
    if (win != nullptr)
        getmaxyx(win, window_rows, window_cols);

    const bool can_draw_frame = window_rows >= 3 && window_cols >= 4;
    row_offset = can_draw_frame ? 1 : 0;
    col_offset = can_draw_frame ? 1 : 0;
    if (can_draw_frame)
        cadre = Cadre(win, {0, 0}, {window_rows - 1, window_cols - 1}, is_linux_console, main_engine.get_color_manager());
    rows = std::max(1, window_rows - (can_draw_frame ? 2 : 0));
    cols = std::max(1, window_cols - (can_draw_frame ? 3 : 0));
    buf->resize(rows, cols);
    pty->spawn(
        rows,
        cols,
        shell,
        main_engine.get_color_manager().get_terminal_color_mode(),
        is_linux_console
    );
}

void Terminal::poll()
{
    if (pty == nullptr || parser == nullptr)
        return;

    char buffer[4096];

    while (true) {
        ssize_t n = pty->read_output(buffer, sizeof(buffer));

        if (n <= 0)
            break;

        parser->feed(buffer, n);
    }
}


void Terminal::draw()
{
    if (win == nullptr || buf == nullptr)
        return;

    werase(win);
    if (row_offset != 0 && col_offset != 0)
        cadre.draw();

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const Cell& cell = buf->at(row, col);
            TerminalPairAttributes attributes =
                main_engine.get_color_manager().get_terminal_pair_attr(
                cell.fg,
                cell.bg,
                cell.bold
            );
            wattr_set(win, attributes.attributes, 0, &attributes.pair);
            mvwaddnwstr(win, row + row_offset, col + col_offset, &cell.ch, 1);
        }
    }

    const int cursor_row = buf->get_cursor_row();
    const int cursor_col = buf->get_cursor_col();

    main_engine.request_cursor(win, cursor_row + row_offset, cursor_col + col_offset);
    wnoutrefresh(win);
}

void Terminal::handle_key(int key)
{
    if (pty == nullptr)
        return;

    switch (key) {
    case KEY_UP: send_sequence(*pty, "\033[A"); return;
    case KEY_DOWN: send_sequence(*pty, "\033[B"); return;
    case KEY_RIGHT: send_sequence(*pty, "\033[C"); return;
    case KEY_LEFT: send_sequence(*pty, "\033[D"); return;
    case KEY_HOME: send_sequence(*pty, "\033[H"); return;
    case KEY_END: send_sequence(*pty, "\033[F"); return;
    case KEY_PPAGE: send_sequence(*pty, "\033[5~"); return;
    case KEY_NPAGE: send_sequence(*pty, "\033[6~"); return;
    case KEY_IC: send_sequence(*pty, "\033[2~"); return;
    case KEY_DC: send_sequence(*pty, "\033[3~"); return;
    case KEY_BACKSPACE: send_sequence(*pty, "\177"); return;
    case KEY_ENTER: send_sequence(*pty, "\r"); return;
    case KEY_RESIZE: return;
    default: break;
    }

    if (key >= 0 && key <= 255) {
        const char character = static_cast<char>(key);
        pty->write_input(&character, 1);
    }
}

void Terminal::resize(int row_count, int column_count)
{
    if (win != nullptr)
        wresize(win, row_count, column_count);

    const bool can_draw_frame = row_count >= 3 && column_count >= 4;
    row_offset = can_draw_frame ? 1 : 0;
    col_offset = can_draw_frame ? 1 : 0;
    if (can_draw_frame)
        cadre = Cadre(win, {0, 0}, {row_count - 1, column_count - 1}, is_linux_console, main_engine.get_color_manager());

    rows = std::max(1, row_count - (can_draw_frame ? 2 : 0));
    cols = std::max(1, column_count - (can_draw_frame ? 3 : 0));
    if (buf != nullptr)
        buf->resize(rows, cols);
    if (parser != nullptr && buf != nullptr)
        parser = std::make_unique<VtParser>(*buf);
    if (pty != nullptr)
        pty->resize(rows, cols);
}
