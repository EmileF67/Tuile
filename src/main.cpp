#include <atomic>
#include <clocale>
#include <filesystem>
#include <memory>
#include <ncurses.h>
#include <signal.h>

#include "Engine/MainEngine.h"
#include "Engine/System.h"

namespace {
    std::atomic<bool> stop_requested{false};

    void handle_sigint(int)
    {
        stop_requested = true;
    }
}

int main(int argc, char** argv)
{
    setlocale(LC_ALL, "");
    signal(SIGINT, handle_sigint);

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    timeout(15);

    const bool is_linux_console = System::isLinuxConsole();

    const std::filesystem::path start_path = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::current_path();
    auto engine = std::make_unique<MainEngine>(stdscr, is_linux_console, start_path);

    bool running = true;
    while (running && !stop_requested) {
        const int key = getch();

        if (key == 17) {
            running = false;
        } else if (key != ERR && key != 3 && key != KEY_RESIZE) {
            engine->handle_key(key);
        }

        if (key == KEY_RESIZE)
            engine->detect_resizing();

        engine->poll();
        engine->refresh_all_and_update();
    }

    engine.reset();
    curs_set(1);
    echo();
    nocbreak();
    endwin();

    return 0;
}
