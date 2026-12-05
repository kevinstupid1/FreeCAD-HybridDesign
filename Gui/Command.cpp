// SPDX-License-Identifier: LGPL-2.1-or-later

#include <QMessageBox>

#include <boost/algorithm/string/predicate.hpp>

#include <App/Document.h>
#include <Gui/ActiveObjectList.h>
#include <Gui/Application.h>
#include <Gui/Command.h>
#include <Gui/CommandT.h>
#include <Gui/Control.h>
#include <Gui/MainWindow.h>
#include <Gui/MDIView.h>
#include <Gui/Selection/Selection.h>
#include <Mod/Part/App/PartFeature.h>
#include <Mod/PartDesign/App/Body.h>

namespace
{

PartDesign::Body* activeBody()
{
    auto* view = Gui::Application::Instance->activeView();
    return view ? view->getActiveObject<PartDesign::Body*>(PDBODYKEY) : nullptr;
}

void warn(const QString& title, const QString& text)
{
    QMessageBox::warning(Gui::getMainWindow(), title, text);
}

}  // namespace

//===========================================================================
// HybridDesign_PressPull
//===========================================================================
DEF_STD_CMD_A(CmdHybridDesignPressPull)

CmdHybridDesignPressPull::CmdHybridDesignPressPull()
    : Command("HybridDesign_PressPull")
{
    sAppModule = "HybridDesign";
    sGroup = QT_TR_NOOP("HybridDesign");
    sMenuText = QT_TR_NOOP("Press Pull");
    sToolTipText = QT_TR_NOOP(
        "Moves the selected faces along their normals, extending the adjacent faces "
        "(Fusion-style direct edit, kept in the Body history)"
    );
    sWhatsThis = "HybridDesign_PressPull";
    sStatusTip = sToolTipText;
    sPixmap = "HybridDesign_PressPull";
    sAccel = "Q";
}

void CmdHybridDesignPressPull::activated(int /*iMsg*/)
{
    PartDesign::Body* body = activeBody();
    if (!body) {
        warn(
            QObject::tr("No active Body"),
            QObject::tr("Activate a PartDesign Body (double-click it) before using Press Pull.")
        );
        return;
    }

    Part::Feature* base = nullptr;
    std::vector<std::string> faces;

    auto selection = getSelection().getSelectionEx(
        nullptr,
        App::DocumentObject::getClassTypeId(),
        Gui::ResolveMode::OldStyleElement
    );
    if (selection.empty()) {
        base = freecad_cast<Part::Feature*>(body->Tip.getValue());
    }
    else {
        if (selection.size() != 1) {
            warn(QObject::tr("Wrong selection"), QObject::tr("Select faces of a single solid."));
            return;
        }
        base = freecad_cast<Part::Feature*>(selection[0].getObject());
        if (!base || PartDesign::Body::findBodyOf(base) != body) {
            warn(
                QObject::tr("Wrong selection"),
                QObject::tr("Select faces of a feature inside the active Body.")
            );
            return;
        }
        for (const auto& sub : selection[0].getSubNames()) {
            if (!boost::starts_with(sub, "Face")) {
                warn(QObject::tr("Wrong selection"), QObject::tr("Press Pull works on faces only."));
                return;
            }
            faces.push_back(sub);
        }
    }
    if (!base) {
        warn(QObject::tr("Empty Body"), QObject::tr("The active Body has no solid to edit yet."));
        return;
    }

    std::ostringstream subs;
    for (const auto& f : faces) {
        subs << "'" << f << "',";
    }

    std::string name = getUniqueObjectName("PressPull", body);

    openCommand(QT_TRANSLATE_NOOP("Command", "Make Press Pull"));
    try {
        doCommand(Doc, "import HybridDesign");
        FCMD_OBJ_CMD(body, "newObject('HybridDesign::FeaturePressPull','" << name << "')");
        App::DocumentObject* feat = body->getDocument()->getObject(name.c_str());
        if (!feat) {
            throw Base::RuntimeError("Failed to create Press Pull feature");
        }
        FCMD_OBJ_CMD(feat, "Base = (" << getObjectCmd(base) << ",[" << subs.str() << "])");
        doCommand(Gui, "Gui.Selection.clearSelection()");
        Gui::cmdAppDocument(feat->getDocument(), "recompute()");
        // The transaction stays open; the task dialog commits or aborts it.
        Gui::cmdSetEdit(feat);
    }
    catch (const Base::Exception& e) {
        abortCommand();
        warn(QObject::tr("Press Pull"), QString::fromUtf8(e.what()));
    }
}

bool CmdHybridDesignPressPull::isActive()
{
    return hasActiveDocument() && !Gui::Control().activeDialog();
}

void CreateHybridDesignCommands()
{
    Gui::CommandManager& rcCmdMgr = Gui::Application::Instance->commandManager();
    rcCmdMgr.addCommand(new CmdHybridDesignPressPull());
}
