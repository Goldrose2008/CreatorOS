#include "StateWidget.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"

StateWidget::StateWidget(QWidget *parent)
    : QWidget(parent),
      titleLabel_(new QLabel(this)),
      descriptionLabel_(new QLabel(this)),
      layout_(new QVBoxLayout(this))
{
    layout_->setContentsMargins(
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge,
        CreatorMetrics::SpacingXLarge
    );
    layout_->setSpacing(CreatorMetrics::SpacingSmall);
    layout_->setAlignment(Qt::AlignCenter);

    CreatorStyle::applyTypographyRole(titleLabel_, CreatorTypography::Role::StateTitle);
    CreatorStyle::applyTextRole(titleLabel_, CreatorColors::TextRole::Primary);

    CreatorStyle::applyTypographyRole(descriptionLabel_, CreatorTypography::Role::Description);
    CreatorStyle::applyTextRole(descriptionLabel_, CreatorColors::TextRole::Secondary);

    layout_->addWidget(titleLabel_);
    layout_->addWidget(descriptionLabel_);
}

void StateWidget::setTitle(const QString &title)
{
    titleLabel_->setText(title);
}

void StateWidget::setDescription(const QString &description)
{
    descriptionLabel_->setText(description);
    descriptionLabel_->setVisible(!description.isEmpty());
}

QVBoxLayout *StateWidget::contentLayout() const
{
    return layout_;
}