#ifndef WORKSPACEMANAGER_H
#define WORKSPACEMANAGER_H


#include <memory>
#include <vector>
#include <optional>
#include "Engine/WorkspaceManager/Workspace.h"
#include "Engine/WorkspaceManager/WorkspaceObserver.h"
#include <algorithm>
// #include "Engine/"       LaunchRequest


using WorkspaceId = int;
using AppId = int;

class AppFactory;
class MainEngine;
struct LaunchRequest;

class WorkspaceManager {
    private:
        MainEngine& main_engine;
        AppFactory& app_factory;

        std::vector<std::unique_ptr<Workspace>> workspaces;
        std::optional<WorkspaceId> active_workspace_id;

        std::vector<WorkspaceObserver*> observers;

    public:
        WorkspaceManager(MainEngine& main_engine_, AppFactory& app_factory_);

        WorkspaceId create_workspace();

        // bool remove_workspace(WorkspaceId id);

        bool switch_to(WorkspaceId id);

        void subscribe(WorkspaceObserver& observer);
        void unsubscribe(WorkspaceObserver& observer);

        Workspace& current();

        const Workspace& current() const;
        WorkspaceId current_id() const;
        std::size_t get_number_of_workspaces() const;

        void draw_current();

        void handle_key(int key);
        void poll_all();
        bool focus_direction(int key);
        bool close_focused_app();
        bool remove_current_app(AppId id);
        App* find_current_app(AppId id);

        void relayout_current(int rows, int cols);

        AppId launch(const LaunchRequest& request);
        AppId launch(std::unique_ptr<App> app);
        bool replace_current_app(AppId id, const LaunchRequest& request);

        bool move_app(AppId appid, WorkspaceId from_id, WorkspaceId to_id);

    private:
        void notify_active_workspace_changed(WorkspaceId id);
};


#endif // WORKSPACEMANAGER_H