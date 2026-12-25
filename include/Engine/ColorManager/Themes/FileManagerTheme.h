#ifndef FILEMANAGERTHEME_H
#define FILEMANAGERTHEME_H


#include "Engine/ColorManager/ColorStyle.h"


struct FileManagerTheme {
    ColorStyle directory;
    ColorStyle selected_directory;
    ColorStyle file;
    ColorStyle selected_file;
    ColorStyle directory_icon;
    ColorStyle selected_directory_icon;
    ColorStyle file_icon;
    ColorStyle selected_file_icon;
};


#endif // FILEMANAGERTHEME_H