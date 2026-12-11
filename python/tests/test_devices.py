"""Devices (WP6): SoWxMouse, SoWxKeyboard, SoWxInputFocus.

In SoWx the devices get their events from the GL area of the render area
(enable()/disable() are empty), so the dispatch is checked end to end: a
synthetic wx event given to the GL widget is translated by the device and
reaches a pivy SoEventCallback of the scene, which counts it.
"""
import pytest
from pivy import coin
from pivy.gui import sowx

from conftest import pump


class Counter:
    def __init__(self, root, event_type):
        self.events = []
        node = coin.SoEventCallback()
        node.addEventCallback(event_type.getClassTypeId(), self.callback)
        root.addChild(node)
        self.node = node

    def callback(self, data, node):
        self.events.append(node.getEvent())


@pytest.fixture
def area(app, frame):
    area = sowx.SoWxRenderArea(frame)
    frame.Show()
    pump(app, 0.1)
    return area


def send(app, gl, event):
    event.SetEventObject(gl)
    event.SetId(gl.GetId())
    gl.GetEventHandler().ProcessEvent(event)
    pump(app, 0.02)


def test_mouse_events_reach_the_scene(app, area):
    import wx

    root = coin.SoSeparator()
    counter = Counter(root, coin.SoMouseButtonEvent)
    area.setSceneGraph(root)
    gl = area.getGLWidget()
    press = wx.MouseEvent(wx.wxEVT_LEFT_DOWN)
    press.SetPosition(wx.Point(20, 30))
    press.SetLeftDown(True)
    send(app, gl, press)
    send(app, gl, wx.MouseEvent(wx.wxEVT_LEFT_UP))
    assert len(counter.events) == 2

    mouse = sowx.SoWxMouse()
    assert isinstance(mouse, sowx.SoWxDevice)
    assert mouse.isOfType(sowx.SoWxDevice.getClassTypeId())
    mouse.setWindowSize(coin.SbVec2s(200, 100))
    assert mouse.getWindowSize() == coin.SbVec2s(200, 100)
    so_event = mouse.translateEvent(press)
    assert so_event.isOfType(coin.SoMouseButtonEvent.getClassTypeId())
    assert so_event.getPosition() == coin.SbVec2s(20, 100 - 1 - 30)
    assert mouse.translateEvent(wx.KeyEvent(wx.wxEVT_KEY_DOWN)) is None


def test_keyboard_events_reach_the_scene(app, area):
    import wx

    root = coin.SoSeparator()
    counter = Counter(root, coin.SoKeyboardEvent)
    area.setSceneGraph(root)
    gl = area.getGLWidget()
    key = wx.KeyEvent(wx.wxEVT_KEY_DOWN)
    key.SetKeyCode(ord("A"))
    send(app, gl, key)
    assert len(counter.events) == 1

    keyboard = sowx.SoWxKeyboard(sowx.SoWxKeyboard.KEY_PRESS)
    so_event = keyboard.translateEvent(key)
    assert so_event.isOfType(coin.SoKeyboardEvent.getClassTypeId())
    assert so_event.getKey() == coin.SoKeyboardEvent.A


def test_input_focus_device(app, area):
    import wx

    focus = sowx.SoWxInputFocus(sowx.SoWxInputFocus.ENTER_WINDOW)
    assert focus.isOfType(sowx.SoWxDevice.getClassTypeId())
    # translateEvent() is a stub in SoWx: no Coin event for the focus
    assert focus.translateEvent(wx.MouseEvent(wx.wxEVT_ENTER_WINDOW)) is None
    area.registerDevice(focus)
    area.unregisterDevice(focus)
