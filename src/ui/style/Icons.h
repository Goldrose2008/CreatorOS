#pragma once

#include <QIcon>

enum class IconId
{
    Home,
    Accounts,
    Objects,
    Platforms,
    Planning,
    Library,
    Analytics,
    Settings
};

namespace Icons
{
    QIcon get(IconId id);
}