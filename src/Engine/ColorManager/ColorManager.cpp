#include "Engine/ColorManager/ColorManager.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <ncurses.h>
#include <term.h>


#define COLOR_GREY 8


namespace {
    constexpr int first_dynamic_pair = 1;
    constexpr int first_terminal_pair = 84;

    ColorDefinition make_color_definition(
        RGB truecolor,
        short palette256,
        short ansi16,
        short ansi8,
        attr_t monochrome = A_NORMAL)
    {
        return ColorDefinition{truecolor, palette256, ansi16, ansi8, monochrome};
    }

    ColorStyle make_style(
        RGB rgb,
        short palette256,
        short ansi16,
        short ansi8,
        bool bold = false,
        attr_t monochrome = A_NORMAL)
    {
        return ColorStyle{
            make_color_definition(rgb, palette256, ansi16, ansi8, monochrome),
            make_color_definition(RGB{0, 0, 0}, -1, -1, -1),
            bold
        };
    }

    ColorStyle make_icon_style(const ColorStyle& entry_style)
    {
        return entry_style;
    }

    bool has_truecolor_term_name(const char* term)
    {
        if (term == nullptr)
            return false;

        const std::string_view name(term);
        for (const std::string_view suffix : {"-direct", "-truecolor", "-24bit"}) {
            if (name.size() >= suffix.size() &&
                name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
                return true;
        }
        return false;
    }

    RGB xterm_color_rgb(int index)
    {
        static constexpr std::array<RGB, 16> ansi_colors = {{
            {0, 0, 0}, {205, 0, 0}, {0, 205, 0}, {205, 205, 0},
            {0, 0, 238}, {205, 0, 205}, {0, 205, 205}, {229, 229, 229},
            {127, 127, 127}, {255, 0, 0}, {0, 255, 0}, {255, 255, 0},
            {92, 92, 255}, {255, 0, 255}, {0, 255, 255}, {255, 255, 255}
        }};

        index = std::clamp(index, 0, 255);
        if (index < 16)
            return ansi_colors[static_cast<std::size_t>(index)];
        if (index < 232) {
            const int cube = index - 16;
            const auto channel = [](int value) {
                return static_cast<std::uint8_t>(value == 0 ? 0 : 55 + value * 40);
            };
            return RGB{
                channel(cube / 36),
                channel((cube / 6) % 6),
                channel(cube % 6)
            };
        }

        const auto gray = static_cast<std::uint8_t>(8 + (index - 232) * 10);
        return RGB{gray, gray, gray};
    }

    int color_distance(RGB lhs, RGB rhs)
    {
        const int red = static_cast<int>(lhs.r) - rhs.r;
        const int green = static_cast<int>(lhs.g) - rhs.g;
        const int blue = static_cast<int>(lhs.b) - rhs.b;
        return red * red + green * green + blue * blue;
    }

    int nearest_xterm_color(RGB color, int max_index)
    {
        int best_index = 0;
        int best_distance = INT_MAX;
        for (int index = 0; index <= max_index; ++index) {
            const int distance = color_distance(color, xterm_color_rgb(index));
            if (distance < best_distance) {
                best_index = index;
                best_distance = distance;
            }
        }
        return best_index;
    }

    int packed_rgb(RGB color)
    {
        return (static_cast<int>(color.r) << 16) |
               (static_cast<int>(color.g) << 8) |
               static_cast<int>(color.b);
    }
}

ColorManager::ColorManager()
    : color_mode(ColorMode::Monochrome),
      next_pair(first_dynamic_pair),
      next_terminal_pair(first_terminal_pair),
      supports_direct_color(false)
{
    theme.system_usage.thresholds = {
        {0,  make_style(RGB{0, 0, 238}, 4, COLOR_BLUE, COLOR_BLUE)},
        {20, make_style(RGB{0, 205, 205}, 6, COLOR_CYAN, COLOR_CYAN)},
        {40, make_style(RGB{0, 205, 0}, 2, COLOR_GREEN, COLOR_GREEN)},
        {60, make_style(RGB{205, 205, 0}, 3, COLOR_YELLOW, COLOR_YELLOW)},
        {80, make_style(RGB{205, 0, 0}, 1, COLOR_RED, COLOR_RED)}
    };
    
    theme.ui.border             = make_style(RGB{127, 127, 127}, COLOR_GREY,  COLOR_GREY, COLOR_WHITE, false, A_DIM);
    theme.ui.title              = make_style(RGB{229, 229, 229},          7, COLOR_WHITE, COLOR_WHITE);
    theme.ui.text               = make_style(RGB{229, 229, 229},          7, COLOR_WHITE, COLOR_WHITE);
    theme.ui.muted_text         = make_style(RGB{127, 127, 127}, COLOR_GREY,  COLOR_GREY, COLOR_WHITE, false, A_DIM);
    theme.ui.selected_text      = make_style(RGB{  0, 205,   0},          2, COLOR_GREEN, COLOR_GREEN);

    theme.file_manager.directory                = make_style(RGB{  0,   0, 238}, 4,   COLOR_BLUE, COLOR_BLUE);
    theme.file_manager.selected_directory       = make_style(RGB{  0, 205, 205}, 6,   COLOR_CYAN, COLOR_CYAN);
    theme.file_manager.file                     = make_style(RGB{  0, 205,   0}, 2,  COLOR_GREEN, COLOR_GREEN);
    theme.file_manager.selected_file            = make_style(RGB{205, 205,   0}, 3, COLOR_YELLOW, COLOR_YELLOW);
    theme.file_manager.directory_icon           = make_icon_style(theme.file_manager.directory);
    theme.file_manager.selected_directory_icon  = make_icon_style(theme.file_manager.selected_directory);
    theme.file_manager.file_icon                = make_icon_style(theme.file_manager.file);
    theme.file_manager.selected_file_icon       = make_icon_style(theme.file_manager.selected_file);

    detect_color_support();

    // color_mode = ColorMode::Ansi16;
}

void ColorManager::detect_color_support() {
    color_mode = ColorMode::Monochrome;
    supports_direct_color = false;

    const char* no_color = std::getenv("NO_COLOR");
    if (no_color != nullptr && no_color[0] != '\0')
        return;

    if (!has_colors())
        return;

    // Indispensable pour initialiser la variable globale COLORS de ncurses
    if (start_color() == ERR)
        return;

    use_default_colors(); // Permet d'utiliser -1 pour garder le fond transparent du terminal

    const char* terminal_name = termname();
    const bool direct_term = has_truecolor_term_name(terminal_name);
    const bool direct_terminfo = tigetflag(const_cast<char*>("RGB")) == 1;
    supports_direct_color =
        COLORS >= 0x1000000 && (direct_term || direct_terminfo);

    const char* colorterm = std::getenv("COLORTERM");
    const bool colorterm_truecolor =
        colorterm != nullptr &&
        (std::string_view(colorterm) == "truecolor" ||
         std::string_view(colorterm) == "24bit");
    if (colorterm_truecolor || direct_term || direct_terminfo) {
        color_mode = ColorMode::TrueColor;
        return;
    }

    if (COLORS <= 0)
        return;

    if (COLORS >= 256) {
        color_mode = ColorMode::Palette256;
    } else if (COLORS >= 16 ||
               (termname() != nullptr && std::string_view(termname()) == "linux")) {
        color_mode = ColorMode::Ansi16;
    } else if (COLORS >= 8) {
        color_mode = ColorMode::Ansi8;
    }
}

int ColorManager::resolve_color(const ColorDefinition& color, bool& use_bold)
{
    if (color.palette256 < 0 && color.ansi16 < 0 && color.ansi8 < 0)
        return -1;

    switch (color_mode) {
        case ColorMode::TrueColor:
            if (supports_direct_color)
                return packed_rgb(color.truecolor);
            if (COLORS >= 256)
                return color.palette256;
            if (COLORS >= 16)
                return color.ansi16;
            if (COLORS >= 8 && termname() != nullptr &&
                std::string_view(termname()) == "linux") {
                if (color.ansi16 >= 8)
                    use_bold = true;
                return color.ansi16 % 8;
            }
            return color.ansi8;

        case ColorMode::Palette256:
            return color.palette256;

        case ColorMode::Ansi16:
            if (COLORS < 16 && color.ansi16 >= 8) {
                use_bold = true;
                return color.ansi16 - 8;
            }
            return color.ansi16;

        case ColorMode::Ansi8:
            return color.ansi8;

        case ColorMode::Monochrome:
            return -1;
    }

    throw std::logic_error("Mode de couleur inconnu");
}

int ColorManager::get_or_create_pair(int foreground, int background)
{
    const ColorPairKey key{foreground, background};
    const auto existing = pair_cache.find(key);
    if (existing != pair_cache.end())
        return existing->second;

    if (next_pair >= first_terminal_pair || next_pair >= COLOR_PAIRS ||
        init_extended_pair(next_pair, foreground, background) == ERR)
        throw std::runtime_error("Impossible d'initialiser une paire de couleurs ncurses");

    const int pair = next_pair++;
    pair_cache.emplace(key, pair);
    return pair;
}

attr_t ColorManager::get_pair_attr(const ColorStyle& style)
{
    if (color_mode == ColorMode::Monochrome)
        return style.foreground.monochrome | (style.bold ? A_BOLD : A_NORMAL);

    bool use_bold = false;
    const int foreground = resolve_color(style.foreground, use_bold);
    const int background = resolve_color(style.background, use_bold);
    const int pair = get_or_create_pair(foreground, background);
    const attr_t attributes = COLOR_PAIR(pair);
    return attributes | ((style.bold || use_bold) ? A_BOLD : A_NORMAL);
}

int ColorManager::resolve_terminal_color(
    const TerminalColor& color,
    bool& use_bold,
    bool& use_blink,
    bool foreground)
{
    if (color_mode == ColorMode::Monochrome)
        return -1;

    RGB rgb = color.kind == TerminalColorKind::RGB
        ? color.rgb
        : xterm_color_rgb(color.index);

    if (color_mode == ColorMode::TrueColor && supports_direct_color)
        return packed_rgb(rgb);

    if (color_mode == ColorMode::Palette256 ||
        (color_mode == ColorMode::TrueColor && COLORS >= 256)) {
        return color.kind == TerminalColorKind::Indexed
            ? std::clamp(color.index, 0, 255)
            : nearest_xterm_color(rgb, 255);
    }

    if (color_mode == ColorMode::Ansi16 ||
        (color_mode == ColorMode::TrueColor && COLORS >= 16)) {
        int index = color.kind == TerminalColorKind::Indexed && color.index < 16
            ? color.index
            : nearest_xterm_color(rgb, 15);
        if (COLORS < 16 && index >= 8) {
            if (foreground)
                use_bold = true;
            else
                use_blink = true;
            index -= 8;
        }
        return index;
    }

    int index = color.kind == TerminalColorKind::Indexed && color.index < 8
        ? color.index
        : nearest_xterm_color(rgb, 7);
    if (color.kind == TerminalColorKind::Indexed &&
        color.index >= 8 && color.index < 16) {
        if (foreground)
            use_bold = true;
        else
            use_blink = true;
    }
    return index;
}

int ColorManager::get_or_create_terminal_pair(int foreground, int background)
{
    const ColorPairKey key{foreground, background};
    const auto existing = terminal_pair_cache.find(key);
    if (existing != terminal_pair_cache.end())
        return existing->second;

    const auto style_pair = pair_cache.find(key);
    if (style_pair != pair_cache.end())
        return style_pair->second;

    if (next_terminal_pair == first_terminal_pair && COLOR_PAIRS <= first_terminal_pair)
        next_terminal_pair = std::max(next_pair, 21);

    if (next_terminal_pair >= COLOR_PAIRS ||
        init_extended_pair(next_terminal_pair, foreground, background) == ERR)
        throw std::runtime_error("Impossible d'initialiser une paire de couleurs du terminal simulé");

    const int pair = next_terminal_pair++;
    terminal_pair_cache.emplace(key, pair);
    return pair;
}

TerminalPairAttributes ColorManager::get_terminal_pair_attr(
    const TerminalColor& foreground,
    const TerminalColor& background,
    bool bold)
{
    bool use_bold = false;
    bool use_blink = false;
    const int resolved_foreground = resolve_terminal_color(
        foreground, use_bold, use_blink, true);
    const int resolved_background = resolve_terminal_color(
        background, use_bold, use_blink, false);
    const attr_t attributes =
        ((bold || use_bold) ? A_BOLD : A_NORMAL) | (use_blink ? A_BLINK : A_NORMAL);

    if (color_mode == ColorMode::Monochrome)
        return {0, attributes};

    return {
        get_or_create_terminal_pair(resolved_foreground, resolved_background),
        attributes
    };
}

const Theme& ColorManager::get_theme()
{
    return theme;
}

void ColorManager::set_theme(const Theme& new_theme)
{
    theme = new_theme;
}

ColorMode ColorManager::get_color_mode()
{
    return color_mode;
}

ColorMode ColorManager::get_terminal_color_mode()
{
    if (color_mode != ColorMode::TrueColor || supports_direct_color)
        return color_mode;
    if (COLORS >= 256)
        return ColorMode::Palette256;
    if (COLORS >= 16 ||
        (COLORS >= 8 && termname() != nullptr &&
         std::string_view(termname()) == "linux"))
        return ColorMode::Ansi16;
    if (COLORS >= 8)
        return ColorMode::Ansi8;
    return ColorMode::Monochrome;
}