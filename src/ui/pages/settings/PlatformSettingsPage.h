#pragma once

#include <QWidget>

class EntityList;
class LocalizationService;
class PlatformService;
struct PlatformServiceInfo;

class PlatformSettingsPage final : public QWidget
{
    Q_OBJECT

public:
    explicit PlatformSettingsPage(
        PlatformService &platformService,
        LocalizationService &localization,
        QWidget *parent = nullptr
    );

    void reload();

private:
    void editService(const PlatformServiceInfo &service);
    void deleteService(const PlatformServiceInfo &service);

    PlatformService &platformService_;
    LocalizationService &localization_;

    EntityList *servicesList_;
};