// SPDX-License-Identifier: LGPL-2.1-or-later

#include <BRepAdaptor_Surface.hxx>
#include <BRepOffset_MakeOffset.hxx>
#include <BRepTools.hxx>
#include <GeomAbs_JoinType.hxx>
#include <GeomLProp_SLProps.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ListOfShape.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <BRep_Tool.hxx>

#include <Base/Exception.h>

#include "HybridOps.h"

using Part::TopoShape;

namespace HybridDesign
{

namespace
{

/// Shape-history adapter so the offset result gets proper topological names
struct MapperOffset: TopoShape::Mapper
{
    BRepOffset_MakeOffset& maker;
    explicit MapperOffset(BRepOffset_MakeOffset& m)
        : maker(m)
    {}

    const std::vector<TopoDS_Shape>& modified(const TopoDS_Shape& s) const override
    {
        _res.clear();
        try {
            for (TopTools_ListIteratorOfListOfShape it(maker.Modified(s)); it.More(); it.Next()) {
                _res.push_back(it.Value());
            }
        }
        catch (const Standard_Failure&) {
        }
        return _res;
    }

    const std::vector<TopoDS_Shape>& generated(const TopoDS_Shape& s) const override
    {
        _res.clear();
        try {
            for (TopTools_ListIteratorOfListOfShape it(maker.Generated(s)); it.More(); it.Next()) {
                _res.push_back(it.Value());
            }
        }
        catch (const Standard_Failure&) {
        }
        return _res;
    }
};

TopoShape pressPullOffset(const TopoShape& base, const std::vector<TopoShape>& faces, double distance)
{
    BRepOffset_MakeOffset maker;
    // Global offset 0: only the faces given SetOffsetOnFace move.
    maker.Initialize(
        base.getShape(),
        0.0,
        Precision::Confusion(),
        BRepOffset_Skin,
        /*Intersection*/ Standard_False,
        /*SelfInter*/ Standard_False,
        GeomAbs_Intersection,
        /*Thickening*/ Standard_False
    );
    for (const auto& face : faces) {
        maker.SetOffsetOnFace(TopoDS::Face(face.getShape()), distance);
    }
    maker.MakeOffsetShape();
    if (!maker.IsDone() || maker.Shape().IsNull()) {
        FC_THROWM(
            Base::CADKernelError,
            "Press Pull (Offset) failed (OCCT error " << static_cast<int>(maker.Error())
                                                      << "). Try Extrude mode or a smaller distance."
        );
    }

    TopoShape offset(0, base.Hasher);
    offset.makeShapeWithElementMap(maker.Shape(), MapperOffset(maker), {base}, PressPullOpCode);

    // BRepOffset in Skin mode returns a shell for a closed input; close it into a solid.
    if (offset.shapeType(/*silent*/ true) == TopAbs_SHELL || !offset.hasSubShape(TopAbs_SOLID)) {
        offset = TopoShape(0, base.Hasher).makeElementSolid(offset, PressPullOpCode);
    }
    return offset;
}

TopoShape pressPullExtrude(const TopoShape& base, const std::vector<TopoShape>& faces, double distance)
{
    std::vector<TopoShape> tools;
    tools.reserve(faces.size());
    for (const auto& face : faces) {
        if (!face.isPlanarFace()) {
            FC_THROWM(
                Base::ValueError,
                "Press Pull (Extrude) only supports planar faces. Use Offset mode for curved faces."
            );
        }
        gp_Vec dir = faceOutwardNormal(face) * distance;
        tools.push_back(face.makeElementPrism(dir, PressPullOpCode));
    }

    std::vector<TopoShape> args {base};
    args.insert(args.end(), tools.begin(), tools.end());
    TopoShape res(0, base.Hasher);
    if (distance > 0) {
        res.makeElementFuse(args, PressPullOpCode);
    }
    else {
        res.makeElementCut(args, PressPullOpCode);
    }
    return res;
}

}  // namespace

gp_Vec faceOutwardNormal(const TopoShape& face)
{
    const TopoDS_Face& f = TopoDS::Face(face.getShape());
    BRepAdaptor_Surface adapt(f);
    double u = 0.5 * (adapt.FirstUParameter() + adapt.LastUParameter());
    double v = 0.5 * (adapt.FirstVParameter() + adapt.LastVParameter());
    GeomLProp_SLProps props(BRep_Tool::Surface(f), u, v, 1, Precision::Confusion());
    if (!props.IsNormalDefined()) {
        FC_THROWM(Base::CADKernelError, "Cannot determine face normal");
    }
    gp_Vec n(props.Normal());
    if (f.Orientation() == TopAbs_REVERSED) {
        n.Reverse();
    }
    return n;
}

TopoShape pressPull(
    const TopoShape& base,
    const std::vector<TopoShape>& faces,
    double distance,
    PressPullMode mode
)
{
    if (base.isNull()) {
        FC_THROWM(Base::ValueError, "Press Pull: base shape is null");
    }
    if (faces.empty() || std::abs(distance) < Precision::Confusion()) {
        return base;
    }
    try {
        TopoShape res = (mode == PressPullMode::Offset)
            ? pressPullOffset(base, faces, distance)
            : pressPullExtrude(base, faces, distance);
        if (res.isNull()) {
            FC_THROWM(Base::CADKernelError, "Press Pull produced an empty shape");
        }
        return res;
    }
    catch (const Standard_Failure& e) {
        FC_THROWM(Base::CADKernelError, "Press Pull: " << e.GetMessageString());
    }
}

}  // namespace HybridDesign
