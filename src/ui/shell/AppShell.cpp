#include "AppShell.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QSizePolicy>

#include "Sidebar.h"
#include "Workspace.h"

#include "../components/navigation/MenuItem.h"
#include "../components/navigation/MenuSection.h"
#include "../localization/LocalizationService.h"
#include "../navigation/NavigationController.h"
#include "../navigation/CurrentPage.h"
#include "../pages/objects/ObjectDetailsPage.h"
#include "../pages/objects/ObjectsList.h"
#include "../pages/platforms/PlatformsList.h"
#include "../pages/settings/PlatformSettingsPage.h"
#include "../pages/settings/ObjectTypesList.h"
#include "../style/CreatorStyle.h"
#include "../style/StyleResources.h"
#include "../../application/objects/ObjectService.h"
#include "../../application/object_types/ObjectTypeService.h"
#include "../../application/platforms/PlatformService.h"

AppShell::AppShell(
    ObjectService &objectService,
    ObjectTypeService &objectTypeService,
    PlatformService &platformService,
    QWidget *parent
)
    : QWidget(parent),
      localization_(new LocalizationService(this)),
      sidebar_(new Sidebar(this)),
      settingsSidebarContainer_(new QWidget(this)),
      settingsSidebar_(new Sidebar(settingsSidebarContainer_)),
      settingsSidebarAnimation_(new QPropertyAnimation(settingsSidebarContainer_, "maximumWidth", this)),
      workspace_(new Workspace(this)),
      navigation_(new NavigationController(workspace_, this))
{
    localization_->load(QStringLiteral(":/localization/localization.tsv"));

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);


    auto *settingsSidebarLayout = new QHBoxLayout(settingsSidebarContainer_);
    settingsSidebarLayout->setContentsMargins(0, 0, 0, 0);
    settingsSidebarLayout->setSpacing(0);
    settingsSidebarLayout->addWidget(settingsSidebar_);
    settingsSidebarContainer_->setMinimumWidth(0);
    settingsSidebarContainer_->setMaximumWidth(0);
    settingsSidebarContainer_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    settingsSidebarContainer_->hide();
    settingsSidebarAnimation_->setDuration(180);

    buildMainMenu();
    buildSettingsMenu();

    layout->addWidget(sidebar_);
    layout->addWidget(settingsSidebarContainer_);
    layout->addWidget(workspace_, 1);

    addDebugPlaceholderPage(QStringLiteral("home"));

    auto *objectsList = new ObjectsList(objectService, objectTypeService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("objects"), objectsList});
    auto *objectDetailsPage = new ObjectDetailsPage(objectService, objectTypeService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("objects/details"), objectDetailsPage});

    connect(
        objectsList,
        &ObjectsList::objectOpenRequested,
        this,
        [this, objectDetailsPage](std::int64_t objectId)
        {
            objectDetailsPage->openObject(objectId);
            navigation_->navigateTo(QStringLiteral("objects/details"));
        }
    );

    connect(
        objectDetailsPage,
        &ObjectDetailsPage::backRequested,
        this,
        [this]()
        {
            navigation_->navigateTo(QStringLiteral("objects"));
        }
    );

    auto *platformsList = new PlatformsList(platformService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("platforms"), platformsList});

    addDebugPlaceholderPage(QStringLiteral("planning"));
    addDebugPlaceholderPage(QStringLiteral("library"));
    addDebugPlaceholderPage(QStringLiteral("analytics"));

// Настройки
    auto *objectTypesList = new ObjectTypesList(objectTypeService, *localization_, workspace_);
    auto *platformSettingsPage = new PlatformSettingsPage(platformService, *localization_, workspace_);

    navigation_->addPage(CurrentPage{QStringLiteral("settings/object-types"), objectTypesList});
    navigation_->addPage(CurrentPage{QStringLiteral("settings/platform"), platformSettingsPage});
    
    connect(
        sidebar_,
        &Sidebar::routeTriggered,
        navigation_,
        &NavigationController::navigateTo
    );

    connect(
        settingsSidebar_,
        &Sidebar::routeTriggered,
        navigation_,
        &NavigationController::navigateTo
    );

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        sidebar_,
        &Sidebar::setActiveRoute
    );

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [this](const QString &route)
        {
            const bool showSettings = route.startsWith(QStringLiteral("settings"));
            settingsSidebar_->setActiveRoute(route);
            settingsSidebarAnimation_->stop();

            if (showSettings)
            {
                settingsSidebarContainer_->show();
                settingsSidebarAnimation_->setStartValue(settingsSidebarContainer_->maximumWidth());
                settingsSidebarAnimation_->setEndValue(CreatorMetrics::SidebarWidth);
            }
            else
            {
                settingsSidebarAnimation_->setStartValue(settingsSidebarContainer_->maximumWidth());
                settingsSidebarAnimation_->setEndValue(0);

                connect(
                    settingsSidebarAnimation_,
                    &QPropertyAnimation::finished,
                    settingsSidebarContainer_,
                    &QWidget::hide,
                    Qt::SingleShotConnection
                );
            }

            settingsSidebarAnimation_->start();
        }
    );

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [objectsList](const QString &route)
        {
            if (route == QStringLiteral("objects"))
                objectsList->reload();
        });    

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [objectTypesList](const QString &route)
        {
            if (route == QStringLiteral("settings/object-types"))
                objectTypesList->reload();
        }
    );

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [platformSettingsPage](const QString &route)
        {
            if (route == QStringLiteral("settings/platform"))
                platformSettingsPage->reload();
        }
    );

    navigation_->navigateTo(QStringLiteral("home"));
}

void AppShell::addMenuItem(Sidebar *sidebar, const QString &textId, Icons::IconId icon, const QString &route)
{
    auto *item = new MenuItem(sidebar);
    item->setIcon(Icons::get(icon));
    item->setText(localization_->text(textId));
    item->setRoute(route);
    sidebar->addItem(item);
}

void AppShell::buildMainMenu()
{
    auto *workspace = new MenuSection(sidebar_);
    workspace->setText(localization_->text(QStringLiteral("common.entity.workspace")));
    sidebar_->addSection(workspace);

    addMenuItem(sidebar_,
        QStringLiteral("home"),
        Icons::IconId::Home,
        QStringLiteral("home")
    );

    addMenuItem(sidebar_,
        QStringLiteral("objects"),
        Icons::IconId::Objects,
        QStringLiteral("objects")
    );

    addMenuItem(sidebar_,
        QStringLiteral("platforms"),
        Icons::IconId::Platforms,
        QStringLiteral("platforms")
    );

    addMenuItem(sidebar_,
        QStringLiteral("planning"),
        Icons::IconId::Planning,
        QStringLiteral("planning")
    );

    addMenuItem(sidebar_,
        QStringLiteral("library"),
        Icons::IconId::Library,
        QStringLiteral("library")
    );

    addMenuItem(sidebar_,
        QStringLiteral("analytics"),
        Icons::IconId::Analytics,
        QStringLiteral("analytics")
    );

    auto *system = new MenuSection(sidebar_);
    system->setText(localization_->text(QStringLiteral("system")));
    sidebar_->addSection(system);

    addMenuItem(sidebar_,
        QStringLiteral("settings"),
        Icons::IconId::Settings,
        QStringLiteral("settings/object-types")
    );
}

void AppShell::buildSettingsMenu()
{
    auto *settings = new MenuSection(settingsSidebar_);
    settings->setText(localization_->text(QStringLiteral("settings")));
    settingsSidebar_->addSection(settings);

    addMenuItem(settingsSidebar_,
        QStringLiteral("object_types"),
        Icons::IconId::Settings,
        QStringLiteral("settings/object-types")
    );

    addMenuItem(settingsSidebar_,
        QStringLiteral("platforms"),
        Icons::IconId::Platforms,
        QStringLiteral("settings/platform")
    );

    addMenuItem(settingsSidebar_,
        QStringLiteral("settings.back"),
        Icons::IconId::Home,
        QStringLiteral("home")
    );
}

void AppShell::addDebugPlaceholderPage(const QString &route)
{
    auto *page = new QWidget(workspace_);
    auto *messageLabel = new QLabel(page);
    auto *layout = new QVBoxLayout(page);

    layout->setContentsMargins(
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge
    );

    messageLabel->setAlignment(Qt::AlignCenter);
    CreatorStyle::applyPageTitle(messageLabel);
    messageLabel->setText(localization_->text(QStringLiteral("debug.page_under_development")));

    layout->addWidget(messageLabel);
    navigation_->addPage(CurrentPage{route, page});
}
