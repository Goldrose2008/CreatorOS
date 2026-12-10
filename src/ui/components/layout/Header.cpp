#include "Header.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"

Header::Header(QWidget *parent)
    : QWidget(parent),
      titleLabel_(new QLabel(this)),
      descriptionLabel_(new QLabel(this)),
      layout_(new QHBoxLayout(this))
{
    auto *textLayout = new QVBoxLayout();
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(CreatorMetrics::SpacingSmall);

    CreatorStyle::applyTypographyRole(titleLabel_, CreatorTypography::Role::PageTitle);
    CreatorStyle::applyTextRole(titleLabel_, CreatorColors::TextRole::Primary);
    CreatorStyle::applyTypographyRole(descriptionLabel_, CreatorTypography::Role::Description);
    CreatorStyle::applyTextRole(descriptionLabel_, CreatorColors::TextRole::Secondary);
    
    descriptionLabel_->setWordWrap(true);

    textLayout->addWidget(titleLabel_);
    textLayout->addWidget(descriptionLabel_);

    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(CreatorMetrics::SpacingMedium);
    layout_->addLayout(textLayout, 1);
}

void Header::setTitle(const QString &title)
{
    titleLabel_->setText(title);
}

void Header::setDescription(const QString &description)
{
    descriptionLabel_->setText(description);
    descriptionLabel_->setVisible(!description.isEmpty());
}

void Header::addAction(QWidget *widget)
{
    if (widget == nullptr)
        return;

    layout_->addWidget(widget);
}