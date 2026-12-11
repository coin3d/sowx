#!/usr/bin/env python3
"""Inventor Mentor example 2.3 (test-code/Mentor/02.3.Trackball.cpp) on a
wxPython application: a red cone under a trackball manipulator in a
SoWxRenderArea. Drag the trackball to rotate the cone.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> closes the window after <ms> milliseconds
(used by the python_examples test).
"""
import os

import wx
from pivy import coin
from pivy.gui import sowx


def main():
    app = wx.App(False)
    frame = wx.Frame(None, title="Trackball", size=(400, 400))

    root = coin.SoSeparator()
    camera = coin.SoPerspectiveCamera()
    root.addChild(camera)
    root.addChild(coin.SoDirectionalLight())
    root.addChild(coin.SoTrackballManip())
    material = coin.SoMaterial()
    material.diffuseColor = (1.0, 0.0, 0.0)
    root.addChild(material)
    root.addChild(coin.SoCone())

    area = sowx.SoWxRenderArea(frame)
    camera.viewAll(root, area.getViewportRegion())
    area.setSceneGraph(root)
    area.setTitle("Trackball")
    area.show()
    frame.Show()

    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        wx.CallLater(int(autoexit), frame.Close)
    app.MainLoop()


if __name__ == "__main__":
    main()
