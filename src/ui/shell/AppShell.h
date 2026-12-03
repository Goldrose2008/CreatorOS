#pragma once

#include <QWidget>

class QPropertyAnimation;
class QString;
class AccountService;
class LocalizationService;
class NavigationController;
class ObjectService;
class ObjectTypeService;
class PlatformService;
class PropertyDefinitionService;
class PropertyValueService;
class Sidebar;
class Workspace;

namespace Icons
{
    enum class IconId;
}

class AppShell final : public QWidget
{
    Q_OBJECT

public:
    explicit AppShell(
        AccountService &accountService,
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        PlatformService &platformService,
        PropertyDefinitionService &propertyDefinitionService,
        PropertyValueService &propertyValueService,
        QWidget *parent = nullptr
    );

private:
    void buildMainMenu();
    void buildSettingsMenu();
    void addMenuItem(Sidebar *sidebar, const QString &textId, Icons::IconId icon, const QString &route);

    void addDebugPlaceholderPage(const QString &route);
    
    LocalizationService *localization_;
    Sidebar *sidebar_;
    QWidget *settingsSidebarContainer_;
    Sidebar *settingsSidebar_;
    QPropertyAnimation *settingsSidebarAnimation_;
    Workspace *workspace_;
    NavigationController *navigation_;
};