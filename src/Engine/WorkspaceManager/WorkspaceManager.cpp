#include "Engine/WorkspaceManager/WorkspaceManager.h"
#include "Engine/AppManager/AppFactory.h"
#include "Engine/AppManager/LaunchRequest.h"
#include "Engine/MainEngine.h"
#include <stdexcept>



WorkspaceManager::WorkspaceManager(MainEngine& main_engine_, AppFactory& app_factory_) :
    main_engine(main_engine_),
    app_factory(app_factory_)
{

}


WorkspaceId WorkspaceManager::create_workspace() {
    WINDOW* win = main_engine.new_window();     // TODO : Demande à MainEngine de créer une window pour un workspace
    WorkspaceId id = static_cast<WorkspaceId>(workspaces.size());

    std::unique_ptr<Workspace> new_workspace = std::make_unique<Workspace>(
        win,
        id
    );

    if (win == nullptr)
        throw std::runtime_error("Impossible de créer la fenêtre du workspace");

    workspaces.push_back(std::move(new_workspace));
    if (!active_workspace_id)
        active_workspace_id = id;
    return id;
}


bool WorkspaceManager::switch_to(WorkspaceId id) {
    if (id < 0 || id >= 10)
        return false;

    while (workspaces.size() <= static_cast<std::size_t>(id))
        create_workspace();

    active_workspace_id = id;
    this->notify_active_workspace_changed(id);
    
    return true;
}


void WorkspaceManager::subscribe(WorkspaceObserver& observer) {
    observers.push_back(&observer);
}   

void WorkspaceManager::unsubscribe(WorkspaceObserver& observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), &observer), observers.end());
}

void WorkspaceManager::notify_active_workspace_changed(WorkspaceId id) {
    for (auto observer : observers) {
        observer->on_active_workspace_changed(id);
    }
}


Workspace& WorkspaceManager::current() {
    if (!active_workspace_id.has_value()) {
        throw std::runtime_error("Aucun workspace actif !");
    }
    return *workspaces[*active_workspace_id];
}


const Workspace& WorkspaceManager::current() const {
    if (!active_workspace_id.has_value()) {
        throw std::runtime_error("Aucun workspace actif !");
    }
    return *workspaces[*active_workspace_id];
}

WorkspaceId WorkspaceManager::current_id() const {
    if (!active_workspace_id.has_value())
        throw std::runtime_error("Aucun workspace actif !");
    return *active_workspace_id;
}


std::size_t WorkspaceManager::get_number_of_workspaces() const {
    return workspaces.size();
}


void WorkspaceManager::draw_current() {
    this->current().draw();
}


void WorkspaceManager::handle_key(int key) {
    this->current().handle_key(key);
}

void WorkspaceManager::poll_all() {
    for (const auto& workspace : workspaces)
        workspace->poll();
}

bool WorkspaceManager::focus_direction(int key) {
    return this->current().focus_direction(key);
}

bool WorkspaceManager::close_focused_app() {
    const AppId id = this->current().get_app_manager().focused_id();
    return id >= 0 && this->current().remove_app(id) != nullptr;
}

bool WorkspaceManager::remove_current_app(AppId id) {
    return this->current().remove_app(id) != nullptr;
}

App* WorkspaceManager::find_current_app(AppId id) {
    return this->current().find_app(id);
}


void WorkspaceManager::relayout_current(int rows, int cols) {
    this->current().relayout(rows, cols);
}


AppId WorkspaceManager::launch(const LaunchRequest& request) {
    std::unique_ptr<App> new_app = app_factory.create(request);
    AppId app_id = this->current().add_app(std::move(new_app));

    return app_id;
}

AppId WorkspaceManager::launch(std::unique_ptr<App> app) {
    return this->current().add_app(std::move(app));
}

bool WorkspaceManager::replace_current_app(AppId id, const LaunchRequest& request) {
    LaunchRequest adjusted_request = request;
    adjusted_request.win = this->current().app_window(id);
    if (adjusted_request.win == nullptr)
        return false;

    std::unique_ptr<App> replacement = app_factory.create(adjusted_request);
    return this->current().replace_app(id, std::move(replacement));
}


bool WorkspaceManager::move_app(AppId appid, WorkspaceId from_id, WorkspaceId to_id) {
    if (from_id < 0 || to_id < 0 ||
        static_cast<std::size_t>(from_id) >= workspaces.size() ||
        static_cast<std::size_t>(to_id) >= workspaces.size()) {
        return false;
    }

    std::unique_ptr<App> app = workspaces[static_cast<std::size_t>(from_id)]->remove_app(appid);
    if (!app)
        return false;
    workspaces[static_cast<std::size_t>(to_id)]->add_app(std::move(app));
    return true;
}