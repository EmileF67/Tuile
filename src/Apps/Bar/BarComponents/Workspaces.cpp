#include "Apps/Bar/BarComponents/Workspaces.h"

#define REFRESH_TIME_WORKSPACES INT64_MAX
#define SIZE_OF_WORKSPACES 19

Workspaces::Workspaces(WorkspaceManager& wm_, bool spaced_)
    : Module(REFRESH_TIME_WORKSPACES, SIZE_OF_WORKSPACES),
      spaced(spaced_),
      wm(wm_)
{
    wm.subscribe(*this);
}



void Workspaces::on_active_workspace_changed(WorkspaceId id) {
    this->active_workspace_id = id;
    this->invalidate();
}


std::string Workspaces::build_line() { 
    std::string result;
    int number_of_workspaces = static_cast<int>(this->wm.get_number_of_workspaces());
    
    for (int i = 0; i < number_of_workspaces; i++) {
        // Ajoute un espace avant chaque élément (sauf le premier) si 'spaced' est vrai
        if (spaced) { result += ' '; }

        if (i == active_workspace_id) {
            result += static_cast<char>('1' + i);
        } else {
            result += "•";
        }
    }

    result += ' ';

    return result;
}


void Workspaces::draw(int x) {
    std::string line = build_line();

    // wattron(win, COLOR_PAIR(color));
    mvwaddstr(win, 1, x, line.c_str());
    // wattroff(win, COLOR_PAIR(color));
}