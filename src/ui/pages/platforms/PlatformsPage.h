
#pragma once

#include <QWidget>

#include "../../../domain/models/Platform.h"

template <typename T> 
class ContentList;

class LocalizationService;
class PlatformService;

class PlatformsPage final : public QWidget
{
    Q_OBJECT

public:
    explicit PlatformsPage(PlatformService &platformService, LocalizationService &localization, QWidget *parent = nullptr);

    void reload();

private:
    PlatformService &platformService_;
    LocalizationService &localization_;

    ContentList<Platform> *platformList_;
};
