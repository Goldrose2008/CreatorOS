#pragma once

#include <QWidget>

class QPropertyAnimation;

class AccountService;
class ContentService;
class LocalizationService;
class NavigationController;
class ObjectService;
class ObjectTypeService;
class PlatformService;
class ProjectService;
class PropertyDefinitionService;
class PropertyValueService;
class Sidebar;
class TaskService;
class Workspace;

class AppShell final : public QWidget
{
    Q_OBJECT

public:
    explicit AppShell(
        AccountService &accountService,
        ContentService &contentService,
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        PlatformService &platformService,
        ProjectService &projectService, 
        PropertyDefinitionService &propertyDefinitionService,
        PropertyValueService &propertyValueService,
        TaskService &taskService,
        QWidget *parent = nullptr
    );

private:
    LocalizationService *localization_;
    Sidebar *sidebar_;
    QWidget *settingsSidebarContainer_;
    Sidebar *settingsSidebar_;
    QPropertyAnimation *settingsSidebarAnimation_;
    Workspace *workspace_;
    NavigationController *navigation_;
    ProjectService *projectService_;
    ContentService *contentService_;
    TaskService *taskService_;
};