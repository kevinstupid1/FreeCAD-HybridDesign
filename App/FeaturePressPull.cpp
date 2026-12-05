// SPDX-License-Identifier: LGPL-2.1-or-later

#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <Standard_Failure.hxx>

#include <QCoreApplication>

#include <Base/Exception.h>
#include <Mod/Part/App/TopoShape.h>

#include "FeaturePressPull.h"
#include "HybridOps.h"

using namespace HybridDesign;

PROPERTY_SOURCE(HybridDesign::FeaturePressPull, PartDesign::DressUp)

// Order must match HybridDesign::PressPullMode
const char* FeaturePressPull::ModeEnums[] = {"Offset", "Extrude", nullptr};

FeaturePressPull::FeaturePressPull()
{
    ADD_PROPERTY_TYPE(
        Distance,
        (5.0),
        "PressPull",
        App::Prop_None,
        "Signed distance along the face normal (positive adds material)"
    );
    ADD_PROPERTY_TYPE(
        Mode,
        (static_cast<long>(PressPullMode::Offset)),
        "PressPull",
        App::Prop_None,
        "Offset: extend adjacent faces (Fusion-like). Extrude: sweep planar faces, creates a step"
    );
    Mode.setEnums(ModeEnums);

    // Press Pull almost always leaves coplanar seams behind; refine by default.
    Refine.setValue(true);
}

short FeaturePressPull::mustExecute() const
{
    if (Distance.isTouched() || Mode.isTouched()) {
        return 1;
    }
    return DressUp::mustExecute();
}

App::DocumentObjectExecReturn* FeaturePressPull::execute()
{
    if (onlyHaveRefined()) {
        return App::DocumentObject::StdReturn;
    }

    Part::TopoShape baseShape;
    try {
        baseShape = getBaseTopoShape();
    }
    catch (Base::Exception& e) {
        return new App::DocumentObjectExecReturn(e.what());
    }
    baseShape.setTransform(Base::Matrix4D());

    std::vector<Part::TopoShape> faces;
    try {
        faces = getFaces(baseShape);
    }
    catch (Base::Exception& e) {
        return new App::DocumentObjectExecReturn(e.what());
    }

    this->positionByBaseFeature();

    if (faces.empty()) {
        // Nothing selected yet (e.g. while the task panel is open): pass through.
        this->Shape.setValue(getSolid(baseShape));
        return App::DocumentObject::StdReturn;
    }

    try {
        auto mode = static_cast<PressPullMode>(Mode.getValue());
        Part::TopoShape res = pressPull(baseShape, faces, Distance.getValue(), mode);

        this->rawShape = res;
        res = refineShapeIfActive(res);

        if (!isSingleSolidRuleSatisfied(res.getShape())) {
            return new App::DocumentObjectExecReturn(
                QT_TRANSLATE_NOOP("Exception", "Press Pull did not produce a single solid")
            );
        }
        this->Shape.setValue(getSolid(res));
    }
    catch (Base::Exception& e) {
        return new App::DocumentObjectExecReturn(e.what());
    }
    catch (Standard_Failure& e) {
        return new App::DocumentObjectExecReturn(e.GetMessageString());
    }

    return App::DocumentObject::StdReturn;
}

void FeaturePressPull::updatePreviewShape()
{
    // Preview = material added + material removed, shown on top of the base.
    Part::TopoShape result = Shape.getShape();
    Part::TopoShape base;
    try {
        base = getBaseTopoShape();
    }
    catch (...) {
        PreviewShape.setValue(TopoDS_Shape());
        return;
    }
    if (result.isNull() || base.isNull()) {
        PreviewShape.setValue(TopoDS_Shape());
        return;
    }
    base.setTransform(Base::Matrix4D());
    result.setTransform(Base::Matrix4D());

    try {
        TopoDS_Shape preview;
        if (Distance.getValue() >= 0) {
            BRepAlgoAPI_Cut added(result.getShape(), base.getShape());
            if (added.IsDone()) {
                preview = added.Shape();
            }
        }
        else {
            BRepAlgoAPI_Cut removed(base.getShape(), result.getShape());
            if (removed.IsDone()) {
                preview = removed.Shape();
            }
        }
        PreviewShape.setValue(preview.IsNull() ? TopoDS_Shape() : Part::TopoShape(preview));
    }
    catch (...) {
        PreviewShape.setValue(TopoDS_Shape());
    }
}
