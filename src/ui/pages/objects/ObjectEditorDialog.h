
#pragma once

#include <QHash>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../components/forms/EditorDialog.h"
#include "../../../domain/models/Object.h"
#include "../../../domain/models/PropertyDefinition.h"
#include "../../../domain/models/PropertyValue.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QScrollArea;
class QVBoxLayout;
class QWidget;

class ObjectService;
class ObjectTypeService;
class PropertyDefinitionService;
class PropertyValueService;
class LocalizationService;

class ObjectEditorDialog final : public EditorDialog
{
    Q_OBJECT

public:
    explicit ObjectEditorDialog(
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        PropertyDefinitionService &propertyDefinitionService,
        PropertyValueService &propertyValueService,
        LocalizationService &localization,
        QWidget *parent = nullptr,
        std::optional<Object> object = std::nullopt
    );

protected:
    bool applyChanges() override;

private:
    ObjectService &objectService_;
    ObjectTypeService &objectTypeService_;
    PropertyDefinitionService &propertyDefinitionService_;
    PropertyValueService &propertyValueService_;
    LocalizationService &localization_;

    std::int64_t objectId_;

    QComboBox *objectTypeCombo_;
    QLineEdit *nameEdit_;
    QPlainTextEdit *descriptionEdit_;
    QCheckBox *deadlineCheck_;
    QDateEdit *deadlineEdit_;
    
    QWidget *propertiesContainer_;
    QVBoxLayout *propertiesLayout_;
    QHash<qint64, QWidget*> propertyEditors_;
    std::vector<PropertyDefinition> currentPropertyDefinitions_;
    std::vector<PropertyValue> propertyValues_;

    void rebuildPropertyEditors();
    void loadPropertyDefinitions();
    void createPropertyEditor(const PropertyDefinition &definition);
    void collectPropertyValues();

    QWidget *createSingleValueEditor(const PropertyDefinition &definition);
    QWidget *createMultipleValueEditor(const PropertyDefinition &definition);
    void addMultipleValueRow(const PropertyDefinition &definition, QWidget *container);

    std::optional<std::string> getSingleValueEditorValue(const PropertyDefinition &definition, QWidget *editor) const;
    void setSingleValueEditorValue(const PropertyDefinition &definition, QWidget *editor, const std::optional<std::string> &value);
    std::optional<std::string> getPropertyEditorValue(const PropertyDefinition &definition) const;
    void setPropertyEditorValue(const PropertyDefinition &definition, const std::optional<std::string> &value);
};
