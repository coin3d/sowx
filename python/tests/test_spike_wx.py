"""wxWindow* <-> wxPython Phoenix round trip (gate of WP0-B)."""
import pytest

import wx_bridge


def test_phoenix_to_cpp(frame):
    wx_bridge.set_title(frame, "after")
    assert frame.GetTitle() == "after"


def test_roundtrip_identity(frame):
    wx_bridge.keep(frame)
    assert wx_bridge.kept() is frame


def test_cpp_created_window_gets_most_derived_phoenix_class(frame):
    import wx

    child = wx_bridge.make_child(frame)
    assert type(child) is wx.Panel
    assert child.GetParent() is frame


def test_none_and_wrong_type(app):
    wx_bridge.keep(None)
    assert wx_bridge.kept() is None
    with pytest.raises(TypeError):
        wx_bridge.keep(42)
