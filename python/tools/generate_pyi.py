"""Writes the type stubs sowx.pyi of a built pivy.gui.sowx (mypy stubgen).

usage: generate_pyi.py <sowx.py> <output directory>

stubgen reads the SWIG proxy module as a member of the pivy.gui package, so
it runs on a copy inside an empty package skeleton.
"""
import os
import pathlib
import shutil
import sys
import tempfile

from mypy.stubgen import main as stubgen


def generate(proxy, outdir):
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp)
        package = root / "src" / "pivy" / "gui"
        package.mkdir(parents=True)
        (root / "src" / "pivy" / "__init__.py").touch()
        (package / "__init__.py").touch()
        shutil.copy(proxy, package / "sowx.py")
        stubs = root / "stubs"
        sys.argv = ["stubgen", "pivy/gui/sowx.py", "-o", str(stubs), "--quiet"]
        cwd = pathlib.Path.cwd()
        try:
            os.chdir(root / "src")
            stubgen()
        finally:
            os.chdir(cwd)
        outdir.mkdir(parents=True, exist_ok=True)
        shutil.copy(stubs / "pivy" / "gui" / "sowx.pyi", outdir / "sowx.pyi")


if __name__ == "__main__":
    generate(pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve())
