#include "AppShell.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPropertyAnimation>
#include <QSizePolicy>

#include "MenuComposer.h"
#include "Sidebar.h"
#include "Workspace.h"

#include "../localization/LocalizationService.h"
#include "../style/Colors.h"
#include "../style/Metrics.h"
#include "../navigation/NavigationController.h"
#include "../navigation/CurrentPage.h"
#include "../pages/accounts/AccountsPage.h"
#include "../pages/content/ContentDetails.h"
#include "../pages/objects/ObjectsPage.h"
#include "../pages/platforms/PlatformsPage.h"
#include "../pages/projects/ProjectsPage.h"
#include "../pages/projects/ProjectDetailsPage.h"
#include "../pages/settings/SettingsPage.h"
#include "../pages/settings/ObjectTypesPage.h"
#include "../pages/tasks/TasksPage.h"
#include "../pages/tasks/TaskDetailsPage.h"
#include "../../application/accounts/AccountService.h"
#include "../../application/content/ContentService.h"
#include "../../application/objects/ObjectService.h"
#include "../../application/object_types/ObjectTypeService.h"
#include "../../application/platforms/PlatformService.h"
#include "../../application/projects/ProjectService.h"
#include "../../application/properties/PropertyDefinitionService.h"
#include "../../application/properties/PropertyValueService.h"
#include "../../application/tasks/TaskService.h"

namespace
{
    void addPlaceholderPage(NavigationController *navigation, Workspace *workspace, const QString &route, const QString &title)
    {
        auto *page = new QWidget(workspace);
        auto *titleLabel = new QLabel(page);
        auto *layout = new QVBoxLayout(page);

        layout->setContentsMargins(
            CreatorMetrics::SpacingXLarge,
            CreatorMetrics::SpacingXLarge,
            CreatorMetrics::SpacingXLarge,
            CreatorMetrics::SpacingXLarge
        );

        titleLabel->setAlignment(Qt::AlignCenter);

        QPalette palette = titleLabel->palette();
        palette.setColor(QPalette::WindowText, CreatorColors::TextPrimary);
        titleLabel->setPalette(palette);

        QFont titleFont = titleLabel->font();
        titleFont.setPointSize(24);
        titleFont.setBold(true);
        titleLabel->setFont(titleFont);
        titleLabel->setText(title);
        layout->addWidget(titleLabel);

        navigation->addPage(CurrentPage{route, page});
    }
}

AppShell::AppShell(
    AccountService &accountService,
    ContentService &contentService,
    ObjectService &objectService,
    ObjectTypeService &objectTypeService,
    PlatformService &platformService,
    ProjectService &projectService,
    PropertyDefinitionService &propertyDefinitionService,
    PropertyValueService &propertyValueService,
    TaskService &taskService,
    QWidget *parent
)
    : QWidget(parent),
      localization_(new LocalizationService(this)),
      sidebar_(new Sidebar(this)),
      settingsSidebarContainer_(new QWidget(this)),
      settingsSidebar_(new Sidebar(settingsSidebarContainer_)),
      settingsSidebarAnimation_(new QPropertyAnimation(settingsSidebarContainer_, "maximumWidth", this)),
      workspace_(new Workspace(this)),
      navigation_(new NavigationController(workspace_, this)),
      contentService_(&contentService),
      projectService_(&projectService),
      taskService_(&taskService)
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

    MenuComposer::build(sidebar_, localization_);
    MenuComposer::buildSettings(settingsSidebar_, localization_);

    layout->addWidget(sidebar_);
    layout->addWidget(settingsSidebarContainer_);
    layout->addWidget(workspace_, 1);

    addPlaceholderPage(
        navigation_,
        workspace_,
        QStringLiteral("home"),
        localization_->text(QStringLiteral("home"))
    );

    auto *projectsPage = new ProjectsPage(*projectService_, *contentService_, *localization_, workspace_);
    auto *projectDetailsPage = new ProjectDetailsPage(*projectService_, *contentService_, *localization_, workspace_);

    navigation_->addPage(CurrentPage{QStringLiteral("projects"), projectsPage});
    navigation_->addPage(CurrentPage{QStringLiteral("project-details"), projectDetailsPage});

    auto *objectsPage = new ObjectsPage(objectService, objectTypeService, propertyDefinitionService, propertyValueService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("objects"), objectsPage});

    auto *contentDetails = new ContentDetails(*contentService_, *projectService_, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("content-details"), contentDetails});

    auto *accountsPage = new AccountsPage(accountService, platformService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("accounts"), accountsPage});

    auto *platformsPage = new PlatformsPage(platformService, *localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("platforms"), platformsPage});

    addPlaceholderPage(navigation_, workspace_, QStringLiteral("planning"), localization_->text(QStringLiteral("planning")));

    auto *tasksPage = new TasksPage(*taskService_, *projectService_, *contentService_, *localization_, workspace_);
    auto *taskDetailsPage = new TaskDetailsPage(*taskService_, *projectService_, *contentService_, *localization_, workspace_);

    navigation_->addPage(CurrentPage{QStringLiteral("tasks"), tasksPage});
    navigation_->addPage(CurrentPage{QStringLiteral("task-details"), taskDetailsPage});

    addPlaceholderPage(navigation_, workspace_, QStringLiteral("library"), localization_->text(QStringLiteral("library")));
    addPlaceholderPage(navigation_, workspace_, QStringLiteral("analytics"), localization_->text(QStringLiteral("analytics")));
  
// Настройки
    auto *settingsPage = new SettingsPage(propertyDefinitionService, *localization_, workspace_);
    auto *objectTypesPage = new ObjectTypesPage(objectTypeService, propertyDefinitionService,*localization_, workspace_);
    navigation_->addPage(CurrentPage{QStringLiteral("settings"), settingsPage});
    navigation_->addPage(CurrentPage{QStringLiteral("settings/object-types"), objectTypesPage});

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
        [projectsPage](const QString &route)
        {
            if (route == QStringLiteral("projects"))
                projectsPage->reload();
        });

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [objectsPage](const QString &route)
        {
            if (route == QStringLiteral("objects"))
                objectsPage->reload();
        });    

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [tasksPage](const QString &route)
        {
            if (route == QStringLiteral("tasks"))
                tasksPage->reload();
        });

    connect(
        projectsPage,
        &ProjectsPage::projectOpenRequested,
        this,
        [this, projectDetailsPage](std::int64_t projectId)
        {
            projectDetailsPage->showProject(projectId);
            navigation_->navigateTo(QStringLiteral("project-details"));
        });

    connect(
        projectDetailsPage,
        &ProjectDetailsPage::contentOpenRequested,
        this,
        [this, contentDetails](std::int64_t contentId)
        {
            contentDetails->showContent(contentId);
            navigation_->navigateTo(QStringLiteral("content-details"));
        });

    connect(
        projectDetailsPage,
        &ProjectDetailsPage::backRequested,
        this,
        [this]()
        {
            navigation_->navigateTo(QStringLiteral("projects"));
        });
        
    connect(
        contentDetails,
        &ContentDetails::backRequested,
        this,
        [this, projectDetailsPage](std::int64_t projectId)
        {
            projectDetailsPage->showProject(projectId);
            navigation_->navigateTo(QStringLiteral("project-details"));
        });

    connect(
        tasksPage,
        &TasksPage::taskOpenRequested,
        this,
        [this, taskDetailsPage](std::int64_t taskId)
        {
            taskDetailsPage->showTask(taskId);
            navigation_->navigateTo(QStringLiteral("task-details"));
        });

    connect(
        taskDetailsPage,
        &TaskDetailsPage::backRequested,
        this,
        [this]()
        {
            navigation_->navigateTo(QStringLiteral("tasks"));
        });

    connect(
        navigation_,
        &NavigationController::currentPageChanged,
        this,
        [objectTypesPage](const QString &route)
        {
            if (route == QStringLiteral("settings/object-types"))
                objectTypesPage->reload();
        }
    );

    navigation_->navigateTo(QStringLiteral("home"));
}