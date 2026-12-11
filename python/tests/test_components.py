"""Editors and components (WP5): construction and set/get round trips on
real pivy.coin nodes, with the Python callbacks. The semantics follow the
C++ unit tests (testsuite/TestSoWx*.cpp).
"""
import os

import pytest
from pivy import coin
from pivy.gui import sowx

from conftest import pump


def children(window, cls):
    """Descendants of `window` of the wx class `cls`, depth first."""
    found = []
    for child in window.GetChildren():
        if isinstance(child, cls):
            found.append(child)
        found.extend(children(child, cls))
    return found


def move_slider(slider, value):
    import wx

    slider.SetValue(value)
    event = wx.CommandEvent(wx.wxEVT_SLIDER, slider.GetId())
    event.SetEventObject(slider)
    event.SetInt(value)
    slider.HandleWindowEvent(event)


def same_color(a, b, eps=2e-3):
    return all(abs(x - y) < eps for x, y in zip(a.getValue(), b.getValue()))


# ---- ColorEditor / MaterialEditor / DirectionalLightEditor -------------------

def test_color_editor_edits_the_attached_field(app, frame):
    import wx

    material = coin.SoMaterial()
    material.diffuseColor.setValue(0.0, 0.0, 0.0)
    editor = sowx.SoWxColorEditor(frame)
    assert isinstance(editor, sowx.SoWxComponent)
    editor.attach(material.diffuseColor, 0, material)
    assert editor.isAttached()
    colors = []
    editor.addColorChangedCallback(lambda user, color: colors.append((user, color)), "u")

    # setColor() changes the field, not the callbacks
    editor.setColor(coin.SbColor(0.25, 0.5, 1.0))
    assert same_color(material.diffuseColor[0], coin.SbColor(0.25, 0.5, 1.0))
    assert same_color(editor.getColor(), coin.SbColor(0.25, 0.5, 1.0))
    assert colors == []

    # the user moves the blue slider
    sliders = children(editor.getWidget(), wx.Slider)
    assert len(sliders) == 6
    move_slider(sliders[2], 750)
    assert same_color(material.diffuseColor[0], coin.SbColor(0.25, 0.5, 0.75))
    assert len(colors) == 1 and colors[0][0] == "u"
    assert isinstance(colors[0][1], coin.SbColor)
    assert same_color(colors[0][1], coin.SbColor(0.25, 0.5, 0.75))

    editor.setUpdateFrequency(sowx.SoWxColorEditor.AFTER_ACCEPT)
    assert editor.getUpdateFrequency() == sowx.SoWxColorEditor.AFTER_ACCEPT
    editor.setCurrentSliders(sowx.SoWxColorEditor.RGB)
    assert editor.getCurrentSliders() == sowx.SoWxColorEditor.RGB
    assert isinstance(editor.getEditor(), coin.SoNode)
    editor.detach()
    assert not editor.isAttached()


def test_color_editor_callback_removal(app, frame):
    import wx

    editor = sowx.SoWxColorEditor(frame)
    calls = []

    def on_color(user, color):
        calls.append(color)

    editor.addColorChangedCallback(on_color)
    sliders = children(editor.getWidget(), wx.Slider)
    move_slider(sliders[0], 100)
    assert len(calls) == 1
    editor.removeColorChangedCallback(on_color)
    move_slider(sliders[0], 200)
    assert len(calls) == 1


def test_material_editor_edits_the_attached_material(app, frame):
    import wx

    material = coin.SoMaterial()
    editor = sowx.SoWxMaterialEditor(frame)
    editor.attach(material)
    assert editor.isAttached() and not editor.isAttachedVRML()
    changed = []
    editor.addMaterialChangedCallback(lambda user, m: changed.append(m))

    gold = coin.SoMaterial()
    gold.diffuseColor.setValue(0.75, 0.6, 0.2)
    gold.shininess = 0.4
    editor.setMaterial(gold)
    assert same_color(material.diffuseColor[0], coin.SbColor(0.75, 0.6, 0.2))
    assert abs(material.shininess[0] - 0.4) < 1e-3
    assert changed == []
    assert isinstance(editor.getMaterial(), coin.SoMaterial)

    shininess = wx.FindWindowByName("shininess", editor.getWidget())
    assert isinstance(shininess, wx.Slider)
    move_slider(shininess, 100)
    assert abs(material.shininess[0] - 0.1) < 1e-3
    assert len(changed) == 1
    assert isinstance(changed[0], coin.SoMaterial)
    assert abs(changed[0].shininess[0] - 0.1) < 1e-3

    editor.setUpdateFrequency(sowx.SoWxMaterialEditor.AFTER_ACCEPT)
    assert editor.getUpdateFrequency() == sowx.SoWxMaterialEditor.AFTER_ACCEPT
    editor.detach()
    assert not editor.isAttached()


def test_directional_light_editor_sets_the_light(app, frame):
    root = coin.SoSeparator()
    light = coin.SoDirectionalLight()
    root.addChild(light)
    path = coin.SoPath(root)
    path.append(light)

    editor = sowx.SoWxDirectionalLightEditor(frame)
    editor.attach(path)
    assert editor.isAttached()
    seen = []
    editor.addLightChangedCallback(lambda user, l: seen.append(l.intensity.getValue()))

    values = coin.SoDirectionalLight()
    values.intensity = 0.3
    values.color.setValue(0, 1, 0)
    editor.setLight(values)
    assert len(seen) == 1 and abs(seen[0] - 0.3) < 1e-4
    assert abs(light.intensity.getValue() - 0.3) < 1e-4
    assert same_color(light.color.getValue(), coin.SbColor(0, 1, 0))
    assert abs(editor.getLight().intensity.getValue() - 0.3) < 1e-4
    editor.detach()
    assert not editor.isAttached()


# ---- SliderSets ---------------------------------------------------------------

def test_slider_keeps_value_and_calls_back_on_user_changes(app, frame):
    import wx

    slider = sowx.SoWxSlider("Size")
    assert slider.getTitle() == "Size"
    slider.setRange(0.0, 2.0)
    slider.setValue(1.0)
    assert slider.getRange() == (0.0, 2.0)
    assert abs(slider.getValue() - 1.0) < 1e-6
    calls = []

    def on_slider(user, title, value):
        calls.append((user, title, value))

    slider.addCallback(on_slider, "u")
    widget = slider.buildWidget(frame)
    assert widget is slider.getWidget()
    control = wx.FindWindowByName("Size", widget)
    assert isinstance(control, wx.Slider) and control.GetValue() == 500
    move_slider(control, 250)
    assert len(calls) == 1
    assert calls[0][:2] == ("u", "Size") and abs(calls[0][2] - 0.5) < 1e-3
    slider.removeCallback(on_slider, "u")
    move_slider(control, 100)
    assert len(calls) == 1


@pytest.mark.parametrize("cls, node", [
    (sowx.SoWxMaterialSliderSet, coin.SoMaterial),
    (sowx.SoWxLightSliderSet, coin.SoPointLight),
    (sowx.SoWxTransformSliderSet, coin.SoTransform),
])
def test_slider_sets_edit_their_node(app, frame, cls, node):
    edited = node()
    sliders = cls(frame, None, True, edited)
    assert isinstance(sliders, sowx.SoWxSliderSet)
    assert isinstance(sliders, sowx.SoWxSliderSetBase)
    assert sliders.getNode() == edited
    assert sliders.getNumSliders() > 0
    first = sliders.getSlider(0)
    assert isinstance(first, sowx.SoWxSlider)
    assert sliders.findSlider(first.getTitle()).getTitle() == first.getTitle()
    width, height = sliders.getLayoutSize()
    assert width > 0 and height > 0
    # a node of another type is refused
    sliders.setNode(coin.SoCube())
    assert sliders.getNode() == edited


def test_material_slider_set_changes_the_material(app, frame):
    import wx

    material = coin.SoMaterial()
    sliders = sowx.SoWxMaterialSliderSet(frame, None, True, material)
    sliders.show()
    pump(app, 0.05)
    shininess = sliders.findSlider("Shininess")
    control = wx.FindWindowByName("Shininess", shininess.getWidget())
    move_slider(control, control.GetMax())
    assert abs(material.shininess[0] - shininess.getRange()[1]) < 1e-3


# ---- PrintDialog / Clipboard ---------------------------------------------------

def red_cube():
    sep = coin.SoSeparator()
    sep.setName("redCube")
    material = coin.SoMaterial()
    material.diffuseColor.setValue(1, 0, 0)
    sep.addChild(material)
    sep.addChild(coin.SoCube())
    return sep


def test_print_dialog_writes_an_image(app, frame, tmp_path):
    import wx

    # an OpenGL context for the offscreen rendering
    area = sowx.SoWxRenderArea(frame)
    frame.Show()
    pump(app, 0.2)

    scene = red_cube()
    dialog = sowx.SoWxPrintDialog(frame)
    order = []
    dialog.setBeforePrintCallback(lambda user, d: order.append(("before", user)), 1)
    dialog.setAfterPrintCallback(lambda user, d: order.append(("after", user)), 2)
    dialog.setSceneGraph(scene)
    assert dialog.getSceneGraph() == scene
    dialog.setPrintSize(coin.SbVec2f(2.0, 1.0))
    dialog.setResolution(64)
    assert dialog.getResolution() == 64
    dialog.setPrintToFile(True)
    assert dialog.isPrintToFile()
    dialog.setLandscape(True)
    assert dialog.isLandscape()
    dialog.setLandscape(False)
    target = str(tmp_path / "scene.png")
    dialog.setFileName(target)
    assert dialog.getFileName() == target
    assert dialog.print()
    assert order == [("before", 1), ("after", 2)]
    image = wx.Image(target)
    assert (image.GetWidth(), image.GetHeight()) == (128, 64)
    assert image.GetRed(64, 32) > 200 and image.GetGreen(64, 32) < 50
    dialog.setBeforePrintCallback(None)
    dialog.setAfterPrintCallback(None)
    del area


def test_clipboard_copy_and_paste_a_node(app, frame):
    clipboard = sowx.SoWxClipboard(frame)
    if sowx.SoWxClipboard.hasSystemClipboard():
        import wx

        probe = wx.TextDataObject("probe")
        if wx.TheClipboard.Open():
            wx.TheClipboard.SetData(probe)
            wx.TheClipboard.Close()
        text = wx.TextDataObject()
        if not (wx.TheClipboard.Open() and wx.TheClipboard.GetData(text)):
            pytest.skip("no usable system clipboard")
        wx.TheClipboard.Close()
    cube = red_cube()
    clipboard.copy(cube)
    pasted = []
    clipboard.paste(lambda user, paths: pasted.append((user, paths)), "u")
    pump(app, 0.1)
    assert len(pasted) == 1
    user, paths = pasted[0]
    assert user == "u"
    assert paths.getLength() == 1
    tail = paths[0].getTail()
    assert isinstance(tail, coin.SoSeparator)
    assert tail != cube
    assert tail.getName().getString() == "redCube"
    assert sowx.SoWxClipboard.INVENTOR_DATA_TYPE


# ---- MaterialList / GraphEditor ------------------------------------------------

def test_material_list_reports_the_selected_material(app, frame):
    import wx

    materials = sowx.SoWxMaterialList(frame)
    received = []

    def on_material(user, material):
        received.append((user, material.diffuseColor[0].getValue()))

    materials.addCallback(on_material, "first")
    names = wx.FindWindowByName("materials", materials.getWidget())
    assert isinstance(names, wx.ListBox) and names.GetCount() > 1

    def select(i):
        names.SetSelection(i)
        event = wx.CommandEvent(wx.wxEVT_LISTBOX, names.GetId())
        event.SetEventObject(names)
        event.SetInt(i)
        names.HandleWindowEvent(event)

    select(0)
    select(1)
    assert [user for user, _ in received] == ["first", "first"]
    assert received[0][1] != received[1][1]
    materials.removeCallback(on_material, "first")
    select(0)
    assert len(received) == 2


def test_graph_editor_shows_the_scene(app, frame):
    import wx

    root = coin.SoSeparator()
    root.setName("root")
    cube = coin.SoCube()
    cube.setName("box")
    root.addChild(coin.SoMaterial())
    root.addChild(cube)
    editor = sowx.SoWxGraphEditor(frame)
    editor.setSceneGraph(root)
    assert editor.getSceneGraph() == root
    trees = children(editor.getWidget(), wx.TreeCtrl)
    assert len(trees) == 1
    tree = trees[0]
    assert tree.GetItemText(tree.GetRootItem()) == 'Separator "root"'
    parts = sowx.SoWxGraphEditor(frame, None, True, sowx.SoWxGraphEditor.GRAPHEDITOR)
    assert len(children(parts.getWidget(), wx.TreeCtrl)) == 1
