
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "../../components/forms/EditorDialog.h"
#include "../../../domain/models/Object.h"
#include "../../../domain/models/PropertyValue.h"

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QCheckBox;
class QDateEdit;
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

    std::vector<PropertyValue> propertyValues_;
};
