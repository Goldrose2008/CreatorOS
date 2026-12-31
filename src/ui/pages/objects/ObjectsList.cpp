
#include "ObjectsList.h"

#include <QDate>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QtMath>
#include <QVBoxLayout>

#include <exception>

#include "ObjectEditorDialog.h"
#include "../../components/entity/EntityCard.h"
#include "../../components/entity/ContentList.h"
#include "../../components/entity/MetadataView.h"
#include "../../components/layout/Header.h"
#include "../../components/layout/Toolbar.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
#include "../../../application/objects/ObjectService.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../domain/models/Object.h"
#include "../../../domain/models/ObjectType.h"

ObjectsList::ObjectsList(
    ObjectService &objectService,
    ObjectTypeService &objectTypeService,
    LocalizationService &localization,
    QWidget *parent
)
    : QWidget(parent),
      objectService_(objectService),
      objectTypeService_(objectTypeService),
      localization_(localization),
      objectList_(new ContentList<Object>(localization_, this))
{
    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new Header(this);
    header->setTitle(localization_.text(QStringLiteral("objects")));
    header->setDescription(localization_.text(QStringLiteral("objects.description")));

    auto *createButton = new QPushButton(localization_.text(QStringLiteral("objects.create.title")), header);
    header->addAction(createButton);

    connect(
        createButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            ObjectEditorDialog dialog(objectService_, objectTypeService_, localization_, this);

            if (dialog.exec() == QDialog::Accepted)
                reload();
        }
    );

    objectList_->setEmptyState(QString(), localization_.text(QStringLiteral("objects.empty.description")));
    
    auto *toolbar = new Toolbar(this);
    toolbar->setSearchVisible(true);
    toolbar->setSortVisible(true);
    toolbar->setSortOptions({
        {QStringLiteral("name"), localization_.text(QStringLiteral("common.label.name"))},
        {QStringLiteral("deadline"), localization_.text(QStringLiteral("objects.deadline"))},
        {QStringLiteral("progress"), localization_.text(QStringLiteral("common.label.progress"))}
    });
    toolbar->setViewSwitcherVisible(true);
    toolbar->setViewModeTooltips(
        localization_.text(QStringLiteral("toolbar.view.single_column")),
        localization_.text(QStringLiteral("toolbar.view.two_columns")),
        localization_.text(QStringLiteral("toolbar.view.table"))
    );
    toolbar->setResultCountVisible(true);
    toolbar->setResultCountFormat(localization_.text(QStringLiteral("toolbar.results_count")));

    objectList_->setSortCriteria(
    {
        {
            QStringLiteral("name"),
            [](const Object &left, const Object &right)
            {
                return left.name < right.name;
            }
        },
        {
            QStringLiteral("deadline"),
            [](const Object &left, const Object &right)
            {
                if (left.deadlineAt.has_value() != right.deadlineAt.has_value())
                    return left.deadlineAt.has_value();

                if (!left.deadlineAt.has_value())
                    return false;

                return left.deadlineAt.value() < right.deadlineAt.value();
            }
        },
        {
            QStringLiteral("progress"),
            [](const Object &left, const Object &right)
            {
                if (left.progress.has_value() != right.progress.has_value())
                    return left.progress.has_value();

                if (!left.progress.has_value())
                    return false;

                return left.progress.value() < right.progress.value();
            }
        }
    });

    objectList_->setRowActivatedHandler(
        [this](const Object &object)
        {
            emit objectOpenRequested(object.id);
        }
    );
    objectList_->connectToolbar(toolbar);

    layout->addWidget(header);
    layout->addWidget(toolbar);
    layout->addWidget(objectList_, 1);

    objectList_->setRetryHandler(
        [this]()
        {
            reload();
        }
    );

    reload();
}

void ObjectsList::reload()
{
    objectList_->showLoading();

    try
    {
        const std::vector<Object> objects = objectService_.getAllActiveObjects();
        const std::vector<ObjectType> objectTypes = objectTypeService_.getAllObjectTypes();

        QHash<qint64, ObjectType> objectTypesById;

        for (const ObjectType &objectType : objectTypes)
            objectTypesById.insert(objectType.id, objectType);

        objectList_->setTableColumns({
            {
                QStringLiteral("name"),
                localization_.text(QStringLiteral("common.label.name")),
                [](const Object &object) -> QWidget *
                {
                    return new QLabel(QString::fromStdString(object.name));
                }
            },
            {
                QStringLiteral("type"),
                localization_.text(QStringLiteral("objects.type")),
                [this, objectTypesById](const Object &object) -> QWidget *
                {
                    QString typeName;

                    if (object.objectTypeId.has_value())
                    {
                        const auto iterator = objectTypesById.constFind(object.objectTypeId.value());

                        if (iterator != objectTypesById.cend())
                            typeName = QString::fromStdString(iterator.value().name);
                    }

                    return new QLabel(typeName);
                }
            },
            {
                QStringLiteral("progress"),
                localization_.text(QStringLiteral("common.label.progress")),
                [](const Object &object) -> QWidget *
                {
                    const QString value = object.progress.has_value()
                        ? QString::number(qRound(object.progress.value())) + QStringLiteral("%")
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("deadline"),
                localization_.text(QStringLiteral("objects.deadline")),
                [](const Object &object) -> QWidget *
                {
                    const QString value = object.deadlineAt.has_value()
                        ? QString::fromStdString(object.deadlineAt.value())
                        : QString();

                    return new QLabel(value);
                }
            },
            {
                QStringLiteral("actions"),
                QString(),
                [this](const Object &object) -> QWidget *
                {
                    return createActions(object);
                }
            }
        });

        objectList_->setItems(
            objects,
            [this, objectTypesById](const Object &object)
            {
                QStringList searchValues;

                searchValues.append(QString::fromStdString(object.name));

                if (object.description.has_value())
                    searchValues.append(QString::fromStdString(object.description.value()));

                if (object.objectTypeId.has_value())
                {
                    const auto iterator = objectTypesById.constFind(object.objectTypeId.value());

                    if (iterator != objectTypesById.cend())
                        searchValues.append(QString::fromUtf8(iterator.value().name.c_str()));
                }

                if (object.deadlineAt.has_value())
                    searchValues.append(QString::fromStdString(object.deadlineAt.value()));

                return searchValues.join(QLatin1Char(' '));
            },
            [this, objectTypesById](const Object &object) -> QWidget *
            {
                auto *item = new EntityCard(localization_, objectList_);
                item->setTitle(QString::fromUtf8(object.name.c_str()));

                item->setOpenAction(
                    [this, object]()
                    {
                        emit objectOpenRequested(object.id);
                    }
                );

                item->addAction(createActions(object));

                QList<MetadataItem> metadataItems;

                const QList<MetadataMode> compactAndFullModes = {
                    MetadataMode::Compact,
                    MetadataMode::Full
                };

                if (object.objectTypeId.has_value())
                {
                    const auto typeIterator = objectTypesById.constFind(object.objectTypeId.value());

                    if (typeIterator != objectTypesById.cend())
                    {
                        metadataItems.append({
                            MetadataType::ObjectType,
                            localization_.text(QStringLiteral("objects.type")),
                            typeIterator.value(),
                            compactAndFullModes
                        });
                    }
                }

                if (object.progress.has_value())
                {
                    metadataItems.append({
                        MetadataType::Progress,
                        localization_.text(QStringLiteral("common.label.progress")),
                        object.progress.value(),
                        compactAndFullModes
                    });

                    item->setProgress(qRound(object.progress.value()));
                }

                if (object.deadlineAt.has_value())
                {
                    const QDate deadline = QDate::fromString(QString::fromUtf8(object.deadlineAt->c_str()), Qt::ISODate);

                    if (deadline.isValid())
                    {
                        metadataItems.append({
                            MetadataType::Deadline,
                            localization_.text(QStringLiteral("objects.deadline")),
                            deadline,
                            compactAndFullModes
                        });
                    }
                }

                auto *metadataView = new MetadataView(item);
                metadataView->setMode(MetadataMode::Compact);
                metadataView->setItems(metadataItems);

                item->setMetadataView(metadataView);

                return item;
            }
        );
    }
    catch (const std::exception &)
    {
        objectList_->showError();
    }
}


void ObjectsList::editObject(const Object &object)
{
    ObjectEditorDialog dialog(objectService_, objectTypeService_, localization_, this, object);

    if (dialog.exec() == QDialog::Accepted)
        reload();
}

QWidget *ObjectsList::createActions(const Object &object)
{
    auto *container = new QWidget();
    auto *actionsLayout = new QHBoxLayout(container);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(CreatorMetrics::SpacingSmall);
    auto *editButton = new QPushButton(localization_.text(QStringLiteral("common.action.edit")), container);
    actionsLayout->addWidget(editButton);

    connect(
        editButton,
        &QPushButton::clicked,
        this,
        [this, object]()
        {
            editObject(object);
        }
    );

    return container;
}