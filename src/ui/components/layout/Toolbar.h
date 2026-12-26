#pragma once

#include <QList>
#include <QPair>
#include <QWidget>

class QButtonGroup;
class QHBoxLayout;
class QComboBox;
class QLabel;
class QLineEdit;
class QString;
class QToolButton;

class Toolbar final : public QWidget
{
    Q_OBJECT



public:
    enum class ViewMode
    {
        SingleColumnCards,
        TwoColumnCards,
        Table
    };

    Q_ENUM(ViewMode)

    explicit Toolbar(QWidget *parent = nullptr);

    void addWidget(QWidget *widget);
    void addStretch();
    
    void setSearchVisible(bool visible);
    void setSearchPlaceholder(const QString &placeholder);
    void setSearchText(const QString &text);
    QString searchText() const;
    
    void setSortVisible(bool visible);
    void setSortOptions(const QList<QPair<QString, QString>> &options);
    void setSortFieldId(const QString &fieldId);
    void setSortAscending(bool ascending);
    QString sortFieldId() const;
    bool sortAscending() const;

    void setViewSwitcherVisible(bool visible);
    void setViewModeTooltips(const QString &singleColumnCards, const QString &twoColumnCards, const QString &table);
    void setViewMode(ViewMode mode);
    ViewMode viewMode() const;

    void setResultCountVisible(bool visible);
    void setResultCountFormat(const QString &format);
    void setResultCount(int count);

signals:
    void searchTextChanged(const QString &text);
    void sortChanged(const QString &fieldId, bool ascending);
    void viewModeChanged(ViewMode mode);

private slots:
    void handleSortFieldChanged(int index);
    void handleSortDirectionClicked();
    void handleViewModeClicked(int id);

private:
    void updateSortDirectionButton();
    void updateResultCountLabel();
    
    QLineEdit *searchEdit_;
    QComboBox *sortFieldCombo_;
    QToolButton *sortDirectionButton_;
    QButtonGroup *viewModeGroup_;
    QToolButton *singleColumnCardsButton_;
    QToolButton *twoColumnCardsButton_;
    QToolButton *tableButton_;
    QLabel *resultCountLabel_;
    QString resultCountFormat_{"%1"};
    int resultCount_{0};
    bool sortAscending_;
    QHBoxLayout *layout_;
};