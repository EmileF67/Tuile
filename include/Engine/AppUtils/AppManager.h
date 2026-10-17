#ifndef APPMANAGER_H 
#define APPMANAGER_H

#include <memory>
#include "Apps/App.h"

class AppManager {
    private:
        int focused;
        std::unique_ptr<App> apps_running;

    public:
        AppManager();
        void launch();
        void update();
        void draw();
};


#endif // APPMANAGER_H