#include "SettingsPage.h"

#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include <exception>

#include "PropertyDefinitionEditorDialog.h"
#include "../../components/entity/EntityCard.h"
#include "../../components/entity/EntityList.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/layout/PageHeader.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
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
    
    auto *createButton = new QPushButton(localization_.text(QStringLiteral("property.create")), this);
    header->addAction(createButton);
    layout->addWidget(header);
    layout->addWidget(propertiesList_, 1);

    propertiesList_->setEmptyState(
        localization_.text(QStringLiteral("property.empty.title")),
        localization_.text(QStringLiteral("property.empty.description"))
    );

    propertiesList_->setErrorState(
        localization_.text(QStringLiteral("common.state.error.title")),
        localization_.text(QStringLiteral("property.load.error")),
        localization_.text(QStringLiteral("common.action.retry"))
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

QString SettingsPage::propertyValueTypeText(PropertyValueType valueType) const
{
    switch (valueType)
    {
    case PropertyValueType::Text:
        return localization_.text(QStringLiteral("property.type.text"));

    case PropertyValueType::Number:
        return localization_.text(QStringLiteral("property.type.number"));

    case PropertyValueType::Boolean:
        return localization_.text(QStringLiteral("property.type.boolean"));

    case PropertyValueType::Date:
        return localization_.text(QStringLiteral("property.type.date"));

    case PropertyValueType::DateTime:
        return localization_.text(QStringLiteral("property.type.datetime"));

    case PropertyValueType::EntityReference:
        return localization_.text(QStringLiteral("property.type.entity_reference"));
    }

    return QString();
}

void SettingsPage::reload()
{
    propertiesList_->showLoading();

    try
    {
        const auto definitions = propertyDefinitionService_.getCommonProperties();

        propertiesList_->setItems(
            definitions,
            [this](const PropertyDefinition &definition)
            {
                auto *card = new EntityCard(localization_, propertiesList_);
                card->setTitle(QString::fromStdString(definition.name));

                if (definition.description.has_value())
                    card->setDescription(QString::fromStdString(definition.description.value()));

                QStringList metadata;
                metadata.append(propertyValueTypeText(definition.valueType));

                if (definition.isMultiple)
                    metadata.append(localization_.text(QStringLiteral("property.multiple")));

                if (definition.isRequired)
                    metadata.append(localization_.text(QStringLiteral("property.meta.required")));

                metadata.append(definition.isEnabled
                        ? localization_.text(QStringLiteral("property.meta.enabled"))
                        : localization_.text(QStringLiteral("property.meta.disabled"))
                );

                metadata.append(definition.showOnCard
                        ? localization_.text(QStringLiteral("property.meta.show_on_card"))
                        : localization_.text(QStringLiteral("property.meta.hidden_from_card"))
                );

                auto *metadataLabel = new QLabel(metadata.join(QStringLiteral(" · ")), card);
                card->addMetaWidget(metadataLabel);

                auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), card);
                auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), card);

                card->addAction(editButton);
                card->addAction(deleteButton);

                connect(
                    editButton,
                    &QPushButton::clicked,
                    card,
                    [this, definition]()
                    {
                        PropertyDefinitionEditorDialog dialog(propertyDefinitionService_, localization_, this, definition);

                        if (dialog.exec() == QDialog::Accepted)
                            reload();
                    }
                );

                connect(
                    deleteButton,
                    &QPushButton::clicked,
                    card,
                    [this, definition]()
                    {
                        ConfirmModal::confirm(this,
                            localization_.text(QStringLiteral("property.delete.title")),
                            localization_.text(QStringLiteral("property.delete.description")),
                            localization_.text(QStringLiteral("common.action.delete")),
                            localization_.text(QStringLiteral("common.action.cancel")),
                            [this, propertyId = definition.id]()
                            {
                                try
                                {
                                    if (!propertyDefinitionService_.deletePropertyDefinition(propertyId))
                                    {
                                        QMessageBox::warning(this,
                                            localization_.text(QStringLiteral("common.state.error.title")),
                                            localization_.text(QStringLiteral("property.delete.error"))
                                        );

                                        return;
                                    }

                                    reload();
                                }
                                catch (const std::exception &)
                                {
                                    QMessageBox::critical(this,
                                        localization_.text(QStringLiteral("common.state.error.title")),
                                        localization_.text(QStringLiteral("property.delete.error"))
                                    );
                                }
                            }
                        );
                    }
                );

                return card;
            }
        );
    }
    catch (const std::exception &)
    {
        propertiesList_->showError();
    }
}
