#include "Engine/WorkspaceManager/Workspace.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>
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

void build_layout(
    WindowsNode& node,
    const std::vector<AppId>& app_ids,
    std::size_t begin,
    std::size_t end,
    const LayoutArea& area,
    WindowsNode* parent)
{
    node.parent = parent;
    node.first.reset();
    node.second.reset();
    node.app_id.reset();

    const std::size_t count = end - begin;
    if (count == 0)
        return;
    if (count == 1) {
        node.app_id = app_ids[begin];
        return;
    }

    const bool can_split_vertically = area.cols > 1;
    const bool can_split_horizontally = area.rows > 1;
    if (can_split_vertically && (!can_split_horizontally || area.cols >= area.rows))
        node.orientation = SplitOrientation::Vertical;
    else
        node.orientation = SplitOrientation::Horizontal;

    const std::size_t first_count = (count + 1) / 2;
    node.split_ratio = static_cast<float>(first_count) / static_cast<float>(count);
    node.first = std::make_unique<WindowsNode>();
    node.second = std::make_unique<WindowsNode>();
    node.first->parent = &node;
    node.second->parent = &node;

    LayoutArea first_area{};
    LayoutArea second_area{};
    split_area(node, area, first_area, second_area);
    build_layout(*node.first, app_ids, begin, begin + first_count, first_area, &node);
    build_layout(*node.second, app_ids, begin + first_count, end, second_area, &node);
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

    const double current_row = focused->second.row + focused->second.rows / 2.0;
    const double current_col = focused->second.col + focused->second.cols / 2.0;
    AppId candidate_id = -1;
    double best_score = std::numeric_limits<double>::infinity();

    for (const auto& [app_id, area] : app_areas) {
        if (app_id == focused_id)
            continue;

        const double row = area.row + area.rows / 2.0;
        const double col = area.col + area.cols / 2.0;
        double primary_distance = 0.0;
        double secondary_distance = 0.0;

        if (key == KEY_LEFT || key == KEY_RIGHT) {
            const double delta = col - current_col;
            if ((key == KEY_LEFT && delta >= 0.0) ||
                (key == KEY_RIGHT && delta <= 0.0))
                continue;
            primary_distance = std::abs(delta);
            secondary_distance = std::abs(row - current_row);
        } else if (key == KEY_UP || key == KEY_DOWN) {
            const double delta = row - current_row;
            if ((key == KEY_UP && delta >= 0.0) ||
                (key == KEY_DOWN && delta <= 0.0))
                continue;
            primary_distance = std::abs(delta);
            secondary_distance = std::abs(col - current_col);
        } else {
            return false;
        }

        const double score = primary_distance + secondary_distance * 2.0;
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

WINDOW* Workspace::app_window(AppId id) const {
    const auto it = app_windows.find(id);
    return it == app_windows.end() ? nullptr : it->second;
}


AppId Workspace::add_app(std::unique_ptr<App> app) {
    if (win == nullptr)
        throw std::runtime_error("Impossible d'ajouter une application à un workspace sans fenêtre");

    const AppId app_id = app_manager->add(std::move(app));
    if (app_id < 0)
        return app_id;

    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);
    app_ids.push_back(app_id);

    int rows = 0;
    int cols = 0;
    getmaxyx(win, rows, cols);
    build_layout(layout, app_ids, 0, app_ids.size(), {0, 0, rows, cols}, nullptr);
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

    std::unique_ptr<App> removed_app = app_manager->remove(id);
    std::vector<AppId> app_ids;
    collect_app_ids(layout, app_ids);
    app_ids.erase(std::remove(app_ids.begin(), app_ids.end(), id), app_ids.end());

    int rows = 0;
    int cols = 0;
    getmaxyx(win, rows, cols);
    build_layout(layout, app_ids, 0, app_ids.size(), {0, 0, rows, cols}, nullptr);
    relayout(rows, cols);
    if (!app_ids.empty())
        app_manager->set_focus(app_ids.back());
    return removed_app;
}