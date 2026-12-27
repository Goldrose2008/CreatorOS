#include "PlatformSettingsPage.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include <exception>

#include "../../components/entity/EntityCard.h"
#include "../../components/entity/ContentList.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/layout/Header.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
#include "../../../application/platforms/PlatformService.h"
#include "../../../domain/models/PlatformServiceInfo.h"

PlatformSettingsPage::PlatformSettingsPage(PlatformService &platformService, LocalizationService &localization, QWidget *parent)
    : QWidget(parent),
      platformService_(platformService),
      localization_(localization),
      servicesList_(new ContentList<PlatformServiceInfo>(localization_, this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new Header(this);
    header->setTitle(localization_.text(QStringLiteral("platforms")));
    header->setDescription(localization_.text(QStringLiteral("platform.settings.description")));
    servicesList_->setEmptyState(localization_.text(QStringLiteral("platform.services.empty.title")), localization_.text(QStringLiteral("platform.services.empty.description")));
    servicesList_->setErrorState(
        localization_.text(QStringLiteral("common.state.error.title")),
        localization_.text(QStringLiteral("platform.services.load.error")),
        localization_.text(QStringLiteral("common.action.retry")));

    layout->addWidget(header);
    layout->addWidget(servicesList_, 1);

    servicesList_->setRetryHandler(
        [this]()
        {
            reload();
        }
    );

    reload();
}

void PlatformSettingsPage::reload()
{
    servicesList_->showLoading();

    try
    {
        const std::vector<PlatformServiceInfo> services = platformService_.getAllPlatformServices();

        servicesList_->setItems(
            services,
            [this](const PlatformServiceInfo &service)
            {
                QStringList searchValues;

                searchValues.append(QString::fromStdString(service.name));
                searchValues.append(QString::fromStdString(service.websiteUrl));

                return searchValues.join(QLatin1Char(' '));
            },
            [this](const PlatformServiceInfo &service) -> QWidget *
            {
                auto *card = new EntityCard(localization_, servicesList_);
                card->setTitle(QString::fromStdString(service.name));
                card->setDescription(QString::fromStdString(service.websiteUrl));

                auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), card);
                auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), card);

                card->addAction(editButton);
                card->addAction(deleteButton);

                connect(
                    editButton,
                    &QPushButton::clicked,
                    card,
                    [this, service]()
                    {
                        editService(service);
                    }
                );

                connect(
                    deleteButton,
                    &QPushButton::clicked,
                    card,
                    [this, service]()
                    {
                        deleteService(service);
                    }
                );

                return card;
            }
        );
    }
    catch (const std::exception &)
    {
        servicesList_->showError();
    }
}

void PlatformSettingsPage::editService(const PlatformServiceInfo &service)
{
    QDialog dialog(this);
    dialog.setWindowTitle(localization_.text(QStringLiteral("platform.service.edit.title")));
    dialog.resize(480, 220);

    auto *layout = new QVBoxLayout(&dialog);
    auto *formLayout = new QFormLayout();
    auto *nameEdit = new QLineEdit(&dialog);
    auto *websiteEdit = new QLineEdit(&dialog);

    nameEdit->setText(QString::fromStdString(service.name));
    websiteEdit->setText(QString::fromStdString(service.websiteUrl));
    nameEdit->setPlaceholderText(localization_.text(QStringLiteral("platform.field.service_name.placeholder")));
    websiteEdit->setPlaceholderText(localization_.text(QStringLiteral("platform.field.service_website.placeholder")));
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.service_name")), nameEdit);
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.service_website")), websiteEdit);
    layout->addLayout(formLayout);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttonBox->button(QDialogButtonBox::Save)->setText(localization_.text(QStringLiteral("common.action.save")));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(localization_.text(QStringLiteral("common.action.cancel")));
    layout->addWidget(buttonBox);

    connect(
        buttonBox,
        &QDialogButtonBox::accepted,
        &dialog,
        &QDialog::accept
    );

    connect(
        buttonBox,
        &QDialogButtonBox::rejected,
        &dialog,
        &QDialog::reject
    );

    if (dialog.exec() != QDialog::Accepted)
        return;

    PlatformServiceInfo sourceService;
    sourceService.id = service.id;
    sourceService.name = nameEdit->text().toStdString();
    sourceService.websiteUrl = websiteEdit->text().toStdString();

    try
    {
        if (!platformService_.updatePlatformService(sourceService))
        {
            QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.save.error")));
            return;
        }

        reload();
    }
    catch (const std::exception &)
    {
        QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.save.error")));
    }
}

void PlatformSettingsPage::deleteService(const PlatformServiceInfo &service)
{
    ConfirmModal::confirm(this,
        localization_.text(QStringLiteral("platform.service.delete.title")),
        localization_.text(QStringLiteral("platform.service.delete.description")),
        localization_.text(QStringLiteral("common.action.delete")),
        localization_.text(QStringLiteral("common.action.cancel")),
        [this, service]()
        {
            try
            {
                if (!platformService_.deletePlatformService(service.id))
                {
                    QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.delete.error")));
                    return;
                }

                reload();
            }
            catch (const std::exception &)
            {
                QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.delete.error")));
            }
        }
    );
}