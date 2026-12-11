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

// SoWxPrintDialog: the controls, the callbacks and the files it writes.

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxPrintDialog.h"
#include "Inventor/Wx/SoWxRenderArea.h"

#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/button.h>
#include <wx/filename.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <wx/panel.h>
#include <wx/radiobox.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/toplevel.h>
#include <wx/utils.h>
#include <wx/weakref.h>

#include <cstdio>
#include <string>
#include <vector>

#include "TestHold.h"

// SoWx is initialized once, in TestSuiteMain.cpp.

namespace {

    void
    processEvents(int rounds = 5) {
        for (int i = 0; i < rounds; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processTimerQueue();
            SoDB::getSensorManager()->processDelayQueue(TRUE);
            wxMilliSleep(10);
        }
    }

    template <class T>
    T *
    find(SoWxComponent * c, const char * name) {
        return dynamic_cast<T *>(wxWindow::FindWindowByName(name, c->getWidget()));
    }

    // a red cube, without camera and without lights
    SoSeparator *
    redCube() {
        SoSeparator * root = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        root->addChild(model);
        SoBaseColor * color = new SoBaseColor;
        color->rgb.setValue(1, 0, 0);
        root->addChild(color);
        root->addChild(new SoCube);
        return root;
    }

#ifndef HAVE_OIV  // used by the tests that write files (see below)
    std::string
    tempFile(const char * name) {
        wxString dir = wxFileName::GetTempDir();
        wxString file = wxString::Format("%s/sowx-print-%lu-%s", dir, wxGetProcessId(), name);
        return file.ToStdString();
    }

    std::string
    head(const std::string & file, size_t n) {
        std::string s;
        FILE * f = std::fopen(file.c_str(), "rb");
        if (!f) return s;
        char buf[64];
        const size_t got = std::fread(buf, 1, std::min(n, sizeof(buf)), f);
        std::fclose(f);
        return std::string(buf, got);
    }
#endif

    // SoOffscreenRenderer needs a SoWx GL area on screen (SoWxOffscreen)
    struct GLArea {
        wxFrame * frame;
        SoWxRenderArea * area;
        SoSeparator * scene;
        GLArea() {
            frame = new wxFrame(NULL, wxID_ANY, "GL area");
            area = new SoWxRenderArea(frame);
            scene = redCube();
            scene->ref();
            area->setSceneGraph(scene);
            area->show();
            frame->Show();
            processEvents(30);
        }
        ~GLArea() {
            delete area;
            frame->Destroy();
            processEvents();
            scene->unref();
        }
    };

    struct Calls {
        std::vector<std::string> order;
        SoNode * scene;
        SoWxPrintDialog * dialog;
        Calls() : scene(NULL), dialog(NULL) {}
    };

    void
    beforeCB(void * user, SoWxPrintDialog * dialog) {
        Calls * c = static_cast<Calls *>(user);
        c->order.push_back("before");
        c->dialog = dialog;
        // as in SceneViewer: the scene is given here
        if (c->scene) dialog->setSceneGraph(c->scene);
    }

    void
    afterCB(void * user, SoWxPrintDialog *) {
        static_cast<Calls *>(user)->order.push_back("after");
    }
}

BOOST_AUTO_TEST_SUITE(TestSoWxPrintDialog)

BOOST_AUTO_TEST_CASE(shouldHaveTitleDefaultsAndTooltips) {
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    BOOST_CHECK(dialog->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(std::string(dialog->getTitle()), "Print Dialog");
    BOOST_CHECK(dialog->getSceneGraph() == NULL);
    BOOST_CHECK(dialog->getSceneGraphPath() == NULL);
    BOOST_CHECK(dialog->getGLRenderAction() == NULL);
    BOOST_CHECK(dialog->isPrintToFile());
    BOOST_CHECK(!dialog->isLandscape());
    BOOST_CHECK_GT(dialog->getResolution(), 0);
    dialog->show();
    processEvents();
    wxTopLevelWindow * shell = dynamic_cast<wxTopLevelWindow *>(dialog->getShellWidget());
    BOOST_REQUIRE(shell != NULL);
    BOOST_CHECK_EQUAL(shell->GetTitle().ToStdString(), "Print Dialog");
    const char * const controls[] = {
        "destination", "fileName", "browse", "orientation", "printWidth",
        "printHeight", "resolution", "print", "close",
    };
    for (const char * name : controls) {
        BOOST_TEST_CONTEXT(name) {
            wxWindow * w = wxWindow::FindWindowByName(name, dialog->getWidget());
            BOOST_REQUIRE(w != NULL);
            BOOST_CHECK(!w->GetToolTipText().IsEmpty());
        }
    }
    holdForInspection();
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(controlsShouldFollowTheSettings) {
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    dialog->setPrintSize(SbVec2f(4.0f, 2.0f));
    dialog->setResolution(100);
    BOOST_CHECK_CLOSE(find<wxSpinCtrlDouble>(dialog, "printWidth")->GetValue(), 4.0, 1e-4);
    BOOST_CHECK_CLOSE(find<wxSpinCtrlDouble>(dialog, "printHeight")->GetValue(), 2.0, 1e-4);
    BOOST_CHECK_EQUAL(find<wxSpinCtrl>(dialog, "resolution")->GetValue(), 100);
    BOOST_CHECK_EQUAL(find<wxStaticText>(dialog, "pixels")->GetLabel().ToStdString(),
                      "Image: 400 x 200 pixels");

    // the size of a render area: printed at the screen resolution
    const float ppi = SoOffscreenRenderer::getScreenPixelsPerInch();
    dialog->setPrintSize(SbVec2s(short(ppi * 3), short(ppi * 2)));
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[0], 3.0f, 1.0);
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[1], 2.0f, 1.0);

    dialog->setPrintToFile(FALSE);
    BOOST_CHECK_EQUAL(find<wxRadioBox>(dialog, "destination")->GetSelection(), 0);
    BOOST_CHECK(!find<wxTextCtrl>(dialog, "fileName")->IsEnabled());
    dialog->setFileName("out.png");
    BOOST_CHECK_EQUAL(find<wxTextCtrl>(dialog, "fileName")->GetValue().ToStdString(), "out.png");
    dialog->setLandscape(TRUE);
    BOOST_CHECK_EQUAL(find<wxRadioBox>(dialog, "orientation")->GetSelection(), 1);

    // what the user does
    wxRadioBox * destination = find<wxRadioBox>(dialog, "destination");
    destination->SetSelection(1);
    wxCommandEvent radio(wxEVT_RADIOBOX, destination->GetId());
    radio.SetEventObject(destination);
    radio.SetInt(1);
    destination->HandleWindowEvent(radio);
    BOOST_CHECK(dialog->isPrintToFile());
    BOOST_CHECK(find<wxTextCtrl>(dialog, "fileName")->IsEnabled());
    find<wxTextCtrl>(dialog, "fileName")->SetValue("typed.ps");   // sends wxEVT_TEXT
    BOOST_CHECK_EQUAL(std::string(dialog->getFileName()), "typed.ps");
    wxSpinCtrlDouble * width = find<wxSpinCtrlDouble>(dialog, "printWidth");
    width->SetValue(5.5);
    wxSpinDoubleEvent spin(wxEVT_SPINCTRLDOUBLE, width->GetId(), 5.5);
    spin.SetEventObject(width);
    width->HandleWindowEvent(spin);
    BOOST_CHECK_CLOSE(dialog->getPrintSize()[0], 5.5f, 1e-4);
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldNotPrintWithoutScene) {
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    Calls calls;
    dialog->setBeforePrintCallback(beforeCB, &calls);
    dialog->setAfterPrintCallback(afterCB, &calls);
    BOOST_CHECK(!dialog->print());
    BOOST_REQUIRE_EQUAL(calls.order.size(), 2u);
    BOOST_CHECK_EQUAL(calls.order[0], "before");
    BOOST_CHECK_EQUAL(calls.order[1], "after");
    BOOST_CHECK(calls.dialog == dialog);
    BOOST_CHECK_EQUAL(find<wxStaticText>(dialog, "status")->GetLabel().ToStdString(), "No scene to print");
    delete dialog;
    processEvents();
}

// The files are rendered off screen: not with SGI Open Inventor, whose
// GLX pixmap renderer fails on Xvfb/Mesa (see BUGS.txt).
#ifndef HAVE_OIV
BOOST_AUTO_TEST_CASE(shouldWriteAnImage) {
    GLArea gl;
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    Calls calls;
    calls.scene = redCube();
    calls.scene->ref();
    dialog->setBeforePrintCallback(beforeCB, &calls);
    dialog->setAfterPrintCallback(afterCB, &calls);
    dialog->setPrintSize(SbVec2f(2.0f, 1.0f));
    dialog->setResolution(64);
    const std::string file = tempFile("scene.png");
    dialog->setFileName(file.c_str());
    BOOST_REQUIRE(dialog->print());
    BOOST_CHECK(dialog->getSceneGraph() == calls.scene);
    BOOST_CHECK_EQUAL(calls.order.size(), 2u);

    wxImage image;
    BOOST_REQUIRE(image.LoadFile(file, wxBITMAP_TYPE_PNG));
    BOOST_CHECK_EQUAL(image.GetWidth(), 128);
    BOOST_CHECK_EQUAL(image.GetHeight(), 64);
    // a camera was added: the cube is in the middle, red
    BOOST_CHECK_GT(image.GetRed(64, 32), 200);
    BOOST_CHECK_LT(image.GetGreen(64, 32), 50);
    // and not everywhere
    BOOST_CHECK_LT(image.GetRed(1, 1), 50);
    wxRemoveFile(file);
    delete dialog;
    calls.scene->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWritePostScript) {
    GLArea gl;
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    SoPath * path = new SoPath(gl.scene);
    dialog->setSceneGraph(path);
    BOOST_CHECK(dialog->getSceneGraphPath() == path);
    BOOST_CHECK(dialog->getSceneGraph() == NULL);
    dialog->setPrintSize(SbVec2f(1.0f, 1.0f));
    dialog->setResolution(50);
    const std::string file = tempFile("scene.eps");
    dialog->setFileName(file.c_str());
    BOOST_REQUIRE(dialog->print());
    BOOST_CHECK_EQUAL(head(file, 2), "%!");
    // 1 x 1 inches, at the origin
    std::string text;
    {
        FILE * f = std::fopen(file.c_str(), "r");
        char line[256];
        while (f && std::fgets(line, sizeof(line), f)) text += line;
        if (f) std::fclose(f);
    }
    BOOST_CHECK(text.find("%%BoundingBox: 0 0 72 72") != std::string::npos);
    BOOST_CHECK(text.find("50 50 8") != std::string::npos);   // 50 x 50 pixels
    wxRemoveFile(file);

    // a format that is not known
    const std::string bad = tempFile("scene.unknown");
    dialog->setFileName(bad.c_str());
    BOOST_CHECK(!dialog->print());
    BOOST_CHECK(!wxFileExists(bad));
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldUseTheGivenRenderAction) {
    GLArea gl;
    const SbViewportRegion region(10, 10);
    SoGLRenderAction * action = new SoGLRenderAction(region);
    SoWxPrintDialog * dialog = new SoWxPrintDialog(action);
    BOOST_CHECK(dialog->getGLRenderAction() == action);
    dialog->setSceneGraph(gl.scene);
    dialog->setPrintSize(SbVec2f(1.0f, 1.0f));
    dialog->setResolution(32);
    const std::string file = tempFile("action.png");
    dialog->setFileName(file.c_str());
    BOOST_CHECK(dialog->print());
    wxImage image;
    BOOST_REQUIRE(image.LoadFile(file, wxBITMAP_TYPE_PNG));
    BOOST_CHECK_EQUAL(image.GetWidth(), 32);
    // the viewport of the action is given back
    BOOST_CHECK(action->getViewportRegion().getWindowSize() == SbVec2s(10, 10));
    wxRemoveFile(file);
    delete dialog;
    delete action;   // the dialog does not own it
    processEvents();
}
#endif // !HAVE_OIV

BOOST_AUTO_TEST_CASE(shouldWorkEmbedded) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Print dialog embedded");
    wxPanel * panel = new wxPanel(frame, wxID_ANY);
    SoWxPrintDialog * dialog = new SoWxPrintDialog(panel);
    BOOST_CHECK(dialog->getWidget()->GetParent() == panel);
    BOOST_CHECK(panel->GetSizer() != NULL);
    frame->Show();
    dialog->show();
    processEvents();
    BOOST_CHECK(dialog->isVisible());
    wxWeakRef<wxWindow> form(dialog->getWidget());
    delete dialog;
    processEvents();
    BOOST_CHECK(!form);
    BOOST_CHECK(frame->IsShown());
    frame->Destroy();
    processEvents();
}
// Regression (C-03): the UI allows sizes whose pixel count overflows the
// int arithmetic and the allocations of a render. pixelSize() caps the
// total at 16384: 30in at 1200 dpi would be 36000 x 36000 (overflowing),
// but the dialog must show a bounded size. The cap is deterministic, so it
// is asserted on the "Image: W x H pixels" label rather than on a render
// that may or may not succeed on the given driver.
BOOST_AUTO_TEST_CASE(shouldCapAnOversizePrint) {
    SoWxPrintDialog * dialog = new SoWxPrintDialog;
    dialog->setPrintSize(SbVec2f(30.0f, 30.0f));
    dialog->setResolution(1200);
    const std::string label =
        find<wxStaticText>(dialog, "pixels")->GetLabel().ToStdString();
    int w = 0, h = 0;
    std::sscanf(label.c_str(), "Image: %d x %d pixels", &w, &h);
    // 36000 would overflow the int arithmetic; the cap bounds each side
    BOOST_CHECK(w > 0);
    BOOST_CHECK(h > 0);
    BOOST_CHECK(w < 36000);
    BOOST_CHECK(h < 36000);
    BOOST_CHECK(w <= 16384);
    BOOST_CHECK(h <= 16384);
    delete dialog;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
