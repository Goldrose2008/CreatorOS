#include "MenuSection.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"

MenuSection::MenuSection(QWidget *parent) : QWidget(parent), label_(new QLabel(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(
        CreatorMetrics::SpacingSmall,
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingSmall,
        CreatorMetrics::SpacingSmall
    );
    layout->addWidget(label_);

    CreatorStyle::applyMenuSection(label_);
}

void MenuSection::setText(const QString &text)
{
    label_->setText(text);
}