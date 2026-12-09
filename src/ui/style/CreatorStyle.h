#pragma once

#include <QProxyStyle>

class CreatorStyle final : public QProxyStyle
{
public:
    CreatorStyle();

    void polish(QApplication *application) override;
    void polish(QPalette &palette) override;
};