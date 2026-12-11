#!/usr/bin/env python3
"""Inventor Mentor example 2.1 (test-code/Mentor/02.1.Cone.cpp) without a
wx.App: SoWx.init() builds the application and its main window, and
SoWx.mainLoop() runs the event loop, as in the C++ programs.

SOWX_EXAMPLE_AUTOEXIT_MS=<ms> leaves the loop after <ms> milliseconds.
"""
import os
import sys

from pivy import coin
from pivy.gui import sowx


def main():
    window = sowx.SoWx.init(sys.argv[0])
    if window is None:
        sys.exit(1)  # no display

    root = coin.SoSeparator()
    camera = coin.SoPerspectiveCamera()
    root.addChild(camera)
    root.addChild(coin.SoDirectionalLight())
    material = coin.SoMaterial()
    material.diffuseColor = (1.0, 0.0, 0.0)
    root.addChild(material)
    root.addChild(coin.SoCone())

    area = sowx.SoWxRenderArea(window)
    camera.viewAll(root, area.getViewportRegion())
    area.setSceneGraph(root)
    area.setTitle("Simple Cone")
    area.show()
    sowx.SoWx.show(window)

    autoexit = os.environ.get("SOWX_EXAMPLE_AUTOEXIT_MS")
    if autoexit:
        alarm = coin.SoAlarmSensor(lambda data, sensor: sowx.SoWx.exitMainLoop(), None)
        alarm.setTimeFromNow(coin.SbTime(int(autoexit) / 1000.0))
        alarm.schedule()
    sowx.SoWx.mainLoop()
    del area


if __name__ == "__main__":
    main()
