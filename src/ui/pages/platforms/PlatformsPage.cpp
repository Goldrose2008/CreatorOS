#include "PlatformsPage.h"

#include <exception>
#include <stdexcept>

#include <QDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include "PlatformEditorDialog.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/entity/EntityCard.h"
#include "../../components/entity/EntityList.h"
#include "../../components/layout/PageHeader.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
#include "../../../application/platforms/PlatformService.h"
#include "../../../domain/models/Platform.h"
#include "../../../domain/models/PlatformServiceInfo.h"

PlatformsPage::PlatformsPage(PlatformService &platformService, LocalizationService &localization, QWidget *parent)
    : QWidget(parent),
      platformService_(platformService),
      localization_(localization),
      platformList_(new EntityList(localization_, this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new PageHeader(this);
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
    
    layout->addWidget(header);
    layout->addWidget(platformList_, 1);

    connect(
        platformList_,
        &EntityList::retryRequested,
        this,
        &PlatformsPage::reload
    );

    reload();
}

void PlatformsPage::reload()
{
    platformList_->showLoading();

    try
    {
        const std::vector<Platform> platforms = platformService_.getAllPlatforms();

        platformList_->setItems(platforms,
            [this](const Platform &platform) -> QWidget *
            {
                const auto service = platformService_.getPlatformServiceByID(platform.serviceId);

                if (!service.has_value())
                    throw std::runtime_error("Platform service could not be loaded.");

                auto *item = new EntityCard(localization_, platformList_);
                item->setTitle(QString::fromStdString(platform.name));
                item->setDescription(QString::fromStdString(service->name));
                item->addUrl(QString::fromStdString(service->websiteUrl));
               
                QStringList metadata;

                if (platform.username.has_value())
                    metadata.append(localization_.text(QStringLiteral("platform.field.username")) + QStringLiteral(": ") + QString::fromStdString(platform.username.value()));

                if (platform.externalId.has_value())
                    metadata.append(localization_.text(QStringLiteral("platform.field.external_id")) + QStringLiteral(": ") + QString::fromStdString(platform.externalId.value()));

                if (!metadata.isEmpty())
                {
                    auto *metadataLabel = new QLabel(metadata.join(QStringLiteral(" · ")), item);
                    item->addMetaWidget(metadataLabel);
                }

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
                        PlatformEditorDialog dialog(platformService_, localization_, this, platform);
                        
                        if (dialog.exec() == QDialog::Accepted)
                            reload();
                    }
                );

                connect(
                    deleteButton,
                    &QPushButton::clicked,
                    this,
                    [this, platform]()
                    {
                        ConfirmModal::confirm(
                            this,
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
                                        QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.delete.error")));
                                        return;
                                    }

                                    reload();
                                }
                                catch (const std::exception &)
                                {
                                    QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.delete.error")));
                                }
                            }
                        );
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
