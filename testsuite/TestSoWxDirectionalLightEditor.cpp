/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxClipboard.h"
#include "Inventor/Wx/SoWxDirectionalLightEditor.h"
#include "Inventor/Wx/SoWxRenderArea.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoLists.h>
#include <Inventor/SoPath.h>
#include <Inventor/draggers/SoDirectionalLightDragger.h>
#include <Inventor/manips/SoDirectionalLightManip.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/button.h>
#include <wx/toplevel.h>
#include <wx/slider.h>
#include <wx/utils.h>

#include "TestHold.h"
#include "TestWidgets.h"

#include <string>
#include <vector>

// SoWx is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxDirectionalLightEditor)

namespace {

    using testwidgets::processEvents;
    using testwidgets::sameColor;

    // gives the tests access to the protected parts
    class LightEditor : public SoWxDirectionalLightEditor {
    public:
        LightEditor() : SoWxDirectionalLightEditor() {}
        LightEditor(wxWindow * parent) : SoWxDirectionalLightEditor(parent) {}
        wxSlider * slider() const { return this->intensitySlider; }
        SoDirectionalLightManip * manip() const { return this->dirLightManip; }
        SoWxRenderArea * preview() const { return this->renderArea; }
    };

    struct Scene {
        SoSeparator * root;
        SoPerspectiveCamera * camera;
        SoDirectionalLight * light;
        SoPath * path;

        Scene() {
            root = new SoSeparator;
            root->ref();
            camera = new SoPerspectiveCamera;
            light = new SoDirectionalLight;
            light->color.setValue(1.0f, 0.5f, 0.25f);
            light->intensity = 0.75f;
            light->direction.setValue(1, 0, 0);
            root->addChild(camera);
            root->addChild(light);
            path = new SoPath(root);
            path->ref();
            path->append(light);
        }
        ~Scene() {
            path->unref();
            root->unref();
        }
    };

    struct CallbackCount {
        int calls;
        float intensity;
        CallbackCount() : calls(0), intensity(-1.0f) {}
    };

    void
    lightChangedCB(void * user, const SoDirectionalLight * light) {
        CallbackCount * count = static_cast<CallbackCount *>(user);
        ++count->calls;
        count->intensity = light->intensity.getValue();
    }

    // what the user does: Edit > Copy or Edit > Paste (the items of the
    // popup menu are sent to the "Edit" button)
    void
    editMenu(SoWxDirectionalLightEditor * editor, int id) {
        wxWindow * edit = testwidgets::find<wxButton>(editor, "edit");
        BOOST_REQUIRE(edit != NULL);
        wxCommandEvent event(wxEVT_MENU, id);
        event.SetEventObject(edit);
        edit->HandleWindowEvent(event);
        processEvents();
    }

    // the node pasted from the clipboard (the first path), referenced
    void
    pasteNodeCB(void * user, SoPathList * paths) {
        SoNode ** node = static_cast<SoNode **>(user);
        if (paths->getLength() > 0) {
            *node = (*paths)[0]->getTail();
            (*node)->ref();
        }
        delete paths;
    }

    SoNode *
    pasteNode() {
        SoNode * node = NULL;
        SoWxClipboard clipboard;
        clipboard.paste(pasteNodeCB, &node);
        return node;
    }

    // Some test machines have no clipboard: a node copied with
    // SoWxClipboard must come back (without the clipboard of the system,
    // SoWxClipboard uses one of the program).
    bool
    haveClipboard() {
        SoCube * cube = new SoCube;
        cube->ref();
        SoWxClipboard().copy(cube);
        cube->unref();
        SoNode * pasted = pasteNode();
        const bool ok = pasted && pasted->isOfType(SoCube::getClassTypeId());
        if (pasted) pasted->unref();
        if (!ok) BOOST_TEST_MESSAGE("no clipboard: test skipped");
        return ok;
    }

} // namespace
// The editor was a stub: getLight() must give the default light and the
// widget must exist.
BOOST_AUTO_TEST_CASE(shouldBuildWithDefaultLight) {
    LightEditor * editor = new LightEditor;
    BOOST_CHECK(editor->getWidget() != NULL);
    // the class type is registered (SoWxComponent::initClasses)
    BOOST_CHECK(editor->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK(SoWxDirectionalLightEditor::getClassTypeId() != SoType::badType());
    // its own window gets the default title
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Dir Light Editor");
    BOOST_CHECK(editor->slider() != NULL);
    BOOST_CHECK(!editor->isAttached());
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 1.0f, 1e-4);
    BOOST_CHECK_EQUAL(editor->slider()->GetValue(), editor->slider()->GetMax());
    delete editor;
}

// The preview is smaller than the default size of a render area (400x400):
// its viewport must be the one of the canvas, or the sphere is cut and off
// center.
BOOST_AUTO_TEST_CASE(shouldFitPreviewViewportToCanvas) {
    LightEditor * editor = new LightEditor;
    editor->show();
    SoWxRenderArea * preview = editor->preview();
    BOOST_REQUIRE(preview != NULL);
    wxWindow * canvas = preview->getGLWidget();
    // the first expose comes from the window system: wait for it (2 s at
    // most)
    for (int i = 0; i < 80; i++) {
        processEvents();
        const SbVec2s viewport = preview->getViewportRegion().getWindowSize();
        if (viewport[0] != 400 && i > 4) break;
        wxMilliSleep(25);
    }
    const wxSize size = canvas->GetClientSize();
    const double scale = canvas->GetContentScaleFactor();
    const SbVec2s viewport = preview->getViewportRegion().getWindowSize();
    BOOST_CHECK_EQUAL(viewport[0], (short) (size.GetWidth() * scale));
    BOOST_CHECK_EQUAL(viewport[1], (short) (size.GetHeight() * scale));
    BOOST_CHECK(viewport[0] < 400);
    holdForInspection();
    delete editor;
}

// Regression: "Color..." opens a SoWxColorEditor in its own window; moving
// its sliders changes the color of the light (it crashed).
BOOST_AUTO_TEST_CASE(shouldChangeColorFromColorEditor) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    wxButton * colorButton = NULL;
    for (wxWindow * child : editor->getWidget()->GetChildren()) {
        wxButton * b = dynamic_cast<wxButton *>(child);
        if (b && b->GetLabel() == "Color...") colorButton = b;
    }
    BOOST_REQUIRE(colorButton != NULL);
    wxCommandEvent click(wxEVT_BUTTON, colorButton->GetId());
    click.SetEventObject(colorButton);
    colorButton->HandleWindowEvent(click);
    processEvents();

    // the window of the color editor and its sliders (R, G, B, H, S, V)
    wxWindow * shell = NULL;
    for (wxWindow * top : wxTopLevelWindows) {
        wxTopLevelWindow * tlw = dynamic_cast<wxTopLevelWindow *>(top);
        if (tlw && tlw->GetTitle() == "Directional Light Color") shell = tlw;
    }
    BOOST_REQUIRE(shell != NULL);
    std::vector<wxSlider *> sliders;
    std::vector<wxWindow *> todo(1, shell);
    while (!todo.empty()) {
        wxWindow * w = todo.back();
        todo.pop_back();
        // depth first, children in order
        const wxWindowList & children = w->GetChildren();
        for (auto it = children.rbegin(); it != children.rend(); ++it) todo.push_back(*it);
        if (wxSlider * slider = dynamic_cast<wxSlider *>(w)) sliders.push_back(slider);
    }
    BOOST_REQUIRE_EQUAL(sliders.size(), 6u);
    // the light is (1, 0.5, 0.25): R to 0.2
    sliders[0]->SetValue(200);
    wxCommandEvent move(wxEVT_SLIDER, sliders[0]->GetId());
    move.SetEventObject(sliders[0]);
    move.SetInt(200);
    sliders[0]->HandleWindowEvent(move);
    processEvents();

    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(0.2f, 0.5f, 0.25f)));
    BOOST_CHECK(sameColor(editor->getLight().color.getValue(), SbColor(0.2f, 0.5f, 0.25f)));
    BOOST_CHECK(count.calls >= 1);
    holdForInspection();
    delete editor;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldCopyAttachedLight) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    BOOST_CHECK(editor->isAttached());
    const SoDirectionalLight & light = editor->getLight();
    BOOST_CHECK(sameColor(light.color.getValue(), SbColor(1.0f, 0.5f, 0.25f)));
    BOOST_CHECK_CLOSE(light.intensity.getValue(), 0.75f, 1e-4);
    BOOST_CHECK(light.direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    BOOST_CHECK_EQUAL(editor->slider()->GetValue(), 75);

    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    delete editor;
}

// An editor deleted while it is attached lets go of the light: no
// reference left, and the light does not notify a deleted sensor.
BOOST_AUTO_TEST_CASE(shouldReleaseTheAttachedLightWhenDeleted) {
    Scene scene;
    const int refs = scene.light->getRefCount();
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    BOOST_CHECK_GT(scene.light->getRefCount(), refs);
    delete editor;
    BOOST_CHECK_EQUAL(scene.light->getRefCount(), refs);
    scene.light->intensity = 0.1f;   // nobody listens anymore
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldSetLightAndInvokeCallbacks) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    SoDirectionalLight * values = new SoDirectionalLight;
    values->ref();
    values->intensity = 0.3f;
    values->color.setValue(0, 1, 0);
    editor->setLight(*values);
    values->unref();

    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(count.intensity, 0.3f, 1e-4);
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.3f, 1e-4);
    BOOST_CHECK(sameColor(scene.light->color.getValue(), SbColor(0, 1, 0)));
    BOOST_CHECK_EQUAL(editor->slider()->GetValue(), 30);

    editor->removeLightChangedCallback(lightChangedCB, &count);
    editor->setLight(*scene.light);
    BOOST_CHECK_EQUAL(count.calls, 1);
    delete editor;
}

// Moving the intensity slider changes the attached light.
BOOST_AUTO_TEST_CASE(shouldChangeIntensityFromSlider) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    wxSlider * slider = editor->slider();
    slider->SetValue(25);
    wxCommandEvent event(wxEVT_SLIDER, slider->GetId());
    event.SetEventObject(slider);
    event.SetInt(25);
    slider->HandleWindowEvent(event);

    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.25f, 1e-4);
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.25f, 1e-4);
    BOOST_CHECK_EQUAL(count.calls, 1);
    delete editor;
}

// Dragging the arrow (the rotation of the dragger) changes the direction of
// the attached light.
BOOST_AUTO_TEST_CASE(shouldChangeDirectionFromDragger) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    SoDirectionalLightDragger * dragger =
        static_cast<SoDirectionalLightDragger *>(editor->manip()->getDragger());
    // the default direction (0,0,-1) turned to (0,-1,0)
    dragger->rotation.setValue(SbRotation(SbVec3f(0, 0, -1), SbVec3f(0, -1, 0)));
    processEvents();

    BOOST_CHECK(scene.light->direction.getValue().equals(SbVec3f(0, -1, 0), 1e-4f));
    BOOST_CHECK(count.calls >= 1);
    delete editor;
}

// While the editor is visible, a change of the light made by someone else
// updates the editor.
BOOST_AUTO_TEST_CASE(shouldFollowExternalChangesWhenVisible) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();
    if (!editor->isVisible()) {
        BOOST_TEST_MESSAGE("editor not shown on screen: test skipped");
        delete editor;
        return;
    }

    scene.light->intensity = 0.4f;
    processEvents();
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.4f, 1e-4);
    BOOST_CHECK_EQUAL(editor->slider()->GetValue(), 40);

    // detached: no more updates
    editor->detach();
    scene.light->intensity = 0.9f;
    processEvents();
    BOOST_CHECK_CLOSE(editor->getLight().intensity.getValue(), 0.4f, 1e-4);

    editor->hide();
    delete editor;
}

// Embedded in a window of the application: the component owns the event
// handler that routes the controls' events, not the controls themselves.
// Deleting the component (C-01) must leave the form and its children
// alive, and a slider event delivered to them afterwards must not touch
// the freed component.
BOOST_AUTO_TEST_CASE(shouldSurviveEmbeddedDelete) {
    Scene scene;
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "DLE embedded");
    wxPanel * panel = new wxPanel(frame);
    LightEditor * editor = new LightEditor(panel);
    BOOST_CHECK(editor->getWidget()->GetParent() == panel);
    editor->attach(scene.path);
    frame->Show();
    processEvents();

    wxSlider * slider = editor->slider();
    BOOST_REQUIRE(slider != NULL);
    wxWeakRef<wxSlider> sliderAlive(slider);

    delete editor;
    processEvents();

    // the form and its children belong to the panel: they survive
    BOOST_REQUIRE(sliderAlive);
    const int value = sliderAlive->GetValue();
    sliderAlive->SetValue(value);
    wxCommandEvent event(wxEVT_SLIDER, sliderAlive->GetId());
    event.SetEventObject(sliderAlive.get());
    event.SetInt(value);
    sliderAlive->HandleWindowEvent(event);
    processEvents();
    // the handler is gone: the event is skipped, the light is unchanged
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.75f, 1e-4);

    frame->Destroy();
    processEvents();
}

// Edit > Copy: the light on the clipboard is a plain directional light
// (not the manip of the preview, with its dragger) with the values of the
// edited one.
BOOST_AUTO_TEST_CASE(shouldCopyLightFromEditMenu) {
    if (!haveClipboard()) return;
    Scene scene;
    LightEditor * editor = new LightEditor;
    BOOST_REQUIRE(testwidgets::find<wxButton>(editor, "edit") != NULL);
    editor->attach(scene.path);
    editMenu(editor, wxID_COPY);

    SoNode * pasted = pasteNode();
    BOOST_REQUIRE(pasted != NULL);
    BOOST_CHECK(pasted->getTypeId() == SoDirectionalLight::getClassTypeId());
    SoDirectionalLight * light = static_cast<SoDirectionalLight *>(pasted);
    BOOST_CHECK(sameColor(light->color.getValue(), SbColor(1.0f, 0.5f, 0.25f)));
    BOOST_CHECK_CLOSE(light->intensity.getValue(), 0.75f, 1e-4);
    BOOST_CHECK(light->direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    pasted->unref();
    delete editor;
}

// Copy in one editor, paste in another: the light of the second scene
// takes the values, the controls and the callbacks follow.
BOOST_AUTO_TEST_CASE(shouldPasteLightCopiedFromAnotherEditor) {
    if (!haveClipboard()) return;
    Scene first, second;
    second.light->color.setValue(0, 0, 1);
    second.light->intensity = 0.2f;
    second.light->direction.setValue(0, 0, -1);
    LightEditor * source = new LightEditor;
    source->attach(first.path);
    LightEditor * target = new LightEditor;
    target->attach(second.path);
    CallbackCount count;
    target->addLightChangedCallback(lightChangedCB, &count);

    editMenu(source, wxID_COPY);
    editMenu(target, wxID_PASTE);

    BOOST_CHECK(sameColor(second.light->color.getValue(), SbColor(1.0f, 0.5f, 0.25f)));
    BOOST_CHECK_CLOSE(second.light->intensity.getValue(), 0.75f, 1e-4);
    BOOST_CHECK(second.light->direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    BOOST_CHECK(target->getLight().direction.getValue().equals(SbVec3f(1, 0, 0), 1e-5f));
    BOOST_CHECK_EQUAL(target->slider()->GetValue(), 75);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(count.intensity, 0.75f, 1e-4);
    // the source is unchanged
    BOOST_CHECK_CLOSE(first.light->intensity.getValue(), 0.75f, 1e-4);
    delete target;
    delete source;
}

// Paste finds the first directional light inside the pasted scene; data
// without one changes nothing.
BOOST_AUTO_TEST_CASE(shouldPasteFirstDirectionalLightOnly) {
    if (!haveClipboard()) return;
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    CallbackCount count;
    editor->addLightChangedCallback(lightChangedCB, &count);

    // no light: a cube
    SoCube * cube = new SoCube;
    cube->ref();
    SoWxClipboard().copy(cube);
    cube->unref();
    editMenu(editor, wxID_PASTE);
    BOOST_CHECK_EQUAL(count.calls, 0);
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.75f, 1e-4);

    // a separator with a cube and two lights: the first one is pasted
    SoSeparator * group = new SoSeparator;
    group->ref();
    group->addChild(new SoCube);
    SoDirectionalLight * firstLight = new SoDirectionalLight;
    firstLight->intensity = 0.5f;
    firstLight->direction.setValue(0, 1, 0);
    group->addChild(firstLight);
    SoDirectionalLight * secondLight = new SoDirectionalLight;
    secondLight->intensity = 0.1f;
    group->addChild(secondLight);
    SoWxClipboard().copy(group);
    group->unref();
    editMenu(editor, wxID_PASTE);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(scene.light->intensity.getValue(), 0.5f, 1e-4);
    BOOST_CHECK(scene.light->direction.getValue().equals(SbVec3f(0, 1, 0), 1e-5f));
    BOOST_CHECK_EQUAL(editor->slider()->GetValue(), 50);
    delete editor;
}

// Regression (C-19): the user closes the window of the color editor; the
// next "Color..." must rebuild a working color editor in a visible window
// (it used to keep using the stale component).
BOOST_AUTO_TEST_CASE(shouldReopenColorEditorAfterWindowClosed) {
    Scene scene;
    LightEditor * editor = new LightEditor;
    editor->attach(scene.path);
    editor->show();
    processEvents();

    wxButton * colorButton = NULL;
    for (wxWindow * child : editor->getWidget()->GetChildren()) {
        wxButton * b = dynamic_cast<wxButton *>(child);
        if (b && b->GetLabel() == "Color...") colorButton = b;
    }
    BOOST_REQUIRE(colorButton != NULL);
    wxCommandEvent click(wxEVT_BUTTON, colorButton->GetId());
    click.SetEventObject(colorButton);

    colorButton->HandleWindowEvent(click);
    processEvents();
    wxWeakRef<wxWindow> firstShell;
    for (wxWindow * top : wxTopLevelWindows) {
        wxTopLevelWindow * tlw = dynamic_cast<wxTopLevelWindow *>(top);
        if (tlw && tlw->GetTitle() == "Directional Light Color")
            firstShell = tlw;
    }
    BOOST_REQUIRE(firstShell);

    // the user closes the window of the color editor
    firstShell->Close(true);
    processEvents();
    BOOST_REQUIRE(!firstShell);

    // the next click rebuilds the editor: a new visible window
    colorButton->HandleWindowEvent(click);
    processEvents();
    wxWindow * secondShell = NULL;
    for (wxWindow * top : wxTopLevelWindows) {
        wxTopLevelWindow * tlw = dynamic_cast<wxTopLevelWindow *>(top);
        if (tlw && tlw->GetTitle() == "Directional Light Color") secondShell = tlw;
    }
    BOOST_REQUIRE(secondShell != NULL);
    BOOST_CHECK(secondShell->IsShown());

    delete editor;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
