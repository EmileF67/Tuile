#include "Engine/WorkspaceManager/Workspace.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
struct LayoutArea {
    int row;
    int col;
    int rows;
    int cols;
};

int split_extent(int extent, float ratio)
{
    if (extent <= 1)
        return 1;

    const int split = static_cast<int>(std::lround(extent * ratio));
    return std::clamp(split, 1, extent - 1);
}

void split_area(
    const WindowsNode& node,
    const LayoutArea& area,
    LayoutArea& first_area,
    LayoutArea& second_area)
{
    first_area = area;
    second_area = area;

    if (node.orientation == SplitOrientation::Vertical) {
        const int first_cols = split_extent(area.cols, node.split_ratio);
        first_area.cols = first_cols;
        if (area.cols > 1) {
            second_area.col += first_cols;
            second_area.cols -= first_cols;
        }
    } else {
        const int first_rows = split_extent(area.rows, node.split_ratio);
        first_area.rows = first_rows;
        if (area.rows > 1) {
            second_area.row += first_rows;
            second_area.rows -= first_rows;
        }
    }
}

void collect_app_ids(const WindowsNode& node, std::vector<AppId>& app_ids)
{
    if (node.app_id) {
        app_ids.push_back(*node.app_id);
        return;
    }

    if (node.first)
        collect_app_ids(*node.first, app_ids);
    if (node.second)
        collect_app_ids(*node.second, app_ids);
}

WindowsNode* find_app_node(WindowsNode& node, AppId app_id)
{
    if (node.app_id == app_id)
        return &node;

    if (node.first) {
        if (WindowsNode* found = find_app_node(*node.first, app_id))
            return found;
    }
    if (node.second)
        return find_app_node(*node.second, app_id);
    return nullptr;
}

void collect_app_areas(
    const WindowsNode& node,
    const LayoutArea& area,
    std::vector<std::pair<AppId, LayoutArea>>& app_areas)
{
    if (node.app_id) {
        app_areas.emplace_back(*node.app_id, area);
        return;
    }

    LayoutArea first_area{};
    LayoutArea second_area{};
    split_area(node, area, first_area, second_area);
    if (node.first)
        collect_app_areas(*node.first, first_area, app_areas);
    if (node.second)
        collect_app_areas(*node.second, second_area, app_areas);
}

bool is_empty(const WindowsNode& node)
{
    return !node.app_id && !node.first && !node.second;
}

void adopt_node_contents(WindowsNode& destination, WindowsNode& source)
{
    destination.app_id = std::move(source.app_id);
    destination.orientation = source.orientation;
    destination.split_ratio = source.split_ratio;
    destination.first = std::move(source.first);
    destination.second = std::move(source.second);
    if (destination.first)
        destination.first->parent = &destination;
    if (destination.second)
        destination.second->parent = &destination;
}

bool remove_app_from_layout(WindowsNode& node, AppId app_id)
{
    if (node.app_id) {
        if (*node.app_id != app_id)
            return false;
        node.app_id.reset();
        return true;
    }

    for (auto* child_ptr : {&node.first, &node.second}) {
        if (!*child_ptr || !remove_app_from_layout(**child_ptr, app_id))
            continue;

        if (is_empty(**child_ptr)) {
            std::unique_ptr<WindowsNode> removed = std::move(*child_ptr);
            std::unique_ptr<WindowsNode>& sibling =
                child_ptr == &node.first ? node.second : node.first;
            if (sibling)
                adopt_node_contents(node, *sibling);
            else {
                node.app_id.reset();
                node.first.reset();
                node.second.reset();
            }
        }
        return true;
    }
    return false;
}
}

Workspace::Workspace(WINDOW* win_, WorkspaceId id_)
    : id(id_),
      win(win_),
      app_manager(std::make_unique<AppManager>())
{

}

Workspace::~Workspace()
{
    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);
    for (const AppId app_id : app_ids) {
        if (App* app = app_manager->find(app_id))
            app->set_window(nullptr);
    }

    for (const auto& entry : app_windows) {
        if (entry.second != nullptr)
            delwin(entry.second);
    }
    if (win != nullptr)
        delwin(win);
}


void Workspace::relayout(int rows, int cols) {
    if (win == nullptr)
        throw std::runtime_error("Impossible de réorganiser un workspace sans fenêtre");
    if (rows <= 0 || cols <= 0)
        throw std::invalid_argument("Les dimensions du workspace doivent être positives");

    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);
    for (const AppId app_id : app_ids) {
        if (App* app = app_manager->find(app_id))
            app->set_window(nullptr);
    }

    for (const auto& entry : app_windows) {
        WINDOW* app_win = entry.second;
        if (app_win != nullptr)
            delwin(app_win);
    }
    app_windows.clear();

    if (wresize(win, rows, cols) == ERR)
        throw std::runtime_error("Impossible de redimensionner la fenêtre du workspace");

    if (!layout.app_id && !layout.first && !layout.second)
        return;

    std::function<void(const WindowsNode&, const LayoutArea&)> create_windows;
    create_windows = [&](const WindowsNode& node, const LayoutArea& area) {
        if (node.app_id) {
            App* app = app_manager->find(*node.app_id);
            if (app == nullptr)
                throw std::runtime_error("Le layout référence une application inconnue");

            WINDOW* app_win = derwin(
                win,
                std::max(1, area.rows),
                std::max(1, area.cols),
                area.row,
                area.col
            );
            if (app_win == nullptr)
                throw std::runtime_error("Impossible de créer une fenêtre pour une application");

            app_windows.emplace(*node.app_id, app_win);
            app->set_window(app_win);
            app->resize(std::max(1, area.rows), std::max(1, area.cols));
            return;
        }

        LayoutArea first_area{};
        LayoutArea second_area{};
        split_area(node, area, first_area, second_area);
        if (node.first)
            create_windows(*node.first, first_area);
        if (node.second)
            create_windows(*node.second, second_area);
    };

    create_windows(layout, {0, 0, rows, cols});
}


void Workspace::draw() {
    app_manager->draw_all();
    for (const auto& entry : app_windows) {
        if (entry.second != nullptr)
            wnoutrefresh(entry.second);
    }
}


void Workspace::handle_key(int key) {
    app_manager->handle_key(key);
}

void Workspace::poll() {
    app_manager->poll();
}

bool Workspace::focus_direction(int key) {
    const AppId focused_id = app_manager->focused_id();
    if (focused_id < 0)
        return false;

    int rows = 0;
    int cols = 0;
    getmaxyx(win, rows, cols);
    std::vector<std::pair<AppId, LayoutArea>> app_areas;
    collect_app_areas(layout, {0, 0, rows, cols}, app_areas);

    const auto focused = std::find_if(
        app_areas.begin(),
        app_areas.end(),
        [focused_id](const auto& app_area) { return app_area.first == focused_id; }
    );
    if (focused == app_areas.end())
        return false;

    if (key != KEY_LEFT && key != KEY_RIGHT &&
        key != KEY_UP && key != KEY_DOWN)
        return false;

    const LayoutArea& current_area = focused->second;
    const auto interval_gap = [](int first_start, int first_extent, int second_start, int second_extent) {
        const int first_end = first_start + first_extent;
        const int second_end = second_start + second_extent;
        return std::max({0, first_start - second_end, second_start - first_end});
    };

    AppId candidate_id = -1;
    auto best_score = std::make_tuple(
        std::numeric_limits<int>::max(),
        std::numeric_limits<int>::max(),
        std::numeric_limits<double>::infinity()
    );

    for (const auto& [app_id, area] : app_areas) {
        if (app_id == focused_id)
            continue;

        int primary_distance = 0;
        int secondary_gap = 0;
        double secondary_center_distance = 0.0;

        if (key == KEY_LEFT) {
            const int candidate_end = area.col + area.cols;
            if (candidate_end > current_area.col)
                continue;
            primary_distance = current_area.col - candidate_end;
            secondary_gap = interval_gap(
                area.row, area.rows, current_area.row, current_area.rows
            );
            secondary_center_distance = std::abs(
                area.row + area.rows / 2.0 -
                (current_area.row + current_area.rows / 2.0)
            );
        } else if (key == KEY_RIGHT) {
            const int current_end = current_area.col + current_area.cols;
            if (area.col < current_end)
                continue;
            primary_distance = area.col - current_end;
            secondary_gap = interval_gap(
                area.row, area.rows, current_area.row, current_area.rows
            );
            secondary_center_distance = std::abs(
                area.row + area.rows / 2.0 -
                (current_area.row + current_area.rows / 2.0)
            );
        } else if (key == KEY_UP) {
            const int candidate_end = area.row + area.rows;
            if (candidate_end > current_area.row)
                continue;
            primary_distance = current_area.row - candidate_end;
            secondary_gap = interval_gap(
                area.col, area.cols, current_area.col, current_area.cols
            );
            secondary_center_distance = std::abs(
                area.col + area.cols / 2.0 -
                (current_area.col + current_area.cols / 2.0)
            );
        } else {
            const int current_end = current_area.row + current_area.rows;
            if (area.row < current_end)
                continue;
            primary_distance = area.row - current_end;
            secondary_gap = interval_gap(
                area.col, area.cols, current_area.col, current_area.cols
            );
            secondary_center_distance = std::abs(
                area.col + area.cols / 2.0 -
                (current_area.col + current_area.cols / 2.0)
            );
        }

        const auto score = std::make_tuple(
            primary_distance,
            secondary_gap,
            secondary_center_distance
        );
        if (score < best_score) {
            best_score = score;
            candidate_id = app_id;
        }
    }

    return candidate_id >= 0 && app_manager->set_focus(candidate_id);
}


AppManager& Workspace::get_app_manager() {
    return *app_manager;
}

App* Workspace::find_app(AppId id) {
    return app_manager->find(id);
}


std::optional<AppId> Workspace::find_app_id_by_window(WINDOW* window) const
{
    for (const auto& [id, app_window] : app_windows)
    {
        if (app_window == window)
            return id;
    }

    return std::nullopt;
}


WINDOW* Workspace::app_window(AppId id) const {
    const auto it = app_windows.find(id);
    return it == app_windows.end() ? nullptr : it->second;
}


AppId Workspace::add_app(std::unique_ptr<App> app) {
    if (win == nullptr)
        throw std::runtime_error("Impossible d'ajouter une application à un workspace sans fenêtre");

    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);

    int rows = 0;
    int cols = 0;
    getmaxyx(win, rows, cols);
    if (app_ids.empty()) {
        const AppId app_id = app_manager->add(std::move(app));
        if (app_id < 0)
            return app_id;
        layout.app_id = app_id;
        relayout(rows, cols);
        return app_id;
    }

    AppId target_id = app_manager->focused_id();
    WindowsNode* target = find_app_node(layout, target_id);
    if (target == nullptr) {
        target_id = app_ids.back();
        target = find_app_node(layout, target_id);
    }
    if (target == nullptr)
        throw std::runtime_error("Impossible de trouver la fenêtre à découper");

    std::vector<std::pair<AppId, LayoutArea>> app_areas;
    collect_app_areas(layout, {0, 0, rows, cols}, app_areas);
    const auto target_area = std::find_if(
        app_areas.begin(),
        app_areas.end(),
        [target_id](const auto& app_area) { return app_area.first == target_id; }
    );
    if (target_area == app_areas.end())
        throw std::runtime_error("Impossible de trouver la zone de la fenêtre à découper");

    const bool can_split_vertically = target_area->second.cols > 1;
    const bool can_split_horizontally = target_area->second.rows > 1;
    if (!can_split_vertically && !can_split_horizontally)
        throw std::runtime_error("Aucune dimension disponible pour découper la fenêtre");

    const SplitOrientation preferred_orientation = target->parent == nullptr
        ? SplitOrientation::Vertical
        : (target->parent->orientation == SplitOrientation::Vertical
            ? SplitOrientation::Horizontal
            : SplitOrientation::Vertical);
    SplitOrientation orientation = preferred_orientation;
    if (orientation == SplitOrientation::Vertical && !can_split_vertically)
        orientation = SplitOrientation::Horizontal;
    else if (orientation == SplitOrientation::Horizontal && !can_split_horizontally)
        orientation = SplitOrientation::Vertical;

    const AppId app_id = app_manager->add(std::move(app));
    if (app_id < 0)
        return app_id;

    const AppId previous_app_id = *target->app_id;
    target->app_id.reset();
    target->orientation = orientation;
    target->split_ratio = 0.5f;
    target->first = std::make_unique<WindowsNode>();
    target->first->parent = target;
    target->first->app_id = previous_app_id;
    target->second = std::make_unique<WindowsNode>();
    target->second->parent = target;
    target->second->app_id = app_id;

    relayout(rows, cols);
    return app_id;
}

bool Workspace::replace_app(AppId id, std::unique_ptr<App> app) {
    if (win == nullptr || !app)
        return false;

    const auto window = app_windows.find(id);
    if (window == app_windows.end() || window->second == nullptr)
        return false;

    int rows = 0;
    int cols = 0;
    getmaxyx(window->second, rows, cols);
    app->set_window(window->second);
    app->resize(rows, cols);

    std::unique_ptr<App> previous = app_manager->replace(id, std::move(app));
    return previous != nullptr;
}

std::unique_ptr<App> Workspace::remove_app(AppId id) {
    if (win == nullptr)
        throw std::runtime_error("Impossible de retirer une application d'un workspace sans fenêtre");

    App* app = app_manager->find(id);
    if (app == nullptr)
        return nullptr;

    app->set_window(nullptr);
    const auto window = app_windows.find(id);
    if (window != app_windows.end()) {
        if (window->second != nullptr)
            delwin(window->second);
        app_windows.erase(window);
    }

    if (!remove_app_from_layout(layout, id))
        throw std::runtime_error("Impossible de retirer l'application du layout");

    std::unique_ptr<App> removed_app = app_manager->remove(id);

    int rows = 0;
    int cols = 0;
    getmaxyx(win, rows, cols);
    relayout(rows, cols);
    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);
    if (!app_ids.empty())
        app_manager->set_focus(app_ids.back());
    return removed_app;
}