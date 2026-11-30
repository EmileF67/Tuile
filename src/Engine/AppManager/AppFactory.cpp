#include "Engine/AppManager/AppFactory.h"


AppFactory::AppFactory(MainEngine& engine_, bool is_linux_console_)
    : engine(engine_),
      is_linux_console(is_linux_console_)
{

}


std::unique_ptr<App> AppFactory::create(const LaunchRequest& request) {
    switch (request.type)
    {
        case Apps::FileManager: {
            const auto& config = std::get<FileManagerLaunchConfig>(request.config);
            return std::make_unique<FileManager>(
                engine,
                request.win,
                is_linux_console,
                config.start_path,
                config.display_size,
                config.display_dotfiles
            );
        }
            

        case Apps::Terminal: {
            const auto& config = std::get<TerminalLaunchConfig>(request.config);
            return std::make_unique<Terminal>(
                engine,
                request.win,
                is_linux_console,
                config.shell
            );
        }
    }


    return nullptr;
}