#ifndef WORKSPACES_H
#define WORKSPACES_H

#include "Apps/Bar/BarComponents/Module.h"
#include "Engine/WorkspaceManager/WorkspaceManager.h"
#include "Engine/WorkspaceManager/WorkspaceObserver.h"
#include "Engine/ColorManager/ColorManager.h"
#include <string>
#include <ncurses.h>

using WorkspaceId = int;


class Workspaces : public Module, public WorkspaceObserver {
    private :
        bool spaced;
        WorkspaceManager& wm;
        ColorManager& color_manager;
        WorkspaceId active_workspace_id = 0;

    public :
        Workspaces(WorkspaceManager& wm_, bool spaced_, ColorManager& color_manager_);
        virtual ~Workspaces() = default;
        void on_active_workspace_changed(WorkspaceId id) override;
        void draw(int x) override;

    private :
};



#endif // WORKSPACES_H