"""Import hook of the pivy-sowx wheel (loaded by pivy_gui_sowx.pth).

pivy.gui is a regular package owned by pivy: when the wheel is installed in
another site-packages than pivy (a virtual environment using the system
pivy, a --user install), its pivy/gui/sowx.py is not inside that package.
This finder, last in sys.meta_path, serves pivy.gui.sowx and
pivy.gui._sowx from the wheel when the normal import does not find them.
"""
import importlib.machinery
import os
import sys

_DIRECTORY = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pivy", "gui")
_MODULES = ("pivy.gui.sowx", "pivy.gui._sowx")


class PivyGuiSowxFinder:
    @classmethod
    def find_spec(cls, name, path=None, target=None):
        if name not in _MODULES:
            return None
        return importlib.machinery.PathFinder.find_spec(name, [_DIRECTORY])


if PivyGuiSowxFinder not in sys.meta_path:
    sys.meta_path.append(PivyGuiSowxFinder)
