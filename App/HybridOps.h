// SPDX-License-Identifier: LGPL-2.1-or-later
//
// Pure geometry operations for HybridDesign. No App::Document, no Qt:
// everything here can be unit-tested headless.

#pragma once

#include <vector>

#include <gp_Vec.hxx>

#include <Mod/Part/App/TopoShape.h>
#include <Mod/HybridDesign/HybridDesignGlobal.h>

namespace HybridDesign
{

/// How Press Pull moves the selected faces
enum class PressPullMode
{
    /// Offset the faces along their normals and extend/trim the adjacent faces
    /// (Fusion 360 "Press Pull" / "Offset Face" behaviour). Works on planar and
    /// curved faces.
    Offset = 0,
    /// Sweep each (planar) face along its normal and fuse/cut the swept volume.
    /// Adjacent faces are NOT extended, a step is created instead. Most robust.
    Extrude = 1
};

/// Element-map op code written into topological names of generated elements
constexpr const char* PressPullOpCode = "HPP";

/// Outward unit normal of a face at its parametric centre (respects orientation).
HybridDesignExport gp_Vec faceOutwardNormal(const Part::TopoShape& face);

/**
 * Move the given faces of @p base by @p distance along their outward normals.
 * Positive distance adds material, negative removes it.
 *
 * @param base     solid shape the faces belong to (same coordinate system)
 * @param faces    faces of @p base (as returned by getSubTopoShape)
 * @param distance signed offset
 * @param mode     see PressPullMode
 * @return the resulting shape with element maps, never null
 * @throws Base::CADKernelError / Base::ValueError on failure
 */
HybridDesignExport Part::TopoShape pressPull(
    const Part::TopoShape& base,
    const std::vector<Part::TopoShape>& faces,
    double distance,
    PressPullMode mode
);

}  // namespace HybridDesign
