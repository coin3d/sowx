"""Viewers on a host wx.Frame (WP4): Examiner, Plane, Walk, Fly, and the
SoWxFullViewer / SoWxConstrainedViewer / SoWxViewer API they share.

The camera is checked before and after synthetic wx mouse events given to
the GL widget, as testsuite/interactive/InteractiveViewerCheck.cpp does.
"""
import math

import pytest
from pivy import coin
from pivy.gui import sowx

from conftest import pump


def make_scene():
    # a floor of cubes and a cone, about 10 units wide (TestSoWxWalkViewer)
    root = coin.SoSeparator()
    for i in range(-2, 3):
        sep = coin.SoSeparator()
        translation = coin.SoTranslation()
        translation.translation = (2.0 * i, -1.0, -5.0)
        sep.addChild(translation)
        sep.addChild(coin.SoCube())
        root.addChild(sep)
    root.addChild(coin.SoCone())
    return root


def mouse(app, gl, event_type, x, y, left=False, middle=False):
    import wx

    event = wx.MouseEvent(event_type)
    event.SetEventObject(gl)
    event.SetId(gl.GetId())
    event.SetPosition(wx.Point(x, y))
    event.SetLeftDown(left)
    event.SetMiddleDown(middle)
    gl.GetEventHandler().ProcessEvent(event)
    pump(app, 0.02)


def drag(app, gl, x0, y0, x1, y1, button=1, hold=0.0):
    import wx

    down = {1: wx.wxEVT_LEFT_DOWN, 2: wx.wxEVT_MIDDLE_DOWN}[button]
    up = {1: wx.wxEVT_LEFT_UP, 2: wx.wxEVT_MIDDLE_UP}[button]
    pressed = dict(left=button == 1, middle=button == 2)
    mouse(app, gl, down, x0, y0, **pressed)
    for i in range(1, 11):
        mouse(app, gl, wx.wxEVT_MOTION,
              x0 + (x1 - x0) * i // 10, y0 + (y1 - y0) * i // 10, **pressed)
    pump(app, hold)
    mouse(app, gl, up, x1, y1)


def camera_state(camera):
    position = camera.position.getValue().getValue()
    orientation = camera.orientation.getValue().getValue()
    return tuple(position), tuple(orientation)


def moved(a, b, eps=1e-4):
    return any(abs(x - y) > eps for x, y in zip(a[0] + a[1], b[0] + b[1]))


@pytest.fixture
def show(app, frame):
    viewers = []

    def make(cls):
        viewer = cls(frame)
        viewer.setSceneGraph(make_scene())
        frame.Show()
        pump(app, 0.3)
        viewers.append(viewer)
        return viewer

    yield make


def center(viewer):
    size = viewer.getGLWidget().GetClientSize()
    return size.GetWidth() // 2, size.GetHeight() // 2


def test_examiner_viewer_rotates_and_pans(app, show):
    viewer = show(sowx.SoWxExaminerViewer)
    assert isinstance(viewer, sowx.SoWxFullViewer)
    viewer.setAnimationEnabled(False)
    assert not viewer.isAnimationEnabled()
    viewer.setFeedbackVisibility(True)
    assert viewer.isFeedbackVisible()
    gl = viewer.getGLWidget()
    cx, cy = center(viewer)
    camera = viewer.getCamera()

    starts, finishes = [], []
    viewer.addStartCallback(lambda user, v: starts.append(user), "s")
    viewer.addFinishCallback(lambda user, v: finishes.append(user), "f")

    before = camera_state(camera)
    drag(app, gl, cx - 60, cy, cx + 60, cy + 20)
    after = camera_state(camera)
    assert after[1] != before[1], "left-button drag rotates"
    assert starts and finishes and set(starts) == {"s"} and set(finishes) == {"f"}

    before = camera_state(camera)
    drag(app, gl, cx, cy, cx + 50, cy + 30, button=2)
    assert camera_state(camera)[0] != before[0], "middle-button drag pans"

    # removing a callback that was never added changes nothing
    count = len(starts)
    viewer.removeStartCallback(starts.append, None)
    drag(app, gl, cx - 40, cy, cx + 40, cy)
    assert len(starts) > count


def test_examiner_viewer_callbacks_can_be_removed(app, show):
    viewer = show(sowx.SoWxExaminerViewer)
    viewer.setAnimationEnabled(False)
    gl = viewer.getGLWidget()
    cx, cy = center(viewer)
    starts = []

    def on_start(user, v):
        starts.append(user)
        assert isinstance(v, sowx.SoWxViewer)

    viewer.addStartCallback(on_start, 1)
    drag(app, gl, cx - 40, cy, cx + 40, cy)
    assert starts
    viewer.removeStartCallback(on_start, 1)
    starts.clear()
    drag(app, gl, cx - 40, cy, cx + 40, cy)
    assert starts == []


def test_plane_viewer_translates(app, show):
    viewer = show(sowx.SoWxPlaneViewer)
    gl = viewer.getGLWidget()
    cx, cy = center(viewer)
    camera = viewer.getCamera()
    before = camera_state(camera)
    drag(app, gl, cx - 50, cy, cx + 50, cy + 20)
    after = camera_state(camera)
    assert after[0] != before[0], "left-button drag translates"
    assert after[1] == before[1], "the plane viewer does not rotate"


def test_walk_viewer_walks_on_the_walk_plane(app, show):
    viewer = show(sowx.SoWxWalkViewer)
    assert isinstance(viewer, sowx.SoWxConstrainedViewer)
    camera = viewer.getCamera()
    camera.position = (0.0, 0.0, 10.0)
    camera.orientation = coin.SbRotation(coin.SbVec3f(1, 0, 0), -math.pi / 6)
    camera.focalDistance = 10.0
    gl = viewer.getGLWidget()
    cx, cy = center(viewer)
    before = camera_state(camera)
    # left button, mouse above the anchor: forward
    drag(app, gl, cx, cy, cx, cy - cy // 2, hold=0.5)
    after = camera_state(camera)
    assert after[0][2] < before[0][2] - 0.1, (before, after)
    assert abs(after[0][1] - before[0][1]) < 1e-3, "eye height unchanged"


def test_fly_viewer_moves_the_camera(app, show):
    viewer = show(sowx.SoWxFlyViewer)
    assert isinstance(viewer, sowx.SoWxConstrainedViewer)
    assert viewer.isOfType(sowx.SoWxConstrainedViewer.getClassTypeId())
    assert viewer.isOfType(sowx.SoWxFullViewer.getClassTypeId())
    viewer.setUpDirection(coin.SbVec3f(0, 1, 0))
    assert viewer.getUpDirection() == coin.SbVec3f(0, 1, 0)
    camera = viewer.getCamera()
    gl = viewer.getGLWidget()
    cx, cy = center(viewer)
    before = camera_state(camera)
    # left click speeds up, the pointer off center steers
    import wx

    mouse(app, gl, wx.wxEVT_LEFT_DOWN, cx, cy, left=True)
    mouse(app, gl, wx.wxEVT_LEFT_UP, cx, cy)
    for _ in range(10):
        mouse(app, gl, wx.wxEVT_MOTION, cx + 40, cy - 30)
    pump(app, 0.5)
    viewer.setViewing(False)
    viewer.setViewing(True)
    assert moved(before, camera_state(camera)), "flying moves the camera"


def test_full_viewer_decoration_and_app_buttons(app, show):
    import wx

    viewer = show(sowx.SoWxExaminerViewer)
    assert viewer.isOfType(sowx.SoWxFullViewer.getClassTypeId())
    assert viewer.isDecoration()
    viewer.setDecoration(False)
    assert not viewer.isDecoration()
    viewer.setDecoration(True)
    viewer.setPopupMenuEnabled(False)
    assert not viewer.isPopupMenuEnabled()
    # the app push buttons are SOWX_STUB() in the C++ library
    assert isinstance(viewer.getRenderAreaWidget(), wx.Window)


def test_viewer_common_api(app, show):
    viewer = show(sowx.SoWxPlaneViewer)
    assert viewer.isOfType(sowx.SoWxViewer.getClassTypeId())
    assert viewer.isOfType(sowx.SoWxRenderArea.getClassTypeId())
    viewer.setHeadlight(False)
    assert not viewer.isHeadlight()
    assert isinstance(viewer.getHeadlight(), coin.SoDirectionalLight)
    viewer.setDrawStyle(sowx.SoWxViewer.STILL, sowx.SoWxViewer.VIEW_LINE)
    assert viewer.getDrawStyle(sowx.SoWxViewer.STILL) == sowx.SoWxViewer.VIEW_LINE
    viewer.setViewing(False)
    assert not viewer.isViewing()
    viewer.setSeekTime(0.5)
    assert viewer.getSeekTime() == 0.5
    viewer.setCameraType(coin.SoOrthographicCamera.getClassTypeId())
    assert viewer.getCameraType() == coin.SoOrthographicCamera.getClassTypeId()
    camera = viewer.getCamera()
    camera.position = (1.0, 2.0, 3.0)
    viewer.saveHomePosition()
    camera.position = (0.0, 0.0, 0.0)
    viewer.resetToHomePosition()
    assert camera.position.getValue() == coin.SbVec3f(1.0, 2.0, 3.0)
    viewer.viewAll()
