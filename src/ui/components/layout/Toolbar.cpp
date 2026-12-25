#include "Toolbar.h"

#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QToolButton>

#include "../../style/StyleResources.h"

Toolbar::Toolbar(QWidget *parent) 
    : QWidget(parent), 
      searchEdit_(new QLineEdit(this)),
      sortFieldCombo_(new QComboBox(this)),
      sortDirectionButton_(new QToolButton(this)),
      sortAscending_(true),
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

    sortFieldCombo_->hide();
    sortDirectionButton_->setAutoRaise(true);
    sortDirectionButton_->hide();

    updateSortDirectionButton();

    layout_->addWidget(sortFieldCombo_);
    layout_->addWidget(sortDirectionButton_);

    connect(
        sortFieldCombo_,
        &QComboBox::currentIndexChanged,
        this,
        &Toolbar::handleSortFieldChanged
    );

    connect(
        sortDirectionButton_,
        &QToolButton::clicked,
        this,
        &Toolbar::handleSortDirectionClicked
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

void Toolbar::setSortVisible(bool visible)
{
    sortFieldCombo_->setVisible(visible);
    sortDirectionButton_->setVisible(visible);
}

void Toolbar::setSortOptions(const QList<QPair<QString, QString>> &options)
{
    const QString currentFieldId = sortFieldId();
    sortFieldCombo_->clear();

    for (const auto &option : options)
        sortFieldCombo_->addItem(option.second, option.first);

    int index = sortFieldCombo_->findData(currentFieldId);

    if (index < 0 && sortFieldCombo_->count() > 0)
        index = 0;

    sortFieldCombo_->setCurrentIndex(index);
    const bool hasOptions = sortFieldCombo_->count() > 0;
    sortFieldCombo_->setEnabled(hasOptions);
    sortDirectionButton_->setEnabled(hasOptions);
}

void Toolbar::setSortFieldId(const QString &fieldId)
{
    const int index = sortFieldCombo_->findData(fieldId);

    if (index >= 0)
        sortFieldCombo_->setCurrentIndex(index);
}

void Toolbar::setSortAscending(bool ascending)
{
    sortAscending_ = ascending;
    updateSortDirectionButton();
}

QString Toolbar::sortFieldId() const
{
    return sortFieldCombo_->currentData().toString();
}

bool Toolbar::sortAscending() const
{
    return sortAscending_;
}

void Toolbar::handleSortFieldChanged(int index)
{
    if (index < 0)
        return;

    emit sortChanged(sortFieldId(), sortAscending_);
}

void Toolbar::handleSortDirectionClicked()
{
    if (sortFieldCombo_->count() == 0)
        return;

    sortAscending_ = !sortAscending_;
    updateSortDirectionButton();
    emit sortChanged(sortFieldId(), sortAscending_);
}

void Toolbar::updateSortDirectionButton()
{
    sortDirectionButton_->setText(sortAscending_ ? "↑" : "↓");
}
