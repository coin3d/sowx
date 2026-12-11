"""SoWx.init / mainLoop / exitMainLoop and the GIL (WP2).

Every case runs in a fresh interpreter: SoWx and wxWidgets keep process
wide state (the wxApp, the SoWx initialization).
"""
import os

import pytest

from conftest import has_display, run_script

needs_display = pytest.mark.skipif(not has_display(), reason="no display")


def check(result):
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout


def test_init_without_display_fails_cleanly():
    # as testsuite/nodisplay: init() reports the error and returns
    out = check(run_script(
        "from pivy.gui import sowx\n"
        "print('result', sowx.SoWx.init('nodisplay'))\n",
        env={"DISPLAY": None, "WAYLAND_DISPLAY": None, "GDK_BACKEND": "x11"}))
    assert "result None" in out


@needs_display
def test_init_with_host_frame_returns_phoenix_objects():
    check(run_script(
        "import wx\n"
        "from pivy.gui import sowx\n"
        "app = wx.App(False)\n"
        "frame = wx.Frame(None, title='host')\n"
        "sowx.SoWx.init(frame)\n"
        "assert wx.GetApp() is app, 'SoWx replaced the host wx.App'\n"
        "assert sowx.SoWx.getTopLevelWidget() is frame\n"
        "assert sowx.SoWx.getShellWidget(frame) is frame\n"
        "assert tuple(sowx.SoWx.getVersionInfo()) == tuple(int(v) for v in "
        "sowx.SoWx.getVersionString().split('.')[:3])\n"
        "frame.Destroy()\n"))


@needs_display
def test_init_by_name_with_host_app_builds_main_frame():
    check(run_script(
        "import wx\n"
        "from pivy.gui import sowx\n"
        "app = wx.App(False)\n"
        "main = sowx.SoWx.init('appname')\n"
        "assert isinstance(main, wx.Frame), type(main)\n"
        "assert wx.GetApp() is app\n"
        "main.Destroy()\n"))


@needs_display
def test_double_init_warns_without_crash():
    check(run_script(
        "import wx\n"
        "from pivy.gui import sowx\n"
        "app = wx.App(False)\n"
        "frame = wx.Frame(None)\n"
        "sowx.SoWx.init(frame)\n"
        "sowx.SoWx.init(frame)\n"
        "assert sowx.SoWx.init('again') is not None\n"
        "frame.Destroy()\n"))


@needs_display
def test_init_with_argv():
    check(run_script(
        "from pivy.gui import sowx\n"
        "main = sowx.SoWx.init(['prog', '--flag'], 'prog')\n"
        "assert main is not None\n"
        "assert main.GetTitle() == 'prog'\n"
        "try:\n"
        "    sowx.SoWx.init([1, 2], 'x')\n"
        "except TypeError:\n"
        "    pass\n"
        "else:\n"
        "    raise AssertionError('argv of int accepted')\n"))


@needs_display
def test_components_initialize_sowx_on_the_host_app():
    # no explicit SoWx.init(): the first component initializes SoWx on
    # the wx.App of the script, no second application nor loop
    check(run_script(
        "import wx\n"
        "from pivy.gui import sowx\n"
        "app = wx.App(False)\n"
        "frame = wx.Frame(None)\n"
        "area = sowx.SoWxRenderArea(frame)\n"
        "assert wx.GetApp() is app\n"
        "assert sowx.SoWx.getTopLevelWidget() is frame\n"
        "del area\n"
        "frame.Destroy()\n"))


@needs_display
def test_host_main_loop_drives_sowx_sensors():
    # the loop is the one of wx.App: Coin sensors fire inside it, and their
    # Python callbacks run (GIL taken back by pivy/SoWx callbacks)
    out = check(run_script(
        "import wx\n"
        "from pivy import coin\n"
        "from pivy.gui import sowx\n"
        "app = wx.App(False)\n"
        "frame = wx.Frame(None)\n"
        "sowx.SoWx.init(frame)\n"
        "fired = []\n"
        "def cb(data, sensor):\n"
        "    fired.append(1)\n"
        "    if len(fired) == 3:\n"
        "        sensor.unschedule()\n"
        "        frame.Close()\n"
        "sensor = coin.SoTimerSensor(cb, None)\n"
        "sensor.setInterval(0.02)\n"
        "sensor.schedule()\n"
        "frame.Show()\n"
        "wx.CallLater(20000, frame.Close)\n"
        "app.MainLoop()\n"
        "print('fired', len(fired))\n"))
    assert "fired 3" in out


@needs_display
def test_sowx_main_loop_releases_the_gil_and_exits():
    # standalone script: SoWx builds its own wxApp; mainLoop() returns after
    # exitMainLoop() called from a Python callback, and a Python thread
    # runs meanwhile (the GIL is released by mainLoop)
    out = check(run_script(
        "import threading, time\n"
        "from pivy import coin\n"
        "from pivy.gui import sowx\n"
        "main = sowx.SoWx.init('standalone')\n"
        "ticks = []\n"
        "stop = threading.Event()\n"
        "def worker():\n"
        "    while not stop.is_set():\n"
        "        ticks.append(1)\n"
        "        time.sleep(0.01)\n"
        "thread = threading.Thread(target=worker)\n"
        "thread.start()\n"
        "def cb(data, sensor):\n"
        "    sowx.SoWx.exitMainLoop()\n"
        "sensor = coin.SoAlarmSensor(cb, None)\n"
        "sensor.setTimeFromNow(coin.SbTime(0.5))\n"
        "sensor.schedule()\n"
        "sowx.SoWx.show(main)\n"
        "sowx.SoWx.mainLoop()\n"
        "stop.set()\n"
        "thread.join()\n"
        "print('ticks', len(ticks))\n"
        "sowx.SoWx.done()\n"))
    ticks = int(out.split("ticks")[1].split()[0])
    assert ticks >= 10, out
