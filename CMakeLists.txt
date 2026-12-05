# SPDX-License-Identifier: LGPL-2.1-or-later
# HybridDesign: Fusion 360-style direct edits (Press Pull, ...) inside PartDesign bodies.

add_subdirectory(App)
if(BUILD_GUI)
    add_subdirectory(Gui)
endif(BUILD_GUI)

set(HybridDesign_Scripts
    Init.py
)
if(BUILD_GUI)
    list(APPEND HybridDesign_Scripts InitGui.py)
endif(BUILD_GUI)

set(HybridDesign_TestScripts
    HybridDesignTests/__init__.py
    HybridDesignTests/TestPressPull.py
)

add_custom_target(HybridDesignScripts ALL SOURCES ${HybridDesign_Scripts} ${HybridDesign_TestScripts})
fc_target_copy_resource(HybridDesignScripts
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_BINARY_DIR}/Mod/HybridDesign
    ${HybridDesign_Scripts}
    ${HybridDesign_TestScripts}
)

INSTALL(FILES ${HybridDesign_Scripts} DESTINATION Mod/HybridDesign)
INSTALL(FILES ${HybridDesign_TestScripts} DESTINATION Mod/HybridDesign/HybridDesignTests)
