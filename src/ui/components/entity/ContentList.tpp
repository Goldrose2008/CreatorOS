#include <QAbstractItemView>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QLayoutItem>
#include <QPointer>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <utility>

#include "../layout/Toolbar.h"
#include "../states/EmptyState.h"
#include "../states/ErrorState.h"
#include "../states/LoadingState.h"
#include "../../localization/LocalizationService.h"
#include "../../style/CreatorStyle.h"
#include "../../style/StyleResources.h"

template <typename T>
ContentList<T>::ContentList(LocalizationService &localization, QWidget *parent)
    : QWidget(parent),
      scrollArea_(new QScrollArea(this)),
      contentWidget_(new QWidget(scrollArea_)),
      layout_(new QGridLayout(contentWidget_)),
      tableWidget_(new QTableWidget(contentWidget_)),
      stateStack_(new QStackedWidget(this)),
      loadingState_(new LoadingState(this)),
      emptyState_(new EmptyState(this)),
      errorState_(new ErrorState(this)),
      localization_(localization),
      itemCount_(0)
{
    scrollArea_->setWidget(contentWidget_);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setFrameShape(QFrame::NoFrame);

    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setHorizontalSpacing(CreatorMetrics::SpacingMedium);
    layout_->setVerticalSpacing(CreatorMetrics::SpacingMedium);

    layout_->setColumnStretch(0, 1);
    layout_->setColumnStretch(1, 1);

    stateStack_->addWidget(scrollArea_);
    stateStack_->addWidget(loadingState_);
    stateStack_->addWidget(emptyState_);
    stateStack_->addWidget(errorState_);

    tableWidget_->setShowGrid(false);
    CreatorStyle::applyTableStyle(tableWidget_);
    tableWidget_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget_->setSelectionMode(QAbstractItemView::SingleSelection);

    tableWidget_->verticalHeader()->hide();
    tableWidget_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableWidget_->hide();

    setLoadingTitle();
    setEmptyState();
    setNoResultsState();
    setErrorState();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(stateStack_);

    connect(
        errorState_,
        &ErrorState::retryRequested,
        this,
        [this]()
        {
            if (retryHandler_)
                retryHandler_();
        }
    );

    connect(
        tableWidget_,
        &QTableWidget::cellDoubleClicked,
        this,
        [this](int row, int)
        {
            if (!rowActivatedHandler_)
                return;

            if (row < 0 || static_cast<std::size_t>(row) >= visibleItems_.size())
                return;

            rowActivatedHandler_(visibleItems_[static_cast<std::size_t>(row)]->value);
        }
    );

    showList();
}

template <typename T>
void ContentList<T>::connectToolbar(Toolbar *toolbar)
{
    QObject::disconnect(searchTextConnection_);
    QObject::disconnect(sortConnection_);
    QObject::disconnect(viewModeConnection_);

    searchTextConnection_ = QMetaObject::Connection();
    sortConnection_ = QMetaObject::Connection();
    viewModeConnection_ = QMetaObject::Connection();

    if (toolbar == nullptr)
    {
        setResultCountChangedHandler({});
        return;
    }

    searchTextConnection_ = connect(
        toolbar,
        &Toolbar::searchTextChanged,
        this,
        [this](const QString &text)
        {
            setSearchText(text);
        }
    );

    sortConnection_ = connect(
        toolbar,
        &Toolbar::sortChanged,
        this,
        [this](const QString &criterionId, bool ascending)
        {
            setSort(criterionId, ascending);
        }
    );

    viewModeConnection_ = connect(
        toolbar,
        &Toolbar::viewModeChanged,
        this,
        [this](Toolbar::ViewMode mode)
        {
            switch (mode)
            {
                case Toolbar::ViewMode::SingleColumnCards:
                    setViewMode(ViewMode::SingleColumnCards);
                    break;

                case Toolbar::ViewMode::TwoColumnCards:
                    setViewMode(ViewMode::TwoColumnCards);
                    break;

                case Toolbar::ViewMode::Table:
                    setViewMode(ViewMode::Table);
                    break;
            }
        }
    );

    setSearchText(toolbar->searchText());
    const QString sortCriterionId = toolbar->sortFieldId();

    if (!sortCriterionId.isEmpty())
        setSort(sortCriterionId, toolbar->sortAscending());

    switch (toolbar->viewMode())
    {
        case Toolbar::ViewMode::SingleColumnCards:
            setViewMode(ViewMode::SingleColumnCards);
            break;

        case Toolbar::ViewMode::TwoColumnCards:
            setViewMode(ViewMode::TwoColumnCards);
            break;

        case Toolbar::ViewMode::Table:
            setViewMode(ViewMode::Table);
            break;
    }

    const QPointer<Toolbar> toolbarGuard(toolbar);

    setResultCountChangedHandler(
        [toolbarGuard](int count)
        {
            if (toolbarGuard)
                toolbarGuard->setResultCount(count);
        }
    );
}

template <typename T>
void ContentList<T>::addItem(QWidget *item)
{
    if (item == nullptr)
        return;

    const int columnCount = viewMode_ == ViewMode::SingleColumnCards ? 1 : 2;
    const int row = itemCount_ / columnCount;
    const int column = itemCount_ % columnCount;

    const int columnSpan = columnCount == 1 ? 2 : 1;
    layout_->addWidget(item, row, column, 1, columnSpan);
    ++itemCount_;
}

template <typename T>
void ContentList<T>::clearItems()
{
    while (layout_->count() > 0)
    {
        QLayoutItem *layoutItem = layout_->takeAt(0);

        if (layoutItem == nullptr)
            continue;

        QWidget *widget = layoutItem->widget();
        delete layoutItem;

        if (widget == tableWidget_)
        {
            tableWidget_->hide();
            tableWidget_->clearContents();
            tableWidget_->setRowCount(0);
        }
        else if (widget != nullptr)
        {
            widget->deleteLater();
        }
    }

    itemCount_ = 0;
}

template <typename T>
void ContentList<T>::refreshItems()
{
    if (itemsReady_)
        updateItems();
}

template <typename T>
void ContentList<T>::setItems(const std::vector<T> &items, SearchTextProvider searchTextProvider, ItemFactory itemFactory)
{
    items_.clear();
    itemFactory_ = std::move(itemFactory);

    for (const T &item : items)
    {
        items_.push_back({item, searchTextProvider(item)});
    }

    itemsReady_ = true;
    updateItems();
}

template <typename T>
int ContentList<T>::count() const
{
    return itemCount_;
}

template <typename T>
void ContentList<T>::setRetryHandler(RetryHandler handler)
{
    retryHandler_ = std::move(handler);
}

template <typename T>
void ContentList<T>::setResultCountChangedHandler(ResultCountChangedHandler handler)
{
    resultCountChangedHandler_ = std::move(handler);
    notifyResultCountChanged();
}

template <typename T>
void ContentList<T>::notifyResultCountChanged() const
{
    if (resultCountChangedHandler_)
        resultCountChangedHandler_(itemCount_);
}

template <typename T>
void ContentList<T>::setSearchText(const QString &text)
{
    searchText_ = text;

    if (itemsReady_)
        updateItems();
}

template <typename T>
void ContentList<T>::setFilters(std::vector<FilterPredicate> filters)
{
    filters_ = std::move(filters);

    if (itemsReady_)
        updateItems();
}

template <typename T>
void ContentList<T>::setLoadingTitle(const QString &title)
{
    loadingState_->setTitle(title.isEmpty() ? localization_.text(QStringLiteral("common.state.loading")) : title);
}

template <typename T>
void ContentList<T>::setSortCriteria(std::vector<SortCriterion> criteria)
{
    sortCriteria_ = std::move(criteria);
    bool currentCriterionExists = false;

    for (const SortCriterion &criterion : sortCriteria_)
    {
        if (criterion.id == sortCriterionId_)
        {
            currentCriterionExists = true;
            break;
        }
    }

    if (!currentCriterionExists)
        sortCriterionId_.clear();

    if (itemsReady_)
        updateItems();
}

template <typename T>
void ContentList<T>::setSort(const QString &criterionId, bool ascending)
{
    bool criterionExists = false;

    for (const SortCriterion &criterion : sortCriteria_)
    {
        if (criterion.id == criterionId)
        {
            criterionExists = true;
            break;
        }
    }

    if (!criterionExists)
        return;

    sortCriterionId_ = criterionId;
    sortAscending_ = ascending;

    if (itemsReady_)
        updateItems();
}

template <typename T>
void ContentList<T>::setEmptyState(const QString &title, const QString &description)
{
    emptyStateTitle_ = title.isEmpty() ? localization_.text(QStringLiteral("common.state.empty.title")) : title;
    emptyStateDescription_ = description.isEmpty() ? localization_.text(QStringLiteral("common.state.empty.description")) : description;
    emptyState_->setTitle(emptyStateTitle_);
    emptyState_->setDescription(emptyStateDescription_);
}

template <typename T>
void ContentList<T>::setNoResultsState(const QString &title, const QString &description)
{
    noResultsTitle_ = title.isEmpty() ? localization_.text(QStringLiteral("common.state.no_results.title")) : title;
    noResultsDescription_ = description.isEmpty() ? localization_.text(QStringLiteral("common.state.no_results.description")) : description;
}

template <typename T>
void ContentList<T>::setErrorState(const QString &title, const QString &description, const QString &retryText)
{
    errorState_->setTitle(title.isEmpty() ? localization_.text(QStringLiteral("common.state.error.title")) : title);
    errorState_->setDescription(description.isEmpty() ? localization_.text(QStringLiteral("common.state.error.load")) : description);
    errorState_->setRetryText(retryText.isEmpty() ? localization_.text(QStringLiteral("common.action.retry")) : retryText);
}

template <typename T>
void ContentList<T>::setViewMode(ViewMode mode)
{
    if (viewMode_ == mode)
        return;

    viewMode_ = mode;

    if (itemsReady_)
        displayItems();
}

template <typename T>
void ContentList<T>::setTableColumns(std::vector<TableColumn> columns)
{
    tableColumns_ = std::move(columns);

    if (itemsReady_ && viewMode_ == ViewMode::Table)
        displayItems();
}

template <typename T>
void ContentList<T>::setRowActivatedHandler(RowActivatedHandler handler)
{
    rowActivatedHandler_ = std::move(handler);
}

template <typename T>
typename ContentList<T>::ViewMode ContentList<T>::viewMode() const
{
    return viewMode_;
}

template <typename T>
void ContentList<T>::showLoading()
{
    itemsReady_ = false;
    itemCount_ = 0;
    stateStack_->setCurrentWidget(loadingState_);
    notifyResultCountChanged();
}

template <typename T>
void ContentList<T>::showList()
{
    stateStack_->setCurrentWidget(scrollArea_);
}

template <typename T>
void ContentList<T>::showEmpty()
{
    itemCount_ = 0;
    emptyState_->setTitle(emptyStateTitle_);
    emptyState_->setDescription(emptyStateDescription_);
    stateStack_->setCurrentWidget(emptyState_);
    notifyResultCountChanged();
}

template <typename T>
void ContentList<T>::showNoResults()
{
    itemCount_ = 0;
    emptyState_->setTitle(noResultsTitle_);
    emptyState_->setDescription(noResultsDescription_);
    stateStack_->setCurrentWidget(emptyState_);
    notifyResultCountChanged();
}

template <typename T>
void ContentList<T>::showError()
{
    itemsReady_ = false;
    itemCount_ = 0;
    stateStack_->setCurrentWidget(errorState_);
    notifyResultCountChanged();
}

template <typename T>
void ContentList<T>::updateItems()
{
    clearItems();
    visibleItems_.clear();

    if (items_.empty())
    {
        showEmpty();
        return;
    }

    const QString query = searchText_.trimmed();

    for (const SearchableItem &item : items_)
    {
        if (!query.isEmpty() && !item.searchText.contains(query, Qt::CaseInsensitive))
            continue;

        bool passesFilters = true;

        for (const FilterPredicate &filter : filters_)
        {
            if (filter && !filter(item.value))
            {
                passesFilters = false;
                break;
            }
        }

        if (!passesFilters)
            continue;
            
        visibleItems_.push_back(&item);
    }

    const SortCriterion *selectedCriterion = nullptr;

    for (const SortCriterion &criterion : sortCriteria_)
    {
        if (criterion.id == sortCriterionId_)
        {
            selectedCriterion = &criterion;
            break;
        }
    }

    if (selectedCriterion != nullptr && selectedCriterion->comparator)
    {
        const SortComparator &comparator = selectedCriterion->comparator;

        std::stable_sort(
            visibleItems_.begin(),
            visibleItems_.end(),
            [this, &comparator](const SearchableItem *left, const SearchableItem *right)
            {
                if (sortAscending_)
                    return comparator(left->value, right->value);

                return comparator(right->value, left->value);
            }
        );
    }

    displayItems();
}

template <typename T>
void ContentList<T>::displayItems()
{
    clearItems();

    if (viewMode_ == ViewMode::Table)
    {
        QStringList headers;

        for (const TableColumn &column : tableColumns_)
            headers.append(column.title);

        tableWidget_->setColumnCount(static_cast<int>(tableColumns_.size()));
        tableWidget_->setHorizontalHeaderLabels(headers);
        tableWidget_->setRowCount(static_cast<int>(visibleItems_.size()));

        for (std::size_t row = 0; row < visibleItems_.size(); ++row)
        {
            const T &item = visibleItems_[row]->value;

            for (std::size_t column = 0; column < tableColumns_.size(); ++column)
            {
                const TableColumn &tableColumn = tableColumns_[column];
                QWidget *cellWidget = nullptr;

                if (tableColumn.cellFactory)
                    cellWidget = tableColumn.cellFactory(item);

                auto *cellContainer = new QWidget(tableWidget_);
                auto *cellLayout = new QVBoxLayout(cellContainer);
                cellLayout->setContentsMargins(12, 8, 12, 0);
                cellLayout->setSpacing(0);

                if (cellWidget != nullptr)
                    cellLayout->addWidget(cellWidget);

                if (row + 1 < visibleItems_.size())
                {
                    auto *separator = new QFrame(cellContainer);
                    separator->setFrameShape(QFrame::HLine);
                    separator->setFixedHeight(1);
                    CreatorStyle::applyTableRowSeparator(separator);
                    cellLayout->addWidget(separator);
                }

                tableWidget_->setCellWidget(static_cast<int>(row), static_cast<int>(column), cellContainer);
            }
        }

        tableWidget_->resizeRowsToContents();
        layout_->addWidget(tableWidget_, 0, 0, 1, 2);
        tableWidget_->show();

        itemCount_ = static_cast<int>(visibleItems_.size());
    }
    else
    {
        for (const SearchableItem *item : visibleItems_)
            addItem(itemFactory_(item->value));
    }

    if (itemCount_ == 0)
    {
        if (items_.empty())
            showEmpty();
        else
            showNoResults();
    }
    else
    {
        showList();
        notifyResultCountChanged();
    }
}

