#!/usr/bin/env python3
"""wxPython application with a SoWx viewer embedded in its window.

The wx.Frame holds, laid out with wx sizers, a control panel made of plain
wxPython widgets (choice, slider, check box, buttons) and a wx.Panel in
which a SoWxExaminerViewer is embedded. The wx controls change the pivy
scene and the viewer; the viewer reports back through its callbacks into
the wx status bar. The event loop is the one of wx.App.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> closes the window after <ms> milliseconds.
"""
import os

import wx
from pivy import coin
from pivy.gui import sowx

SHAPES = {"Cone": coin.SoCone, "Cube": coin.SoCube, "Sphere": coin.SoSphere,
          "Cylinder": coin.SoCylinder}


class MainFrame(wx.Frame):
    def __init__(self):
        super().__init__(None, title="wxPython + SoWx", size=(900, 600))
        self.CreateStatusBar()

        # the pivy scene: material and a switchable shape
        self.root = coin.SoSeparator()
        self.material = coin.SoMaterial()
        self.material.diffuseColor = (0.8, 0.2, 0.2)
        self.root.addChild(self.material)
        self.shape = coin.SoSwitch()
        for make in SHAPES.values():
            self.shape.addChild(make())
        self.shape.whichChild = 0
        self.root.addChild(self.shape)

        # left: wxPython controls; right: the panel hosting the SoWx viewer
        controls = wx.Panel(self)
        host = wx.Panel(self)

        self.viewer = sowx.SoWxExaminerViewer(host)
        self.viewer.setSceneGraph(self.root)
        self.viewer.addStartCallback(lambda user, v: self.SetStatusText("interaction..."))
        self.viewer.addFinishCallback(self.on_interaction_end)
        # SoWx builds the viewer inside the host panel and lays it out there
        # (the host panel is the base widget of the viewer): the host only
        # has to be sized by the frame sizer below.

        self.shape_choice = shape = wx.Choice(controls, choices=list(SHAPES))
        shape.SetSelection(0)
        shape.Bind(wx.EVT_CHOICE, self.on_shape)
        self.red_slider = red = wx.Slider(controls, value=80, minValue=0, maxValue=100,
                        style=wx.SL_HORIZONTAL | wx.SL_LABELS)
        red.Bind(wx.EVT_SLIDER, self.on_red)
        headlight = wx.CheckBox(controls, label="Headlight")
        headlight.SetValue(self.viewer.isHeadlight())
        headlight.Bind(wx.EVT_CHECKBOX,
                       lambda event: self.viewer.setHeadlight(event.IsChecked()))
        decoration = wx.CheckBox(controls, label="Viewer decorations")
        decoration.SetValue(self.viewer.isDecoration())
        decoration.Bind(wx.EVT_CHECKBOX,
                        lambda event: self.viewer.setDecoration(event.IsChecked()))
        view_all = wx.Button(controls, label="View all")
        view_all.Bind(wx.EVT_BUTTON, lambda event: self.viewer.viewAll())
        home = wx.Button(controls, label="Home")
        home.Bind(wx.EVT_BUTTON, lambda event: self.viewer.resetToHomePosition())

        column = wx.BoxSizer(wx.VERTICAL)
        column.Add(wx.StaticText(controls, label="Shape"), 0, wx.ALL, 4)
        column.Add(shape, 0, wx.EXPAND | wx.ALL, 4)
        column.Add(wx.StaticText(controls, label="Red (%)"), 0, wx.ALL, 4)
        column.Add(red, 0, wx.EXPAND | wx.ALL, 4)
        column.Add(headlight, 0, wx.ALL, 4)
        column.Add(decoration, 0, wx.ALL, 4)
        column.Add(view_all, 0, wx.EXPAND | wx.ALL, 4)
        column.Add(home, 0, wx.EXPAND | wx.ALL, 4)
        controls.SetSizer(column)

        row = wx.BoxSizer(wx.HORIZONTAL)
        row.Add(controls, 0, wx.EXPAND)
        row.Add(host, 1, wx.EXPAND)
        self.SetSizer(row)

        self.viewer.viewAll()
        self.viewer.saveHomePosition()
        self.viewer.show()

    def on_shape(self, event):
        self.shape.whichChild = event.GetSelection()
        self.SetStatusText("shape: " + event.GetString())

    def on_red(self, event):
        color = self.material.diffuseColor[0].getValue()
        self.material.diffuseColor = (event.GetInt() / 100.0, color[1], color[2])

    def on_interaction_end(self, user, viewer):
        position = viewer.getCamera().position.getValue().getValue()
        self.SetStatusText("camera at (%.2f, %.2f, %.2f)" % tuple(position))


def main():
    app = wx.App(False)
    frame = MainFrame()
    frame.Show()
    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        wx.CallLater(int(autoexit), frame.Close)
    app.MainLoop()


if __name__ == "__main__":
    main()
