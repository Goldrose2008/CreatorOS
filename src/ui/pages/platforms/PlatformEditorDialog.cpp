
#include "PlatformEditorDialog.h"

#include <exception>
#include <stdexcept>

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "../../localization/LocalizationService.h"
#include "../../../application/platforms/PlatformService.h"
#include "../../../domain/models/PlatformServiceInfo.h"

PlatformEditorDialog::PlatformEditorDialog(
    PlatformService &platformService,
    LocalizationService &localization,
    QWidget *parent,
    std::optional<Platform> platform
)
    : EditorDialog(
        platform.has_value() ? Mode::Edit : Mode::Create,
        platform.has_value() ? localization.text(QStringLiteral("common.dialog.edit.title")) : localization.text(QStringLiteral("platform.create.title")),
        platform.has_value() ? localization.text(QStringLiteral("common.action.save")) : localization.text(QStringLiteral("common.action.create")),
        localization.text(QStringLiteral("common.action.cancel")),
        parent
    ),
      platformService_(platformService),
      localization_(localization),
      platformId_(platform.has_value() ? platform->id : 0),
      serviceId_(platform.has_value() ? platform->serviceId : 0),
      nameEdit_(new QLineEdit(this)),
      serviceCombo_(new QComboBox(this)),
      newServiceContainer_(new QWidget(this)),
      serviceNameEdit_(new QLineEdit(newServiceContainer_)),
      serviceWebsiteUrlEdit_(new QLineEdit(newServiceContainer_)),
      usernameEdit_(new QLineEdit(this)),
      profileUrlEdit_(new QLineEdit(this)),
      externalIdEdit_(new QLineEdit(this)),
      editServiceButton_(new QPushButton(localization_.text(QStringLiteral("platform.service.edit")), this))
{
    resize(560, 520);

    nameEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.name.placeholder")));
    serviceNameEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.service_name.placeholder")));
    serviceWebsiteUrlEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.service_website.placeholder")));
    usernameEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.username.placeholder")));
    profileUrlEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.profile_url.placeholder")));
    externalIdEdit_->setPlaceholderText(localization_.text(QStringLiteral("platform.field.external_id.placeholder")));

    auto *formLayout = new QFormLayout();
    formLayout->addRow(localization_.text(QStringLiteral("common.label.name")), nameEdit_);
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.service")), serviceCombo_);

    auto *newServiceLayout = new QFormLayout(newServiceContainer_);
    newServiceLayout->addRow(localization_.text(QStringLiteral("platform.field.service_name")), serviceNameEdit_);
    newServiceLayout->addRow(localization_.text(QStringLiteral("platform.field.service_website")), serviceWebsiteUrlEdit_);

    formLayout->addRow(newServiceContainer_);
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.username")), usernameEdit_);
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.profile_url")), profileUrlEdit_);
    formLayout->addRow(localization_.text(QStringLiteral("platform.field.external_id")), externalIdEdit_);

    contentLayout()->addLayout(formLayout);
    contentLayout()->addWidget(editServiceButton_);

    connect(
        serviceCombo_,
        &QComboBox::currentIndexChanged,
        this,
        [this](int)
        {
            updateServiceFieldsVisibility();
        }
    );

    connect(
        editServiceButton_,
        &QPushButton::clicked,
        this,
        &PlatformEditorDialog::editSelectedService
    );

    if (platform.has_value())
    {
        nameEdit_->setText(QString::fromStdString(platform->name));

        if (platform->username.has_value())
            usernameEdit_->setText(QString::fromStdString(platform->username.value()));

        if (platform->profileUrl.has_value())
            profileUrlEdit_->setText(QString::fromStdString(platform->profileUrl.value()));

        if (platform->externalId.has_value())
            externalIdEdit_->setText(QString::fromStdString(platform->externalId.value()));

        nameEdit_->setFocus();
    }

    try
    {
        if (isEditMode())
        {
            const auto service = platformService_.getPlatformServiceByID(serviceId_);

            if (!service.has_value())
                throw std::runtime_error("Platform service could not be loaded.");

            serviceNameEdit_->setText(QString::fromStdString(service->name));
            serviceWebsiteUrlEdit_->setText(QString::fromStdString(service->websiteUrl));
            serviceNameEdit_->setReadOnly(true);
            serviceWebsiteUrlEdit_->setReadOnly(true);
            serviceCombo_->hide();
        }
        else
        {
            loadServices();
        }
    }
    catch (const std::exception &)
    {
        QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.load.error")));
        setSaveEnabled(false);
    }

    updateServiceFieldsVisibility();
}

bool PlatformEditorDialog::applyChanges()
{
    if (!platformService_.isPlatformNameValid(nameEdit_->text().toStdString()))
    {
        QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("common.validation.name_required")));
        nameEdit_->setFocus();
        return false;
    }

    try
    {
        Platform sourcePlatform;
        sourcePlatform.id = platformId_;
        sourcePlatform.name = nameEdit_->text().toStdString();
        sourcePlatform.username = optionalFieldValue(usernameEdit_);
        sourcePlatform.profileUrl = optionalFieldValue(profileUrlEdit_);
        sourcePlatform.externalId = optionalFieldValue(externalIdEdit_);

        if (isEditMode())
        {
            sourcePlatform.serviceId = serviceId_;
            const bool updated = platformService_.updatePlatform(sourcePlatform);

            if (!updated)
                QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.save.error")));

            return updated;
        }

        const auto selectedService = selectedServiceId();

        if (selectedService.has_value())
        {
            sourcePlatform.serviceId = selectedService.value();
            platformService_.createPlatform(sourcePlatform);
        }
        else
        {
            PlatformServiceInfo newService;
            newService.name = serviceNameEdit_->text().toStdString();
            newService.websiteUrl = serviceWebsiteUrlEdit_->text().toStdString();
            platformService_.createPlatform(sourcePlatform, newService);
        }

        return true;
    }
    catch (const std::exception &)
    {
        QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.save.error")));

        return false;
    }
}

void PlatformEditorDialog::loadServices(std::optional<std::int64_t> selectedId)
{
    serviceCombo_->clear();

    const std::vector<PlatformServiceInfo> services = platformService_.getAllPlatformServices();
    int selectedIndex = -1;

    for (const PlatformServiceInfo &service : services)
    {
        serviceCombo_->addItem(QString::fromStdString(service.name), QVariant::fromValue<qlonglong>(service.id));

        if (selectedId.has_value() && service.id == selectedId.value())
            selectedIndex = serviceCombo_->count() - 1;
    }

    serviceCombo_->addItem(localization_.text(QStringLiteral("platform.service.add_new")), QVariant::fromValue<qlonglong>(0));

    if (selectedIndex >= 0)
    {
        serviceCombo_->setCurrentIndex(selectedIndex);
    }
    else if (services.empty() || selectedId.has_value())
    {
        serviceCombo_->setCurrentIndex(serviceCombo_->count() - 1);
    }
    else
    {
        serviceCombo_->setCurrentIndex(0);
    }

    updateServiceFieldsVisibility();
}

std::optional<std::int64_t> PlatformEditorDialog::selectedServiceId() const
{
    if (isEditMode())
        return serviceId_ > 0 ? std::optional<std::int64_t>(serviceId_) : std::nullopt;

    if (serviceCombo_->currentIndex() < 0)
        return std::nullopt;

    const std::int64_t id = serviceCombo_->currentData().toLongLong();

    if (id <= 0)
        return std::nullopt;

    return id;
}

std::optional<std::string> PlatformEditorDialog::optionalFieldValue(const QLineEdit *edit) const
{
    if (edit->text().trimmed().isEmpty())
        return std::nullopt;

    return edit->text().toStdString();
}

void PlatformEditorDialog::updateServiceFieldsVisibility()
{
    const bool editingPlatform = isEditMode();
    const bool hasExistingService = editingPlatform || selectedServiceId().has_value();
    
    serviceCombo_->setVisible(!editingPlatform);
    newServiceContainer_->setVisible(editingPlatform || !hasExistingService);
    editServiceButton_->setVisible(hasExistingService);
}

void PlatformEditorDialog::editSelectedService()
{
    const auto id = selectedServiceId();

    if (!id.has_value())
        return;

    try
    {
        const auto service = platformService_.getPlatformServiceByID(id.value());

        if (!service.has_value())
        {
            QMessageBox::warning(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.load.error")));
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle(localization_.text(QStringLiteral("platform.service.edit.title")));

        auto *layout = new QVBoxLayout(&dialog);
        auto *formLayout = new QFormLayout();
        auto *nameEdit = new QLineEdit(&dialog);
        auto *websiteEdit = new QLineEdit(&dialog);

        nameEdit->setText(QString::fromStdString(service->name));
        websiteEdit->setText(QString::fromStdString(service->websiteUrl));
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
        sourceService.id = service->id;
        sourceService.name = nameEdit->text().toStdString();
        sourceService.websiteUrl = websiteEdit->text().toStdString();
        
        if (!platformService_.updatePlatformService(sourceService))
            throw std::runtime_error("Platform service could not be updated.");

        if (isEditMode())
        {
            serviceNameEdit_->setText(nameEdit->text());
            serviceWebsiteUrlEdit_->setText(websiteEdit->text());
        }
        else
        {
            loadServices(id);
        }
    }
    catch (const std::exception &)
    {
        QMessageBox::critical(this, localization_.text(QStringLiteral("common.state.error.title")), localization_.text(QStringLiteral("platform.service.save.error")));
    }
}
