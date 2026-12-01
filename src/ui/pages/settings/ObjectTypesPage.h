#pragma once

#include <QWidget>

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "PropertyDefinitionEditorDialog.h"
#include "../../../domain/models/ObjectType.h"
#include "../../../domain/models/PropertyDefinition.h"

class EntityList;
class LocalizationService;
class ObjectTypeService;
class PropertyDefinitionService;

class ObjectTypesPage final : public QWidget
{
    Q_OBJECT

public:
    explicit ObjectTypesPage(
        ObjectTypeService &objectTypeService,
        PropertyDefinitionService &propertyDefinitionService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void reload();

private:
    QString propertyValueTypeText(PropertyValueType valueType) const;

    ObjectTypeService &objectTypeService_;
    PropertyDefinitionService &propertyDefinitionService_;
    LocalizationService &localization_;

    EntityList *objectTypesList_;

    std::unordered_map<std::int64_t, ObjectType> editedObjectTypes_;
    std::unordered_map<std::int64_t, std::vector<PropertyDefinitionEditorDraft>> editedProperties_;
    std::unordered_map<std::int64_t, std::vector<std::int64_t>> deletedPropertyIds_;
};