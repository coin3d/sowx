#!/usr/bin/env python3
"""The wx events of a render area seen from Python before SoWx handles
them (SoWxRenderArea.setEventCallback), next to the Coin events of the
scene (pivy SoEventCallback): click in the window to see both.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> closes the window after <ms> milliseconds.
"""
import os

import wx
from pivy import coin
from pivy.gui import sowx


def on_wx_event(user, event):
    if isinstance(event, wx.MouseEvent) and event.ButtonDown():
        print("wx: button", event.GetButton(), "at", tuple(event.GetPosition()))
    return False  # not handled: SoWx gives it to the scene too


def on_coin_event(user, node):
    event = node.getEvent()
    if coin.SoMouseButtonEvent.isButtonPressEvent(event, coin.SoMouseButtonEvent.ANY):
        print("Coin: press at", event.getPosition().getValue())


def main():
    app = wx.App(False)
    frame = wx.Frame(None, title="Event callbacks", size=(400, 400))

    root = coin.SoSeparator()
    camera = coin.SoPerspectiveCamera()
    root.addChild(camera)
    root.addChild(coin.SoDirectionalLight())
    handler = coin.SoEventCallback()
    handler.addEventCallback(coin.SoMouseButtonEvent.getClassTypeId(), on_coin_event)
    root.addChild(handler)
    root.addChild(coin.SoCube())

    area = sowx.SoWxRenderArea(frame)
    camera.viewAll(root, area.getViewportRegion())
    area.setSceneGraph(root)
    area.setEventCallback(on_wx_event)
    area.show()
    frame.Show()

    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        wx.CallLater(int(autoexit), frame.Close)
    app.MainLoop()


if __name__ == "__main__":
    main()
