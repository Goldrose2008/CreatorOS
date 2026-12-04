
#pragma once

#include <optional>

#include "../../components/forms/EditorDialog.h"
#include "../../../domain/models/Platform.h"

class LocalizationService;
class PlatformService;
class QComboBox;
class QLineEdit;
class QPushButton;
class QWidget;

class PlatformEditorDialog final : public EditorDialog
{
    Q_OBJECT

public:
    explicit PlatformEditorDialog(
        PlatformService &platformService,
        LocalizationService &localization,
        QWidget *parent = nullptr,
        std::optional<Platform> platform = std::nullopt
    );

protected:
    bool applyChanges() override;

private:
    void updateServiceFieldsVisibility();
    void editSelectedService();

    PlatformService &platformService_;
    LocalizationService &localization_;
    std::int64_t platformId_ = 0;

    QLineEdit *nameEdit_;

    QComboBox *serviceCombo_;
    QWidget *newServiceContainer_;
    QLineEdit *serviceNameEdit_;
    QLineEdit *serviceWebsiteUrlEdit_;

    QLineEdit *usernameEdit_;
    QLineEdit *profileUrlEdit_;
    QLineEdit *externalIdEdit_;

    QPushButton *editServiceButton_;
};
