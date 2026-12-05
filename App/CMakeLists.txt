# SPDX-License-Identifier: LGPL-2.1-or-later

disable_occt8_deprecation_warnings()

include_directories(
    SYSTEM
    ${nlohmann_json_INCLUDE_DIRS}
)

set(HybridDesign_LIBS
    ${OCC_LIBRARIES}
    ${OCC_DEBUG_LIBRARIES}
    PartDesign
    Part
    FreeCADApp
)

set(HybridDesign_SRCS
    AppHybridDesign.cpp
    FeaturePressPull.cpp
    FeaturePressPull.h
    HybridOps.cpp
    HybridOps.h
    ../HybridDesignGlobal.h
)

add_library(HybridDesign SHARED ${HybridDesign_SRCS})

target_include_directories(
    HybridDesign
    PRIVATE
    ${CMAKE_BINARY_DIR}
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_directories(HybridDesign PUBLIC ${OCC_LIBRARY_DIR})
target_link_libraries(HybridDesign ${HybridDesign_LIBS})

if (MSVC)
    target_compile_options(HybridDesign PRIVATE /wd4251 /wd4275)
endif()

target_compile_warn_error(HybridDesign)

SET_BIN_DIR(HybridDesign)
SET_PYTHON_PREFIX_SUFFIX(HybridDesign)

INSTALL(TARGETS HybridDesign DESTINATION ${CMAKE_INSTALL_LIBDIR})
