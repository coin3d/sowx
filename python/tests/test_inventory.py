"""API inventory gate (M2): every class exposed by pivy.gui.sowx is used by
the tests, and the tests use no class that is not exposed.

The exposed classes are read from the built module; the covered ones are
the sowx.<Class> references of the other test files.
"""
import inspect
import pathlib
import re

from pivy.gui import sowx

TESTS = pathlib.Path(__file__).resolve().parent


def exposed():
    return {
        name for name, obj in vars(sowx).items()
        if inspect.isclass(obj) and name.startswith("SoWx")
        and obj.__module__ == sowx.__name__
    }


def covered():
    names = set()
    for path in TESTS.glob("test_*.py"):
        if path.name == pathlib.Path(__file__).name:
            continue
        names.update(re.findall(r"\bsowx\.(SoWx\w*)\b", path.read_text()))
    return names


def test_every_exposed_class_is_tested():
    missing = exposed() - covered()
    assert not missing, "exposed classes without tests: %s" % sorted(missing)


def test_tests_use_only_exposed_classes():
    unknown = covered() - exposed()
    assert not unknown, "tested classes not exposed: %s" % sorted(unknown)
