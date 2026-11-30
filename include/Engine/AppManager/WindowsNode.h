#ifndef WINDOWSNODE_H
#define WINDOWSNODE_H


#include <memory>
#include <optional>


using AppId = int;


enum class SplitOrientation {
    Vertical,
    Horizontal
};

struct WindowsNode {
    WindowsNode* parent = nullptr; // non propriétaire

    std::unique_ptr<WindowsNode> first;
    std::unique_ptr<WindowsNode> second;

    std::optional<AppId> app_id;

    SplitOrientation orientation = SplitOrientation::Vertical;
    float split_ratio = 0.5f;

    bool is_leaf() const {
        return app_id.has_value();
    }
};

#endif // WINDOWSNODE_H