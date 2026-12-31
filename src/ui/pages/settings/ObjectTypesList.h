#pragma once

#include <QWidget>

#include <cstdint>
#include <unordered_map>

#include "../../../domain/models/ObjectType.h"

template <typename T>
class ContentList;
class LocalizationService;
class ObjectTypeService;

class ObjectTypesList final : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectTypesList(
        ObjectTypeService &objectTypeService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void reload();

private:
    ObjectTypeService &objectTypeService_;
    LocalizationService &localization_;
    ContentList<ObjectType> *objectTypesList_;
    std::unordered_map<std::int64_t, ObjectType> editedObjectTypes_;
};