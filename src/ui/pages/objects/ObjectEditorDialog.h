
#pragma once

#include <cstdint>
#include <optional>

#include "../../components/forms/EditorDialog.h"
#include "../../../domain/models/Object.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QWidget;

class ObjectService;
class ObjectTypeService;
class LocalizationService;

class ObjectEditorDialog final : public EditorDialog
{
    Q_OBJECT

public:
    explicit ObjectEditorDialog(
        ObjectService &objectService,
        ObjectTypeService &objectTypeService,
        LocalizationService &localization,
        QWidget *parent = nullptr,
        std::optional<Object> object = std::nullopt
    );

protected:
    bool applyChanges() override;

private:
    ObjectService &objectService_;
    ObjectTypeService &objectTypeService_;
    LocalizationService &localization_;

    std::int64_t objectId_;

    QComboBox *objectTypeCombo_;
    QLineEdit *nameEdit_;
    QPlainTextEdit *descriptionEdit_;
    QCheckBox *deadlineCheck_;
    QDateEdit *deadlineEdit_;
};
