// SPDX-License-Identifier: LGPL-2.1-or-later

#include <QMenu>
#include <QMessageBox>

#include <Gui/Control.h>
#include <Gui/MainWindow.h>
#include <Gui/Selection/Selection.h>
#include <Mod/PartDesign/App/FeatureDressUp.h>

#include "TaskPressPull.h"
#include "ViewProviderPressPull.h"

using namespace HybridDesignGui;

PROPERTY_SOURCE(HybridDesignGui::ViewProviderPressPull, PartDesignGui::ViewProviderDressUp)

ViewProviderPressPull::ViewProviderPressPull()
{
    sPixmap = "HybridDesign_PressPull";
    menuName = QObject::tr("Press Pull Parameters");
}

const std::string& ViewProviderPressPull::featureName() const
{
    static const std::string name = "PressPull";
    return name;
}

void ViewProviderPressPull::setupContextMenu(QMenu* menu, QObject* receiver, const char* member)
{
    addDefaultAction(menu, QObject::tr("Edit Press Pull"));
    PartDesignGui::ViewProvider::setupContextMenu(menu, receiver, member);
}

bool ViewProviderPressPull::setEdit(int ModNum)
{
    if (ModNum != ViewProvider::Default) {
        return ViewProviderDressUp::setEdit(ModNum);
    }

    auto* feature = getObject<PartDesign::DressUp>();
    if (!feature || !feature->getBaseObject(/*silent*/ true)) {
        QMessageBox::warning(
            Gui::getMainWindow(),
            QObject::tr("Feature error"),
            QObject::tr("This Press Pull has no base feature and cannot be edited.")
        );
        return false;
    }

    if (Gui::TaskView::TaskDialog* dlg = Gui::Control().activeDialog()) {
        auto* ours = qobject_cast<TaskDlgPressPull*>(dlg);
        if (ours && ours->viewProvider() == this) {
            return true;  // double-click while already editing
        }
        QMessageBox::warning(
            Gui::getMainWindow(),
            QObject::tr("Task panel busy"),
            QObject::tr("Close the open task dialog first.")
        );
        return false;
    }

    Gui::Selection().clearSelection();
    Gui::Control().showDialog(new TaskDlgPressPull(this));
    return true;
}
