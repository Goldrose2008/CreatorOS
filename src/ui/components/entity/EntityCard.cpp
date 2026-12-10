#include "EntityCard.h"

#include <QAbstractTextDocumentLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSizePolicy>
#include <QTextEdit>
#include <QTextDocument>
#include <QTextOption>
#include <QtMath>
#include <QVBoxLayout>

#include <utility>

#include "../../style/CreatorStyle.h"
#include "../../localization/LocalizationService.h"

EntityCard::EntityCard(LocalizationService &localization, QWidget *parent)
    : Card(parent),
      localization_(localization),
      titleLabel_(new QLabel(this)),
      descriptionLabel_(new QLabel(this)),
      titleLayout_(new QHBoxLayout()),
      metaLayout_(new QHBoxLayout()),
      actionsLayout_(new QHBoxLayout()),
      contentWidgetsLayout_(new QVBoxLayout()),
      progressBar_(new QProgressBar(this))
{
    titleLayout_->setContentsMargins(0, 0, 0, 0);
    titleLayout_->setSpacing(CreatorMetrics::SpacingMedium);

    metaLayout_->setContentsMargins(0, 0, 0, 0);
    metaLayout_->setSpacing(CreatorMetrics::SpacingSmall);

    actionsLayout_->setContentsMargins(0, 0, 0, 0);
    actionsLayout_->setSpacing(CreatorMetrics::SpacingSmall);

    contentWidgetsLayout_->setContentsMargins(0, 0, 0, 0);
    contentWidgetsLayout_->setSpacing(CreatorMetrics::SpacingMedium);

    CreatorStyle::applyTypographyRole(titleLabel_, CreatorTypography::Role::CardTitle);
    CreatorStyle::applyTextRole(titleLabel_, CreatorColors::TextRole::Primary);

    CreatorStyle::applyTypographyRole(descriptionLabel_, CreatorTypography::Role::Description);
    CreatorStyle::applyTextRole(descriptionLabel_, CreatorColors::TextRole::Secondary);

    descriptionLabel_->setWordWrap(true);
    
    titleLayout_->addWidget(titleLabel_);
    titleLayout_->addStretch();

    metaLayout_->addStretch();

    progressBar_->setRange(0, 100);
    progressBar_->setVisible(false);
    progressBar_->setTextVisible(false);

    contentLayout()->addLayout(titleLayout_);
    contentLayout()->addWidget(descriptionLabel_);
    contentLayout()->addLayout(contentWidgetsLayout_);
    contentLayout()->addWidget(progressBar_);
    contentLayout()->addLayout(metaLayout_);
    contentLayout()->addLayout(actionsLayout_);
}

void EntityCard::setTitle(const QString &title)
{
    titleLabel_->setText(title);
}

void EntityCard::setDescription(const QString &description)
{
    descriptionLabel_->setText(description);
    descriptionLabel_->setVisible(!description.isEmpty());
}

void EntityCard::setDeadline(const QString &label, const QString &value)
{
    if (value.isEmpty())
        return;

    auto *deadlineLabel = new QLabel(this);
    deadlineLabel->setText(label + QStringLiteral(": ") + value);
}

void EntityCard::setProgress(int value)
{
    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;

    progressBar_->setValue(value);
    progressBar_->setVisible(true);
}

void EntityCard::clearProgress()
{
    progressBar_->setVisible(false);
}

void EntityCard::addContentWidget(QWidget *widget)
{
    if (widget == nullptr)
        return;

    widget->setParent(this);
    contentWidgetsLayout_->addWidget(widget);
}

void EntityCard::addUrl(const QString &url)
{
    if (url.isEmpty())
        return;

    auto *urlText = new QTextEdit(this);
    urlText->setPlainText(url);
    urlText->document()->setDocumentMargin(0);
    urlText->setReadOnly(true);
    urlText->setFrameShape(QFrame::NoFrame);
    urlText->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    urlText->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    urlText->setLineWrapMode(QTextEdit::WidgetWidth);
    urlText->setWordWrapMode(QTextOption::WrapAnywhere);
    urlText->setTextInteractionFlags(Qt::TextSelectableByMouse);
    urlText->setMinimumWidth(0);
    urlText->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    CreatorStyle::applyTextRole(urlText, CreatorColors::TextRole::Secondary);

    connect(
        urlText->document()->documentLayout(),
        &QAbstractTextDocumentLayout::documentSizeChanged,
        urlText,
        [urlText](const QSizeF &documentSize)
        {
            const int textHeight = qCeil(documentSize.height());
            urlText->setFixedHeight(textHeight + 2);
        }
    );

    addContentWidget(urlText);
}

void EntityCard::addAction(QWidget *widget)
{
    if (widget == nullptr)
        return;

    widget->setParent(this);
    actionsLayout_->addWidget(widget);
}

void EntityCard::setOpenAction(std::function<void()> handler, const QString &text)
{
    const QString buttonText = text.isEmpty() ? localization_.text(QStringLiteral("common.action.open")) : text;

    auto *openButton = new QPushButton(buttonText, this);
    addAction(openButton);

    connect(
        openButton,
        &QPushButton::clicked,
        this,
        [handler = std::move(handler)]()
        {
            if (handler)
                handler();
        }
    );
}
