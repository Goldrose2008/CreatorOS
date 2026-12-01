
#include "PropertyDefinitionEditorDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

#include <exception>
#include <stdexcept>
#include <utility>

#include "../../components/forms/FormField.h"
#include "../../localization/LocalizationService.h"
#include "../../../application/properties/PropertyDefinitionService.h"

PropertyDefinitionEditorDialog::PropertyDefinitionEditorDialog(
    PropertyDefinitionService &propertyDefinitionService,
    LocalizationService &localization,
    QWidget *parent,
    std::optional<PropertyDefinition> definition,
    PropertyDefinitionScope scope,
    std::optional<std::int64_t> objectTypeId,
    SaveMode saveMode,
    std::optional<PropertyDefinitionEditorDraft> initialDraft
)
    : EditorDialog(
        definition.has_value() ? Mode::Edit : Mode::Create,
        definition.has_value() ? localization.text(QStringLiteral("property.edit.title")) : localization.text(QStringLiteral("property.create.title")),
        localization.text(QStringLiteral("common.action.save")),
        localization.text(QStringLiteral("common.action.cancel")),
        parent
    ),
      propertyDefinitionService_(propertyDefinitionService),
      localization_(localization),
      scope_(definition.has_value() ? definition->scope : scope),
      objectTypeId_(definition.has_value() ? definition->objectTypeId : objectTypeId),
      saveMode_(saveMode),
      propertyId_(definition.has_value() ? definition->id : 0),
      nameEdit_(new QLineEdit(this)),
      descriptionEdit_(new QPlainTextEdit(this)),
      valueTypeCombo_(new QComboBox(this)),
      multipleCheck_(new QCheckBox(localization_.text(QStringLiteral("property.multiple")), this)),
      requiredCheck_(new QCheckBox(localization_.text(QStringLiteral("property.field.required")), this)),
      enabledCheck_(new QCheckBox(localization_.text(QStringLiteral("property.field.enabled")), this)),
      showOnCardCheck_(new QCheckBox(localization_.text(QStringLiteral("property.field.show_on_card")), this)),
      defaultValueEdit_(new QPlainTextEdit(this)),
      optionsEdit_(new QPlainTextEdit(this)),
      minLengthEdit_(new QLineEdit(this)),
      maxLengthEdit_(new QLineEdit(this)),
      targetEntityTypeEdit_(new QLineEdit(this)),
      textSettingsContainer_(new QWidget(this)),
      entityReferenceSettingsContainer_(new QWidget(this))
{
    resize(620, 760);

    auto *formLayout = contentLayout();
    auto *nameField = new FormField(this);
    nameField->setLabel(localization_.text(QStringLiteral("common.label.name")));
    nameField->setField(nameEdit_);
    formLayout->addWidget(nameField);

    auto *descriptionField = new FormField(this);
    descriptionField->setLabel(localization_.text(QStringLiteral("common.label.description")));
    descriptionField->setField(descriptionEdit_);
    descriptionEdit_->setMinimumHeight(70);
    formLayout->addWidget(descriptionField);

    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.text")), static_cast<int>(PropertyValueType::Text));
    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.number")), static_cast<int>(PropertyValueType::Number));
    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.boolean")), static_cast<int>(PropertyValueType::Boolean));
    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.date")), static_cast<int>(PropertyValueType::Date));
    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.datetime")), static_cast<int>(PropertyValueType::DateTime));
    valueTypeCombo_->addItem(localization_.text(QStringLiteral("property.type.entity_reference")), static_cast<int>(PropertyValueType::EntityReference));

    auto *valueTypeField = new FormField(this);
    valueTypeField->setLabel(localization_.text(QStringLiteral("property.field.value_type")));
    valueTypeField->setField(valueTypeCombo_);
    formLayout->addWidget(valueTypeField);
    formLayout->addWidget(multipleCheck_);
    formLayout->addWidget(requiredCheck_);

    auto *defaultValueField = new FormField(this);
    defaultValueField->setLabel(localization_.text(QStringLiteral("property.field.default_value")));
    defaultValueField->setDescription(localization_.text(QStringLiteral("property.field.default_value.description")));
    defaultValueField->setField(defaultValueEdit_);
    defaultValueEdit_->setMinimumHeight(65);
    formLayout->addWidget(defaultValueField);

    auto *optionsField = new FormField(this);
    optionsField->setLabel(localization_.text(QStringLiteral("property.field.options")));
    optionsField->setDescription(localization_.text(QStringLiteral("property.field.options.description")));
    optionsField->setField(optionsEdit_);
    optionsEdit_->setMinimumHeight(90);
    formLayout->addWidget(optionsField);

    auto *textSettingsLayout = new QFormLayout(textSettingsContainer_);
    textSettingsLayout->setContentsMargins(0, 0, 0, 0);
    textSettingsLayout->addRow(localization_.text(QStringLiteral("property.field.min_length")), minLengthEdit_);
    textSettingsLayout->addRow(localization_.text(QStringLiteral("property.field.max_length")), maxLengthEdit_);
    formLayout->addWidget(textSettingsContainer_);

    auto *entityReferenceLayout = new QFormLayout(entityReferenceSettingsContainer_);
    entityReferenceLayout->setContentsMargins(0, 0, 0, 0);
    entityReferenceLayout->addRow(localization_.text(QStringLiteral("property.field.target_entity_type")), targetEntityTypeEdit_);

    formLayout->addWidget(entityReferenceSettingsContainer_);
    formLayout->addWidget(enabledCheck_);
    formLayout->addWidget(showOnCardCheck_);

    connect(
        valueTypeCombo_,
        qOverload<int>(&QComboBox::currentIndexChanged),
        this,
        [this](int)
        {
            updateValueTypeFields();
        }
    );

    if (definition.has_value())
    {
        loadDefinition();
    }
    else
    {
        enabledCheck_->setChecked(true);
        showOnCardCheck_->setChecked(false);
        updateValueTypeFields();
    }

    if (initialDraft.has_value())
        loadDraft(initialDraft.value());
}

void PropertyDefinitionEditorDialog::loadDefinition()
{
    const auto definition = propertyDefinitionService_.getPropertyDefinitionByID(propertyId_);

    if (!definition.has_value())
        throw std::runtime_error("Property definition was not found.");

    nameEdit_->setText(QString::fromStdString(definition->name));

    if (definition->description.has_value())
        descriptionEdit_->setPlainText(QString::fromStdString(definition->description.value()));

    const int typeIndex = valueTypeCombo_->findData(static_cast<int>(definition->valueType));

    if (typeIndex >= 0)
        valueTypeCombo_->setCurrentIndex(typeIndex);

    multipleCheck_->setChecked(definition->isMultiple);
    requiredCheck_->setChecked(definition->isRequired);
    enabledCheck_->setChecked(definition->isEnabled);
    showOnCardCheck_->setChecked(definition->showOnCard);

    if (definition->defaultValue.has_value())
        defaultValueEdit_->setPlainText(QString::fromStdString(definition->defaultValue.value()));

    const auto textSettings = propertyDefinitionService_.getTextSettings(propertyId_);

    if (textSettings.has_value())
    {
        if (textSettings->minLength.has_value())
            minLengthEdit_->setText(QString::number(textSettings->minLength.value()));

        if (textSettings->maxLength.has_value())
            maxLengthEdit_->setText(QString::number(textSettings->maxLength.value()));
    }

    const auto entityReferenceSettings = propertyDefinitionService_.getEntityReferenceSettings(propertyId_);

    if (entityReferenceSettings.has_value())
    {
        targetEntityTypeEdit_->setText(QString::fromStdString(entityReferenceSettings->targetEntityType));
        // Изменение целевого типа может сделать ранее сохранённые
        // ссылки на сущности некорректными.
        targetEntityTypeEdit_->setEnabled(false);
    }
    const auto options = propertyDefinitionService_.getOptions(propertyId_);
    QStringList optionLines;

    for (const PropertyOption &option : options)
        optionLines.append(QString::fromStdString(option.value));

    optionsEdit_->setPlainText(optionLines.join(QStringLiteral("\n")));

    // Пока не реализованы правила преобразования сохранённых значений,
    // тип уже существующего свойства менять нельзя.
    valueTypeCombo_->setEnabled(false);

    updateValueTypeFields();
}

void PropertyDefinitionEditorDialog::loadDraft(const PropertyDefinitionEditorDraft &draft)
{
    const PropertyDefinition &definition = draft.definition;
    propertyId_ = definition.id;
    scope_ = definition.scope;
    objectTypeId_ = definition.objectTypeId;
    nameEdit_->setText(QString::fromStdString(definition.name));

    if (definition.description.has_value())
        descriptionEdit_->setPlainText(QString::fromStdString(definition.description.value()));
    else
        descriptionEdit_->clear();

    const int typeIndex = valueTypeCombo_->findData(static_cast<int>(definition.valueType));

    if (typeIndex >= 0)
        valueTypeCombo_->setCurrentIndex(typeIndex);

    multipleCheck_->setChecked(definition.isMultiple);
    requiredCheck_->setChecked(definition.isRequired);
    enabledCheck_->setChecked(definition.isEnabled);
    showOnCardCheck_->setChecked(definition.showOnCard);

    if (definition.defaultValue.has_value())
        defaultValueEdit_->setPlainText(QString::fromStdString(definition.defaultValue.value()));
    else
        defaultValueEdit_->clear();

    if (draft.textSettings.has_value())
    {
        if (draft.textSettings->minLength.has_value())
            minLengthEdit_->setText(QString::number(draft.textSettings->minLength.value()));
        else
            minLengthEdit_->clear();

        if (draft.textSettings->maxLength.has_value())
            maxLengthEdit_->setText(QString::number(draft.textSettings->maxLength.value()));
        else
            maxLengthEdit_->clear();
    }
    else
    {
        minLengthEdit_->clear();
        maxLengthEdit_->clear();
    }

    if (draft.entityReferenceSettings.has_value())
        targetEntityTypeEdit_->setText(QString::fromStdString(draft.entityReferenceSettings->targetEntityType));
    else
        targetEntityTypeEdit_->clear();

    QStringList optionLines;

    for (const PropertyOption &option : draft.options)
        optionLines.append(QString::fromStdString(option.value));

    optionsEdit_->setPlainText(optionLines.join(QStringLiteral("\n")));
    // Тип существующего свойства менять нельзя.
    valueTypeCombo_->setEnabled(propertyId_ <= 0);
    // Целевой тип уже сохранённого EntityReference менять нельзя.
    targetEntityTypeEdit_->setEnabled(propertyId_ <= 0);

    updateValueTypeFields();
}

void PropertyDefinitionEditorDialog::updateValueTypeFields()
{
    const auto valueType = static_cast<PropertyValueType>(valueTypeCombo_->currentData().toInt());
    textSettingsContainer_->setVisible(valueType == PropertyValueType::Text);
    entityReferenceSettingsContainer_->setVisible(valueType == PropertyValueType::EntityReference);
}

const std::optional<PropertyDefinitionEditorDraft> &PropertyDefinitionEditorDialog::draft() const
{
    return draft_;
}

std::optional<std::string> PropertyDefinitionEditorDialog::collectDefaultValue() const
{
    const QString value = defaultValueEdit_->toPlainText().trimmed();

    if (value.isEmpty())
        return std::nullopt;

    return value.toStdString();
}

std::vector<PropertyOption> PropertyDefinitionEditorDialog::collectOptions() const
{
    std::vector<PropertyOption> options;

    const QStringList lines = optionsEdit_->toPlainText().split('\n', Qt::SkipEmptyParts);

    for (const QString &line : lines)
    {
        const QString value = line.trimmed();

        if (value.isEmpty())
            continue;

        const QByteArray wrappedJson = QByteArray("[") + value.toUtf8() + QByteArray("]");
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(wrappedJson, &parseError);

        if (parseError.error != QJsonParseError::NoError || !document.isArray() || document.array().size() != 1)
            throw std::invalid_argument("Each property option must be one valid JSON scalar.");

        PropertyOption option;
        option.value = value.toStdString();
        options.push_back(option);
    }

    return options;
}

bool PropertyDefinitionEditorDialog::collectDraft(PropertyDefinitionEditorDraft &draft)
{
    PropertyDefinition sourceDefinition;

    sourceDefinition.id = propertyId_;
    sourceDefinition.scope = scope_;
    sourceDefinition.objectTypeId = objectTypeId_;
    sourceDefinition.name = nameEdit_->text().toStdString();
    const QString description = descriptionEdit_->toPlainText();

    if (!description.trimmed().isEmpty())
        sourceDefinition.description = description.toStdString();
    else
        sourceDefinition.description = std::nullopt;

    sourceDefinition.valueType = static_cast<PropertyValueType>(valueTypeCombo_->currentData().toInt());
    sourceDefinition.isMultiple = multipleCheck_->isChecked();
    sourceDefinition.isRequired = requiredCheck_->isChecked();
    sourceDefinition.defaultValue = collectDefaultValue();
    sourceDefinition.isEnabled = enabledCheck_->isChecked();
    sourceDefinition.showOnCard = showOnCardCheck_->isChecked();

    if (!propertyDefinitionService_.isPropertyNameValid(sourceDefinition.name, sourceDefinition.scope,
        sourceDefinition.objectTypeId, propertyId_ > 0 ? std::optional<std::int64_t>(propertyId_) : std::nullopt))
    {
        QMessageBox::warning(this,
            localization_.text(QStringLiteral("common.state.error.title")),
            localization_.text(QStringLiteral("property.save.error"))
        );

        return false;
    }

    std::optional<PropertyTextSettings> textSettings;
    std::optional<PropertyEntityReferenceSettings> entityReferenceSettings;

    if (sourceDefinition.valueType == PropertyValueType::Text)
    {
        PropertyTextSettings settings;
        settings.propertyId = propertyId_;
        bool minValid = true;
        bool maxValid = true;
        const QString minText = minLengthEdit_->text().trimmed();
        const QString maxText = maxLengthEdit_->text().trimmed();

        if (!minText.isEmpty())
        {
            const qlonglong value = minText.toLongLong(&minValid);

            if (minValid)
                settings.minLength = value;
        }

        if (!maxText.isEmpty())
        {
            const qlonglong value = maxText.toLongLong(&maxValid);

            if (maxValid)
                settings.maxLength = value;
        }

        if (!minValid || !maxValid)
        {
            QMessageBox::warning(this,
                localization_.text(QStringLiteral("common.state.error.title")),
                localization_.text(QStringLiteral("property.validation.length"))
            );

            return false;
        }

        textSettings = settings;
    }
    else if (sourceDefinition.valueType == PropertyValueType::EntityReference)
    {
        PropertyEntityReferenceSettings settings;
        settings.propertyId = propertyId_;
        settings.targetEntityType = targetEntityTypeEdit_->text().toStdString();
        entityReferenceSettings = settings;
    }

    std::vector<PropertyOption> options = collectOptions();

    if (isEditMode())
    {
        const auto oldOptions = propertyDefinitionService_.getOptions(propertyId_);

        if (!oldOptions.empty())
        {
            bool optionsChanged = oldOptions.size() != options.size();

            if (!optionsChanged)
            {
                for (std::size_t i = 0; i < oldOptions.size(); ++i)
                {
                    if (oldOptions[i].value != options[i].value)
                    {
                        optionsChanged = true;
                        break;
                    }
                }
            }

            if (optionsChanged)
            {
                const auto answer = QMessageBox::warning(this,
                    localization_.text(QStringLiteral("property.options.change.title")),
                    localization_.text(QStringLiteral("property.options.change.description")),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No
                );

                if (answer != QMessageBox::Yes)
                    return false;
            }
        }
    }

    for (PropertyOption &option : options)
        option.propertyId = propertyId_;

    draft.definition = sourceDefinition;
    draft.textSettings = textSettings;
    draft.entityReferenceSettings = entityReferenceSettings;
    draft.options = std::move(options);

    return true;
}

bool PropertyDefinitionEditorDialog::applyChanges()
{
    try
    {
        PropertyDefinitionEditorDraft preparedDraft;

        if (!collectDraft(preparedDraft))
            return false;

        if (saveMode_ == SaveMode::Draft)
        {
            draft_ = std::move(preparedDraft);
            return true;
        }

        if (isEditMode())
        {
            if (!propertyDefinitionService_.updatePropertyDefinition(preparedDraft.definition, preparedDraft.textSettings, preparedDraft.entityReferenceSettings, preparedDraft.options))
            {
                QMessageBox::warning(this,
                    localization_.text(QStringLiteral("common.state.error.title")),
                    localization_.text(QStringLiteral("property.save.error"))
                );

                return false;
            }
        }
        else
        {
            propertyDefinitionService_.createPropertyDefinition(preparedDraft.definition, preparedDraft.textSettings, preparedDraft.entityReferenceSettings, preparedDraft.options);
        }

        return true;
    }
    catch (const std::exception &)
    {
        QMessageBox::warning(this,
            localization_.text(QStringLiteral("common.state.error.title")),
            localization_.text(QStringLiteral("property.save.error"))
        );

        return false;
    }
}