#include "FormField.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"

FormField::FormField(QWidget *parent)
    : QWidget(parent),
      label_(new QLabel(this)),
      descriptionLabel_(new QLabel(this)),
      errorLabel_(new QLabel(this)),
      layout_(new QVBoxLayout(this))
{
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(CreatorMetrics::SpacingSmall);

    CreatorStyle::applyTypographyRole(label_, CreatorTypography::Role::FieldLabel);
    CreatorStyle::applyTextRole(label_, CreatorColors::TextRole::Primary);

    CreatorStyle::applyTypographyRole(descriptionLabel_, CreatorTypography::Role::HelperText);
    CreatorStyle::applyTextRole(descriptionLabel_, CreatorColors::TextRole::Secondary);

    CreatorStyle::applyTypographyRole(errorLabel_, CreatorTypography::Role::ErrorText);
    CreatorStyle::applyTextRole(errorLabel_, CreatorColors::TextRole::Danger);

    layout_->addWidget(label_);
    layout_->addWidget(descriptionLabel_);
    layout_->addWidget(errorLabel_);
}

void FormField::setLabel(const QString &label)
{
    label_->setText(label);
}

void FormField::setDescription(const QString &description)
{
    descriptionLabel_->setText(description);
    descriptionLabel_->setVisible(!description.isEmpty());
}

void FormField::setError(const QString &error)
{
    errorLabel_->setText(error);
    errorLabel_->setVisible(!error.isEmpty());
}

void FormField::setField(QWidget *field)
{
    if (field == nullptr)
        return;

    layout_->insertWidget(1, field);
}