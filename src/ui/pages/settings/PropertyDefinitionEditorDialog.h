#pragma once

#include <optional>
#include <vector>

#include "../../components/forms/EditorDialog.h"
#include "../../../domain/models/PropertyDefinition.h"
#include "../../../domain/models/PropertyEntityReferenceSettings.h"
#include "../../../domain/models/PropertyOption.h"
#include "../../../domain/models/PropertyTextSettings.h"

class LocalizationService;
class PropertyDefinitionService;

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QWidget;

class PropertyDefinitionEditorDialog final : public EditorDialog
{
    Q_OBJECT

public:
    explicit PropertyDefinitionEditorDialog(
        PropertyDefinitionService &propertyDefinitionService,
        LocalizationService &localization,
        QWidget *parent = nullptr,
        std::optional<PropertyDefinition> definition = std::nullopt
    );

protected:
    bool applyChanges() override;

private:
    void loadDefinition();
    void updateValueTypeFields();

    std::optional<std::string> collectDefaultValue() const;
    std::vector<PropertyOption> collectOptions() const;

    PropertyDefinitionService &propertyDefinitionService_;
    LocalizationService &localization_;

    std::int64_t propertyId_ = 0;

    QLineEdit *nameEdit_;
    QPlainTextEdit *descriptionEdit_;

    QComboBox *valueTypeCombo_;

    QCheckBox *multipleCheck_;
    QCheckBox *requiredCheck_;
    QCheckBox *enabledCheck_;
    QCheckBox *showOnCardCheck_;

    QPlainTextEdit *defaultValueEdit_;
    QPlainTextEdit *optionsEdit_;

    QLineEdit *minLengthEdit_;
    QLineEdit *maxLengthEdit_;

    QLineEdit *targetEntityTypeEdit_;

    QWidget *textSettingsContainer_;
    QWidget *entityReferenceSettingsContainer_;
};