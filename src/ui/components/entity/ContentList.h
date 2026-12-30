#pragma once

#include <functional>
#include <vector>

#include <QMetaObject>
#include <QString>
#include <QWidget>

class QGridLayout;
class QScrollArea;
class QStackedWidget;
class QTableWidget;

class EmptyState;
class ErrorState;
class LoadingState;
class LocalizationService;
class Toolbar;

template <typename T>
class ContentList final : public QWidget
{
public:
    using SearchTextProvider = std::function<QString(const T &)>;
    using ItemFactory = std::function<QWidget *(const T &)>;
    using FilterPredicate = std::function<bool(const T &)>;
    using SortComparator = std::function<bool(const T &, const T &)>;
    using RetryHandler = std::function<void()>;
    using CellFactory = std::function<QWidget *(const T &)>;
    using RowActivatedHandler = std::function<void(const T &)>;
    using ResultCountChangedHandler = std::function<void(int)>;

    struct SortCriterion
    {
        QString id;
        SortComparator comparator;
    };

    struct TableColumn
    {
        QString id;
        QString title;
        CellFactory cellFactory;
    };

    enum class ViewMode
    {
        SingleColumnCards,
        TwoColumnCards,
        Table
    };

    explicit ContentList(LocalizationService &localization, QWidget *parent = nullptr);

    void connectToolbar(Toolbar *toolbar);
    
    void addItem(QWidget *item);
    void clearItems();
    void refreshItems();
    void setItems(const std::vector<T> &items, SearchTextProvider searchTextProvider, ItemFactory itemFactory);

    int count() const;

    void setRetryHandler(RetryHandler handler);
    void setResultCountChangedHandler(ResultCountChangedHandler handler);
    void setSearchText(const QString &text);
    void setFilters(std::vector<FilterPredicate> filters);
    void setLoadingTitle(const QString &title = QString());
    void setSortCriteria(std::vector<SortCriterion> criteria);
    void setSort(const QString &criterionId, bool ascending);
    void setEmptyState(const QString &title = QString(), const QString &description = QString());
    void setNoResultsState(const QString &title = QString(), const QString &description = QString());
    void setErrorState(const QString &title = QString(), const QString &description = QString(), const QString &retryText = QString());
    void setViewMode(ViewMode mode);
    void setTableColumns(std::vector<TableColumn> columns);
    void setRowActivatedHandler(RowActivatedHandler handler);
    
    ViewMode viewMode() const;
    
    void showLoading();
    void showList();
    void showEmpty();
    void showError();

private:
    struct SearchableItem
    {
        T value;
        QString searchText;
    };

    void updateItems();
    void displayItems();
    void notifyResultCountChanged() const;
    void showNoResults();

    QScrollArea *scrollArea_;
    QWidget *contentWidget_;
    QGridLayout *layout_;
    QTableWidget *tableWidget_;

    QStackedWidget *stateStack_;
    LoadingState *loadingState_;
    EmptyState *emptyState_;
    QString noResultsTitle_;
    QString noResultsDescription_;
    QString emptyStateTitle_;
    QString emptyStateDescription_;
    ErrorState *errorState_;

    LocalizationService &localization_;

    std::vector<SearchableItem> items_;
    ItemFactory itemFactory_;
    int itemCount_{0};
    bool itemsReady_{false};

    std::vector<const SearchableItem *> visibleItems_;
    ViewMode viewMode_{ViewMode::SingleColumnCards};
    RetryHandler retryHandler_;
    ResultCountChangedHandler resultCountChangedHandler_;
    QMetaObject::Connection searchTextConnection_;
    QMetaObject::Connection sortConnection_;
    QMetaObject::Connection viewModeConnection_;
    QString searchText_;
    std::vector<FilterPredicate> filters_;
    std::vector<SortCriterion> sortCriteria_;
    QString sortCriterionId_;
    bool sortAscending_{true};
    std::vector<TableColumn> tableColumns_;
    RowActivatedHandler rowActivatedHandler_;
};

#include "ContentList.tpp"