#include "Engine/AppManager/AppManager.h"


AppManager::AppManager()
    : focused_app_id(-1),
      next_id(1)
{

}



AppId AppManager::add(std::unique_ptr<App> app) {
    if (!app) {
        return -1; // Sécurité si le pointeur passé est nul
    }

    AppId id = next_id++;
    apps.emplace(id, std::move(app));

    // Optionnel : donner le focus automatiquement à la nouvelle app
    focused_app_id = id;

    return id;
}

std::unique_ptr<App> AppManager::replace(AppId id, std::unique_ptr<App> app) {
    auto it = apps.find(id);
    if (it == apps.end() || !app)
        return nullptr;

    std::unique_ptr<App> previous = std::move(it->second);
    it->second = std::move(app);
    focused_app_id = id;
    return previous;
}


std::unique_ptr<App> AppManager::remove(AppId id) {
    auto it = apps.find(id);
    if (it == apps.end()) {
        return nullptr; // L'ID n'existe pas
    }

    // On récupère le unique_ptr en le déplaçant hors de la map
    std::unique_ptr<App> removed_app = std::move(it->second);

    // On supprime l'entrée (désormais vide) de la map
    apps.erase(it);

    // Si l'app supprimée avait le focus, on réinitialise le focus
    if (focused_app_id == id) {
        focused_app_id = apps.empty() ? -1 : apps.begin()->first;
    }

    return removed_app;
}


App* AppManager::find(AppId id) {
    auto it = apps.find(id);
    if (it == apps.end()) {
        return nullptr;
    }

    // .get() retourne le pointeur brut contenu dans le unique_ptr
    return it->second.get();
}


App* AppManager::focused_app() {
    return find(focused_app_id);
}

AppId AppManager::focused_id() const noexcept {
    return focused_app_id;
}

bool AppManager::set_focus(AppId id) noexcept {
    if (apps.find(id) == apps.end())
        return false;
    focused_app_id = id;
    return true;
}


void AppManager::draw_all() {
    for (const auto& [_, app] : apps) {
        if (app) {
            app->draw();
        }
    }
}


void AppManager::handle_key(int key) {
    if (App* app = focused_app())
        app->handle_key(key);
}


void AppManager::poll() {
    for (const auto& [_, app] : apps) {
        if (app) {
            app->poll();
        }
    }
}