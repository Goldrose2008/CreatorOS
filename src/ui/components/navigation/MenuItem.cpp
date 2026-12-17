#include "MenuItem.h"

#include <QPainter>
#include <QPen>

#include "../../style/CreatorStyle.h"
#include "../../style/StyleResources.h"

MenuItem::MenuItem(QWidget *parent) : QAbstractButton(parent)
{
    setCheckable(true);
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    CreatorStyle::applyMenuText(this);

    connect(this, &QAbstractButton::clicked, this, [this] {emit triggered(route_);});
}

void MenuItem::setIcon(const QIcon &icon)
{
    icon_ = icon;
    update();
}

void MenuItem::setRoute(const QString &route)
{
    route_ = route;
}

void MenuItem::setActive(bool active)
{
    setChecked(active);
    update();
}

QString MenuItem::route() const
{
    return route_;
}

void MenuItem::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF backgroundRect{0.5, 0.5, width() - 1.0, height() - 1.0};

    if (isChecked())
        painter.setBrush(CreatorColors::Active);
    else if (underMouse())
        painter.setBrush(CreatorColors::Hover);
    else
        painter.setBrush(Qt::NoBrush);

    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(backgroundRect, CreatorMetrics::SmallCornerRadius, CreatorMetrics::SmallCornerRadius);

    if (hasFocus())
    {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(CreatorColors::Accent, CreatorMetrics::FocusBorderWidth));

        painter.drawRoundedRect(
            backgroundRect.adjusted(
                CreatorMetrics::FocusBorderWidth / 2.0,
                CreatorMetrics::FocusBorderWidth / 2.0,
                -CreatorMetrics::FocusBorderWidth / 2.0,
                -CreatorMetrics::FocusBorderWidth / 2.0
            ),
            CreatorMetrics::SmallCornerRadius,
            CreatorMetrics::SmallCornerRadius
        );
    }

    const int iconSize = CreatorMetrics::IconSizeMedium;
    const int iconTop = (height() - iconSize) / 2;
    const QIcon::Mode iconMode = !isEnabled() ? QIcon::Disabled : underMouse() ? QIcon::Active : QIcon::Normal;
    const QIcon::State iconState = isChecked() ? QIcon::On : QIcon::Off;

    icon_.paint(&painter, QRect(CreatorMetrics::MenuItemIconLeft, iconTop, iconSize, iconSize), Qt::AlignCenter, iconMode, iconState);

    QColor textColor = CreatorColors::TextSecondary;

    if (isChecked() || underMouse())
        textColor = CreatorColors::TextPrimary;

    if (!isEnabled())
        textColor = CreatorColors::TextMuted;

    painter.setPen(textColor);
    painter.setFont(font());

    const QRect textRect{
        CreatorMetrics::MenuItemTextLeft,
        0,
        width() - CreatorMetrics::MenuItemTextLeft - CreatorMetrics::MenuItemTextRight,
        height()
    };

    painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text());
}

QSize MenuItem::sizeHint() const
{
    return {220, CreatorMetrics::MenuItemHeight};
}