#ifndef APP_H
#define APP_H

class App {
    protected:
        MainEngine& engine;
        WINDOW* win;
        bool is_linux_console;

    public:
        virtual ~App() = default;

        virtual void draw() = 0;
        virtual void handle_key(int key) = 0;
};

#endif // APP_H