#include "ObjectDetailsPage.h"

#include <QDate>
#include <QtMath>
#include <QProgressBar>
#include <QPushButton>

#include <exception>

#include "../../components/entity/MetadataView.h"
#include "../../components/layout/Header.h"
#include "../../components/states/StateWidget.h"
#include "../../localization/LocalizationService.h"
#include "../../../application/objects/ObjectService.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../domain/models/Object.h"
#include "../../../domain/models/ObjectType.h"

ObjectDetailsPage::ObjectDetailsPage(
    ObjectService &objectService,
    ObjectTypeService &objectTypeService,
    LocalizationService &localization,
    QWidget *parent
)
    : EntityDetails(parent),
      objectService_(objectService),
      objectTypeService_(objectTypeService),
      localization_(localization),
      header_(new Header(this)),
      stateWidget_(new StateWidget(this)),
      metadataView_(new MetadataView(this)),
      progressBar_(new QProgressBar(this))
{
    auto *backButton = new QPushButton(localization_.text(QStringLiteral("common.action.back")), this);

    setNavigationWidget(backButton);
    setHeaderWidget(header_);
    setStateWidget(stateWidget_);
    
    metadataView_->setMode(MetadataMode::Full);
    addContentWidget(metadataView_);

    progressBar_->setRange(0, 100);
    progressBar_->setTextVisible(false);
    setSummaryWidget(progressBar_);
    
    setSummaryVisible(false);
    setHeaderVisible(false);
    setStateVisible(false);

    connect(
        backButton,
        &QPushButton::clicked,
        this,
        &ObjectDetailsPage::backRequested
    );
}

void ObjectDetailsPage::openObject(std::int64_t objectId)
{
    setHeaderVisible(false);
    setStateVisible(false);
    setSummaryVisible(false);
    metadataView_->setItems({});

    try
    {
        const auto object = objectService_.getObjectByID(objectId);

        if (!object.has_value())
        {
            showError();
            return;
        }

        header_->setTitle(QString::fromUtf8(object->name.c_str()));

        QList<MetadataItem> metadataItems;

        const QList<MetadataMode> fullMode = { MetadataMode::Full };
        const QList<MetadataMode> compactAndFullModes = { MetadataMode::Compact, MetadataMode::Full };
    
        if (object->objectTypeId.has_value())
        {
            const auto objectType = objectTypeService_.getObjectTypeByID(object->objectTypeId.value());

            if (objectType.has_value())
            {
                metadataItems.append({
                    MetadataType::ObjectType,
                    localization_.text(QStringLiteral("objects.type")),
                    objectType.value(),
                    compactAndFullModes
                });
            }
        }

        if (object->description.has_value())
        {
            const QString description = QString::fromUtf8(object->description->c_str());

            if (!description.isEmpty())
            {
                metadataItems.append({
                    MetadataType::Description,
                    localization_.text(QStringLiteral("common.label.description")),
                    description,
                    fullMode
                });
            }
        }

        if (object->deadlineAt.has_value())
        {
            const QDate deadline = QDate::fromString(QString::fromUtf8(object->deadlineAt->c_str()), Qt::ISODate);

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

        if (object->progress.has_value())
        {
            metadataItems.append({
                MetadataType::Progress,
                localization_.text(QStringLiteral("common.label.progress")),
                object->progress.value(),
                compactAndFullModes
            });

            progressBar_->setValue(qRound(object->progress.value()));
            setSummaryVisible(true);
        }

        metadataView_->setItems(metadataItems);
        setHeaderVisible(true);  
    }
    catch (const std::exception &)
    {
        showError();
    }
}

void ObjectDetailsPage::showError()
{
    stateWidget_->setTitle(localization_.text(QStringLiteral("common.state.error.title")));
    stateWidget_->setDescription(localization_.text(QStringLiteral("common.state.error.load")));

    setStateVisible(true);
}