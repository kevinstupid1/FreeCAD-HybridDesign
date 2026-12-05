// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include <Mod/PartDesign/Gui/ViewProviderDressUp.h>
#include <Mod/HybridDesign/HybridDesignGlobal.h>

namespace HybridDesignGui
{

/**
 * View provider for HybridDesign::FeaturePressPull.
 *
 * Reuses PartDesignGui::ViewProviderDressUp (exported) for body integration,
 * preview shape and reference highlighting, but opens its own task dialog,
 * because PartDesign's task-panel classes are not exported from PartDesignGui.
 */
class HybridDesignGuiExport ViewProviderPressPull: public PartDesignGui::ViewProviderDressUp
{
    PROPERTY_HEADER_WITH_OVERRIDE(HybridDesignGui::ViewProviderPressPull);

public:
    ViewProviderPressPull();

    const std::string& featureName() const override;
    void setupContextMenu(QMenu* menu, QObject* receiver, const char* member) override;

protected:
    bool setEdit(int ModNum) override;
};

}  // namespace HybridDesignGui
