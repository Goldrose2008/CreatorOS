
#include "ObjectEditorDialog.h"

#include <QComboBox>
#include <QCheckBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDoubleValidator>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonValue>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <exception>
#include <memory>

#include "../../components/forms/FormField.h"
#include "../../localization/LocalizationService.h"
#include "../../../application/objects/ObjectService.h"
#include "../../../application/object_types/ObjectTypeService.h"
#include "../../../application/properties/PropertyDefinitionService.h"
#include "../../../application/properties/PropertyValueService.h"
#include "../../../domain/models/ObjectType.h"

ObjectEditorDialog::ObjectEditorDialog(
    ObjectService &objectService,
    ObjectTypeService &objectTypeService,
    PropertyDefinitionService &propertyDefinitionService,
    PropertyValueService &propertyValueService,
    LocalizationService &localization,
    QWidget *parent,
    std::optional<Object> object
)
    : EditorDialog(
        object.has_value() ? Mode::Edit : Mode::Create,
        object.has_value() ? localization.text(QStringLiteral("common.dialog.edit.title")) : localization.text(QStringLiteral("objects.create.title")),
        localization.text(QStringLiteral("common.action.save")),
        localization.text(QStringLiteral("common.action.cancel")),
        parent
    ),
      objectService_(objectService),
      objectTypeService_(objectTypeService),
      propertyDefinitionService_(propertyDefinitionService),
      propertyValueService_(propertyValueService),
      localization_(localization),
      objectId_(object.has_value() ? object->id : 0),
      objectTypeCombo_(new QComboBox(this)),
      nameEdit_(new QLineEdit(this)),
      descriptionEdit_(new QPlainTextEdit(this)),
      deadlineCheck_(new QCheckBox(this)),
      deadlineEdit_(new QDateEdit(this)),
      propertiesContainer_(new QWidget(this)),
      propertiesLayout_(new QVBoxLayout(propertiesContainer_))
{
    resize(620, 680);

    auto *objectTypeField = new FormField(this);
    objectTypeField->setLabel(localization_.text(QStringLiteral("objects.type")));
    objectTypeField->setField(objectTypeCombo_);

    auto *nameField = new FormField(this);
    nameField->setLabel(localization_.text(QStringLiteral("common.label.name")));
    nameField->setField(nameEdit_);

    auto *descriptionField = new FormField(this);
    descriptionField->setLabel(localization_.text(QStringLiteral("common.label.description")));
    descriptionField->setField(descriptionEdit_);

    auto *deadlineField = new FormField(this);
    deadlineField->setLabel(localization_.text(QStringLiteral("objects.deadline")));
    deadlineField->setField(deadlineEdit_);

    deadlineCheck_->setText(localization_.text(QStringLiteral("objects.deadline.enabled")));
    deadlineEdit_->setCalendarPopup(true);
    deadlineEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));

    const QDate tomorrow = QDate::currentDate().addDays(1);
    deadlineEdit_->setDate(tomorrow);

    contentLayout()->addWidget(objectTypeField);
    contentLayout()->addWidget(nameField);
    contentLayout()->addWidget(descriptionField);
    contentLayout()->addWidget(deadlineCheck_);
    contentLayout()->addWidget(deadlineField);

    propertiesLayout_->setContentsMargins(0, 0, 0, 0);
    propertiesLayout_->setSpacing(8);

    auto *propertiesScrollArea = new QScrollArea(this);
    propertiesScrollArea->setWidgetResizable(true);
    propertiesScrollArea->setFrameShape(QFrame::NoFrame);
    propertiesScrollArea->setWidget(propertiesContainer_);

    contentLayout()->addWidget(propertiesScrollArea);

    const std::vector<ObjectType> objectTypes = objectTypeService_.getAllObjectTypes();

    for (const ObjectType &objectType : objectTypes)
        objectTypeCombo_->addItem(QString::fromUtf8(objectType.name.c_str()), QVariant::fromValue<qlonglong>(objectType.id));

    connect(
        objectTypeCombo_,
        &QComboBox::currentIndexChanged,
        this,
        [this](int)
        {
            QHash<qint64, std::optional<std::string>> commonValues;

            // Сохраняем текущие значения общих свойств перед перестроением формы.
            for (const PropertyDefinition &definition : currentPropertyDefinitions_)
            {
                if (definition.scope != PropertyDefinitionScope::Common)
                    continue;

                commonValues.insert(definition.id, getPropertyEditorValue(definition));
            }

            loadPropertyDefinitions();
            rebuildPropertyEditors();

            // Возвращаем значения общих свойств.
            for (const PropertyDefinition &definition : currentPropertyDefinitions_)
            {
                if (definition.scope != PropertyDefinitionScope::Common)
                    continue;

                if (commonValues.contains(definition.id))
                    setPropertyEditorValue(definition, commonValues.value(definition.id));
            }
        }
    );

    loadPropertyDefinitions();
    rebuildPropertyEditors();

    if (object.has_value())
    {
        nameEdit_->setText(QString::fromUtf8(object->name.c_str()));

        if (object->description.has_value())
            descriptionEdit_->setPlainText(QString::fromUtf8(object->description->c_str()));

        if (object->objectTypeId.has_value())
        {
            const int index = objectTypeCombo_->findData(QVariant::fromValue<qlonglong>(object->objectTypeId.value()));

            if (index >= 0)
                objectTypeCombo_->setCurrentIndex(index);
        }

        if (object->deadlineAt.has_value())
        {
            const QDate date = QDate::fromString(QString::fromUtf8(object->deadlineAt->c_str()), Qt::ISODate);

            if (date.isValid())
                deadlineEdit_->setDate(date);
        }

        const std::vector<PropertyValue> existingValues = propertyValueService_.getPropertyValuesForObject(objectId_);

        for (const PropertyDefinition &definition : currentPropertyDefinitions_)
        {
            const auto valueIterator = std::find_if(
                existingValues.begin(),
                existingValues.end(),
                [&definition](const PropertyValue &value)
                {
                    return value.propertyId == definition.id;
                }
            );

            if (valueIterator != existingValues.end())
                setPropertyEditorValue(definition, valueIterator->value);
        }
    }

    deadlineCheck_->setChecked(true);

    connect(
        deadlineCheck_,
        &QCheckBox::toggled,
        deadlineEdit_,
        &QDateEdit::setEnabled
    );

    deadlineEdit_->setEnabled(deadlineCheck_->isChecked());

    if (objectTypeCombo_->count() == 0)
    {
        setSaveEnabled(false);

        QMessageBox::warning(
            this,
            localization_.text(QStringLiteral("common.state.error.title")),
            localization_.text(QStringLiteral("objects.type.none_available"))
        );
    }
}

bool ObjectEditorDialog::applyChanges()
{
    if (nameEdit_->text().trimmed().isEmpty())
    {
        QMessageBox::warning(
            this,
            localization_.text(QStringLiteral("common.state.error.title")),
            localization_.text(QStringLiteral("common.validation.name_required"))
        );

        nameEdit_->setFocus();
        return false;
    }

    if (objectTypeCombo_->currentIndex() < 0)
        return false;

    Object sourceObject;

    sourceObject.id = objectId_;
    sourceObject.name = nameEdit_->text().toStdString();
    sourceObject.description = descriptionEdit_->toPlainText().toStdString();
    sourceObject.objectTypeId = objectTypeCombo_->currentData().toLongLong();

    if (deadlineCheck_->isChecked())
        sourceObject.deadlineAt = deadlineEdit_->date().toString(Qt::ISODate).toStdString();
    else
        sourceObject.deadlineAt = std::nullopt;

    try
    {
        collectPropertyValues();

        if (isEditMode())
        {
            if (!objectService_.updateObject(sourceObject, propertyValues_))
                return false;
        }
        else
        {
            objectService_.createObject(sourceObject, propertyValues_);
        }

        return true;
    }
    catch (const std::exception &)
    {
        QMessageBox::warning(
            this,
            localization_.text(QStringLiteral("common.state.error.title")),
            localization_.text(QStringLiteral("objects.save.error"))
        );

        return false;
    }
}

void ObjectEditorDialog::loadPropertyDefinitions()
{
    currentPropertyDefinitions_.clear();

    if (objectTypeCombo_->currentIndex() < 0)
        return;

    const std::int64_t objectTypeId = objectTypeCombo_->currentData().toLongLong();
    const std::vector<PropertyDefinition> commonProperties = propertyDefinitionService_.getCommonProperties();
    const std::vector<PropertyDefinition> typeProperties = propertyDefinitionService_.getPropertiesByObjectTypeID(objectTypeId);

    for (const PropertyDefinition &definition : commonProperties)
    {
        if (definition.isEnabled)
            currentPropertyDefinitions_.push_back(definition);
    }

    for (const PropertyDefinition &definition : typeProperties)
    {
        if (definition.isEnabled)
            currentPropertyDefinitions_.push_back(definition);
    }
}

void ObjectEditorDialog::rebuildPropertyEditors()
{
    propertyEditors_.clear();

    while (QLayoutItem *item = propertiesLayout_->takeAt(0))
    {
        QWidget *widget = item->widget();

        if (widget != nullptr)
            delete widget;

        delete item;
    }

    for (const PropertyDefinition &definition : currentPropertyDefinitions_)
        createPropertyEditor(definition);
}

void ObjectEditorDialog::createPropertyEditor(const PropertyDefinition &definition)
{
    QWidget *editor = definition.isMultiple ? createMultipleValueEditor(definition) : createSingleValueEditor(definition);

    if (editor == nullptr)
        return;

    auto *field = new FormField(propertiesContainer_);
    field->setLabel(QString::fromUtf8(definition.name.c_str()));

    if (definition.description.has_value())
        field->setDescription(QString::fromUtf8(definition.description->c_str()));

    field->setField(editor);
    propertiesLayout_->addWidget(field);
    propertyEditors_.insert(definition.id, editor);

    setPropertyEditorValue(definition, definition.defaultValue);
}

void ObjectEditorDialog::collectPropertyValues()
{
    propertyValues_.clear();

    for (const PropertyDefinition &definition : currentPropertyDefinitions_)
    {
        const std::optional<std::string> value = getPropertyEditorValue(definition);

        if (!value.has_value())
            continue;

        PropertyValue propertyValue;
        propertyValue.propertyId = definition.id;
        propertyValue.value = value.value();
        propertyValues_.push_back(std::move(propertyValue));
    }
}

QWidget *ObjectEditorDialog::createSingleValueEditor(const PropertyDefinition &definition)
{
    QWidget *editor = nullptr;

    switch (definition.valueType)
    {
        case PropertyValueType::Text:
        {
            editor = new QLineEdit();
            break;
        }

        case PropertyValueType::Number:
        {
            auto *lineEdit = new QLineEdit();
            auto *validator = new QDoubleValidator(lineEdit);
            validator->setNotation(QDoubleValidator::StandardNotation);
            validator->setLocale(QLocale::c());
            lineEdit->setValidator(validator);
            editor = lineEdit;
            break;
        }

        case PropertyValueType::Boolean:
        {
            auto *checkBox = new QCheckBox();
            checkBox->setTristate(true);
            checkBox->setCheckState(Qt::PartiallyChecked);
            editor = checkBox;
            break;
        }

        case PropertyValueType::Date:
        {
            auto *dateEdit = new QDateEdit();
            dateEdit->setCalendarPopup(true);
            dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
            dateEdit->setDate(QDate::currentDate());
            editor = dateEdit;
            break;
        }

        case PropertyValueType::DateTime:
        {
            auto *dateTimeEdit = new QDateTimeEdit();
            dateTimeEdit->setCalendarPopup(true);
            dateTimeEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            dateTimeEdit->setDateTime(QDateTime::currentDateTime());
            editor = dateTimeEdit;
            break;
        }

        case PropertyValueType::EntityReference:
        {
            auto *lineEdit = new QLineEdit();
            lineEdit->setPlaceholderText(QStringLiteral("UUID"));
            editor = lineEdit;
            break;
        }
    }

    return editor;
}

QWidget *ObjectEditorDialog::createMultipleValueEditor(const PropertyDefinition &definition)
{
    auto *container = new QWidget(propertiesContainer_);
    auto *layout = new QVBoxLayout(container);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *addButton = new QPushButton(QStringLiteral("+ Add value"), container);
    addButton->setProperty("propertyValueAddButton", true);

    connect(
        addButton,
        &QPushButton::clicked,
        container,
        [this, definition, container]()
        {
            addMultipleValueRow(definition, container);
        }
    );

    layout->addWidget(addButton);

    addMultipleValueRow(definition, container);

    return container;
}

void ObjectEditorDialog::addMultipleValueRow(const PropertyDefinition &definition, QWidget *container)
{
    auto *layout = qobject_cast<QVBoxLayout *>(container->layout());

    if (layout == nullptr)
        return;

    auto *row = new QWidget(container);
    auto *rowLayout = new QHBoxLayout(row);

    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(6);

    QWidget *editor = createSingleValueEditor(definition);

    if (editor == nullptr)
    {
        delete row;
        return;
    }

    editor->setParent(row);

    auto *removeButton = new QPushButton(QStringLiteral("×"), row);
    removeButton->setFixedWidth(32);
    removeButton->setToolTip(QStringLiteral("Remove value"));
    rowLayout->addWidget(editor, 1);
    rowLayout->addWidget(removeButton);
    row->setProperty("propertyValueRow", true);

    const int addButtonIndex = layout->count() - 1;
    layout->insertWidget(addButtonIndex, row);

    connect(
        removeButton,
        &QPushButton::clicked,
        row,
        [row, layout]()
        {
            layout->removeWidget(row);
            delete row;
        }
    );
}

std::optional<std::string> ObjectEditorDialog::getSingleValueEditorValue(const PropertyDefinition &definition, QWidget *editor) const
{
    if (editor == nullptr)
        return std::nullopt;

    QJsonValue jsonValue;

    switch (definition.valueType)
    {
        case PropertyValueType::Text:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit == nullptr || lineEdit->text().trimmed().isEmpty())
                return std::nullopt;

            jsonValue = lineEdit->text();
            break;
        }

        case PropertyValueType::Number:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit == nullptr || lineEdit->text().trimmed().isEmpty())
                return std::nullopt;

            bool ok = false;
            const double number = lineEdit->text().toDouble(&ok);

            if (!ok)
                return std::nullopt;

            jsonValue = number;
            break;
        }

        case PropertyValueType::Boolean:
        {
            auto *checkBox = qobject_cast<QCheckBox *>(editor);

            if (checkBox == nullptr || checkBox->checkState() == Qt::PartiallyChecked)
                return std::nullopt;

            jsonValue = checkBox->isChecked();
            break;
        }

        case PropertyValueType::Date:
        {
            auto *dateEdit = qobject_cast<QDateEdit *>(editor);

            if (dateEdit == nullptr)
                return std::nullopt;

            jsonValue = dateEdit->date().toString(Qt::ISODate);
            break;
        }

        case PropertyValueType::DateTime:
        {
            auto *dateTimeEdit = qobject_cast<QDateTimeEdit *>(editor);

            if (dateTimeEdit == nullptr)
                return std::nullopt;

            jsonValue = dateTimeEdit->dateTime().toUTC().toString(Qt::ISODateWithMs);
            break;
        }

        case PropertyValueType::EntityReference:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit == nullptr || lineEdit->text().trimmed().isEmpty())
                return std::nullopt;

            jsonValue = lineEdit->text().trimmed();
            break;
        }
    }

    QJsonArray array;
    array.append(jsonValue);

    const QByteArray serialized = QJsonDocument(array).toJson(QJsonDocument::Compact);

    return serialized.mid(1, serialized.size() - 2).toStdString();
}

void ObjectEditorDialog::setSingleValueEditorValue(const PropertyDefinition &definition, QWidget *editor, const std::optional<std::string> &value)
{
    if (editor == nullptr)
        return;

    if (!value.has_value())
    {
        switch (definition.valueType)
        {
            case PropertyValueType::Text:
            case PropertyValueType::Number:
            case PropertyValueType::EntityReference:
            {
                auto *lineEdit = qobject_cast<QLineEdit *>(editor);

                if (lineEdit != nullptr)
                    lineEdit->clear();

                break;
            }

            case PropertyValueType::Boolean:
            {
                auto *checkBox = qobject_cast<QCheckBox *>(editor);

                if (checkBox != nullptr)
                    checkBox->setCheckState(Qt::PartiallyChecked);

                break;
            }

            case PropertyValueType::Date:
            {
                auto *dateEdit = qobject_cast<QDateEdit *>(editor);

                if (dateEdit != nullptr)
                    dateEdit->setDate(QDate::currentDate());

                break;
            }

            case PropertyValueType::DateTime:
            {
                auto *dateTimeEdit = qobject_cast<QDateTimeEdit *>(editor);

                if (dateTimeEdit != nullptr)
                    dateTimeEdit->setDateTime(QDateTime::currentDateTime());

                break;
            }
        }

        return;
    }

    const QByteArray wrappedJson = QByteArray("[") + QByteArray::fromStdString(value.value()) + QByteArray("]");
    const QJsonDocument document = QJsonDocument::fromJson(wrappedJson);

    if (!document.isArray() || document.array().size() != 1)
        return;

    const QJsonValue jsonValue = document.array().first();

    switch (definition.valueType)
    {
        case PropertyValueType::Text:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit != nullptr && jsonValue.isString())
                lineEdit->setText(jsonValue.toString());

            break;
        }

        case PropertyValueType::Number:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit != nullptr && jsonValue.isDouble())
                lineEdit->setText(QString::number(jsonValue.toDouble(), 'g', 17));

            break;
        }

        case PropertyValueType::Boolean:
        {
            auto *checkBox = qobject_cast<QCheckBox *>(editor);

            if (checkBox != nullptr && jsonValue.isBool())
                checkBox->setCheckState(jsonValue.toBool() ? Qt::Checked : Qt::Unchecked);

            break;
        }

        case PropertyValueType::Date:
        {
            auto *dateEdit = qobject_cast<QDateEdit *>(editor);

            if (dateEdit != nullptr && jsonValue.isString())
            {
                const QDate date = QDate::fromString(jsonValue.toString(), Qt::ISODate);

                if (date.isValid())
                    dateEdit->setDate(date);
            }

            break;
        }

        case PropertyValueType::DateTime:
        {
            auto *dateTimeEdit = qobject_cast<QDateTimeEdit *>(editor);

            if (dateTimeEdit != nullptr && jsonValue.isString())
            {
                const QDateTime dateTime = QDateTime::fromString(jsonValue.toString(), Qt::ISODateWithMs);

                if (dateTime.isValid())
                    dateTimeEdit->setDateTime(dateTime.toLocalTime());
            }

            break;
        }

        case PropertyValueType::EntityReference:
        {
            auto *lineEdit = qobject_cast<QLineEdit *>(editor);

            if (lineEdit != nullptr && jsonValue.isString())
                lineEdit->setText(jsonValue.toString());

            break;
        }
    }
}

std::optional<std::string> ObjectEditorDialog::getPropertyEditorValue(const PropertyDefinition &definition) const
{
    QWidget *editor = propertyEditors_.value(definition.id, nullptr);

    if (editor == nullptr)
        return std::nullopt;

    if (!definition.isMultiple)
        return getSingleValueEditorValue(definition, editor);

    auto *layout = qobject_cast<QVBoxLayout *>(editor->layout());

    if (layout == nullptr)
        return std::nullopt;

    QJsonArray values;

    for (int i = 0; i < layout->count(); ++i)
    {
        QWidget *row = layout->itemAt(i)->widget();

        if (row == nullptr || !row->property("propertyValueRow").toBool())
            continue;

        auto *rowLayout = qobject_cast<QHBoxLayout *>(row->layout());

        if (rowLayout == nullptr || rowLayout->count() == 0)
            continue;

        QWidget *valueEditor = rowLayout->itemAt(0)->widget();
        const std::optional<std::string> value = getSingleValueEditorValue(definition, valueEditor);

        if (!value.has_value())
            continue;

        const QByteArray wrappedJson = QByteArray("[") + QByteArray::fromStdString(value.value()) + QByteArray("]");
        const QJsonDocument document = QJsonDocument::fromJson(wrappedJson);

        if (!document.isArray() || document.array().size() != 1)
            continue;

        values.append(document.array().first());
    }

    if (values.isEmpty())
        return std::nullopt;

    return QJsonDocument(values).toJson(QJsonDocument::Compact).toStdString();
}

void ObjectEditorDialog::setPropertyEditorValue(const PropertyDefinition &definition, const std::optional<std::string> &value)
{
    QWidget *editor = propertyEditors_.value(definition.id, nullptr);

    if (editor == nullptr)
        return;

    if (!definition.isMultiple)
    {
        setSingleValueEditorValue(definition, editor, value);
        return;
    }

    auto *layout = qobject_cast<QVBoxLayout *>(editor->layout());

    if (layout == nullptr)
        return;

    // Удаляем все существующие строки, но оставляем кнопку добавления.
    while (layout->count() > 1)
    {
        QLayoutItem *item = layout->takeAt(0);
        QWidget *row = item->widget();

        if (row != nullptr)
            delete row;

        delete item;
    }

    QJsonArray values;

    if (value.has_value())
    {
        const QJsonDocument document = QJsonDocument::fromJson(QByteArray::fromStdString(value.value()));

        if (document.isArray())
            values = document.array();
    }

    // Если значений нет, создаём одну пустую строку для удобства редактирования.
    if (values.isEmpty())
    {
        addMultipleValueRow(definition, editor);
        return;
    }

    for (const QJsonValue &jsonValue : values)
    {
        addMultipleValueRow(definition, editor);

        const int rowIndex = layout->count() - 2;
        QWidget *row = layout->itemAt(rowIndex)->widget();

        if (row == nullptr)
            continue;

        auto *rowLayout = qobject_cast<QHBoxLayout *>(row->layout());

        if (rowLayout == nullptr || rowLayout->count() == 0)
            continue;

        QWidget *valueEditor = rowLayout->itemAt(0)->widget();
        const QByteArray wrappedJson = QJsonDocument(QJsonArray{jsonValue}).toJson(QJsonDocument::Compact);
        const QByteArray scalarJson = wrappedJson.mid(1, wrappedJson.size() - 2);

        setSingleValueEditorValue(definition, valueEditor, scalarJson.toStdString());
    }
}