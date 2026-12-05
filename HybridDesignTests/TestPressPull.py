# SPDX-License-Identifier: LGPL-2.1-or-later
# Headless tests:  FreeCADCmd -t HybridDesignTests.TestPressPull

import unittest

import FreeCAD
import Part  # noqa: F401
import PartDesign  # noqa: F401
import HybridDesign  # noqa: F401

TOL = 1e-6


def _top_face_name(shape):
    """Name of the planar face with the highest centre whose normal points +Z."""
    best, best_z = None, None
    for i, f in enumerate(shape.Faces, start=1):
        try:
            n = f.normalAt(*f.Surface.parameter(f.CenterOfMass))
        except Exception:
            continue
        if n.z > 0.999 and (best_z is None or f.CenterOfMass.z > best_z):
            best, best_z = f"Face{i}", f.CenterOfMass.z
    return best


class TestPressPull(unittest.TestCase):
    def setUp(self):
        self.doc = FreeCAD.newDocument("HybridPressPull")
        self.body = self.doc.addObject("PartDesign::Body", "Body")
        self.box = self.body.newObject("PartDesign::AdditiveBox", "Box")
        self.box.Length = self.box.Width = self.box.Height = 10
        self.doc.recompute()

    def tearDown(self):
        FreeCAD.closeDocument(self.doc.Name)

    def _press_pull(self, base, distance, mode="Offset"):
        pp = self.body.newObject("HybridDesign::FeaturePressPull", "PressPull")
        pp.Base = (base, [_top_face_name(base.Shape)])
        pp.Distance = distance
        pp.Mode = mode
        self.doc.recompute()
        self.assertTrue(pp.isValid(), pp.getStatusString())
        return pp

    def test_pull_box_offset(self):
        pp = self._press_pull(self.box, 5)
        self.assertAlmostEqual(pp.Shape.Volume, 1500, delta=TOL * 1500)

    def test_push_box_offset(self):
        pp = self._press_pull(self.box, -3)
        self.assertAlmostEqual(pp.Shape.Volume, 700, delta=TOL * 700)

    def test_pull_box_extrude(self):
        pp = self._press_pull(self.box, 5, "Extrude")
        self.assertAlmostEqual(pp.Shape.Volume, 1500, delta=TOL * 1500)
        # Refine is on by default: still a simple box, 6 faces
        self.assertEqual(len(pp.Shape.Faces), 6)

    def _chamfered(self):
        ch = self.body.newObject("PartDesign::Chamfer", "Chamfer")
        # front-top edge (y = 0, z = 10)
        edge = None
        for i, e in enumerate(self.box.Shape.Edges, start=1):
            a, b = e.Vertexes[0].Point, e.Vertexes[-1].Point
            if abs(a.z - 10) < TOL and abs(b.z - 10) < TOL and abs(a.y) < TOL and abs(b.y) < TOL:
                edge = f"Edge{i}"
        ch.Base = (self.box, [edge])
        ch.Size = 3
        self.doc.recompute()
        self.assertAlmostEqual(ch.Shape.Volume, 955, delta=1e-3)
        return ch

    def test_offset_extends_chamfer(self):
        # Fusion-like: the chamfer face is extended, values verified against OCCT directly
        ch = self._chamfered()
        pp = self._press_pull(ch, 4, "Offset")
        self.assertAlmostEqual(pp.Shape.Volume, 1155, delta=1e-3)

    def test_extrude_creates_step(self):
        ch = self._chamfered()
        pp = self._press_pull(ch, 4, "Extrude")
        self.assertAlmostEqual(pp.Shape.Volume, 1235, delta=1e-3)

    def test_parametric_update(self):
        # Changing an earlier feature re-runs Press Pull (it lives in the history)
        pp = self._press_pull(self.box, 5)
        self.box.Height = 20
        self.doc.recompute()
        self.assertTrue(pp.isValid(), pp.getStatusString())
        self.assertAlmostEqual(pp.Shape.Volume, 2500, delta=TOL * 2500)

    def test_save_reload(self):
        import os
        import tempfile

        pp = self._press_pull(self.box, 5)
        path = os.path.join(tempfile.mkdtemp(), "pp.FCStd")
        self.doc.saveAs(path)
        FreeCAD.closeDocument(self.doc.Name)
        self.doc = FreeCAD.openDocument(path)
        pp = self.doc.getObject("PressPull")
        self.assertEqual(pp.TypeId, "HybridDesign::FeaturePressPull")
        self.doc.getObject("Box").Height = 12
        self.doc.recompute()
        self.assertTrue(pp.isValid(), pp.getStatusString())
        self.assertAlmostEqual(pp.Shape.Volume, 1700, delta=TOL * 1700)

    def test_no_faces_passthrough(self):
        pp = self.body.newObject("HybridDesign::FeaturePressPull", "PressPull")
        pp.Base = (self.box, [])
        self.doc.recompute()
        self.assertTrue(pp.isValid(), pp.getStatusString())
        self.assertAlmostEqual(pp.Shape.Volume, 1000, delta=TOL * 1000)


if __name__ == "__main__":
    unittest.main()
