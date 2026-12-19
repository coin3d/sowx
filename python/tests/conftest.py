"""Shared fixtures of the pivy.gui.sowx tests.

The GUI tests need a display (Xvfb on CI, like the C++ test suite): without
one the session ends with return code 77, reported by ctest as skipped.
"""
import os
import subprocess
import sys
import time

import pytest


# wxPython 4.2.1 of Ubuntu 24.04 sometimes fails to start ("wxEntryStart
# failed, unable to initialize wxWidgets") when the machine is busy: a bare
# wx.App(False) fails in about 1 of 3 starts with the CPUs saturated, also
# without SoWx (the same call of C++ wxWidgets never fails). The tests start
# again: a real error of SoWx fails every attempt.
START_ATTEMPTS = 5
START_FAILURE = "wxEntryStart failed"


def has_display():
    return bool(os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY"))


@pytest.fixture(scope="session")
def app():
    if not has_display():
        pytest.exit("no display (run the tests under xvfb-run)", returncode=77)
    import wx

    application = None
    for _ in range(START_ATTEMPTS):
        try:
            application = wx.App(False)
            break
        except SystemError as error:   # wxEntryStart failed, see START_ATTEMPTS
            last_error = error
            time.sleep(0.5)
    if application is None:
        raise last_error
    yield application


@pytest.fixture
def frame(app):
    import wx

    top = wx.Frame(None, title="pivy.gui.sowx test", size=(400, 400))
    yield top
    if top:
        top.Destroy()
        pump(app, 0.05)


def pump(app, seconds=0.05):
    """Runs the host wx event loop for a while, as the C++ tests do."""
    import wx

    end = time.monotonic() + seconds
    while time.monotonic() < end:
        app.Yield(True)
        wx.MilliSleep(5)


def run_script(code, env=None, timeout=120):
    """Runs `code` in a fresh interpreter (process wide SoWx/wx state)."""
    full_env = dict(os.environ)
    if env is not None:
        full_env.update(env)
        for key, value in env.items():
            if value is None:
                del full_env[key]
    for _ in range(START_ATTEMPTS):
        result = subprocess.run(
            [sys.executable, "-c", code],
            env=full_env,
            capture_output=True,
            text=True,
            timeout=timeout,
        )
        if START_FAILURE not in result.stderr:
            break
        time.sleep(0.5)
    return result
