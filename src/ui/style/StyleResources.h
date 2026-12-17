#pragma once

#include <QColor>
#include <QIcon>

namespace CreatorColors
{
    enum class TextRole
    {
        Primary,
        Secondary,
        Muted,
        Accent,
        Success,
        Warning,
        Danger,
        Info
    };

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

   // Status colors
    inline const QColor Success{"#4CCB91"};
    inline const QColor SuccessSoft{"#1D3A32"};

    inline const QColor Warning{"#E6B85C"};
    inline const QColor WarningSoft{"#3D3421"};

    inline const QColor Danger{"#F07878"};
    inline const QColor DangerSoft{"#402629"};

    inline const QColor Info{"#70A7E8"};
    inline const QColor InfoSoft{"#24354A"};

    // Disabled state
    inline const QColor TextDisabled{"#526360"};
    inline const QColor SurfaceDisabled{"#182125"};
    inline const QColor BorderDisabled{"#253034"};
}

namespace CreatorMetrics
{
    inline constexpr int SidebarWidth = 248;

    inline constexpr int SpacingSmall = 8;
    inline constexpr int SpacingMedium = 12;
    inline constexpr int SpacingLarge = 16;
    inline constexpr int SpacingXLarge = 24;

    inline constexpr int MenuItemHeight = 42;
    inline constexpr int MenuItemIconLeft = 14;
    inline constexpr int MenuItemTextLeft = 48;
    inline constexpr int MenuItemTextRight = 12;
    inline constexpr int ControlHeight = 40;

    inline constexpr int CornerRadius = 10;
    inline constexpr int SmallCornerRadius = 7;

    inline constexpr int SmallControlHeight = 32;

    inline constexpr int BorderWidth = 1;
    inline constexpr int FocusBorderWidth = 2;

    // Button padding
    inline constexpr int ButtonHorizontalPadding = 16;
    inline constexpr int ButtonVerticalPadding = 8;

    // Input padding
    inline constexpr int InputHorizontalPadding = 12;
    inline constexpr int InputVerticalPadding = 8;

    // Icon sizes
    inline constexpr int IconSizeSmall = 16;
    inline constexpr int IconSizeMedium = 20;
    inline constexpr int IconSizeLarge = 24;
}

namespace CreatorTypography
{
    inline constexpr char FontFamily[] = "IBM Plex Sans";

    enum class Role
    {
        Body,
        PageTitle,
        SectionTitle,
        CardTitle,
        StateTitle,
        Description,
        FieldLabel,
        HelperText,
        ErrorText,
        ButtonText,
        MenuText,
        MenuSection
    };

    inline constexpr double BodySize = 10.0;
    inline constexpr double PageTitleSize = 24.0;
    inline constexpr double SectionTitleSize = 14.0;
    inline constexpr double CardTitleSize = 16.0;
    inline constexpr double StateTitleSize = 18.0;
    inline constexpr double DescriptionSize = 10.0;
    inline constexpr double FieldLabelSize = 10.0;
    inline constexpr double HelperTextSize = 9.0;
    inline constexpr double ErrorTextSize = 9.0;
    inline constexpr double ButtonTextSize = 10.0;
    inline constexpr double MenuTextSize = 10.0;
    inline constexpr double MenuSectionSize = 9.0;

    inline constexpr int WeightRegular = 400;
    inline constexpr int WeightMedium = 500;
    inline constexpr int WeightSemiBold = 600;
    inline constexpr int WeightBold = 700;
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