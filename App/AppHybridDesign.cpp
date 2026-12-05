// SPDX-License-Identifier: LGPL-2.1-or-later

#include <Base/Console.h>
#include <Base/Interpreter.h>
#include <Base/PyObjectBase.h>

#include "FeaturePressPull.h"

namespace HybridDesign
{
class Module: public Py::ExtensionModule<Module>
{
public:
    Module()
        : Py::ExtensionModule<Module>("HybridDesign")
    {
        initialize("HybridDesign: Fusion-style direct edits for PartDesign bodies.");
    }
};

PyObject* initModule()
{
    return Base::Interpreter().addModule(new Module);
}
}  // namespace HybridDesign

/* Python entry */
PyMOD_INIT_FUNC(HybridDesign)
{
    // Our features derive from PartDesign types: make sure they are registered first.
    try {
        Base::Interpreter().runString("import Part");
        Base::Interpreter().runString("import PartDesign");
    }
    catch (const Base::Exception& e) {
        PyErr_SetString(PyExc_ImportError, e.what());
        PyMOD_Return(nullptr);
    }

    PyObject* mod = HybridDesign::initModule();

    // clang-format off
    HybridDesign::FeaturePressPull ::init();
    // clang-format on

    Base::Console().log("Loading HybridDesign module... done\n");
    PyMOD_Return(mod);
}
