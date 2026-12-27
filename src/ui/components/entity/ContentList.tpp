#include <QFrame>
#include <QLayoutItem>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

#include "../states/EmptyState.h"
#include "../states/ErrorState.h"
#include "../states/LoadingState.h"
#include "../../localization/LocalizationService.h"
#include "../../style/StyleResources.h"

template <typename T>
ContentList<T>::ContentList(LocalizationService &localization, QWidget *parent)
    : QWidget(parent),
      scrollArea_(new QScrollArea(this)),
      contentWidget_(new QWidget(scrollArea_)),
      layout_(new QVBoxLayout(contentWidget_)),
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
    layout_->setSpacing(CreatorMetrics::SpacingMedium);
    layout_->addStretch();

    stateStack_->addWidget(scrollArea_);
    stateStack_->addWidget(loadingState_);
    stateStack_->addWidget(emptyState_);
    stateStack_->addWidget(errorState_);

    setLoadingTitle();
    setEmptyState();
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

    showList();
}

template <typename T>
void ContentList<T>::addItem(QWidget *item)
{
    if (item == nullptr)
        return;

    layout_->insertWidget(layout_->count() - 1, item);
    ++itemCount_;
}

template <typename T>
void ContentList<T>::clearItems()
{
    while (layout_->count() > 1)
    {
        QLayoutItem *layoutItem = layout_->takeAt(0);

        if (layoutItem == nullptr)
            continue;

        QWidget *widget = layoutItem->widget();
        delete layoutItem;

        if (widget != nullptr)
            widget->deleteLater();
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
void ContentList<T>::setEmptyState(const QString &title, const QString &description)
{
    emptyState_->setTitle(title.isEmpty() ? localization_.text(QStringLiteral("common.state.empty.title")) : title);
    emptyState_->setDescription(description.isEmpty() ? localization_.text(QStringLiteral("common.state.empty.description")) : description);
}

template <typename T>
void ContentList<T>::setErrorState(const QString &title, const QString &description, const QString &retryText)
{
    errorState_->setTitle(title.isEmpty() ? localization_.text(QStringLiteral("common.state.error.title")) : title);
    errorState_->setDescription(description.isEmpty() ? localization_.text(QStringLiteral("common.state.error.load")) : description);
    errorState_->setRetryText(retryText.isEmpty() ? localization_.text(QStringLiteral("common.action.retry")) : retryText);
}

template <typename T>
void ContentList<T>::showLoading()
{
    itemsReady_ = false;
    stateStack_->setCurrentWidget(loadingState_);
}

template <typename T>
void ContentList<T>::showList()
{
    stateStack_->setCurrentWidget(scrollArea_);
}

template <typename T>
void ContentList<T>::showEmpty()
{
    stateStack_->setCurrentWidget(emptyState_);
}

template <typename T>
void ContentList<T>::showError()
{
    itemsReady_ = false;
    stateStack_->setCurrentWidget(errorState_);
}

template <typename T>
void ContentList<T>::updateItems()
{
    clearItems();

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
            
        addItem(itemFactory_(item.value));
    }

    if (itemCount_ == 0)
        showEmpty();
    else
        showList();
}
