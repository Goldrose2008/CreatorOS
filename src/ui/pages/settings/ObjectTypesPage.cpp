#include "ObjectTypesPage.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

#include <exception>
#include <stdexcept>
#include <utility>

#include "ObjectTypeEditorDialog.h"
#include "../../components/entity/EntityList.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/layout/PageHeader.h"
#include "../../localization/LocalizationService.h"
#include "../../style/Metrics.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../application/properties/PropertyDefinitionService.h"
#include "../../../domain/models/ObjectType.h"
#include "../../../domain/models/PropertyDefinition.h"

ObjectTypesPage::ObjectTypesPage(
    ObjectTypeService &objectTypeService,
    PropertyDefinitionService &propertyDefinitionService,
    LocalizationService &localization,
    QWidget *parent
)
    : QWidget(parent),
      objectTypeService_(objectTypeService),
      propertyDefinitionService_(propertyDefinitionService),
      localization_(localization),
      objectTypesList_(new EntityList(localization_, this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new PageHeader(this);
    header->setTitle(localization_.text(QStringLiteral("object_types")));
    header->setDescription(localization_.text(QStringLiteral("object_types.description")));

    auto *createButton = new QPushButton(localization_.text(QStringLiteral("common.action.create")), this);
    header->addAction(createButton);
    
    objectTypesList_->setEmptyState(QString(), localization_.text(QStringLiteral("object_types.empty.description")));
    layout->addWidget(header);
    layout->addWidget(objectTypesList_, 1);

    connect(
        objectTypesList_,
        &EntityList::retryRequested,
        this,
        &ObjectTypesPage::reload
    );

    connect(
        createButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            ObjectTypeEditorDialog dialog(objectTypeService_, localization_, this);

            if (dialog.exec() == QDialog::Accepted)
                reload();
        }
    );

    reload();
}

QString ObjectTypesPage::propertyValueTypeText(PropertyValueType valueType) const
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

void ObjectTypesPage::reload()
{
    objectTypesList_->showLoading();

    try
    {
        const std::vector<ObjectType> objectTypes = objectTypeService_.getAllObjectTypes();
        const bool canDelete = objectTypes.size() > 1;

        objectTypesList_->setItems(
            objectTypes,
            [this, canDelete](const ObjectType &storedObjectType) -> QWidget *
            {
                ObjectType objectType = storedObjectType;
                const auto edited = editedObjectTypes_.find(objectType.id);

                if (edited != editedObjectTypes_.end())
                    objectType = edited->second;

                auto *section = new QFrame(objectTypesList_);
                auto *sectionLayout = new QVBoxLayout(section);

                sectionLayout->setContentsMargins(
                    CreatorMetrics::SpacingLarge,
                    CreatorMetrics::SpacingLarge,
                    CreatorMetrics::SpacingLarge,
                    CreatorMetrics::SpacingLarge
                );

                sectionLayout->setSpacing(CreatorMetrics::SpacingMedium);

                // Заголовок раскрываемой секции.
                auto *headerLayout = new QHBoxLayout();
                auto *expandButton = new QToolButton(section);
                expandButton->setText(QString::fromStdString(objectType.name));
                expandButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
                expandButton->setArrowType(Qt::RightArrow);
                expandButton->setCheckable(true);
                expandButton->setChecked(false);
                expandButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
                expandButton->setStyleSheet(QStringLiteral("QToolButton { border: none; text-align: left; font-weight: bold; }"));

                auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), section);
                auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), section);
                deleteButton->setEnabled(canDelete);

                if (!canDelete)
                    deleteButton->setToolTip(localization_.text(QStringLiteral("object_types.delete.last_forbidden")));

                headerLayout->addWidget(expandButton, 1);
                headerLayout->addWidget(editButton);
                headerLayout->addWidget(deleteButton);
                sectionLayout->addLayout(headerLayout);

                // Содержимое раскрываемой секции.
                auto *detailsWidget = new QWidget(section);
                auto *detailsLayout = new QVBoxLayout(detailsWidget);
                detailsLayout->setContentsMargins(0, 0, 0, 0);
                detailsLayout->setSpacing(CreatorMetrics::SpacingMedium);
                auto *nameLabel = new QLabel(localization_.text(QStringLiteral("common.label.name")) + QStringLiteral(": ") + QString::fromStdString(objectType.name), detailsWidget);
                auto *descriptionLabel = new QLabel(detailsWidget);
                descriptionLabel->setWordWrap(true);
                descriptionLabel->setText(localization_.text(QStringLiteral("common.label.description")) + QStringLiteral(": ") + (objectType.description.has_value()
                    ? QString::fromStdString(objectType.description.value()) : localization_.text(QStringLiteral("object_types.description.empty"))));

                auto *nameEdit = new QLineEdit(detailsWidget);
                nameEdit->setText(QString::fromStdString(objectType.name));
                auto *descriptionEdit = new QPlainTextEdit(detailsWidget);

                if (objectType.description.has_value())
                    descriptionEdit->setPlainText(QString::fromStdString(objectType.description.value()));

                descriptionEdit->setMinimumHeight(80);
                detailsLayout->addWidget(nameLabel);
                detailsLayout->addWidget(descriptionLabel);
                detailsLayout->addWidget(nameEdit);
                detailsLayout->addWidget(descriptionEdit);

                // Свойства ObjectType.
                auto *propertiesTitle = new QLabel(localization_.text(QStringLiteral("object_types.properties.title")), detailsWidget);
                QFont propertiesTitleFont = propertiesTitle->font();
                propertiesTitleFont.setBold(true);
                propertiesTitle->setFont(propertiesTitleFont);
                detailsLayout->addWidget(propertiesTitle);
                const std::vector<PropertyDefinition> properties = propertyDefinitionService_.getPropertiesByObjectTypeID(objectType.id);

                if (properties.empty())
                {
                    auto *emptyPropertiesLabel = new QLabel(localization_.text(QStringLiteral("object_types.properties.empty")), detailsWidget);
                    detailsLayout->addWidget(emptyPropertiesLabel);
                }
                else
                {
                    for (const PropertyDefinition &property : properties)
                    {
                        QStringList metadata;
                        metadata.append(propertyValueTypeText(property.valueType));

                        if (property.isMultiple)
                            metadata.append(localization_.text(QStringLiteral("property.multiple")));

                        if (property.isRequired)
                            metadata.append(localization_.text(QStringLiteral("property.meta.required")));

                        metadata.append(property.isEnabled ? localization_.text(QStringLiteral("property.meta.enabled")) : localization_.text(QStringLiteral("property.meta.disabled")));
                        auto *propertyWidget = new QWidget(detailsWidget);
                        auto *propertyLayout = new QVBoxLayout(propertyWidget);

                        propertyLayout->setContentsMargins(
                            CreatorMetrics::SpacingMedium,
                            CreatorMetrics::SpacingSmall,
                            CreatorMetrics::SpacingMedium,
                            CreatorMetrics::SpacingSmall
                        );

                        propertyLayout->setSpacing(CreatorMetrics::SpacingSmall);
                        auto *propertyNameLabel = new QLabel(QString::fromStdString(property.name), propertyWidget);
                        QFont propertyNameFont = propertyNameLabel->font();
                        propertyNameFont.setBold(true);
                        propertyNameLabel->setFont(propertyNameFont);
                        propertyLayout->addWidget(propertyNameLabel);

                        if (property.description.has_value())
                        {
                            auto *propertyDescriptionLabel = new QLabel(QString::fromStdString(property.description.value()), propertyWidget);
                            propertyDescriptionLabel->setWordWrap(true);
                            propertyLayout->addWidget(propertyDescriptionLabel);
                        }

                        auto *propertyMetadataLabel = new QLabel(metadata.join(QStringLiteral(" · ")), propertyWidget);
                        propertyLayout->addWidget(propertyMetadataLabel);
                        detailsLayout->addWidget(propertyWidget);
                    }
                }

                detailsWidget->setVisible(false);
                nameEdit->setVisible(false);
                descriptionEdit->setVisible(false);
                sectionLayout->addWidget(detailsWidget);

                connect(
                    expandButton,
                    &QToolButton::toggled,
                    section,
                    [detailsWidget, expandButton](bool expanded)
                    {
                        detailsWidget->setVisible(expanded);
                        expandButton->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
                    }
                );

                // Переход к inline-редактированию.
                connect(
                    editButton,
                    &QPushButton::clicked,
                    section,
                    [this, objectType, expandButton, nameLabel, descriptionLabel, nameEdit, descriptionEdit, editButton]()
                    {
                        if (!expandButton->isChecked())
                            expandButton->setChecked(true);

                        const bool editing = nameEdit->isVisible();

                        if (!editing)
                        {
                            nameLabel->setVisible(false);
                            descriptionLabel->setVisible(false);
                            nameEdit->setVisible(true);
                            descriptionEdit->setVisible(true);
                            nameEdit->setFocus();
                            editButton->setText(localization_.text(QStringLiteral("common.action.done")));
                        }
                        else
                        {
                            ObjectType editedObjectType = objectType;
                            editedObjectType.name = nameEdit->text().toStdString();
                            const QString description = descriptionEdit->toPlainText();

                            if (description.trimmed().isEmpty())
                                editedObjectType.description = std::nullopt;
                            else
                                editedObjectType.description = description.toStdString();

                            editedObjectTypes_[objectType.id] = editedObjectType;
                            nameLabel->setText(localization_.text(QStringLiteral("common.label.name")) + QStringLiteral(": ") + nameEdit->text());

                            descriptionLabel->setText(localization_.text(QStringLiteral("common.label.description")) + QStringLiteral(": ") + (editedObjectType.description.has_value()
                                ? QString::fromStdString(editedObjectType.description.value()) : localization_.text(QStringLiteral("object_types.description.empty"))));

                            nameEdit->setVisible(false);
                            descriptionEdit->setVisible(false);
                            nameLabel->setVisible(true);
                            descriptionLabel->setVisible(true);
                            editButton->setText(localization_.text(QStringLiteral("common.action.edit")));
                        }
                    }
                );

                connect(
                    deleteButton,
                    &QPushButton::clicked,
                    section,
                    [this, objectType]()
                    {
                        ConfirmModal::confirm(this,
                            localization_.text(QStringLiteral("object_types.delete.title")),
                            localization_.text(QStringLiteral("object_types.delete.description")),
                            localization_.text(QStringLiteral("common.action.delete")),
                            localization_.text(QStringLiteral("common.action.cancel")),
                            [this, objectType]()
                            {
                                try
                                {
                                    if (!objectTypeService_.deleteObjectType(objectType.id))
                                    {
                                        QMessageBox::warning(this,
                                            localization_.text(QStringLiteral("common.state.error.title")),
                                            localization_.text(QStringLiteral("object_types.delete.error"))
                                        );

                                        return;
                                    }

                                    editedObjectTypes_.erase(objectType.id);
                                    reload();
                                }
                                catch (const std::invalid_argument &)
                                {
                                    QMessageBox::warning(this,
                                        localization_.text(QStringLiteral("common.state.error.title")),
                                        localization_.text(QStringLiteral("object_types.delete.blocked"))
                                    );
                                }
                                catch (const std::exception &)
                                {
                                    QMessageBox::critical(this,
                                        localization_.text(QStringLiteral("common.state.error.title")),
                                        localization_.text(QStringLiteral("object_types.delete.error"))
                                    );
                                }
                            }
                        );
                    }
                );

                return section;
            }
        );
    }
    catch (const std::exception &)
    {
        objectTypesList_->showError();
    }
}