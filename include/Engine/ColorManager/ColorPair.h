#ifndef COLORPAIR_H
#define COLORPAIR_H

#include <cstddef>

struct ColorPairKey {
    int foreground;
    int background;

    bool operator==(const ColorPairKey& other) const;
};

class ColorPairHash {
public:
    std::size_t operator()(const ColorPairKey& key) const;
};

#endif // COLORPAIR_H

