// SPDX-License-Identifier: LGPL-2.1-or-later

#include <Base/Console.h>
#include <Base/Interpreter.h>
#include <Base/PyObjectBase.h>
#include <Gui/Application.h>
#include <Gui/Language/Translator.h>

#include "ViewProviderPressPull.h"

void CreateHybridDesignCommands();

void loadHybridDesignResource()
{
    Q_INIT_RESOURCE(HybridDesign);
    Gui::Translator::instance()->refresh();
}

namespace HybridDesignGui
{
class Module: public Py::ExtensionModule<Module>
{
public:
    Module()
        : Py::ExtensionModule<Module>("HybridDesignGui")
    {
        initialize("GUI part of the HybridDesign module.");
    }
};

PyObject* initModule()
{
    return Base::Interpreter().addModule(new Module);
}
}  // namespace HybridDesignGui

/* Python entry */
PyMOD_INIT_FUNC(HybridDesignGui)
{
    if (!Gui::Application::Instance) {
        PyErr_SetString(PyExc_ImportError, "Cannot load Gui module in console application.");
        PyMOD_Return(nullptr);
    }

    try {
        Base::Interpreter().runString("import HybridDesign");
        Base::Interpreter().runString("import PartDesignGui");
    }
    catch (const Base::Exception& e) {
        PyErr_SetString(PyExc_ImportError, e.what());
        PyMOD_Return(nullptr);
    }

    PyObject* mod = HybridDesignGui::initModule();

    CreateHybridDesignCommands();
    // clang-format off
    HybridDesignGui::ViewProviderPressPull ::init();
    // clang-format on

    loadHybridDesignResource();

    Base::Console().log("Loading GUI of HybridDesign module... done\n");
    PyMOD_Return(mod);
}
