#include "Toolbar.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QSignalBlocker>

#include "../../style/StyleResources.h"

Toolbar::Toolbar(QWidget *parent) 
    : QWidget(parent), 
      searchEdit_(new QLineEdit(this)),
      layout_(new QHBoxLayout(this))
{
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(CreatorMetrics::SpacingSmall);

    searchEdit_->setClearButtonEnabled(true);
    searchEdit_->hide();

    layout_->addWidget(searchEdit_, 1);

    connect(
        searchEdit_,
        &QLineEdit::textChanged,
        this,
        &Toolbar::searchTextChanged
    );
}

void Toolbar::addWidget(QWidget *widget)
{
    if (widget == nullptr)
        return;

    layout_->addWidget(widget);
}

void Toolbar::addStretch()
{
    layout_->addStretch();
}

void Toolbar::setSearchVisible(bool visible)
{
    searchEdit_->setVisible(visible);
}

void Toolbar::setSearchPlaceholder(const QString &placeholder)
{
    searchEdit_->setPlaceholderText(placeholder);
}

void Toolbar::setSearchText(const QString &text)
{
    const QSignalBlocker blocker(searchEdit_);
    searchEdit_->setText(text);
}

QString Toolbar::searchText() const
{
    return searchEdit_->text();
}
