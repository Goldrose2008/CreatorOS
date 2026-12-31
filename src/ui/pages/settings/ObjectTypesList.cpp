#include "ObjectTypesList.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <stdexcept>
#include <utility>

#include "ObjectTypeEditorDialog.h"
#include "../../components/entity/ContentList.h"
#include "../../components/forms/ConfirmModal.h"
#include "../../components/layout/Header.h"
#include "../../components/layout/Toolbar.h"
#include "../../localization/LocalizationService.h"
#include "../../style/CreatorStyle.h"
#include "../../style/StyleResources.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../domain/models/ObjectType.h"

ObjectTypesList::ObjectTypesList(
    ObjectTypeService &objectTypeService,
    LocalizationService &localization,
    QWidget *parent
)
    : QWidget(parent),
      objectTypeService_(objectTypeService),
      localization_(localization),
      objectTypesList_(new ContentList<ObjectType>(localization_, this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new Header(this);
    header->setTitle(localization_.text(QStringLiteral("object_types")));
    header->setDescription(localization_.text(QStringLiteral("object_types.description")));

    auto *createButton = new QPushButton(localization_.text(QStringLiteral("common.action.create")), this);
    header->addAction(createButton);
    
    objectTypesList_->setEmptyState(QString(), localization_.text(QStringLiteral("object_types.empty.description")));

    auto *toolbar = new Toolbar(this);
    toolbar->setSearchVisible(true);
    toolbar->setResultCountVisible(true);
    toolbar->setResultCountFormat(localization_.text(QStringLiteral("toolbar.results_count")));

    objectTypesList_->connectToolbar(toolbar);

    layout->addWidget(header);
    layout->addWidget(toolbar);
    layout->addWidget(objectTypesList_, 1);

    objectTypesList_->setRetryHandler(
        [this]()
        {
            reload();
        }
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

void ObjectTypesList::reload()
{
    objectTypesList_->showLoading();

    try
    {
        const std::vector<ObjectType> objectTypes = objectTypeService_.getAllObjectTypes();
        const bool canDelete = objectTypes.size() > 1;

        objectTypesList_->setItems(
            objectTypes,
            [this](const ObjectType &objectType)
            {
                QStringList searchValues;

                searchValues.append(QString::fromStdString(objectType.name));

                if (objectType.description.has_value())
                    searchValues.append(QString::fromStdString(objectType.description.value()));

                return searchValues.join(QLatin1Char(' '));
            },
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

                auto *headerLayout = new QHBoxLayout();
                auto *expandButton = new QToolButton(section);
                expandButton->setText(QString::fromStdString(objectType.name));
                expandButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
                expandButton->setArrowType(Qt::RightArrow);
                expandButton->setCheckable(true);
                expandButton->setChecked(false);
                expandButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
                expandButton->setAutoRaise(true);
                CreatorStyle::applySectionToggle(expandButton);
                expandButton->setStyleSheet(QStringLiteral("QToolButton { text-align: left; }"));

                auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), section);
                auto *deleteButton = new QPushButton(localization_.text(QStringLiteral("common.action.delete")), section);
                deleteButton->setEnabled(canDelete);

                if (!canDelete)
                    deleteButton->setToolTip(localization_.text(QStringLiteral("object_types.delete.last_forbidden")));

                headerLayout->addWidget(expandButton, 1);
                headerLayout->addWidget(editButton);
                headerLayout->addWidget(deleteButton);
                sectionLayout->addLayout(headerLayout);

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