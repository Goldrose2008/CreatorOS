#pragma once

#include <QWidget>

#include "../../../domain/models/PropertyDefinition.h"

class EntityList;
class LocalizationService;
class PropertyDefinitionService;

class SettingsPage final : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(PropertyDefinitionService &propertyDefinitionService, LocalizationService &localization, QWidget *parent = nullptr);
    
    void reload();

private:
    QString propertyValueTypeText(PropertyValueType valueType) const;

    PropertyDefinitionService &propertyDefinitionService_; 
    LocalizationService &localization_;
    EntityList *propertiesList_;
       
};