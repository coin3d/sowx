"""Smoke test of an installed pivy-sowx wheel (milestone M3): imports the
module, embeds an examiner viewer with a pivy scene in a wx.Frame and runs
the wx.App loop briefly. Needs a display (xvfb-run on CI).
"""
import sys

import wx
from pivy import coin
from pivy.gui import sowx


def main():
    print("pivy.gui.sowx from", sowx.__file__)
    app = wx.App(False)
    frame = wx.Frame(None, title="pivy-sowx wheel")
    viewer = sowx.SoWxExaminerViewer(frame)
    root = coin.SoSeparator()
    root.addChild(coin.SoCone())
    viewer.setSceneGraph(root)
    if viewer.getSceneGraph() != root:
        sys.exit("scene graph not set")
    frame.Show()
    wx.CallLater(300, frame.Close)
    app.MainLoop()
    print("SoWx", sowx.SoWx.getVersionString(), "ok")


if __name__ == "__main__":
    main()
