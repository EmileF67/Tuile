#ifndef LAUNCHCONFIGS_H
#define LAUNCHCONFIGS_H

#include <string>
#include <filesystem>


struct TerminalLaunchConfig {
    std::string shell;
};



struct FileManagerLaunchConfig {
    std::filesystem::path start_path;
    bool display_size;
    bool display_dotfiles;
};



#endif // LAUNCHCONFIGS_H