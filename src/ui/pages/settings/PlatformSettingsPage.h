#pragma once

#include <QWidget>

template <typename T>
class ContentList;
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

    ContentList<PlatformServiceInfo> *servicesList_;
};