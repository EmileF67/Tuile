#ifndef WORKSPACE_H
#define WORKSPACE_H

#include <vector>
#include <ncurses.h>
#include <unordered_map>
#include <memory>
#include "Engine/AppManager/AppManager.h"
#include "Engine/AppManager/WindowsNode.h"

using WorkspaceId = int;
using AppId = int;


class Workspace {
    private:
        WorkspaceId id;
        WINDOW* win;
        std::unordered_map<AppId, WINDOW*> app_windows;
        std::unique_ptr<AppManager> app_manager;
        WindowsNode layout;

    public:
        Workspace(WINDOW* win_, WorkspaceId id_);
        ~Workspace();

        void relayout(int rows, int cols);

        void draw();

        void handle_key(int key);
        void poll();
        bool focus_direction(int key);

        AppManager& get_app_manager();
        App* find_app(AppId id);
        std::optional<AppId> find_app_id_by_window(WINDOW* window) const;
        WINDOW* app_window(AppId id) const;

        AppId add_app(std::unique_ptr<App> app);
        bool replace_app(AppId id, std::unique_ptr<App> app);
        std::unique_ptr<App> remove_app(AppId id);

};


#endif // WORKSPACE_H