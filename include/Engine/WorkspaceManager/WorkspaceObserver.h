#ifndef WORKSPACEOBSERVER_H
#define WORKSPACEOBSERVER_H


using WorkspaceId = int;


class WorkspaceObserver {
    public :
        virtual void on_active_workspace_changed(WorkspaceId id) = 0;
};



#endif //WORKSPACEOBSERVER_H