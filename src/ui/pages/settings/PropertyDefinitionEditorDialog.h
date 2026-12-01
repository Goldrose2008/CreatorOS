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

struct PropertyDefinitionEditorDraft
{
    PropertyDefinition definition;

    std::optional<PropertyTextSettings> textSettings;
    std::optional<PropertyEntityReferenceSettings> entityReferenceSettings;

    std::vector<PropertyOption> options;
};

class PropertyDefinitionEditorDialog final : public EditorDialog
{
    Q_OBJECT

public:
    enum class SaveMode
    {
        Immediate,
        Draft
    };
    explicit PropertyDefinitionEditorDialog(
        PropertyDefinitionService &propertyDefinitionService,
        LocalizationService &localization,
        QWidget *parent = nullptr,
        std::optional<PropertyDefinition> definition = std::nullopt,
        PropertyDefinitionScope scope = PropertyDefinitionScope::Common,
        std::optional<std::int64_t> objectTypeId = std::nullopt,
        SaveMode saveMode = SaveMode::Immediate,
        std::optional<PropertyDefinitionEditorDraft> initialDraft = std::nullopt
    );

    const std::optional<PropertyDefinitionEditorDraft> &draft() const;

protected:
    bool applyChanges() override;

private:
    void loadDefinition();
    void loadDraft(const PropertyDefinitionEditorDraft &draft);
    void updateValueTypeFields();
    bool collectDraft(PropertyDefinitionEditorDraft &draft);

    std::optional<std::string> collectDefaultValue() const;
    std::vector<PropertyOption> collectOptions() const;

    PropertyDefinitionService &propertyDefinitionService_;
    LocalizationService &localization_;

    PropertyDefinitionScope scope_;
    std::optional<std::int64_t> objectTypeId_;
    SaveMode saveMode_;

    std::optional<PropertyDefinitionEditorDraft> draft_;
    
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