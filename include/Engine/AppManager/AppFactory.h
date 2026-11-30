#ifndef APPFACTORY_H 
#define APPFACTORY_H

#include <memory>
#include "Apps/AppLauncher/Apps.h"
#include "Engine/AppManager/LaunchRequest.h"
#include "Apps/App.h"
#include "Apps/FileManager/FileManager.h"
#include "Apps/Terminal/Terminal.h"

class MainEngine;

class AppFactory {
    private:
        MainEngine& engine;
        bool is_linux_console;
        
    public:
        AppFactory(MainEngine& engine_, bool is_linux_console_);
        std::unique_ptr<App> create(const LaunchRequest& request);
        
};


#endif // APPFACTORY_H