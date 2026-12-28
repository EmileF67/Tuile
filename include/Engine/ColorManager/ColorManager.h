#ifndef COLORMANAGER_H
#define COLORMANAGER_H


#include <unordered_map>
#include <ncurses.h>
#include "Engine/ColorManager/ColorMode.h"
#include "Engine/ColorManager/Theme.h"
#include "Engine/ColorManager/ColorPair.h"
#include "Engine/ColorManager/ColorDefinition.h"


class ColorManager {
    private: 
        ColorMode color_mode;
        Theme theme;
        std::unordered_map<ColorPairKey, int, ColorPairHash> pair_cache;
        std::unordered_map<ColorPairKey, int, ColorPairHash> terminal_pair_cache;
        int next_pair;
        int next_terminal_pair;
        bool supports_direct_color;
    
    private:
        void detect_color_support();
        int resolve_color(const ColorDefinition& color, bool& use_bold);
        int resolve_terminal_color(
            const TerminalColor& color,
            bool& use_bold,
            bool& use_blink,
            bool foreground);
        int get_or_create_pair(int foreground, int background);
        int get_or_create_terminal_pair(int foreground, int background);
    
    public:
        ColorManager();
        attr_t get_pair_attr(const ColorStyle& style);
        TerminalPairAttributes get_terminal_pair_attr(
            const TerminalColor& foreground,
            const TerminalColor& background,
            bool bold);
        const Theme& get_theme();
        void set_theme(const Theme& new_theme);
        ColorMode get_color_mode();
        ColorMode get_terminal_color_mode();
};


#endif // COLORMANAGER_H