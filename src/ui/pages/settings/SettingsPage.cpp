#include "SettingsPage.h"

#include <QPushButton>
#include <QVBoxLayout>

#include "../../components/layout/PageHeader.h"
#include "../../localization/LocalizationService.h"
#include "../../style/Metrics.h"
#include "../../../application/properties/PropertyDefinitionService.h"

SettingsPage::SettingsPage(PropertyDefinitionService &propertyDefinitionService, LocalizationService &localization, QWidget *parent) 
    : propertyDefinitionService_(propertyDefinitionService),
      QWidget(parent)     
{
    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(CreatorMetrics::SpacingXLarge);

    auto *header = new PageHeader(this);
    header->setTitle(localization.text(QStringLiteral("object")));
    header->setDescription(localization.text(QStringLiteral("settings.object.description")));
    layout->addWidget(header);

}
