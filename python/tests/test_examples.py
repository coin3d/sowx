"""Every example of python/examples ends with exit code 0 (WP7, M2)."""
import os
import pathlib

import pytest

from conftest import has_display, run_script

EXAMPLES = sorted(pathlib.Path(os.environ.get(
    "SOWX_PYTHON_EXAMPLES_DIR",
    pathlib.Path(__file__).resolve().parent.parent / "examples")).glob("*.py"))


def test_examples_exist():
    assert EXAMPLES


@pytest.mark.skipif(not has_display(), reason="no display")
@pytest.mark.parametrize("example", EXAMPLES, ids=lambda p: p.name)
def test_example_exits_cleanly(example):
    code = "import runpy, sys\nsys.argv = [{0!r}]\nrunpy.run_path({0!r}, run_name='__main__')\n".format(str(example))
    result = run_script(code, env={"SOWX_EXAMPLE_AUTOEXIT_MS": "500"})
    assert result.returncode == 0, result.stdout + result.stderr
    assert "Traceback" not in result.stderr, result.stderr


@pytest.mark.skipif(not has_display(), reason="no display")
def test_wx_integration_controls_drive_the_embedded_viewer():
    # the wx widgets of the host window change the pivy scene and the SoWx
    # viewer embedded next to them
    example = next(p for p in EXAMPLES if p.name == "wx_integration.py")
    code = (
        "import runpy, wx\n"
        "from pivy.gui import sowx\n"
        "ns = runpy.run_path(%r)\n"
        "app = wx.App(False)\n"
        "frame = ns['MainFrame']()\n"
        "frame.Show()\n"
        "for _ in range(20): app.Yield(True); wx.MilliSleep(10)\n"
        "gl = frame.viewer.getGLWidget()\n"
        "assert gl.GetTopLevelParent() is frame\n"
        "assert isinstance(frame.viewer, sowx.SoWxExaminerViewer)\n"
        "choice = frame.shape_choice\n"
        "choice.SetSelection(2)\n"
        "ev = wx.CommandEvent(wx.wxEVT_CHOICE, choice.GetId()); ev.SetEventObject(choice)\n"
        "ev.SetInt(2); ev.SetString('Sphere'); choice.HandleWindowEvent(ev)\n"
        "assert frame.shape.whichChild.getValue() == 2\n"
        "assert frame.GetStatusBar().GetStatusText() == 'shape: Sphere'\n"
        "slider = frame.red_slider\n"
        "slider.SetValue(10)\n"
        "ev = wx.CommandEvent(wx.wxEVT_SLIDER, slider.GetId()); ev.SetEventObject(slider)\n"
        "ev.SetInt(10); slider.HandleWindowEvent(ev)\n"
        "assert abs(frame.material.diffuseColor[0][0] - 0.1) < 1e-6\n"
        "frame.Destroy()\n"
        "print('integration ok')\n" % str(example))
    result = run_script(code)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "integration ok" in result.stdout
