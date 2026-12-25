#pragma once

#include <QList>
#include <QPair>
#include <QWidget>

class QHBoxLayout;
class QComboBox;
class QLineEdit;
class QString;
class QToolButton;

class Toolbar final : public QWidget
{
    Q_OBJECT

public:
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

signals:
    void searchTextChanged(const QString &text);
    void sortChanged(const QString &fieldId, bool ascending);

private slots:
    void handleSortFieldChanged(int index);
    void handleSortDirectionClicked();

private:
    void updateSortDirectionButton();
    
    QLineEdit *searchEdit_;
    QComboBox *sortFieldCombo_;
    QToolButton *sortDirectionButton_;
    bool sortAscending_;
    QHBoxLayout *layout_;
};