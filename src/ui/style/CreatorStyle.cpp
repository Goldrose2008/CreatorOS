#include "CreatorStyle.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QFrame>
#include <QHeaderView>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QStyleOption>
#include <QStringList>
#include <QStyleFactory>
#include <QTableWidget>
#include <QWidget>

#include "StyleResources.h"

CreatorStyle::CreatorStyle() : QProxyStyle(QStyleFactory::create("Fusion"))
{
}

void CreatorStyle::polish(QApplication *application)
{
    QProxyStyle::polish(application);

    const QString familyName = QString::fromLatin1(CreatorTypography::FontFamily);

    const QStringList fontResources = {
        ":/fonts/IBMPlexSans-Thin.ttf",
        ":/fonts/IBMPlexSans-ThinItalic.ttf",

        ":/fonts/IBMPlexSans-ExtraLight.ttf",
        ":/fonts/IBMPlexSans-ExtraLightItalic.ttf",

        ":/fonts/IBMPlexSans-Light.ttf",
        ":/fonts/IBMPlexSans-LightItalic.ttf",

        ":/fonts/IBMPlexSans-Regular.ttf",
        ":/fonts/IBMPlexSans-Italic.ttf",

        ":/fonts/IBMPlexSans-Medium.ttf",
        ":/fonts/IBMPlexSans-MediumItalic.ttf",

        ":/fonts/IBMPlexSans-SemiBold.ttf",
        ":/fonts/IBMPlexSans-SemiBoldItalic.ttf",

        ":/fonts/IBMPlexSans-Bold.ttf",
        ":/fonts/IBMPlexSans-BoldItalic.ttf"
    };

    bool regularFontLoaded = false;

    for (const QString &fontResource : fontResources)
    {
        const int fontId = QFontDatabase::addApplicationFont(fontResource);

        if (fontId < 0)
        {
            qWarning() << "Failed to load IBM Plex Sans font:" << fontResource;
            continue;
        }

        if (fontResource == ":/fonts/IBMPlexSans-Regular.ttf")
        {
            const QStringList families = QFontDatabase::applicationFontFamilies(fontId);

            if (!families.contains(familyName))
            {
                qWarning() << "Unexpected IBM Plex Sans font family:" << families;
                return;
            }

            regularFontLoaded = true;
        }
    }

    if (!regularFontLoaded)
    {
        qWarning() << "Failed to load IBM Plex Sans regular font.";
        return;
    }

    QFont applicationFont = application->font();
    applicationFont.setFamily(familyName);
    applicationFont.setPointSizeF(CreatorTypography::BodySize);
    applicationFont.setWeight(static_cast<QFont::Weight>(CreatorTypography::WeightRegular));

    application->setFont(applicationFont);
}

void CreatorStyle::polish(QPalette &palette)
{
    QProxyStyle::polish(palette);

    palette.setColor(QPalette::Window, CreatorColors::WindowBackground);
    palette.setColor(QPalette::Base, CreatorColors::Surface);
    palette.setColor(QPalette::AlternateBase, CreatorColors::SurfaceElevated);

    palette.setColor(QPalette::Text, CreatorColors::TextPrimary);
    palette.setColor(QPalette::WindowText, CreatorColors::TextPrimary);
    palette.setColor(QPalette::PlaceholderText, CreatorColors::TextMuted);

    palette.setColor(QPalette::Button, CreatorColors::SurfaceElevated);
    palette.setColor(QPalette::ButtonText, CreatorColors::TextPrimary);

    palette.setColor(QPalette::Highlight, CreatorColors::Accent);
    palette.setColor(QPalette::HighlightedText, CreatorColors::WindowBackground);

    palette.setColor(QPalette::Mid, CreatorColors::Border);
    palette.setColor(QPalette::Dark, CreatorColors::WindowBackground);
    palette.setColor(QPalette::Light, CreatorColors::SurfaceElevated);

    // Disabled state
    palette.setColor(QPalette::Disabled, QPalette::WindowText, CreatorColors::TextDisabled);
    palette.setColor(QPalette::Disabled, QPalette::Text, CreatorColors::TextDisabled);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, CreatorColors::TextDisabled);
    palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, CreatorColors::TextDisabled);

    palette.setColor(QPalette::Disabled, QPalette::Window, CreatorColors::SurfaceDisabled);
    palette.setColor(QPalette::Disabled, QPalette::Base, CreatorColors::SurfaceDisabled);
    palette.setColor(QPalette::Disabled, QPalette::Button, CreatorColors::SurfaceDisabled);

    palette.setColor(QPalette::Disabled, QPalette::Mid, CreatorColors::BorderDisabled);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, CreatorColors::AccentSoft);
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, CreatorColors::TextDisabled);
}

void CreatorStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);

    auto *lineEdit = qobject_cast<QLineEdit *>(widget);

    if (lineEdit == nullptr)
        return;

    lineEdit->setTextMargins(
        CreatorMetrics::InputHorizontalPadding,
        CreatorMetrics::InputVerticalPadding,
        CreatorMetrics::InputHorizontalPadding,
        CreatorMetrics::InputVerticalPadding
    );
}

int CreatorStyle::pixelMetric(QStyle::PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    switch (metric)
    {
    case QStyle::PM_ButtonIconSize:
        return CreatorMetrics::IconSizeMedium;

    case QStyle::PM_SmallIconSize:
        return CreatorMetrics::IconSizeSmall;

    case QStyle::PM_LargeIconSize:
        return CreatorMetrics::IconSizeLarge;
    
    case QStyle::PM_ToolBarIconSize:
        return CreatorMetrics::IconSizeMedium;

    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

QSize CreatorStyle::sizeFromContents(QStyle::ContentsType type, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    QSize size = QProxyStyle::sizeFromContents(type, option, contentsSize, widget);

    if (type == QStyle::CT_PushButton)
    {
        const int defaultMargin = QProxyStyle::pixelMetric(QStyle::PM_ButtonMargin, option, widget);

        size.rwidth() += 2 * (CreatorMetrics::ButtonHorizontalPadding - defaultMargin);
        size.rheight() += 2 * (CreatorMetrics::ButtonVerticalPadding - defaultMargin);
        size.setHeight(qMax(size.height(), CreatorMetrics::ControlHeight));
    }
    else if (type == QStyle::CT_ToolButton)
    {
        size.setHeight(qMax(size.height(), CreatorMetrics::SmallControlHeight));
    }
    else if (type == QStyle::CT_LineEdit || type == QStyle::CT_ComboBox || type == QStyle::CT_SpinBox)
    {
        size.setHeight(qMax(size.height(), CreatorMetrics::ControlHeight));
    }

    return size;
}

void CreatorStyle::drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    if (option == nullptr || painter == nullptr)
    {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    const bool isButton = element == QStyle::PE_PanelButtonCommand || element == QStyle::PE_PanelButtonTool;
    const bool isLineEdit = element == QStyle::PE_PanelLineEdit;

    if (!isButton && !isLineEdit)
    {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    const bool enabled = option->state.testFlag(QStyle::State_Enabled);
    const bool hovered = option->state.testFlag(QStyle::State_MouseOver);
    const bool pressed = option->state.testFlag(QStyle::State_Sunken);
    const bool focused = option->state.testFlag(QStyle::State_HasFocus);

    QColor background;
    QColor border = CreatorColors::Border;

    if (!enabled)
    {
        background = isButton ? CreatorColors::SurfaceDisabled : CreatorColors::SurfaceDisabled;
        border = CreatorColors::BorderDisabled;
    }
    else if (isLineEdit)
    {
        background = CreatorColors::Surface;
    }
    else if (pressed || option->state.testFlag(QStyle::State_On))
    {
        background = CreatorColors::Active;
    }
    else if (hovered)
    {
        background = CreatorColors::Hover;
    }
    else
    {
        background = option->palette.color(QPalette::Button);
    }

    const int borderWidth = focused ? CreatorMetrics::FocusBorderWidth : CreatorMetrics::BorderWidth;

    if (enabled && focused)
        border = CreatorColors::Accent;

    const qreal radius = element == QStyle::PE_PanelButtonTool ? CreatorMetrics::SmallCornerRadius : CreatorMetrics::CornerRadius;
    const qreal halfBorder = borderWidth / 2.0;
    const QRectF rect = QRectF(option->rect).adjusted(halfBorder, halfBorder, -halfBorder, -halfBorder);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(background);
    painter->setPen(QPen(border, borderWidth));
    painter->drawRoundedRect(rect, radius, radius);
    painter->restore();
}

void CreatorStyle::applyTextStyle(QWidget *widget, double pointSize, int weight, const QColor &color, bool italic)
{
    if (widget == nullptr)
        return;

    QFont font = widget->font();
    font.setFamily(QString::fromLatin1(CreatorTypography::FontFamily));
    font.setPointSizeF(pointSize);
    font.setWeight(static_cast<QFont::Weight>(weight));
    font.setItalic(italic);

    widget->setFont(font);

    QPalette palette = widget->palette();
    palette.setColor(QPalette::WindowText, color);
    palette.setColor(QPalette::Text, color);
    palette.setColor(QPalette::ButtonText, color);

    widget->setPalette(palette);
}

void CreatorStyle::applyPageTitle(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::PageTitleSize,
        CreatorTypography::WeightBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applySectionTitle(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::SectionTitleSize,
        CreatorTypography::WeightSemiBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applySectionToggle(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::BodySize,
        CreatorTypography::WeightBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applyCardTitle(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::CardTitleSize,
        CreatorTypography::WeightSemiBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applyStateTitle(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::StateTitleSize,
        CreatorTypography::WeightSemiBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applyDescription(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::DescriptionSize,
        CreatorTypography::WeightRegular,
        CreatorColors::TextSecondary,
        true
    );
}

void CreatorStyle::applyFieldLabel(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::FieldLabelSize,
        CreatorTypography::WeightSemiBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applyHelperText(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::HelperTextSize,
        CreatorTypography::WeightRegular,
        CreatorColors::TextSecondary
    );
}

void CreatorStyle::applyErrorText(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::ErrorTextSize,
        CreatorTypography::WeightMedium,
        CreatorColors::Danger
    );
}

void CreatorStyle::applyButtonText(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::ButtonTextSize,
        CreatorTypography::WeightSemiBold,
        CreatorColors::TextPrimary
    );
}

void CreatorStyle::applyMenuText(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::MenuTextSize,
        CreatorTypography::WeightMedium,
        CreatorColors::TextSecondary
    );
}

void CreatorStyle::applyMenuSection(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::MenuSectionSize,
        CreatorTypography::WeightBold,
        CreatorColors::TextMuted
    );
}

void CreatorStyle::applySecondaryText(QWidget *widget)
{
    applyTextStyle(widget,
        CreatorTypography::BodySize,
        CreatorTypography::WeightRegular,
        CreatorColors::TextSecondary
    );
}

void CreatorStyle::applyTableStyle(QTableWidget *table)
{
    if (table == nullptr)
        return;

    table->setStyleSheet(
        QStringLiteral(
            "QTableWidget {"
            " background-color: %1;"
            " color: %2;"
            " border: none;"
            "}"
        ).arg(
            CreatorColors::Surface.name(),
            CreatorColors::TextPrimary.name()
        )
    );

    table->horizontalHeader()->setStyleSheet(
        QStringLiteral(
            "QHeaderView::section {"
            " background-color: %1;"
            " color: %2;"
            " border: none;"
            " border-bottom: 1px solid %3;"
            " padding: 8px 12px;"
            "}"
        ).arg(
            CreatorColors::Surface.name(),
            CreatorColors::TextPrimary.name(),
            CreatorColors::Border.name()
        )
    );
}

void CreatorStyle::applyTableRowSeparator(QFrame *separator)
{
    if (separator == nullptr)
        return;

    separator->setStyleSheet(
        QStringLiteral(
            "QFrame {"
            " border: none;"
            " border-top: 1px solid %1;"
            "}"
        ).arg(CreatorColors::Border.name())
    );
}
