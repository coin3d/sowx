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
#include "Inventor/Wx/SoWxColorEditor.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"

#include <Inventor/SoDB.h>
#include <Inventor/fields/SoMFUInt32.h>
#include <Inventor/fields/SoSFColor.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPackedColor.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/app.h>
#include <wx/button.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/weakref.h>

#include <vector>

#include "TestHold.h"
#include "TestWidgets.h"

// SoWx is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxColorEditor)

namespace {

    using testwidgets::moveSlider;
    using testwidgets::click;
    using testwidgets::processEvents;
    using testwidgets::sameColor;

    // R, G, B, H, S, V: the sliders in the order of the form
    std::vector<wxSlider *>
    sliders(wxWindow * form) {
        std::vector<wxSlider *> list;
        for (wxWindow * child : form->GetChildren()) {
            wxSlider * slider = dynamic_cast<wxSlider *>(child);
            if (slider) list.push_back(slider);
        }
        return list;
    }

    wxButton *
    button(wxWindow * form, const wxString & label) {
        for (wxWindow * child : form->GetChildren()) {
            wxButton * b = dynamic_cast<wxButton *>(child);
            if (b && b->GetLabel() == label) return b;
        }
        return NULL;
    }

    struct CallbackCount {
        int calls;
        SbColor color;
        CallbackCount() : calls(0), color(0, 0, 0) {}
    };

    void
    colorChangedCB(void * user, const SbColor * color) {
        CallbackCount * count = static_cast<CallbackCount *>(user);
        ++count->calls;
        count->color = *color;
    }

} // namespace

// Without parent the editor opens in its own window.
BOOST_AUTO_TEST_CASE(shouldBuildInOwnWindow) {
    SoWxColorEditor * editor = new SoWxColorEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoWxColorEditor::CONTINUOUS);
    BOOST_CHECK(editor->isTopLevelShell());
    BOOST_CHECK(editor->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(sliders(editor->getWidget()).size(), 6u);
    BOOST_CHECK(!editor->isAttached());
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    holdForInspection();
    delete editor;
}

// The editor embedded in a window of the application, next to a viewer of
// the scene whose color it edits: one window, no other frames.
BOOST_AUTO_TEST_CASE(shouldEmbedInApplicationWindow) {
    const size_t topLevels = wxTopLevelWindows.GetCount();

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Embedded color editor");
    // the user may close the window while it is held on screen
    wxWeakRef<wxFrame> alive(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    wxPanel * viewerPanel = new wxPanel(frame);
    wxPanel * editorPanel = new wxPanel(frame);
    sizer->Add(viewerPanel, 1, wxEXPAND);
    sizer->Add(editorPanel, 0, wxEXPAND);
    frame->SetSizer(sizer);

    SoSeparator * root = new SoSeparator;
    root->ref();
    SoBaseColor * color = new SoBaseColor;
    color->rgb.setValue(0.2f, 0.4f, 0.6f);
    root->addChild(color);
    root->addChild(new SoCube);

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(viewerPanel);
    viewer->setSceneGraph(root);
    SoWxColorEditor * editor = new SoWxColorEditor(editorPanel);
    editor->attach(&color->rgb, 0);

    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->getWidget()->GetParent() == editorPanel);
    BOOST_CHECK(!editor->isTopLevelShell());
    BOOST_CHECK(wxGetTopLevelParent(editor->getWidget()) == frame);
    // the panel had no sizer: the editor fills it
    BOOST_REQUIRE(editorPanel->GetSizer() != NULL);
    BOOST_CHECK(editorPanel->GetSizer()->GetItem(editor->getWidget()) != NULL);
    // no window of its own
    BOOST_CHECK_EQUAL(wxTopLevelWindows.GetCount(), topLevels + 1);

    frame->SetSize(800, 400);
    frame->Show();
    viewer->show();
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    BOOST_CHECK(editor->getWidget()->GetSize().GetWidth() > 0);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.2f, 0.4f, 0.6f)));

    // the slider of the embedded editor changes the scene of the viewer
    moveSlider(sliders(editor->getWidget())[0], 900);
    BOOST_CHECK(sameColor(color->rgb[0], SbColor(0.9f, 0.4f, 0.6f)));
    holdForInspection();

    // deleting the editor removes its panel, the window stays
    wxWindow * form = editor->getWidget();
    delete editor;
    // (std::find: with wxWidgets 3.3 Find() returns an iterator that
    // cannot be compared with NULL)
    const wxWindowList & children = editorPanel->GetChildren();
    BOOST_CHECK(std::find(children.begin(), children.end(), form) == children.end());
    color->rgb.setValue(0, 0, 0);   // nothing listens anymore

    delete viewer;
    root->unref();
    if (alive) frame->Destroy();
    processEvents();
}

// Regression: the user changes the editor embedded next to a viewer (slider,
// numeric field, slider set, WYSIWYG, Continuous) and closes the window;
// then the application deletes the editor and the viewer.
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
    SoBaseColor * color = new SoBaseColor;
    root->addChild(color);
    root->addChild(new SoCube);
    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(viewerPanel);
    viewer->setSceneGraph(root);
    SoWxColorEditor * editor = new SoWxColorEditor(editorPanel);
    editor->attach(&color->rgb, 0);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    frame->SetSize(800, 400);
    frame->Show();
    viewer->show();
    editor->show();
    processEvents();

    wxWindow * form = editor->getWidget();
    moveSlider(sliders(form)[0], 400);
    for (wxWindow * child : form->GetChildren()) {
        if (wxChoice * choice = dynamic_cast<wxChoice *>(child)) {
            for (int set = 0; set <= SoWxColorEditor::RGB_HSV; set++) {
                choice->SetSelection(set);
                wxCommandEvent event(wxEVT_CHOICE, choice->GetId());
                event.SetEventObject(choice);
                event.SetInt(set);
                choice->HandleWindowEvent(event);
                processEvents();
            }
        } else if (wxCheckBox * check = dynamic_cast<wxCheckBox *>(child)) {
            for (int value = 0; value < 2; value++) {
                check->SetValue(value == 0 ? !check->GetValue() : true);
                wxCommandEvent event(wxEVT_CHECKBOX, check->GetId());
                event.SetEventObject(check);
                event.SetInt(check->GetValue());
                check->HandleWindowEvent(event);
            }
        }
    }
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoWxColorEditor::RGB_HSV);
    BOOST_CHECK(editor->isWYSIWYG());
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoWxColorEditor::CONTINUOUS);
    for (wxWindow * child : form->GetChildren()) {
        if (wxSpinCtrlDouble * spin = dynamic_cast<wxSpinCtrlDouble *>(child)) {
            spin->SetFocus();
            spin->SetValue(0.5);
            wxSpinDoubleEvent event(wxEVT_SPINCTRLDOUBLE, spin->GetId(), 0.5);
            event.SetEventObject(spin);
            spin->HandleWindowEvent(event);
            break;  // R
        }
    }
    BOOST_CHECK_CLOSE(color->rgb[0][0], 0.5f, 1e-3);
    const int calls = count.calls;
    BOOST_CHECK(calls >= 2);

    // the user closes the window
    frame->Close(true);
    processEvents();
    BOOST_REQUIRE(!alive);
    BOOST_CHECK(editor->getWidget() == NULL);

    // the field still changes: the editor follows it without widgets
    color->rgb.setValue(0.1f, 0.2f, 0.3f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.1f, 0.2f, 0.3f)));
    editor->setColor(SbColor(1, 1, 1));
    BOOST_CHECK_EQUAL(count.calls, calls);

    delete editor;
    delete viewer;
    root->unref();
    processEvents();
}

// Regression: the same with the editor in its own window, closed by the
// user (e.g. the color editor of the directional light editor).
BOOST_AUTO_TEST_CASE(shouldSurviveOwnWindowClosedByUser) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor);
    editor->show();
    processEvents();
    wxWeakRef<wxWindow> shell(editor->getShellWidget());
    BOOST_REQUIRE(shell);
    shell->Close(true);
    processEvents();
    BOOST_REQUIRE(!shell);

    material->diffuseColor.setValue(0.3f, 0.6f, 0.9f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.3f, 0.6f, 0.9f)));
    editor->setCurrentSliders(SoWxColorEditor::HSV);
    editor->setWYSIWYG(TRUE);
    delete editor;
    material->unref();
}

// A parent with its own sizer: the application places the editor.
BOOST_AUTO_TEST_CASE(shouldLeaveParentSizerToApplication) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Sizer");
    wxPanel * panel = new wxPanel(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    panel->SetSizer(sizer);
    SoWxColorEditor * editor = new SoWxColorEditor(panel);
    BOOST_CHECK(panel->GetSizer() == sizer);
    BOOST_CHECK(sizer->GetItem(editor->getWidget()) == NULL);
    sizer->Add(editor->getWidget(), 1, wxEXPAND);
    delete editor;
    BOOST_CHECK(sizer->GetItemCount() == 0);
    frame->Destroy();
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldFollowAttachedField) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.setValue(0.1f, 0.2f, 0.3f);
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor);
    BOOST_CHECK(editor->isAttached());
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.1f, 0.2f, 0.3f)));
    BOOST_CHECK_EQUAL(sliders(editor->getWidget())[1]->GetValue(), 200);

    // a change of the field is shown, without callbacks
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    material->diffuseColor.setValue(0.5f, 0.5f, 0.5f);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.5f, 0.5f, 0.5f)));
    BOOST_CHECK_EQUAL(count.calls, 0);

    editor->detach();
    BOOST_CHECK(!editor->isAttached());
    material->diffuseColor.setValue(1, 1, 1);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.5f, 0.5f, 0.5f)));
    delete editor;
    material->unref();
}

BOOST_AUTO_TEST_CASE(shouldChangeFieldAndInvokeCallbacksFromSlider) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.setValue(0, 0, 0);
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);

    std::vector<wxSlider *> list = sliders(editor->getWidget());
    moveSlider(list[2], 750);   // blue
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0, 0, 0.75f)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(count.color, SbColor(0, 0, 0.75f)));
    // the V slider follows
    BOOST_CHECK_EQUAL(list[5]->GetValue(), 750);

    editor->removeColorChangedCallback(colorChangedCB, &count);
    moveSlider(list[0], 500);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0.5f, 0, 0.75f)));
    delete editor;
    material->unref();
}

// setColor() changes the field, not the callbacks (SGI); a detached editor
// still invokes the callbacks for the changes of the user.
BOOST_AUTO_TEST_CASE(shouldSetColorWithoutCallbacks) {
    SoWxColorEditor * editor = new SoWxColorEditor;
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    editor->setColor(SbColor(0.25f, 0.5f, 1.0f));
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.25f, 0.5f, 1.0f)));
    BOOST_CHECK_EQUAL(sliders(editor->getWidget())[0]->GetValue(), 250);
    BOOST_CHECK_EQUAL(count.calls, 0);

    moveSlider(sliders(editor->getWidget())[1], 0);
    BOOST_CHECK_EQUAL(count.calls, 1);
    BOOST_CHECK(sameColor(count.color, SbColor(0.25f, 0.0f, 1.0f)));
    delete editor;
}

BOOST_AUTO_TEST_CASE(shouldWaitForAcceptAfterAccept) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.setValue(0, 0, 0);
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor);
    editor->setUpdateFrequency(SoWxColorEditor::AFTER_ACCEPT);
    BOOST_CHECK_EQUAL(editor->getUpdateFrequency(), SoWxColorEditor::AFTER_ACCEPT);
    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);

    wxButton * accept = button(editor->getWidget(), "Accept");
    BOOST_REQUIRE(accept != NULL);
    BOOST_CHECK(accept->IsEnabled());

    moveSlider(sliders(editor->getWidget())[0], 1000);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(1, 0, 0)));
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0, 0, 0)));
    BOOST_CHECK_EQUAL(count.calls, 0);

    click(accept);
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(1, 0, 0)));
    BOOST_CHECK_EQUAL(count.calls, 1);

    editor->setUpdateFrequency(SoWxColorEditor::CONTINUOUS);
    BOOST_CHECK(!accept->IsEnabled());
    delete editor;
    material->unref();
}

// An element past the first of a multiple-value field, and a single-value
// field.
BOOST_AUTO_TEST_CASE(shouldEditElementOfMultipleValueField) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.set1Value(0, SbColor(1, 0, 0));
    material->diffuseColor.set1Value(1, SbColor(0, 1, 0));
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor, 1, material);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 1, 0)));
    moveSlider(sliders(editor->getWidget())[2], 500);
    BOOST_CHECK(sameColor(material->diffuseColor[1], SbColor(0, 1, 0.5f)));
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(1, 0, 0)));

    SoSFColor single;
    single.setValue(0.5f, 0.5f, 0.5f);
    editor->attach(&single);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0.5f, 0.5f, 0.5f)));
    moveSlider(sliders(editor->getWidget())[1], 0);
    BOOST_CHECK(sameColor(single.getValue(), SbColor(0.5f, 0, 0.5f)));
    editor->detach();
    delete editor;
    material->unref();
}

// The slider set chooses the rows shown; the choice and the switches show
// the settings.
BOOST_AUTO_TEST_CASE(shouldShowTheRowsOfTheSliderSet) {
    SoWxColorEditor * editor = new SoWxColorEditor;
    wxWindow * form = editor->getWidget();
    wxChoice * choice = NULL;
    wxCheckBox * wysiwyg = NULL;
    for (wxWindow * child : form->GetChildren()) {
        if (wxChoice * c = dynamic_cast<wxChoice *>(child)) choice = c;
        wxCheckBox * check = dynamic_cast<wxCheckBox *>(child);
        if (check && check->GetLabel() == "WYSIWYG") wysiwyg = check;
    }
    BOOST_REQUIRE(choice != NULL);
    BOOST_REQUIRE(wysiwyg != NULL);
    std::vector<wxSlider *> list = sliders(form);
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoWxColorEditor::RGB_V);
    BOOST_CHECK_EQUAL(choice->GetSelection(), (int) SoWxColorEditor::RGB_V);
    BOOST_CHECK(list[0]->IsShown());
    BOOST_CHECK(!list[3]->IsShown());
    BOOST_CHECK(list[5]->IsShown());

    // the user picks HSV
    choice->SetSelection((int) SoWxColorEditor::HSV);
    wxCommandEvent event(wxEVT_CHOICE, choice->GetId());
    event.SetEventObject(choice);
    event.SetInt((int) SoWxColorEditor::HSV);
    choice->HandleWindowEvent(event);
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoWxColorEditor::HSV);
    BOOST_CHECK(!list[0]->IsShown());
    BOOST_CHECK(list[3]->IsShown());

    editor->setCurrentSliders(SoWxColorEditor::NONE);
    BOOST_CHECK_EQUAL(choice->GetSelection(), (int) SoWxColorEditor::NONE);
    BOOST_CHECK(!list[5]->IsShown());

    BOOST_CHECK(!editor->isWYSIWYG());
    testwidgets::toggle(wysiwyg, true);
    BOOST_CHECK(editor->isWYSIWYG());
    delete editor;
}

// The slider set shows only its sliders; H and S keep their value when the
// color becomes black.
BOOST_AUTO_TEST_CASE(shouldShowSliderSetsAndKeepHue) {
    SoWxColorEditor * editor = new SoWxColorEditor;
    std::vector<wxSlider *> list = sliders(editor->getWidget());

    editor->setCurrentSliders(SoWxColorEditor::INTENSITY);
    BOOST_CHECK_EQUAL(editor->getCurrentSliders(), SoWxColorEditor::INTENSITY);
    for (int i = 0; i < 5; i++) BOOST_CHECK(!list[i]->IsShown());
    BOOST_CHECK(list[5]->IsShown());

    editor->setCurrentSliders(SoWxColorEditor::RGB_HSV);
    for (int i = 0; i < 6; i++) BOOST_CHECK(list[i]->IsShown());

    editor->setColor(SbColor(0, 1, 0));     // hue 1/3
    const int hue = list[3]->GetValue();
    BOOST_CHECK_EQUAL(hue, 333);
    moveSlider(list[5], 0);                 // V = 0: black
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 0, 0)));
    BOOST_CHECK_EQUAL(list[3]->GetValue(), hue);
    BOOST_CHECK_EQUAL(list[4]->GetValue(), 1000);
    moveSlider(list[5], 500);
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 0.5f, 0)));

    editor->setWYSIWYG(TRUE);
    BOOST_CHECK(editor->isWYSIWYG());
    delete editor;
}

// The node of getEditor() (material editor of sogui) follows the editor
// and its color changes the editor.
BOOST_AUTO_TEST_CASE(shouldKeepEditorNodeInStep) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&material->diffuseColor);
    editor->setColor(SbColor(0.1f, 0.2f, 0.3f));
    editor->setCurrentSliders(SoWxColorEditor::HSV);

#ifdef HAVE_OIV
    // the node of sogui does not work with SGI Open Inventor
    BOOST_CHECK(editor->getEditor() == NULL);
    delete editor;
    material->unref();
    return;
#endif
    SoGuiColorEditor * node = editor->getEditor();
    BOOST_REQUIRE(node != NULL);
    BOOST_CHECK(node == editor->getEditor());
    BOOST_CHECK(sameColor(node->color.getValue(), SbColor(0.1f, 0.2f, 0.3f)));
    BOOST_CHECK_EQUAL(node->sliders.getValue(), (int) SoGuiColorEditor::HSV);
    BOOST_CHECK_EQUAL(node->update.getValue(), (int) SoGuiColorEditor::CONTINUOUS);

    moveSlider(sliders(editor->getWidget())[0], 600);
    BOOST_CHECK(sameColor(node->color.getValue(), SbColor(0.6f, 0.2f, 0.3f)));

    CallbackCount count;
    editor->addColorChangedCallback(colorChangedCB, &count);
    node->color.setValue(0.0f, 1.0f, 0.0f);
    processEvents();
    BOOST_CHECK(sameColor(editor->getColor(), SbColor(0, 1, 0)));
    BOOST_CHECK(sameColor(material->diffuseColor[0], SbColor(0, 1, 0)));
    BOOST_CHECK_EQUAL(count.calls, 1);
    delete editor;
    material->unref();
}

// Packed colors: the editor changes RGB and keeps the alpha.
BOOST_AUTO_TEST_CASE(shouldKeepAlphaOfPackedColor) {
    SoPackedColor * packed = new SoPackedColor;
    packed->ref();
    packed->orderedRGBA.setValue(0x00000080);
    SoWxColorEditor * editor = new SoWxColorEditor;
    editor->attach(&packed->orderedRGBA, 0);
    moveSlider(sliders(editor->getWidget())[0], 1000);
    BOOST_CHECK_EQUAL(packed->orderedRGBA[0], 0xff000080u);
    delete editor;
    packed->unref();
}

BOOST_AUTO_TEST_SUITE_END()
