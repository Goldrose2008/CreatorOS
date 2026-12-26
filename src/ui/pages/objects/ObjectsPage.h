
#pragma once

#include <QWidget>
#include <QString>
#include <cstdint>

class LocalizationService;
class ObjectService;
class ObjectTypeService;
struct Object;

template <typename T> 
class ContentList;

class ObjectsPage final : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectsPage(
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void reload();

signals:
    void objectOpenRequested(std::int64_t objectId);

private:
    ObjectService &objectService_;
    ObjectTypeService &objectTypeService_;
    LocalizationService &localization_;

    ContentList<Object> *objectList_;
};