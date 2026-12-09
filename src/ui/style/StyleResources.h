#pragma once

#include <QColor>
#include <QIcon>

namespace CreatorColors
{
    inline const QColor WindowBackground{"#0F1417"};
    inline const QColor Surface{"#151D21"};
    inline const QColor SurfaceElevated{"#1B252A"};
    inline const QColor Border{"#2A363B"};

    inline const QColor TextPrimary{"#E8F1F0"};
    inline const QColor TextSecondary{"#91A5A4"};
    inline const QColor TextMuted{"#627573"};

    inline const QColor Accent{"#35D5C8"};
    inline const QColor AccentSoft{"#223C3C"};

    inline const QColor Hover{"#1F2B2F"};
    inline const QColor Active{"#193F3C"};
}

namespace CreatorMetrics
{
    inline constexpr int SidebarWidth = 248;

    inline constexpr int SpacingSmall = 8;
    inline constexpr int SpacingMedium = 12;
    inline constexpr int SpacingLarge = 16;
    inline constexpr int SpacingXLarge = 24;

    inline constexpr int MenuItemHeight = 42;
    inline constexpr int ControlHeight = 40;

    inline constexpr int CornerRadius = 10;
    inline constexpr int SmallCornerRadius = 7;
}

namespace CreatorTypography
{
    inline constexpr char FontFamily[] = "Inter Variable";
}

namespace Icons
{
    enum class IconId
    {
        Home,
        Objects,
        Platforms,
        Planning,
        Library,
        Analytics,
        Settings
    };

    QIcon get(IconId id);
}