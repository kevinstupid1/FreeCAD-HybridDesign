# SPDX-License-Identifier: LGPL-2.1-or-later
# HybridDesign: Fusion 360-style direct edits for PartDesign bodies.
# The C++ module is imported on demand (e.g. when a document containing
# HybridDesign::FeaturePressPull is opened, FreeCAD auto-imports "HybridDesign").

FreeCAD.__unit_test__ += ["HybridDesignTests.TestPressPull"]
