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

    CreatorStyle::applyFieldLabel(label_);
    CreatorStyle::applyHelperText(descriptionLabel_);
    CreatorStyle::applyErrorText(errorLabel_);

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