#include "Card.h"

#include "../../style/StyleResources.h"

Card::Card(QWidget *parent) : SurfaceWidget(parent)
{
}

QColor Card::fillColor() const
{
    return CreatorColors::SurfaceElevated;
}