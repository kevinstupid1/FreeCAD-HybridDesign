// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include <App/DocumentObserver.h>
#include <Gui/Selection/Selection.h>
#include <Gui/TaskView/TaskDialog.h>
#include <Gui/TaskView/TaskView.h>

class QCheckBox;
class QComboBox;
class QListWidget;
class QPushButton;

namespace Gui
{
class QuantitySpinBox;
}

namespace HybridDesign
{
class FeaturePressPull;
}

namespace HybridDesignGui
{

class ViewProviderPressPull;

/// Parameter box: face list, distance, mode, refine
class TaskPressPull: public Gui::TaskView::TaskBox, public Gui::SelectionObserver
{
    Q_OBJECT

public:
    explicit TaskPressPull(ViewProviderPressPull* vp, QWidget* parent = nullptr);
    ~TaskPressPull() override;

    HybridDesign::FeaturePressPull* feature() const;
    std::vector<std::string> faces() const;
    void setPicking(bool on);

private Q_SLOTS:
    void onPickToggled(bool on);
    void onRemoveFace();
    void onDistanceChanged(double value);
    void onFlip();
    void onModeChanged(int index);
    void onRefineToggled(bool on);

private:
    void onSelectionChanged(const Gui::SelectionChanges& msg) override;
    void toggleFace(const std::string& face);
    void writeFacesToFeature();
    void refreshFaceList();
    void recompute();

    ViewProviderPressPull* vp;
    App::DocumentObjectT featureT;

    QListWidget* faceList {nullptr};
    QPushButton* pickButton {nullptr};
    QPushButton* removeButton {nullptr};
    Gui::QuantitySpinBox* distance {nullptr};
    QPushButton* flipButton {nullptr};
    QComboBox* mode {nullptr};
    QCheckBox* refine {nullptr};
};

/// The dialog: owns the parameter box, commits/aborts the document transaction
class TaskDlgPressPull: public Gui::TaskView::TaskDialog
{
    Q_OBJECT

public:
    explicit TaskDlgPressPull(ViewProviderPressPull* vp);
    ~TaskDlgPressPull() override;

    ViewProviderPressPull* viewProvider() const
    {
        return vp;
    }

    void open() override;
    bool accept() override;
    bool reject() override;
    bool isAllowedAlterDocument() const override
    {
        return false;
    }

private:
    ViewProviderPressPull* vp;
    TaskPressPull* parameter;
};

}  // namespace HybridDesignGui
