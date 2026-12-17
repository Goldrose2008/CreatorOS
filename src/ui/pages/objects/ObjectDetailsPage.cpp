#include "ObjectDetailsPage.h"

#include <QPushButton>

#include <exception>

#include "../../components/layout/Header.h"
#include "../../components/states/StateWidget.h"
#include "../../localization/LocalizationService.h"
#include "../../../application/objects/ObjectService.h"

ObjectDetailsPage::ObjectDetailsPage(
    ObjectService &objectService,
    LocalizationService &localization,
    QWidget *parent
)
    : EntityDetails(parent),
      objectService_(objectService),
      localization_(localization),
      header_(new Header(this)),
      stateWidget_(new StateWidget(this))
{
    auto *backButton = new QPushButton(localization_.text(QStringLiteral("common.action.back")), this);

    setNavigationWidget(backButton);
    setHeaderWidget(header_);
    setStateWidget(stateWidget_);

    setHeaderVisible(false);
    setStateVisible(false);

    connect(
        backButton,
        &QPushButton::clicked,
        this,
        &ObjectDetailsPage::backRequested
    );
}

void ObjectDetailsPage::openObject(std::int64_t objectId)
{
    setHeaderVisible(false);
    setStateVisible(false);

    try
    {
        const auto object = objectService_.getObjectByID(objectId);

        if (!object.has_value())
        {
            showError();
            return;
        }

        header_->setTitle(QString::fromUtf8(object->name.c_str()));
        setHeaderVisible(true);
    }
    catch (const std::exception &)
    {
        showError();
    }
}

void ObjectDetailsPage::showError()
{
    stateWidget_->setTitle(localization_.text(QStringLiteral("common.state.error.title")));
    stateWidget_->setDescription(localization_.text(QStringLiteral("common.state.error.load")));

    setStateVisible(true);
}