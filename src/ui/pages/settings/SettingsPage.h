#pragma once

#include <QWidget>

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
    EntityList *propertiesList_;
    PropertyDefinitionService &propertyDefinitionService_;    
};