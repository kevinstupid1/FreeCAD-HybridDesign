# SPDX-License-Identifier: LGPL-2.1-or-later
# Adds the HybridDesign commands to the PartDesign workbench without touching
# any PartDesign source file (WorkbenchManipulator API).


class _HybridDesignManipulator:
    def modifyToolBars(self):
        return [
            {"append": "HybridDesign_PressPull", "toolBar": "Part Design Dress-Up Features"},
        ]

    def modifyMenuBar(self):
        # Insert right before Defeaturing in Part Design > Apply a dress-up feature
        return [
            {"insert": "HybridDesign_PressPull", "menuItem": "PartDesign_Defeaturing"},
        ]


def _hybrid_design_setup():
    try:
        import HybridDesignGui  # registers commands, view providers and icons
    except Exception as exc:  # never break FreeCAD start-up because of the fork module
        FreeCAD.Console.PrintError(f"HybridDesign: GUI module failed to load: {exc}\n")
        return
    if not getattr(Gui, "_HybridDesignManipulator", None):
        Gui._HybridDesignManipulator = _HybridDesignManipulator()
        Gui.addWorkbenchManipulator(Gui._HybridDesignManipulator)


_hybrid_design_setup()
