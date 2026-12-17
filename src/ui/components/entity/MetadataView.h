
#pragma once

#include <QDate>
#include <QList>
#include <QString>
#include <QWidget>

#include <variant>

#include "../../../domain/models/ObjectType.h"

enum class MetadataMode
{
    Compact,
    Full
};

enum class MetadataType
{
    ObjectType,
    Description,
    Deadline,
    Progress
};

using MetadataValue = std::variant<ObjectType, QString, QDate, double>;

struct MetadataItem
{
    MetadataType type;
    QString label;
    MetadataValue value;
    QList<MetadataMode> visibleIn;
};

class QVBoxLayout;

class MetadataView final : public QWidget
{
    Q_OBJECT

public:
    explicit MetadataView(QWidget *parent = nullptr);

    void setItems(const QList<MetadataItem> &items);
    void setMode(MetadataMode mode);

private:
    void rebuild();
    QString valueText(const MetadataItem &item) const;

    QList<MetadataItem> items_;
    MetadataMode mode_ = MetadataMode::Compact;
    QVBoxLayout *rootLayout_;
    QWidget *contentWidget_;
};
