#pragma once

#include <cstdint>

#include "../../components/entity/EntityDetails.h"

class QProgressBar;
class Header;
class LocalizationService;
class MetadataView;
class ObjectService;
class ObjectTypeService;
class StateWidget;

class ObjectDetailsPage final : public EntityDetails
{
    Q_OBJECT

public:
    explicit ObjectDetailsPage(
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void openObject(std::int64_t objectId);

signals:
    void backRequested();

private:
    void showError();

    ObjectService &objectService_;
    ObjectTypeService &objectTypeService_;
    LocalizationService &localization_;

    Header *header_;
    StateWidget *stateWidget_;
    MetadataView *metadataView_;
    QProgressBar *progressBar_;
};