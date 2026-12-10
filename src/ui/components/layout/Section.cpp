#include "Section.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"

Section::Section(QWidget *parent) : QWidget(parent), titleLabel_(new QLabel(this)), layout_(new QVBoxLayout(this))
{
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(CreatorMetrics::SpacingMedium);

    CreatorStyle::applyTypographyRole(titleLabel_, CreatorTypography::Role::SectionTitle);
    CreatorStyle::applyTextRole(titleLabel_, CreatorColors::TextRole::Primary);
    
    layout_->addWidget(titleLabel_);
}

void Section::setTitle(const QString &title)
{
    titleLabel_->setText(title);
}

QVBoxLayout *Section::contentLayout() const
{
    return layout_;
}