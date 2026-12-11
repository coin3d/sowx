#!/usr/bin/env python3
"""Inventor Mentor example 16.4 (test-code/Mentor/16.4.OneWindow.cpp): a
render area and a material editor in one wxPython window, laid out with
wx sizers; the editor changes the material of the scene.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> closes the window after <ms> milliseconds.
"""
import math
import os

import wx
from pivy import coin
from pivy.gui import sowx


def main():
    app = wx.App(False)
    frame = wx.Frame(None, title="One window", size=(800, 450))

    form = wx.Panel(frame)
    render_panel = wx.Panel(form)
    editor_panel = wx.Panel(form)
    sizer = wx.BoxSizer(wx.HORIZONTAL)
    sizer.Add(render_panel, 40, wx.EXPAND)
    sizer.Add(editor_panel, 60, wx.EXPAND)
    form.SetSizer(sizer)

    area = sowx.SoWxRenderArea(render_panel)
    editor = sowx.SoWxMaterialEditor(editor_panel)

    root = coin.SoSeparator()
    camera = coin.SoPerspectiveCamera()
    camera.position = (0.212482, -0.881014, 2.5)
    camera.heightAngle = math.pi / 4
    root.addChild(camera)
    root.addChild(coin.SoDirectionalLight())
    material = coin.SoMaterial()
    root.addChild(material)
    root.addChild(coin.SoSphere())

    area.setSceneGraph(root)
    editor.attach(material)
    editor.addMaterialChangedCallback(
        lambda user, changed: print("diffuse", changed.diffuseColor[0].getValue()))

    area.show()
    editor.show()
    form.Layout()
    frame.Show()

    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        wx.CallLater(int(autoexit), frame.Close)
    app.MainLoop()


if __name__ == "__main__":
    main()
