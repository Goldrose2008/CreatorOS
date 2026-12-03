#include "StyleResources.h"

#include <QApplication>
#include <QStyle>

namespace Icons
{
    QIcon get(IconId id)
    {
        QStyle::StandardPixmap pixmap = QStyle::SP_FileIcon;

        switch (id)
        {
        case IconId::Home:
            pixmap = QStyle::SP_DirHomeIcon;
            break;

        case IconId::Accounts:
            pixmap = QStyle::SP_DirHomeIcon;
            break;

        case IconId::Objects:
            pixmap = QStyle::SP_DirIcon;
            break;

        case IconId::Platforms:
            pixmap = QStyle::SP_ComputerIcon;
            break;

        case IconId::Planning:
            pixmap = QStyle::SP_FileDialogContentsView;
            break;

        case IconId::Library:
            pixmap = QStyle::SP_DirOpenIcon;
            break;

        case IconId::Analytics:
            pixmap = QStyle::SP_ComputerIcon;
            break;

        case IconId::Settings:
            pixmap = QStyle::SP_FileDialogDetailedView;
            break;
        }

        return QApplication::style()->standardIcon(pixmap);
    }
}