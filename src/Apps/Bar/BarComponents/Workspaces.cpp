#include "Apps/Bar/BarComponents/Workspaces.h"

#define REFRESH_TIME_WORKSPACES INT64_MAX
#define SIZE_OF_WORKSPACES 19

Workspaces::Workspaces(WorkspaceManager& wm_, bool spaced_, ColorManager& color_manager_)
    : Module(REFRESH_TIME_WORKSPACES, SIZE_OF_WORKSPACES),
      spaced(spaced_),
      wm(wm_),
      color_manager(color_manager_)
{
    wm.subscribe(*this);
}



void Workspaces::on_active_workspace_changed(WorkspaceId id) {
    this->active_workspace_id = id;
    this->invalidate();
}


void Workspaces::draw(int x) {
    int number_of_workspaces = static_cast<int>(this->wm.get_number_of_workspaces());
    const auto& theme = color_manager.get_theme().ui;
    int cursor = x;

    for (int i = 0; i < number_of_workspaces; i++) {
        if (spaced) {
            wattrset(win, color_manager.get_pair_attr(theme.text));
            mvwaddch(win, 1, cursor++, ' ');
        }

        wattrset(win, color_manager.get_pair_attr(
            i == active_workspace_id ? theme.selected_text : theme.text
        ));
        if (i == active_workspace_id) {
            mvwaddch(win, 1, cursor++, static_cast<char>('1' + i));
        } else {
            mvwaddstr(win, 1, cursor, "•");
            cursor++;
        }
    }

    wattrset(win, color_manager.get_pair_attr(theme.text));
    mvwaddch(win, 1, cursor, ' ');
}