
#pragma once

#include <QWidget>
#include <QString>
#include <cstdint>

class QWidget;

template <typename T> 
class ContentList;
class LocalizationService;
class ObjectService;
class ObjectTypeService;
struct Object;

class ObjectsList final : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectsList(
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

    void editObject(const Object &object);
    QWidget *createActions(const Object &object);
};