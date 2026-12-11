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


#include <algorithm>
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxMaterialEditor.h"
#include "Inventor/Wx/SoWxColorEditor.h"
#include "Inventor/Wx/SoWxDirectionalLightEditor.h"
#include "Inventor/Wx/SoWxGraphEditor.h"
#include "Inventor/Wx/SoWxMaterialList.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"

#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#ifdef __COIN__
#include <Inventor/VRMLnodes/SoVRMLMaterial.h>
#endif

#include <wx/app.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/frame.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/treectrl.h>
#include <wx/weakref.h>

#include <string>
#include <vector>

#include "TestHold.h"

// SoWx is initialized once, in TestSuiteMain.cpp.

namespace {

    void
    processEvents() {
        for (int i = 0; i < 5; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    template <class T>
    T *
    find(SoWxComponent * editor, const char * name) {
        wxWindow * w = wxWindow::FindWindowByName(name, editor->getWidget());
        return dynamic_cast<T *>(w);
    }

    // what the user does: move the slider
    void
    moveSlider(wxSlider * slider, int value) {
        slider->SetValue(value);
        wxCommandEvent event(wxEVT_SLIDER, slider->GetId());
        event.SetEventObject(slider);
        event.SetInt(value);
        slider->HandleWindowEvent(event);
    }

    void
    typeValue(wxSpinCtrlDouble * spin, double value) {
        spin->SetValue(value);
        wxSpinDoubleEvent event(wxEVT_SPINCTRLDOUBLE, spin->GetId(), value);
        event.SetEventObject(spin);
        spin->HandleWindowEvent(event);
    }

    void
    click(wxButton * b) {
        wxCommandEvent event(wxEVT_BUTTON, b->GetId());
        event.SetEventObject(b);
        b->HandleWindowEvent(event);
    }

    void
    toggle(wxCheckBox * check, bool value) {
        check->SetValue(value);
        wxCommandEvent event(wxEVT_CHECKBOX, check->GetId());
        event.SetEventObject(check);
        event.SetInt(value);
        check->HandleWindowEvent(event);
    }

    struct CallbackCount {
        int calls;
        SbColor diffuse;
        float transparency;
        CallbackCount() : calls(0), diffuse(0, 0, 0), transparency(0) {}
    };

    void
    materialChangedCB(void * user, const SoMaterial * material) {
        CallbackCount * count = static_cast<CallbackCount *>(user);
        ++count->calls;
        count->diffuse = material->diffuseColor[0];
        count->transparency = material->transparency[0];
    }

    bool
    sameColor(const SbColor & a, const SbColor & b) {
        return a.equals(b, 2e-3f);
    }

    // the controls of a form that the user acts on, without tooltip
    void
    controlsWithoutTooltip(wxWindow * w, std::vector<std::string> & missing) {
        for (wxWindow * child : w->GetChildren()) {
            const bool control =
                dynamic_cast<wxButton *>(child) || dynamic_cast<wxSlider *>(child) ||
                dynamic_cast<wxSpinCtrlDouble *>(child) || dynamic_cast<wxCheckBox *>(child) ||
                dynamic_cast<wxChoice *>(child) || dynamic_cast<wxListBox *>(child) ||
                dynamic_cast<wxTextCtrl *>(child) || dynamic_cast<wxTreeCtrl *>(child);
            if (control && child->GetToolTipText().empty()) {
                std::string label = child->GetName().ToStdString();
                if (!child->GetLabel().empty())
                    label += " \"" + child->GetLabel().ToStdString() + "\"";
                missing.push_back(label);
            }
            controlsWithoutTooltip(child, missing);
        }
    }

    wxSlider *
    firstSlider(wxWindow * w) {
        for (wxWindow * child : w->GetChildren()) {
            if (wxSlider * slider = dynamic_cast<wxSlider *>(child)) return slider;
            if (wxSlider * slider = firstSlider(child)) return slider;
        }
        return NULL;
    }

    std::string
    join(const std::vector<std::string> & list) {
        std::string s;
        for (const std::string & item : list) s += item + "; ";
        return s;
    }

    // a SoMaterial with two sets of values
    SoMaterial *
    twoMaterials() {
        SoMaterial * material = new SoMaterial;
        const SbColor diffuse[] = {SbColor(0.8f, 0.1f, 0.1f), SbColor(0.1f, 0.6f, 0.2f)};
        const float transparency[] = {0.0f, 0.25f};
        const float shininess[] = {0.1f, 0.7f};
        material->diffuseColor.setValues(0, 2, diffuse);
        material->transparency.setValues(0, 2, transparency);
        material->shininess.setValues(0, 2, shininess);
        return material;
    }

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoWxMaterialEditor)

// Without parent the editor opens in its own window, titled "Material
// Editor", with native controls: no render area of its own.
BOOST_AUTO_TEST_CASE(shouldBuildInOwnWindow) {
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->isTopLevelShell());
    BOOST_CHECK(editor->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK(!editor->isOfType(SoWxRenderArea::getClassTypeId()));
    BOOST_CHECK(SoWxMaterialEditor::getClassTypeId() != SoType::badType());
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Material Editor");
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoWxMaterialEditor::CONTINUOUS);
    BOOST_CHECK(!editor->isAttached());

    static const char * const rows[] = {
        "ambient", "diffuse", "specular", "emissive", "shininess", "transparency"
    };
    for (const char * row : rows) {
        BOOST_TEST_CONTEXT(row) {
            BOOST_CHECK(find<wxSlider>(editor, row) != NULL);
            BOOST_CHECK(find<wxSpinCtrlDouble>(editor, (std::string(row) + "Value").c_str()) != NULL);
        }
    }
    BOOST_CHECK(find<wxButton>(editor, "diffuseColor") != NULL);
    BOOST_CHECK(find<wxCheckBox>(editor, "continuous") != NULL);
    BOOST_CHECK(find<wxButton>(editor, "accept") != NULL);
    BOOST_CHECK(find<wxPanel>(editor, "preview") != NULL);

    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    wxTopLevelWindow * shell = dynamic_cast<wxTopLevelWindow *>(editor->getShellWidget());
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK_EQUAL(shell->GetTitle().ToStdString(), "Material Editor");
    holdForInspection();
    delete editor;
}

// Every button, slider and field explains itself.
BOOST_AUTO_TEST_CASE(shouldHaveTooltips) {
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    std::vector<std::string> missing;
    controlsWithoutTooltip(editor->getWidget(), missing);
    BOOST_CHECK_MESSAGE(missing.empty(), "without tooltip: " << join(missing));
    BOOST_CHECK(!find<wxButton>(editor, "accept")->GetToolTipText().empty());
    delete editor;
}

// The editor embedded in a window of the application, next to a viewer of
// the scene whose material it edits: one window, no other frames.
BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    const size_t topLevels = wxTopLevelWindows.GetCount();

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Embedded material editor");
    wxWeakRef<wxFrame> alive(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    wxPanel * viewerPanel = new wxPanel(frame);
    wxPanel * editorPanel = new wxPanel(frame);
    sizer->Add(viewerPanel, 1, wxEXPAND);
    sizer->Add(editorPanel, 0, wxEXPAND);
    frame->SetSizer(sizer);

    SoSeparator * root = new SoSeparator;
    root->ref();
    SoMaterial * material = new SoMaterial;
    material->diffuseColor.setValue(0.2f, 0.4f, 0.6f);
    root->addChild(material);
    root->addChild(new SoCube);

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(viewerPanel);
    viewer->setSceneGraph(root);
    SoWxMaterialEditor * editor = new SoWxMaterialEditor(editorPanel);
    editor->attach(material);

    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->getWidget()->GetParent() == editorPanel);
    BOOST_CHECK(!editor->isTopLevelShell());
    BOOST_CHECK(wxGetTopLevelParent(editor->getWidget()) == frame);
    BOOST_REQUIRE(editorPanel->GetSizer() != NULL);
    BOOST_CHECK(editorPanel->GetSizer()->GetItem(editor->getWidget()) != NULL);
    BOOST_CHECK_EQUAL(wxTopLevelWindows.GetCount(), topLevels + 1);
    // embedded: the title of the window is the one of the application
    BOOST_CHECK_EQUAL(frame->GetTitle().ToStdString(), "Embedded material editor");

    frame->SetSize(1000, 420);
    frame->Show();
    viewer->show();
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    BOOST_CHECK(editor->getWidget()->GetSize().GetWidth() > 0);
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.2f, 0.4f, 0.6f)));

    // the diffuse slider changes the intensity of the color in the scene
    moveSlider(find<wxSlider>(editor, "diffuse"), 900);
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0.3f, 0.6f, 0.9f)));
    holdForInspection();

    wxWindow * form = editor->getWidget();
    delete editor;
    const wxWindowList & children = editorPanel->GetChildren();
    BOOST_CHECK(std::find(children.begin(), children.end(), form) == children.end());
    material->diffuseColor.setValue(0, 0, 0);   // nothing listens anymore

    delete viewer;
    root->unref();
    if (alive) frame->Destroy();
    processEvents();
}

// A parent with its own sizer: the application places the editor.
BOOST_AUTO_TEST_CASE(shouldLeaveParentSizerToApplication) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Sizer");
    wxPanel * panel = new wxPanel(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    panel->SetSizer(sizer);
    SoWxMaterialEditor * editor = new SoWxMaterialEditor(panel);
    BOOST_CHECK(panel->GetSizer() == sizer);
    BOOST_CHECK(sizer->GetItem(editor->getWidget()) == NULL);
    delete editor;
    frame->Destroy();
    processEvents();
}

// The controls show the attached values and follow their changes, without
// invoking the callbacks; the index selects the values.
BOOST_AUTO_TEST_CASE(shouldFollowAttachedMaterial) {
    SoMaterial * material = twoMaterials();
    material->ref();
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    editor->attach(material, 1);
    BOOST_CHECK(editor->isAttached());
    BOOST_CHECK(!editor->isAttachedVRML());
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.1f, 0.6f, 0.2f)));
    BOOST_CHECK_CLOSE(find<wxSpinCtrlDouble>(editor, "transparencyValue")->GetValue(), 0.25, 1e-3);
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "shininess")->GetValue(), 700);
    // V of the diffuse color
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "diffuse")->GetValue(), 600);

    material->transparency.set1Value(1, 0.5f);
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "transparency")->GetValue(), 500);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.5f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 0);

    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    material->transparency.set1Value(1, 0.9f);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.5f, 1e-3);
    delete editor;
    material->unref();
}

// A change of the user goes to the values at the index and to the
// callbacks; the other values stay.
BOOST_AUTO_TEST_CASE(shouldChangeMaterialAndInvokeCallbacks) {
    SoMaterial * material = twoMaterials();
    material->ref();
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(material, 1);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    typeValue(find<wxSpinCtrlDouble>(editor, "transparencyValue"), 0.75);
    BOOST_CHECK_CLOSE(material->transparency[1], 0.75f, 1e-3);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.0f, 1e-3);
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "transparency")->GetValue(), 750);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_CLOSE(count.transparency, 0.75f, 1e-3);

    // intensity of the diffuse color: hue and saturation stay
    moveSlider(find<wxSlider>(editor, "diffuse"), 300);
    BOOST_CHECK(sameColor(material->diffuseColor[1], SbColor(0.05f, 0.3f, 0.1f)));
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0.8f, 0.1f, 0.1f)));
    BOOST_CHECK_EQUAL(count.calls, 2);
    // to black and back: the color comes back
    moveSlider(find<wxSlider>(editor, "diffuse"), 0);
    moveSlider(find<wxSlider>(editor, "diffuse"), 600);
    BOOST_CHECK(sameColor(material->diffuseColor[1], SbColor(0.1f, 0.6f, 0.2f)));

    moveSlider(find<wxSlider>(editor, "emissive"), 500);
    BOOST_CHECK(sameColor(material->emissiveColor[1], SbColor(0.5f, 0.5f, 0.5f)));

    editor->removeMaterialChangedCallback(materialChangedCB, &count);
    const int calls = count.calls;
    moveSlider(find<wxSlider>(editor, "shininess"), 100);
    BOOST_CHECK_CLOSE(material->shininess[1], 0.1f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    material->unref();
}

// setMaterial() changes the editor and the attached material, not the
// callbacks.
BOOST_AUTO_TEST_CASE(shouldSetMaterialWithoutCallbacks) {
    SoMaterial * attached = new SoMaterial;
    attached->ref();
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(attached);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    SoMaterial * gold = new SoMaterial;
    gold->ref();
    gold->diffuseColor.setValue(0.75f, 0.6f, 0.2f);
    gold->specularColor.setValue(0.6f, 0.55f, 0.35f);
    gold->shininess = 0.4f;
    editor->setMaterial(*gold);
    BOOST_CHECK(sameColor(attached->diffuseColor[0], SbColor(0.75f, 0.6f, 0.2f)));
    BOOST_CHECK(sameColor(attached->specularColor[0], SbColor(0.6f, 0.55f, 0.35f)));
    BOOST_CHECK_CLOSE(attached->shininess[0], 0.4f, 1e-3);
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "shininess")->GetValue(), 400);
    BOOST_CHECK_EQUAL(count.calls, 0);

    delete editor;
    gold->unref();
    attached->unref();
}

// AFTER_ACCEPT: the attached material and the callbacks wait for Accept.
BOOST_AUTO_TEST_CASE(shouldWaitForAccept) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);

    wxCheckBox * continuous = find<wxCheckBox>(editor, "continuous");
    wxButton * accept = find<wxButton>(editor, "accept");
    BOOST_CHECK(continuous->GetValue());
    BOOST_CHECK(!accept->IsEnabled());
    toggle(continuous, false);
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoWxMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK(accept->IsEnabled());

    moveSlider(find<wxSlider>(editor, "transparency"), 400);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.4f, 1e-3);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.0f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 0);

    click(accept);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.4f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 1);

    // back to CONTINUOUS: a change not accepted is applied
    moveSlider(find<wxSlider>(editor, "transparency"), 600);
    editor->setUpdateFrequency(SoWxMaterialEditor::CONTINUOUS);
    BOOST_CHECK(continuous->GetValue());
    BOOST_CHECK_CLOSE(material->transparency[0], 0.6f, 1e-3);
    BOOST_CHECK_EQUAL(count.calls, 2);

    delete editor;
    material->unref();
}

// "Color..." opens a color editor on that color of the material: its
// changes reach the attached material and the callbacks.
BOOST_AUTO_TEST_CASE(shouldEditColorWithColorEditor) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->specularColor.setValue(0.2f, 0.3f, 0.4f);
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);
    editor->show();

    const size_t topLevels = wxTopLevelWindows.GetCount();
    click(find<wxButton>(editor, "specularColor"));
    processEvents();
    BOOST_CHECK_EQUAL(wxTopLevelWindows.GetCount(), topLevels + 1);
    wxTopLevelWindow * colorShell = NULL;
    for (wxWindow * w : wxTopLevelWindows) {
        wxTopLevelWindow * top = dynamic_cast<wxTopLevelWindow *>(w);
        if (top && top->GetTitle() == "Specular Color") colorShell = top;
    }
    BOOST_REQUIRE(colorShell != NULL);
    // the R slider of the color editor
    wxSlider * red = firstSlider(colorShell);
    BOOST_REQUIRE(red != NULL);
    BOOST_CHECK_EQUAL(red->GetValue(), 200);
    moveSlider(red, 900);
    BOOST_CHECK(sameColor(material->specularColor[0], SbColor(0.9f, 0.3f, 0.4f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK_EQUAL(find<wxSlider>(editor, "specular")->GetValue(), 900);

    // the user closes the color editor, then opens it again
    wxWeakRef<wxWindow> alive(colorShell);
    colorShell->Close(true);
    processEvents();
    BOOST_CHECK(!alive);
    click(find<wxButton>(editor, "ambientColor"));
    processEvents();
    BOOST_CHECK_EQUAL(wxTopLevelWindows.GetCount(), topLevels + 1);

    delete editor;
    processEvents();
    BOOST_CHECK_EQUAL(wxTopLevelWindows.GetCount(), topLevels - 1);
    material->unref();
}

#ifdef __COIN__
// A VRML material: its ambient intensity is a gray ambient color.
BOOST_AUTO_TEST_CASE(shouldEditVRMLMaterial) {
    SoVRMLMaterial * material = new SoVRMLMaterial;
    material->ref();
    material->ambientIntensity = 0.4f;
    material->diffuseColor.setValue(0.1f, 0.2f, 0.9f);
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(material);
    BOOST_CHECK(editor->isAttachedVRML());
    BOOST_CHECK(sameColor(editor->getMaterial().ambientColor[0], SbColor(0.4f, 0.4f, 0.4f)));
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.1f, 0.2f, 0.9f)));
    moveSlider(find<wxSlider>(editor, "ambient"), 700);
    BOOST_CHECK_CLOSE(material->ambientIntensity.getValue(), 0.7f, 1e-3);
    typeValue(find<wxSpinCtrlDouble>(editor, "transparencyValue"), 0.3);
    BOOST_CHECK_CLOSE(material->transparency.getValue(), 0.3f, 1e-3);
    delete editor;
    material->unref();
}
#endif

// getEditor(): the node of sogui, following the update frequency.
BOOST_AUTO_TEST_CASE(shouldKeepEditorNodeInStep) {
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
#ifdef HAVE_OIV
    // the node of sogui does not work with SGI Open Inventor
    BOOST_CHECK(editor->getEditor() == NULL);
    delete editor;
    return;
#endif
    SoGuiMaterialEditor * node = editor->getEditor();
    BOOST_REQUIRE(node != NULL);
    BOOST_CHECK(editor->getEditor() == node);
    BOOST_CHECK_EQUAL(node->update.getValue(), (int) SoGuiMaterialEditor::CONTINUOUS);
    editor->setUpdateFrequency(SoWxMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK_EQUAL(node->update.getValue(), (int) SoGuiMaterialEditor::AFTER_ACCEPT);
    delete editor;
}

// Regression: the user changes the editor embedded next to a viewer and
// closes the window; then the application deletes the editor and the
// viewer.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Closed by the user");
    wxWeakRef<wxFrame> alive(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    wxPanel * viewerPanel = new wxPanel(frame);
    wxPanel * editorPanel = new wxPanel(frame);
    sizer->Add(viewerPanel, 1, wxEXPAND);
    sizer->Add(editorPanel, 0, wxEXPAND);
    frame->SetSizer(sizer);

    SoSeparator * root = new SoSeparator;
    root->ref();
    SoMaterial * material = new SoMaterial;
    root->addChild(material);
    root->addChild(new SoCube);
    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(viewerPanel);
    viewer->setSceneGraph(root);
    SoWxMaterialEditor * editor = new SoWxMaterialEditor(editorPanel);
    editor->attach(material);
    CallbackCount count;
    editor->addMaterialChangedCallback(materialChangedCB, &count);
    frame->SetSize(1000, 420);
    frame->Show();
    viewer->show();
    editor->show();
    processEvents();

    moveSlider(find<wxSlider>(editor, "diffuse"), 400);
    toggle(find<wxCheckBox>(editor, "continuous"), false);
    toggle(find<wxCheckBox>(editor, "continuous"), true);
    click(find<wxButton>(editor, "diffuseColor"));
    processEvents();
    const int calls = count.calls;
    BOOST_CHECK(calls >= 1);

    frame->Close(true);
    processEvents();
    BOOST_REQUIRE(!alive);
    BOOST_CHECK(editor->getWidget() == NULL);

    // the material still changes: the editor follows it without widgets
    material->transparency.setValue(0.2f);
    BOOST_CHECK_CLOSE(editor->getMaterial().transparency[0], 0.2f, 1e-3);
    editor->setMaterial(*material);
    editor->setUpdateFrequency(SoWxMaterialEditor::AFTER_ACCEPT);
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    delete viewer;
    root->unref();
    processEvents();
}

// The same with the editor in its own window, closed by the user.
BOOST_AUTO_TEST_CASE(shouldSurviveOwnWindowClosedByUser) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoWxMaterialEditor * editor = new SoWxMaterialEditor;
    editor->attach(material);
    editor->show();
    processEvents();
    wxWeakRef<wxWindow> shell(editor->getShellWidget());
    BOOST_REQUIRE(shell);
    shell->Close(true);
    processEvents();
    BOOST_REQUIRE(!shell);

    material->diffuseColor.setValue(0.3f, 0.6f, 0.9f);
    BOOST_CHECK(sameColor(editor->getMaterial().diffuseColor[0], SbColor(0.3f, 0.6f, 0.9f)));
    delete editor;
    material->unref();
}

BOOST_AUTO_TEST_SUITE_END()

// *************************************************************************

// The title of every editor in its own window, and the tooltips of its
// controls.
BOOST_AUTO_TEST_SUITE(TestSoWxEditors)

BOOST_AUTO_TEST_CASE(shouldHaveTitlesAndTooltips) {
    struct Expected {
        SoWxComponent * editor;
        const char * title;
    };
    const Expected editors[] = {
        {new SoWxColorEditor, "Color Editor"},
        {new SoWxMaterialEditor, "Material Editor"},
        {new SoWxDirectionalLightEditor, "Dir Light Editor"},
        {new SoWxMaterialList, "Material List"},
        {new SoWxGraphEditor, "Graph Editor"},
    };
    for (const Expected & e : editors) {
        BOOST_TEST_CONTEXT(e.title) {
            BOOST_CHECK_EQUAL(std::string(e.editor->getTitle()), e.title);
            e.editor->show();
            processEvents();
            wxTopLevelWindow * shell = dynamic_cast<wxTopLevelWindow *>(e.editor->getShellWidget());
            BOOST_REQUIRE(shell != NULL);
            BOOST_CHECK_EQUAL(shell->GetTitle().ToStdString(), e.title);
            std::vector<std::string> missing;
            controlsWithoutTooltip(e.editor->getWidget(), missing);
            BOOST_CHECK_MESSAGE(missing.empty(), "without tooltip: " << join(missing));
        }
    }
    for (const Expected & e : editors) delete e.editor;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
