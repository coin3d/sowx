"""SoWxRenderArea and SoWxGLWidget on a host wx.Frame (WP3, milestone M1).

The redraws are counted by a pivy SoCallback node in the scene: the count
grows while the host wx event loop runs. The pixels are checked by the C++
tests (TestSoWxOffscreen).
"""
import pytest
from pivy import coin
from pivy.gui import sowx

from conftest import pump


class RenderCounter:
    def __init__(self):
        self.count = 0
        self.node = coin.SoCallback()
        self.node.setCallback(self.callback)

    def callback(self, data, action):
        if action.isOfType(coin.SoGLRenderAction.getClassTypeId()):
            self.count += 1


def scene(counter):
    root = coin.SoSeparator()
    root.addChild(coin.SoPerspectiveCamera())
    root.addChild(coin.SoDirectionalLight())
    root.addChild(counter.node)
    root.addChild(coin.SoCone())
    return root


def wait_for(app, predicate, seconds=5.0):
    import time

    end = time.monotonic() + seconds
    while not predicate() and time.monotonic() < end:
        pump(app, 0.02)
    return predicate()


@pytest.fixture
def area(app, frame):
    ra = sowx.SoWxRenderArea(frame)
    frame.Show()
    pump(app, 0.1)
    yield ra
    ra.setEventCallback(None)


def test_scene_of_pivy_nodes_is_rendered(app, frame):
    counter = RenderCounter()
    root = scene(counter)
    area = sowx.SoWxRenderArea(frame)
    area.setSceneGraph(root)
    frame.Show()
    assert area.getSceneGraph() == root
    assert isinstance(area.getSceneGraph(), coin.SoSeparator)
    assert wait_for(app, lambda: counter.count > 0), "no redraw"
    # a change of the scene schedules a new redraw from the host loop
    before = counter.count
    root.addChild(coin.SoCube())
    assert wait_for(app, lambda: counter.count > before), "no redraw after change"
    before = counter.count
    area.scheduleRedraw()
    assert wait_for(app, lambda: counter.count > before), "scheduleRedraw()"


def test_render_area_widgets_are_phoenix_windows(app, frame, area):
    import wx

    gl = area.getGLWidget()
    assert isinstance(gl, wx.Window)
    assert gl.GetTopLevelParent() is frame
    assert area.getNormalWidget() is gl
    assert area.getParentWidget() is frame
    assert not area.isTopLevelShell()
    assert sowx.SoWx.getShellWidget(area.getWidget()) is frame
    assert sowx.SoWxComponent.getComponent(area.getWidget()) is not None
    assert area.hasNormalGLArea()
    assert area.isOfType(sowx.SoWxGLWidget.getClassTypeId())
    assert area.getTypeId() == sowx.SoWxRenderArea.getClassTypeId()
    assert isinstance(area, sowx.SoWxGLWidget)


def test_render_area_settings_roundtrip(area):
    area.setBackgroundColor(coin.SbColor(0.25, 0.5, 0.75))
    assert area.getBackgroundColor() == coin.SbColor(0.25, 0.5, 0.75)
    area.setTransparencyType(coin.SoGLRenderAction.BLEND)
    assert area.getTransparencyType() == coin.SoGLRenderAction.BLEND
    area.setAntialiasing(True, 2)
    assert area.getAntialiasing() == (True, 2)
    area.setAutoRedraw(False)
    assert not area.isAutoRedraw()
    area.setAutoRedraw(True)
    area.setClearBeforeRender(True, False)
    assert area.isClearBeforeRender() and not area.isClearZBufferBeforeRender()
    assert isinstance(area.getGLRenderAction(), coin.SoGLRenderAction)
    assert isinstance(area.getSceneManager(), coin.SoSceneManager)
    assert area.getViewportRegion().getWindowSize()[0] > 0
    size, granularity = area.getPointSizeLimits()
    assert len(size) == 2 and size[1] >= size[0]
    size, granularity = area.getLineWidthLimits()
    assert len(size) == 2 and size[1] >= size[0]
    area.setTitle("render area")
    assert area.getTitle() == "render area"
    assert sowx.SoWxRenderArea.getDefaultRedrawPriority() == area.getRedrawPriority()


def test_event_callback_receives_phoenix_events(app, area):
    import wx

    received = []

    def on_event(user, event):
        received.append((user, type(event), event.GetEventType()))
        return True  # handled: SoWx does not process it

    area.setEventCallback(on_event, "data")
    gl = area.getGLWidget()
    event = wx.MouseEvent(wx.wxEVT_LEFT_DOWN)
    event.SetEventObject(gl)
    event.SetPosition(wx.Point(10, 10))
    gl.GetEventHandler().ProcessEvent(event)
    release = wx.MouseEvent(wx.wxEVT_LEFT_UP)
    release.SetEventObject(gl)
    gl.GetEventHandler().ProcessEvent(release)
    pump(app, 0.05)
    assert ("data", wx.MouseEvent, wx.wxEVT_LEFT_DOWN) in received
    assert ("data", wx.MouseEvent, wx.wxEVT_LEFT_UP) in received

    received.clear()
    area.setEventCallback(None)
    motion = wx.MouseEvent(wx.wxEVT_MOTION)
    motion.SetEventObject(gl)
    gl.GetEventHandler().ProcessEvent(motion)
    pump(app, 0.05)
    assert received == []


def test_event_callback_exception_does_not_propagate(app, area, capfd):
    import wx

    def broken(user, event):
        raise RuntimeError("callback failure")

    area.setEventCallback(broken)
    gl = area.getGLWidget()
    event = wx.MouseEvent(wx.wxEVT_MOTION)
    event.SetEventObject(gl)
    gl.GetEventHandler().ProcessEvent(event)
    pump(app, 0.05)
    assert "callback failure" in capfd.readouterr().err


def test_so_events_reach_the_scene(app, area):
    seen = []
    root = coin.SoSeparator()
    handler = coin.SoEventCallback()
    handler.addEventCallback(coin.SoKeyboardEvent.getClassTypeId(),
                             lambda data, node: seen.append(node.getEvent().getKey()))
    root.addChild(handler)
    area.setSceneGraph(root)
    event = coin.SoKeyboardEvent()
    event.setKey(coin.SoKeyboardEvent.A)
    event.setState(coin.SoButtonEvent.DOWN)
    area.sendSoEvent(event)
    assert seen == [coin.SoKeyboardEvent.A]


def test_window_close_callback(app):
    import wx

    closed = []
    area = sowx.SoWxRenderArea(None, "standalone", False)
    area.setWindowCloseCallback(lambda user, component: closed.append(user), 7)
    area.show()
    pump(app, 0.1)
    shell = area.getShellWidget()
    assert isinstance(shell, wx.TopLevelWindow)
    shell.Close()
    pump(app, 0.1)
    assert closed == [7]


def test_object_types_and_cursors(app, area):
    assert isinstance(area, sowx.SoWxObject)
    assert area.isOfType(sowx.SoWxObject.getClassTypeId())
    assert sowx.SoWxRenderArea.getClassTypeId().getName().getString() == "SoWxRenderArea"
    cursor = sowx.SoWxCursor(sowx.SoWxCursor.CROSSHAIR)
    assert cursor.getShape() == sowx.SoWxCursor.CROSSHAIR
    cursor.setShape(sowx.SoWxCursor.BUSY)
    assert sowx.SoWxCursor(cursor).getShape() == sowx.SoWxCursor.BUSY
    assert sowx.SoWxCursor.getRotateCursor().getShape() == sowx.SoWxCursor.CUSTOM_BITMAP
    area.setComponentCursor(cursor)
    sowx.SoWxComponent.setWidgetCursor(area.getGLWidget(), sowx.SoWxCursor.getZoomCursor())
