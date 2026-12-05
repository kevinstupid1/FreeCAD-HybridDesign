# SPDX-License-Identifier: LGPL-2.1-or-later

include_directories(
    SYSTEM
    ${nlohmann_json_INCLUDE_DIRS}
)

set(HybridDesignGui_LIBS
    HybridDesign
    PartDesignGui
    PartGui
    FreeCADGui
)

qt_add_resources(HybridDesignGui_QRC_SRCS
    Resources/HybridDesign.qrc
    OPTIONS ${FREECAD_RCC_OPTIONS}
)

set(HybridDesignGui_SRCS
    ${HybridDesignGui_QRC_SRCS}
    AppHybridDesignGui.cpp
    Command.cpp
    TaskPressPull.cpp
    TaskPressPull.h
    ViewProviderPressPull.cpp
    ViewProviderPressPull.h
)

add_library(HybridDesignGui SHARED ${HybridDesignGui_SRCS})

target_include_directories(
    HybridDesignGui
    PRIVATE
    ${CMAKE_BINARY_DIR}
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(HybridDesignGui ${HybridDesignGui_LIBS})

if (MSVC)
    target_compile_options(HybridDesignGui PRIVATE /wd4251 /wd4275)
endif()

target_compile_warn_error(HybridDesignGui)

SET_BIN_DIR(HybridDesignGui)
SET_PYTHON_PREFIX_SUFFIX(HybridDesignGui)

INSTALL(TARGETS HybridDesignGui DESTINATION ${CMAKE_INSTALL_LIBDIR})
