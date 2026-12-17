
#include "MetadataView.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QtMath>
#include <QVBoxLayout>

#include "../../style/CreatorStyle.h"
#include "../../style/StyleResources.h"

MetadataView::MetadataView(QWidget *parent)
    : QWidget(parent),
      rootLayout_(new QVBoxLayout(this)),
      contentWidget_(nullptr)
{
    rootLayout_->setContentsMargins(0, 0, 0, 0);
    rootLayout_->setSpacing(0);

    setVisible(false);
}

void MetadataView::setItems(const QList<MetadataItem> &items)
{
    items_ = items;
    rebuild();
}

void MetadataView::setMode(MetadataMode mode)
{
    if (mode_ == mode)
        return;

    mode_ = mode;
    rebuild();
}

void MetadataView::rebuild()
{
    if (contentWidget_ != nullptr)
    {
        rootLayout_->removeWidget(contentWidget_);
        delete contentWidget_;
        contentWidget_ = nullptr;
    }

    QList<MetadataItem> visibleItems;

    for (const MetadataItem &item : items_)
    {
        if (!item.visibleIn.contains(mode_))
            continue;

        if (valueText(item).isEmpty())
            continue;

        visibleItems.append(item);
    }

    if (visibleItems.isEmpty())
    {
        setVisible(false);
        return;
    }

    contentWidget_ = new QWidget(this);

    if (mode_ == MetadataMode::Compact)
    {
        auto *layout = new QHBoxLayout(contentWidget_);

        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(CreatorMetrics::SpacingSmall);

        for (qsizetype i = 0; i < visibleItems.size(); ++i)
        {
            if (i > 0)
                layout->addSpacing(CreatorMetrics::SpacingLarge);

            const MetadataItem &item = visibleItems.at(i);

            auto *label = new QLabel(item.label + QStringLiteral(":"), contentWidget_);
            auto *value = new QLabel(valueText(item), contentWidget_);

            CreatorStyle::applyFieldLabel(label);
            CreatorStyle::applySecondaryText(value);

            value->setWordWrap(true);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);

            layout->addWidget(label);
            layout->addWidget(value);
        }

        layout->addStretch();
    }
    else
    {
        auto *layout = new QGridLayout(contentWidget_);

        layout->setContentsMargins(0, 0, 0, 0);
        layout->setHorizontalSpacing(CreatorMetrics::SpacingMedium);
        layout->setVerticalSpacing(CreatorMetrics::SpacingSmall);
        layout->setColumnStretch(1, 1);

        for (qsizetype i = 0; i < visibleItems.size(); ++i)
        {
            const MetadataItem &item = visibleItems.at(i);

            auto *label = new QLabel(item.label, contentWidget_);
            auto *value = new QLabel(valueText(item), contentWidget_);

            CreatorStyle::applyFieldLabel(label);
            CreatorStyle::applySecondaryText(value);

            value->setWordWrap(true);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);

            layout->addWidget(label, static_cast<int>(i), 0, Qt::AlignTop);
            layout->addWidget(value, static_cast<int>(i), 1);
        }
    }

    rootLayout_->addWidget(contentWidget_);
    setVisible(true);
}

QString MetadataView::valueText(const MetadataItem &item) const
{
    switch (item.type)
    {
        case MetadataType::ObjectType:
        {
            const auto *value = std::get_if<ObjectType>(&item.value);

            Q_ASSERT_X(value != nullptr, "MetadataView::valueText", "ObjectType metadata must contain ObjectType value.");

            if (value == nullptr)
                return {};

            return QString::fromStdString(value->name);
        }

        case MetadataType::Description:
        {
            const auto *value = std::get_if<QString>(&item.value);

            Q_ASSERT_X(value != nullptr, "MetadataView::valueText", "Description metadata must contain QString value.");

            if (value == nullptr)
                return {};

            return *value;
        }

        case MetadataType::Deadline:
        {
            const auto *value = std::get_if<QDate>(&item.value);

            Q_ASSERT_X(value != nullptr, "MetadataView::valueText", "Deadline metadata must contain QDate value.");

            if (value == nullptr || !value->isValid())
                return {};

            return locale().toString(*value, QLocale::ShortFormat);
        }

        case MetadataType::Progress:
        {
            const auto *value = std::get_if<double>(&item.value);

            Q_ASSERT_X(value != nullptr, "MetadataView::valueText", "Progress metadata must contain double value.");

            if (value == nullptr)
                return {};

            return QString::number(qRound(*value)) + QLatin1Char('%');
        }
    }

    return {};
}
