#pragma once

#include <QProxyStyle>
#include <QSize>
#include "StyleResources.h"

class QFrame;
class QPainter;
class QStyleOption;
class QTableWidget;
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

    static void applyPageTitle(QWidget *widget);
    static void applySectionTitle(QWidget *widget);
    static void applySectionToggle(QWidget *widget);
    static void applyCardTitle(QWidget *widget);
    static void applyStateTitle(QWidget *widget);
    static void applyDescription(QWidget *widget);
    static void applyFieldLabel(QWidget *widget);
    static void applyHelperText(QWidget *widget);
    static void applyErrorText(QWidget *widget);
    static void applyButtonText(QWidget *widget);
    static void applyMenuText(QWidget *widget);
    static void applyMenuSection(QWidget *widget);
    static void applySecondaryText(QWidget *widget);
    static void applyTableStyle(QTableWidget *table);
    static void applyTableRowSeparator(QFrame *separator);

private:
    static void applyTextStyle(QWidget *widget, double pointSize, int weight, const QColor &color, bool italic = false);
};