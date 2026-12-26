#include "Toolbar.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QToolButton>

#include "../../style/StyleResources.h"

class QAbstractButton;

Toolbar::Toolbar(QWidget *parent) 
    : QWidget(parent), 
      searchEdit_(new QLineEdit(this)),
      sortFieldCombo_(new QComboBox(this)),
      sortDirectionButton_(new QToolButton(this)),
      viewModeGroup_(new QButtonGroup(this)),
      singleColumnCardsButton_(new QToolButton(this)),
      twoColumnCardsButton_(new QToolButton(this)),
      tableButton_(new QToolButton(this)),
      resultCountLabel_(new QLabel(this)),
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

    viewModeGroup_->setExclusive(true);
    singleColumnCardsButton_->setCheckable(true);
    twoColumnCardsButton_->setCheckable(true);
    tableButton_->setCheckable(true);
    
    singleColumnCardsButton_->setAutoRaise(true);
    twoColumnCardsButton_->setAutoRaise(true);
    tableButton_->setAutoRaise(true);
    
    singleColumnCardsButton_->setText("▤");
    twoColumnCardsButton_->setText("▥");
    tableButton_->setText("▦");

    viewModeGroup_->addButton(singleColumnCardsButton_, static_cast<int>(ViewMode::SingleColumnCards));
    viewModeGroup_->addButton(twoColumnCardsButton_, static_cast<int>(ViewMode::TwoColumnCards));
    viewModeGroup_->addButton(tableButton_, static_cast<int>(ViewMode::Table));

    singleColumnCardsButton_->setChecked(true);

    layout_->addWidget(singleColumnCardsButton_);
    layout_->addWidget(twoColumnCardsButton_);
    layout_->addWidget(tableButton_);

    singleColumnCardsButton_->hide();
    twoColumnCardsButton_->hide();
    tableButton_->hide();

    connect(
        viewModeGroup_,
        &QButtonGroup::idClicked,
        this,
        &Toolbar::handleViewModeClicked
    );

    resultCountLabel_->setText(QString::number(resultCount_));
    resultCountLabel_->hide();
    layout_->addWidget(resultCountLabel_);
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

void Toolbar::setViewSwitcherVisible(bool visible)
{
    singleColumnCardsButton_->setVisible(visible);
    twoColumnCardsButton_->setVisible(visible);
    tableButton_->setVisible(visible);
}

void Toolbar::setViewModeTooltips(const QString &singleColumnCards, const QString &twoColumnCards, const QString &table)
{
    singleColumnCardsButton_->setToolTip(singleColumnCards);
    singleColumnCardsButton_->setAccessibleName(singleColumnCards);

    twoColumnCardsButton_->setToolTip(twoColumnCards);
    twoColumnCardsButton_->setAccessibleName(twoColumnCards);

    tableButton_->setToolTip(table);
    tableButton_->setAccessibleName(table);
}

void Toolbar::setViewMode(ViewMode mode)
{
    QAbstractButton *button = viewModeGroup_->button(static_cast<int>(mode));

    if (button == nullptr)
        return;

    button->setChecked(true);
}

Toolbar::ViewMode Toolbar::viewMode() const
{
    const int id = viewModeGroup_->checkedId();

    if (id < 0)
        return ViewMode::SingleColumnCards;

    return static_cast<ViewMode>(id);
}

void Toolbar::handleViewModeClicked(int id)
{
    if (viewModeGroup_->button(id) == nullptr)
        return;

    emit viewModeChanged(static_cast<ViewMode>(id));
}

void Toolbar::setResultCountVisible(bool visible)
{
    resultCountLabel_->setVisible(visible);
}

void Toolbar::setResultCountFormat(const QString &format)
{
    resultCountFormat_ = format;
    updateResultCountLabel();
}

void Toolbar::setResultCount(int count)
{
    resultCount_ = count;
    updateResultCountLabel();
}

void Toolbar::updateResultCountLabel()
{
    resultCountLabel_->setText(resultCountFormat_.arg(resultCount_));
}
