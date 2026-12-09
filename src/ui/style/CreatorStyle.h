#pragma once

#include <QProxyStyle>
#include <QSize>
#include "StyleResources.h"

class QPainter;
class QStyleOption;
class QWidget;

class CreatorStyle final : public QProxyStyle
{
public:
    CreatorStyle();

    void polish(QApplication *application) override;
    void polish(QPalette &palette) override;
    void polish(QWidget *widget) override;

    int pixelMetric(QStyle::PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;
    QSize sizeFromContents(QStyle::ContentsType type, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget = nullptr) const override;
    void drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;

    static void applyTypographyRole(QWidget *widget, CreatorTypography::Role role);
    static void applyTextRole(QWidget *widget, CreatorColors::TextRole role);
};