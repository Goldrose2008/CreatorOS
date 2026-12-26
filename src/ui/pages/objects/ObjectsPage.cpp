
#include "ObjectsPage.h"

#include <QDate>
#include <QHash>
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
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"
#include "../../../application/objects/ObjectService.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../domain/models/Object.h"
#include "../../../domain/models/ObjectType.h"

ObjectsPage::ObjectsPage(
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
    layout->addWidget(header);
    layout->addWidget(objectList_, 1);

    connect(
        objectList_,
        objectList_->setRetryHandler(
            [this]()
            {
                reload();
            }
        );
        this,
        &ObjectsPage::reload
    );

    reload();
}

void ObjectsPage::reload()
{
    objectList_->showLoading();

    try
    {
        const std::vector<Object> objects = objectService_.getAllActiveObjects();
        const std::vector<ObjectType> objectTypes = objectTypeService_.getAllObjectTypes();

        QHash<qint64, ObjectType> objectTypesById;

        for (const ObjectType &objectType : objectTypes)
            objectTypesById.insert(objectType.id, objectType);

        objectList_->setItems(
            objects,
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
    }
    catch (const std::exception &)
    {
        objectList_->showError();
    }
}
