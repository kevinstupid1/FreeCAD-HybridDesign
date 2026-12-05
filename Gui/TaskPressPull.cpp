// SPDX-License-Identifier: LGPL-2.1-or-later

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <boost/algorithm/string/predicate.hpp>

#include <App/Document.h>
#include <App/ObjectIdentifier.h>
#include <Base/Console.h>
#include <Gui/Application.h>
#include <Gui/BitmapFactory.h>
#include <Gui/Command.h>
#include <Gui/CommandT.h>
#include <Gui/QuantitySpinBox.h>
#include <Mod/HybridDesign/App/FeaturePressPull.h>

#include "TaskPressPull.h"
#include "ViewProviderPressPull.h"

using namespace HybridDesignGui;
using HybridDesign::FeaturePressPull;

// ---------------------------------------------------------------------------
// TaskPressPull
// ---------------------------------------------------------------------------

TaskPressPull::TaskPressPull(ViewProviderPressPull* vp, QWidget* parent)
    : Gui::TaskView::TaskBox(
          Gui::BitmapFactory().pixmap("HybridDesign_PressPull"),
          tr("Press Pull"),
          true,
          parent
      )
    , Gui::SelectionObserver(/*attach*/ false, Gui::ResolveMode::OldStyleElement)
    , vp(vp)
    , featureT(vp->getObject())
{
    auto* feat = feature();

    auto* box = new QWidget(this);
    auto* layout = new QVBoxLayout(box);

    // Faces
    auto* faceRow = new QHBoxLayout();
    pickButton = new QPushButton(tr("Select faces"), box);
    pickButton->setCheckable(true);
    pickButton->setToolTip(tr("Click faces in the 3D view to add or remove them"));
    removeButton = new QPushButton(tr("Remove"), box);
    faceRow->addWidget(pickButton);
    faceRow->addWidget(removeButton);
    layout->addLayout(faceRow);

    faceList = new QListWidget(box);
    faceList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    faceList->setMaximumHeight(110);
    layout->addWidget(faceList);

    // Parameters
    auto* form = new QFormLayout();
    auto* distRow = new QHBoxLayout();
    distance = new Gui::QuantitySpinBox(box);
    distance->setUnit(Base::Unit::Length);
    distance->setMinimum(-1.0e7);
    distance->setMaximum(1.0e7);
    distance->setValue(feat->Distance.getValue());
    distance->bind(App::ObjectIdentifier(feat->Distance));  // enables expressions (=)
    flipButton = new QPushButton(tr("Flip"), box);
    flipButton->setToolTip(tr("Reverse direction (push instead of pull)"));
    distRow->addWidget(distance, 1);
    distRow->addWidget(flipButton);
    form->addRow(tr("Distance"), distRow);

    mode = new QComboBox(box);
    mode->addItem(tr("Offset (extend adjacent faces)"));
    mode->addItem(tr("Extrude (planar faces, creates a step)"));
    mode->setCurrentIndex(static_cast<int>(feat->Mode.getValue()));
    form->addRow(tr("Mode"), mode);

    refine = new QCheckBox(tr("Refine shape"), box);
    refine->setChecked(feat->Refine.getValue());
    form->addRow(QString(), refine);
    layout->addLayout(form);

    groupLayout()->addWidget(box);

    refreshFaceList();

    // clang-format off
    connect(pickButton,   &QPushButton::toggled,  this, &TaskPressPull::onPickToggled);
    connect(removeButton, &QPushButton::clicked,  this, &TaskPressPull::onRemoveFace);
    connect(flipButton,   &QPushButton::clicked,  this, &TaskPressPull::onFlip);
    connect(distance, qOverload<double>(&Gui::QuantitySpinBox::valueChanged),
            this, &TaskPressPull::onDistanceChanged);
    connect(mode, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &TaskPressPull::onModeChanged);
    connect(refine, &QCheckBox::toggled, this, &TaskPressPull::onRefineToggled);
    // clang-format on
}

TaskPressPull::~TaskPressPull()
{
    detachSelection();
}

FeaturePressPull* TaskPressPull::feature() const
{
    return featureT.getObjectAs<FeaturePressPull>();
}

std::vector<std::string> TaskPressPull::faces() const
{
    auto* feat = feature();
    return feat ? feat->Base.getSubValues() : std::vector<std::string>();
}

void TaskPressPull::setPicking(bool on)
{
    if (pickButton->isChecked() != on) {
        pickButton->setChecked(on);  // emits toggled -> onPickToggled
    }
    else {
        onPickToggled(on);
    }
}

void TaskPressPull::onPickToggled(bool on)
{
    if (on) {
        attachSelection();
        vp->showPreviousFeature(true);  // pick on the solid *before* this feature
        vp->highlightReferences(true);
        vp->showPreview(true);          // overlay added/removed volume
        pickButton->setText(tr("Done selecting"));
    }
    else {
        detachSelection();
        vp->highlightReferences(false);
        vp->showPreview(false);
        vp->showPreviousFeature(false);  // show the result again
        pickButton->setText(tr("Select faces"));
    }
    Gui::Selection().clearSelection();
}

void TaskPressPull::onSelectionChanged(const Gui::SelectionChanges& msg)
{
    if (msg.Type != Gui::SelectionChanges::AddSelection) {
        return;
    }
    auto* feat = feature();
    if (!feat) {
        return;
    }
    App::DocumentObject* base = feat->getBaseObject(/*silent*/ true);
    if (!base || std::string(msg.pObjectName) != base->getNameInDocument()) {
        return;
    }
    std::string sub = msg.pSubName ? msg.pSubName : "";
    if (!boost::starts_with(sub, "Face")) {
        return;
    }

    toggleFace(sub);
    // Clear after the current selection event has been dispatched
    QMetaObject::invokeMethod(
        this,
        [] { Gui::Selection().clearSelection(); },
        Qt::QueuedConnection
    );
}

void TaskPressPull::toggleFace(const std::string& face)
{
    auto list = faces();
    auto it = std::find(list.begin(), list.end(), face);
    if (it != list.end()) {
        list.erase(it);
    }
    else {
        list.push_back(face);
    }
    auto* feat = feature();
    vp->highlightReferences(false);
    feat->Base.setValue(feat->getBaseObject(true), list);
    refreshFaceList();
    recompute();
    vp->highlightReferences(true);
}

void TaskPressPull::onRemoveFace()
{
    auto list = faces();
    const auto selected = faceList->selectedItems();
    if (selected.isEmpty()) {
        return;
    }
    for (auto* item : selected) {
        auto name = item->text().toStdString();
        list.erase(std::remove(list.begin(), list.end(), name), list.end());
    }
    auto* feat = feature();
    vp->highlightReferences(false);
    feat->Base.setValue(feat->getBaseObject(true), list);
    refreshFaceList();
    recompute();
    if (pickButton->isChecked()) {
        vp->highlightReferences(true);
    }
}

void TaskPressPull::refreshFaceList()
{
    faceList->clear();
    for (const auto& f : faces()) {
        faceList->addItem(QString::fromStdString(f));
    }
    removeButton->setEnabled(faceList->count() > 0);
}

void TaskPressPull::onDistanceChanged(double value)
{
    if (auto* feat = feature()) {
        feat->Distance.setValue(value);
        recompute();
    }
}

void TaskPressPull::onFlip()
{
    distance->setValue(-distance->rawValue());  // triggers onDistanceChanged
}

void TaskPressPull::onModeChanged(int index)
{
    if (auto* feat = feature()) {
        feat->Mode.setValue(static_cast<long>(index));
        recompute();
    }
}

void TaskPressPull::onRefineToggled(bool on)
{
    if (auto* feat = feature()) {
        feat->Refine.setValue(on);
        recompute();
    }
}

void TaskPressPull::recompute()
{
    auto* feat = feature();
    if (!feat) {
        return;
    }
    feat->recomputeFeature();
    if (feat->isError()) {
        Base::Console().warning("Press Pull: {}\n", feat->getStatusString());
    }
}

// ---------------------------------------------------------------------------
// TaskDlgPressPull
// ---------------------------------------------------------------------------

TaskDlgPressPull::TaskDlgPressPull(ViewProviderPressPull* vp)
    : vp(vp)
    , parameter(new TaskPressPull(vp))
{
    Content.push_back(parameter);
}

TaskDlgPressPull::~TaskDlgPressPull() = default;

void TaskDlgPressPull::open()
{
    // Start in face-picking mode for a fresh feature with no faces yet
    parameter->setPicking(parameter->faces().empty());
}

bool TaskDlgPressPull::accept()
{
    auto* feat = parameter->feature();
    if (!feat) {
        return true;
    }
    parameter->setPicking(false);

    // Re-issue the final values as Python so they end up in macros / the console
    std::ostringstream faces;
    for (const auto& f : parameter->faces()) {
        faces << "'" << f << "',";
    }
    App::DocumentObject* base = feat->getBaseObject(true);
    if (base) {
        FCMD_OBJ_CMD(feat, "Base = (" << Gui::Command::getObjectCmd(base) << ",[" << faces.str() << "])");
    }
    FCMD_OBJ_CMD(feat, "Distance = " << feat->Distance.getValue());
    FCMD_OBJ_CMD(feat, "Mode = '" << feat->Mode.getValueAsString() << "'");
    FCMD_OBJ_CMD(feat, "Refine = " << (feat->Refine.getValue() ? "True" : "False"));

    Gui::cmdAppDocument(feat->getDocument(), "recompute()");
    if (!feat->isValid()) {
        Base::Console().error("Press Pull: {}\n", feat->getStatusString());
        return false;  // keep the dialog open so the user can fix it
    }

    if (base) {
        Gui::cmdAppObjectHide(base);
    }
    Gui::cmdGuiDocument(feat, "resetEdit()");
    feat->getDocument()->commitTransaction();
    return true;
}

bool TaskDlgPressPull::reject()
{
    auto* feat = parameter->feature();
    parameter->setPicking(false);
    if (!feat) {
        return true;
    }

    App::Document* doc = feat->getDocument();
    App::DocumentObject* previous = feat->getBaseObject(true);
    App::DocumentObjectT previousT(previous);
    App::DocumentObjectWeakPtrT weak(feat);

    doc->abortTransaction();

    // If the abort deleted the new feature, show the previous solid again
    if (weak.expired()) {
        if (auto* prev = previousT.getObject()) {
            if (auto* pvp = Gui::Application::Instance->getViewProvider(prev)) {
                pvp->show();
            }
        }
    }
    Gui::cmdAppDocument(doc, "recompute()");
    Gui::cmdGuiDocument(doc, "resetEdit()");
    return true;
}
