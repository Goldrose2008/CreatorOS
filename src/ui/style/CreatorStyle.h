#pragma once

#include <QProxyStyle>
#include "StyleResources.h"

class QWidget;

class CreatorStyle final : public QProxyStyle
{
public:
    CreatorStyle();

    void polish(QApplication *application) override;
    void polish(QPalette &palette) override;
    
    static void applyTypographyRole(QWidget *widget, CreatorTypography::Role role);
    static void applyTextRole(QWidget *widget, CreatorColors::TextRole role);
};