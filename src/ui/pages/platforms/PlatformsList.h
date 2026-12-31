
#pragma once

#include <QWidget>

#include "../../../domain/models/Platform.h"

template <typename T> 
class ContentList;

class LocalizationService;
class PlatformService;

class PlatformsList final : public QWidget
{
    Q_OBJECT

public:
    explicit PlatformsList(PlatformService &platformService, LocalizationService &localization, QWidget *parent = nullptr);

    void reload();

private:
    void editPlatform(const Platform &platform);
    void deletePlatform(const Platform &platform);
    
    PlatformService &platformService_;
    LocalizationService &localization_;

    ContentList<Platform> *platformList_;
};
