#include "Engine/ColorManager/ColorPair.h"
#include <functional>

bool ColorPairKey::operator==(const ColorPairKey& other) const {
    return foreground == other.foreground && background == other.background;
}

std::size_t ColorPairHash::operator()(const ColorPairKey& key) const {
    const std::size_t foreground = std::hash<int>{}(key.foreground);
    const std::size_t background = std::hash<int>{}(key.background);
    return foreground ^ (background + 0x9e3779b9 + (foreground << 6) + (foreground >> 2));
}

