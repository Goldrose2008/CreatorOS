#include "CreatorStyle.h"

#include <QApplication>
#include <QDebug>
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QPalette>
#include <QStringList>
#include <QStyleFactory>

#include "StyleResources.h"

CreatorStyle::CreatorStyle() : QProxyStyle(QStyleFactory::create("Fusion"))
{
}

void CreatorStyle::polish(QApplication *application)
{
    qDebug() << "CreatorStyle::polish(QApplication*) called";

    QProxyStyle::polish(application);

    const int fontId = QFontDatabase::addApplicationFont(":/fonts/InterVariable.ttf");

    if (fontId < 0)
    {
        qWarning() << "Failed to load Inter font.";
        return;
    }

    const int italicFontId = QFontDatabase::addApplicationFont(":/fonts/InterVariable-Italic.ttf");

    if (italicFontId < 0)
        qWarning() << "Failed to load Inter italic font.";

    const QString familyName = QString::fromLatin1(CreatorTypography::FontFamily);
    const QStringList families = QFontDatabase::applicationFontFamilies(fontId);

    qDebug() << "Inter font families returned by Qt:" << families;

    if (!families.contains(familyName))
    {
        qWarning() << "Inter font family was not found.";
        return;
    }

    qDebug() << "Inter font families:" << families;

    QFont applicationFont = application->font();
    applicationFont.setFamily(familyName);
    application->setFont(applicationFont);

    const QFontInfo fontInfo(application->font());
    qDebug() << "Application font:" << application->font().family();
    qDebug() << "Resolved font:" << fontInfo.family();
    qDebug() << "Exact font match:" << fontInfo.exactMatch();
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
}