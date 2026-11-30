#include "SettingsPage.h"

#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include <exception>

#include "PropertyDefinitionEditorDialog.h"
#include "../../components/entity/EntityCard.h"
#include "../../components/entity/EntityList.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/layout/PageHeader.h"
#include "../../localization/LocalizationService.h"
#include "../../style/Metrics.h"
#include "../../../application/properties/PropertyDefinitionService.h"
#include "../../../domain/models/PropertyDefinition.h"

SettingsPage::SettingsPage(PropertyDefinitionService &propertyDefinitionService, LocalizationService &localization, QWidget *parent) 
    : QWidget(parent),
      propertyDefinitionService_(propertyDefinitionService),
      localization_(localization),
      propertiesList_(new EntityList(localization_, this))
{
    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new PageHeader(this);
    header->setTitle(localization.text(QStringLiteral("object")));
    header->setDescription(localization.text(QStringLiteral("settings.object.description")));
    layout->addWidget(header);
    layout->addWidget(propertiesList_, 1);

    auto *createButton = new QPushButton(localization_.text(QStringLiteral("property.create")), this);
    header->addAction(createButton);

    propertiesList_->setEmptyState(
        localization_.text(QStringLiteral("property.empty.title")),
        localization_.text(QStringLiteral("property.empty.description"))
    );

    connect(
        propertiesList_,
        &EntityList::retryRequested,
        this,
        &SettingsPage::reload
    );

    connect(
        createButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            PropertyDefinitionEditorDialog dialog(propertyDefinitionService_, localization_, this);

            if (dialog.exec() == QDialog::Accepted)
                reload();
        }
    );

    reload();
}
