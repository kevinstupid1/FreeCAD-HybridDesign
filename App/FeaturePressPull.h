// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include <App/PropertyStandard.h>
#include <App/PropertyUnits.h>
#include <Mod/PartDesign/App/FeatureDressUp.h>
#include <Mod/HybridDesign/HybridDesignGlobal.h>

namespace HybridDesign
{

/**
 * Press Pull: move one or more faces of the previous solid along their normals.
 *
 * It is a regular PartDesign feature (derived from DressUp, like Fillet or
 * Defeaturing), so it lives in the Body's history: editing an earlier sketch
 * re-runs it, the Tip can be moved before/after it, and it can be patterned.
 *
 * Base     : previous feature + face references (TNP-aware via shadow subs)
 * Distance : signed, > 0 adds material, < 0 removes material
 * Mode     : Offset (extend neighbours, Fusion-like) or Extrude (step)
 */
class HybridDesignExport FeaturePressPull: public PartDesign::DressUp
{
    PROPERTY_HEADER_WITH_OVERRIDE(HybridDesign::FeaturePressPull);

public:
    FeaturePressPull();

    App::PropertyDistance Distance;
    App::PropertyEnumeration Mode;

    App::DocumentObjectExecReturn* execute() override;
    short mustExecute() const override;
    void updatePreviewShape() override;

    const char* getViewProviderName() const override
    {
        return "HybridDesignGui::ViewProviderPressPull";
    }

private:
    static const char* ModeEnums[];
};

}  // namespace HybridDesign
