#ifndef APPMANAGER_H 
#define APPMANAGER_H

#include <memory>
#include <unordered_map>
#include "Apps/App.h"


using WorkspaceId = int;
using AppId = int;


class AppManager {
    private:
        std::unordered_map<AppId, std::unique_ptr<App>> apps;
        AppId focused_app_id;
        AppId next_id;

    public:
        AppManager();
        AppId add(std::unique_ptr<App> app);
        std::unique_ptr<App> replace(AppId id, std::unique_ptr<App> app);
        std::unique_ptr<App> remove(AppId id);
        App* find(AppId id);
        App* focused_app();
        AppId focused_id() const noexcept;
        bool set_focus(AppId id) noexcept;
        void draw_all();
        void handle_key(int key);
        void poll();
};


#endif // APPMANAGER_H