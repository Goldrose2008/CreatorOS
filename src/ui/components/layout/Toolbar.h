#pragma once

#include <QWidget>

class QHBoxLayout;
class QLineEdit;
class QString;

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

signals:
    void searchTextChanged(const QString &text);

private:
    QHBoxLayout *layout_;
    QLineEdit *searchEdit_;
};