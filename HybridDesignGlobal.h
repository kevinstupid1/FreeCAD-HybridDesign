// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include <FCGlobal.h>

#ifndef HybridDesignExport
# ifdef HybridDesign_EXPORTS
#  define HybridDesignExport FREECAD_DECL_EXPORT
# else
#  define HybridDesignExport FREECAD_DECL_IMPORT
# endif
#endif

#ifndef HybridDesignGuiExport
# ifdef HybridDesignGui_EXPORTS
#  define HybridDesignGuiExport FREECAD_DECL_EXPORT
# else
#  define HybridDesignGuiExport FREECAD_DECL_IMPORT
# endif
#endif
