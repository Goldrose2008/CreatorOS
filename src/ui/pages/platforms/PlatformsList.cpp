#include "PlatformsList.h"

#include <exception>
#include <stdexcept>

#include <QDialog>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include "PlatformEditorDialog.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/entity/EntityCard.h"
#include "../../components/entity/ContentList.h"
#include "../../components/layout/Header.h"
#include "../../components/layout/Toolbar.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
#include "../../../application/platforms/PlatformService.h"
#include "../../../domain/models/Platform.h"
#include "../../../domain/models/PlatformServiceInfo.h"

PlatformsList::PlatformsList(PlatformService &platformService, LocalizationService &localization, QWidget *parent)
    : QWidget(parent),
      platformService_(platformService),
      localization_(localization),
      platformList_(new ContentList<Platform>(localization_, this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new Header(this);
    header->setTitle(localization_.text(QStringLiteral("platforms")));
    header->setDescription(localization_.text(QStringLiteral("platforms.description")));

    auto *createButton = new QPushButton(localization_.text(QStringLiteral("platforms.create")), this);
    header->addAction(createButton);

    connect(
        createButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            PlatformEditorDialog dialog(platformService_, localization_, this);
            
            if (dialog.exec() == QDialog::Accepted)
                reload();
        }
    );

    platformList_->setEmptyState(QString(), localization_.text(QStringLiteral("platforms.empty.description")));
    platformList_->setErrorState(
        localization_.text(QStringLiteral("common.state.error.title")),
        localization_.text(QStringLiteral("common.state.error.load")),
        localization_.text(QStringLiteral("common.action.retry")));
    
    auto *toolbar = new Toolbar(this);

    toolbar->setSearchVisible(true);

    toolbar->setSortVisible(true);
    toolbar->setSortOptions({
        {QStringLiteral("name"), localization_.text(QStringLiteral("common.label.name"))},
        {QStringLiteral("username"), localization_.text(QStringLiteral("platform.field.username"))},
        {QStringLiteral("external_id"), localization_.text(QStringLiteral("platform.field.external_id"))}
    });

    toolbar->setViewSwitcherVisible(true);
    toolbar->setViewModeTooltips(
        localization_.text(QStringLiteral("toolbar.view.single_column")),
        localization_.text(QStringLiteral("toolbar.view.two_columns")),
        localization_.text(QStringLiteral("toolbar.view.table"))
    );

    toolbar->setResultCountVisible(true);
    toolbar->setResultCountFormat(localization_.text(QStringLiteral("toolbar.results_count")));

    platformList_->setSortCriteria({
        {
            QStringLiteral("name"),
            [](const Platform &left, const Platform &right)
            {
                return left.name < right.name;
            }
        },
        {
            QStringLiteral("username"),
            [](const Platform &left, const Platform &right)
            {
                if (left.username.has_value() != right.username.has_value())
                    return left.username.has_value();

                if (!left.username.has_value())
                    return false;

                return left.username.value() < right.username.value();
            }
        },
        {
            QStringLiteral("external_id"),
            [](const Platform &left, const Platform &right)
            {
                if (left.externalId.has_value() != right.externalId.has_value())
                    return left.externalId.has_value();

                if (!left.externalId.has_value())
                    return false;

                return left.externalId.value() < right.externalId.value();
            }
        }
    });

    platformList_->connectToolbar(toolbar);

    layout->addWidget(header);
    layout->addWidget(toolbar);
    layout->addWidget(platformList_, 1);

    platformList_->setRetryHandler(
        [this]()
        {
            reload();
        }
    );

    reload();
}

void PlatformsList::reload()
{
    platformList_->showLoading();

    try
    {
        const std::vector<Platform> platforms = platformService_.getAllPlatforms();
        QHash<qint64, PlatformServiceInfo> servicesById;

        for (const Platform &platform : platforms)
        {
            if (servicesById.contains(platform.serviceId))
                continue;

            const auto service = platformService_.getPlatformServiceByID(platform.serviceId);

            if (!service.has_value())
                throw std::runtime_error("Platform service could not be loaded.");

            servicesById.insert(platform.serviceId, service.value());
        }

        platformList_->setTableColumns({
            {
                QStringLiteral("name"),
                localization_.text(QStringLiteral("common.label.name")),
                [](const Platform &platform) -> QWidget *
                {
                    return new QLabel(QString::fromStdString(platform.name));
                }
            },
            {
                QStringLiteral("service"),
                localization_.text(QStringLiteral("platform.field.service")),
                [servicesById](const Platform &platform) -> QWidget *
                {
                    const auto service = servicesById.constFind(platform.serviceId);

                    const QString value = service != servicesById.cend()
                        ? QString::fromStdString(service.value().name)
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("username"),
                localization_.text(QStringLiteral("platform.field.username")),
                [](const Platform &platform) -> QWidget *
                {
                    const QString value = platform.username.has_value()
                        ? QString::fromStdString(platform.username.value())
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("external_id"),
                localization_.text(QStringLiteral("platform.field.external_id")),
                [](const Platform &platform) -> QWidget *
                {
                    const QString value = platform.externalId.has_value()
                        ? QString::fromStdString(platform.externalId.value())
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("profile_url"),
                localization_.text(QStringLiteral("platform.field.profile_url")),
                [](const Platform &platform) -> QWidget *
                {
                    const QString value = platform.profileUrl.has_value()
                        ? QString::fromStdString(platform.profileUrl.value())
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("actions"),
                QString(),
                [this](const Platform &platform) -> QWidget *
                {
                    auto *container = new QWidget();
                    auto *actionsLayout = new QHBoxLayout(container);
                    actionsLayout->setContentsMargins(0, 0, 0, 0);
                    actionsLayout->setSpacing(CreatorMetrics::SpacingSmall);
                    auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), container);
                    auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), container);
                    actionsLayout->addWidget(editButton);
                    actionsLayout->addWidget(deleteButton);

                    connect(
                        editButton,
                        &QPushButton::clicked,
                        this,
                        [this, platform]()
                        {
                            editPlatform(platform);
                        }
                    );

                    connect(
                        deleteButton,
                        &QPushButton::clicked,
                        this,
                        [this, platform]()
                        {
                            deletePlatform(platform);
                        }
                    );

                    return container;
                }
            }
        });

        platformList_->setItems(
            platforms,
            [servicesById](const Platform &platform)
            {
                QStringList searchValues;
                searchValues.append(QString::fromStdString(platform.name));
                const auto service = servicesById.constFind(platform.serviceId);

                if (service != servicesById.cend())
                    searchValues.append(QString::fromStdString(service.value().name));

                if (platform.username.has_value())
                    searchValues.append(QString::fromStdString(platform.username.value()));

                if (platform.externalId.has_value())
                    searchValues.append(QString::fromStdString(platform.externalId.value()));

                if (platform.profileUrl.has_value())
                    searchValues.append(QString::fromStdString(platform.profileUrl.value()));

                if (service != servicesById.cend())
                    searchValues.append(QString::fromStdString(service.value().websiteUrl));

                return searchValues.join(QLatin1Char(' '));
            },
            [this, servicesById](const Platform &platform) -> QWidget *
            {
                const auto service = servicesById.constFind(platform.serviceId);
                auto *item = new EntityCard(localization_, platformList_);
                item->setTitle(QString::fromStdString(platform.name));
                item->setDescription(QString::fromStdString(service.value().name));
                item->addUrl(QString::fromStdString(service.value().websiteUrl));
                QStringList metadata;

                if (platform.username.has_value())
                    metadata.append(localization_.text(QStringLiteral("platform.field.username")) + QStringLiteral(": ") + QString::fromStdString(platform.username.value()));

                if (platform.externalId.has_value())
                    metadata.append(localization_.text(QStringLiteral("platform.field.external_id")) + QStringLiteral(": ") + QString::fromStdString(platform.externalId.value()));

                if (platform.profileUrl.has_value())
                    item->addUrl(QString::fromStdString(platform.profileUrl.value()));

                auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), item);
                auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), item);
                item->addAction(editButton);
                item->addAction(deleteButton);

                connect(
                    editButton,
                    &QPushButton::clicked,
                    this,
                    [this, platform]()
                    {
                        editPlatform(platform);
                    }
                );

                connect(
                    deleteButton,
                    &QPushButton::clicked,
                    this,
                    [this, platform]()
                    {
                        deletePlatform(platform);
                    }
                );

                return item;
            }
        );
    }
    catch (const std::exception &)
    {
        platformList_->showError();
    }
}

void PlatformsList::editPlatform(const Platform &platform)
{
    PlatformEditorDialog dialog(platformService_, localization_, this, platform);

    if (dialog.exec() == QDialog::Accepted)
        reload();
}

void PlatformsList::deletePlatform(const Platform &platform)
{
    ConfirmModal::confirm(this,
        localization_.text(QStringLiteral("common.dialog.delete.title")),
        localization_.text(QStringLiteral("common.dialog.delete.description")),
        localization_.text(QStringLiteral("common.action.delete")),
        localization_.text(QStringLiteral("common.action.cancel")),
        [this, platform]()
        {
            try
            {
                if (!platformService_.deletePlatform(platform.id))
                {
                    QMessageBox::warning(this,
                        localization_.text(QStringLiteral("common.state.error.title")),
                        localization_.text(QStringLiteral("platform.delete.error"))
                    );
                    return;
                }

                reload();
            }
            catch (const std::exception &)
            {
                QMessageBox::critical(this,
                    localization_.text(QStringLiteral("common.state.error.title")),
                    localization_.text(QStringLiteral("platform.delete.error"))
                );
            }
        }
    );
}
