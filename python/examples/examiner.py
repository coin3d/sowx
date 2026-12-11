#!/usr/bin/env python3
"""A pivy scene in a SoWxExaminerViewer embedded in a wxPython frame: the
event loop is the one of wx.App.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> closes the window after <ms> milliseconds.
"""
import os

import wx
from pivy import coin
from pivy.gui import sowx


def main():
    app = wx.App(False)
    frame = wx.Frame(None, title="SoWx + pivy", size=(600, 500))

    root = coin.SoSeparator()
    root.addChild(coin.SoPerspectiveCamera())
    root.addChild(coin.SoDirectionalLight())
    root.addChild(coin.SoCone())

    viewer = sowx.SoWxExaminerViewer(frame)
    viewer.setSceneGraph(root)
    viewer.viewAll()
    viewer.show()
    frame.Show()

    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        wx.CallLater(int(autoexit), frame.Close)
    app.MainLoop()


if __name__ == "__main__":
    main()
