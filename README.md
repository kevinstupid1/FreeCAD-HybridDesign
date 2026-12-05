# FreeCAD-HybridDesign

Fusion 360-style **hybrid modeling** for a personal FreeCAD fork: direct edits
(Press Pull, ...) that live inside a PartDesign Body's parametric history.

This repository is a **git submodule** of the fork at `src/Mod/HybridDesign`.
The fork itself only adds a 3-file CMake build hook, so `git rebase upstream/main`
stays conflict-free.

## Features

| Command | Shortcut | What it does |
|---|---|---|
| `HybridDesign_PressPull` | `Q` | Moves selected faces along their normals. **Offset** mode extends the adjacent faces (Fusion-like, planar and curved faces); **Extrude** mode sweeps planar faces and creates a step. |

Delete Face already exists upstream as `PartDesign_Defeaturing`.

Press Pull is a `PartDesign::DressUp`-derived feature, so it re-runs when an
earlier sketch/feature changes, works with Tip/rollback, and references faces
through FreeCAD's topological naming (element maps).

The command is added to PartDesign's *Dress-Up Features* toolbar and menu via
`Gui.addWorkbenchManipulator` — no PartDesign file is modified.

## Layout

```
App/   HybridOps.*          pure OCCT operations (headless-testable)
       FeaturePressPull.*   PartDesign feature
Gui/   Command.cpp, TaskPressPull.*, ViewProviderPressPull.*, Resources/
HybridDesignTests/          FreeCADCmd -t HybridDesignTests.TestPressPull
```

Gui code only uses classes exported from PartDesignGui (`ViewProviderDressUp`),
because PartDesign's task-panel classes are not exported on Windows.

## Build

Enabled by `-DBUILD_HYBRIDDESIGN=ON` (default ON in the fork).

```
git clone --recurse-submodules -b kevin/hybrid https://github.com/kevinstupid1/FreeCAD.git
```

## Test

```
FreeCADCmd -t HybridDesignTests.TestPressPull
```
