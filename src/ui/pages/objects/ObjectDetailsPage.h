#pragma once

#include <cstdint>

#include "../../components/entity/EntityDetails.h"

class Header;
class StateWidget;
class ObjectService;
class LocalizationService;

class ObjectDetailsPage final : public EntityDetails
{
    Q_OBJECT

public:
    explicit ObjectDetailsPage(
        ObjectService &objectService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void openObject(std::int64_t objectId);

signals:
    void backRequested();

private:
    void showError();

    ObjectService &objectService_;
    LocalizationService &localization_;

    Header *header_;
    StateWidget *stateWidget_;
};