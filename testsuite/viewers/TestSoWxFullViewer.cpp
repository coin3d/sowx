/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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

// Regression tests for SoWxFullViewer (needs an OpenGL capable display).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"

#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/button.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

BOOST_AUTO_TEST_SUITE(TestSoWxFullViewer)

class TestViewer : public SoWxExaminerViewer {
public:
    explicit TestViewer(wxWindow * parent) : SoWxExaminerViewer(parent) { }
    using SoWxFullViewer::setLeftWheelString;
    using SoWxFullViewer::setBottomWheelString;
};

static wxString
labelOf(wxWindow * parent, const char * name) {
    wxWindow * w = wxWindow::FindWindowByName(name, parent);
    return w ? w->GetLabel() : wxString("<not found>");
}

BOOST_AUTO_TEST_CASE(shouldSetTheRightWheelLabels) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "viewer");
    wxPanel * panel = new wxPanel(frame);
    TestViewer * viewer = new TestViewer(panel);

    viewer->setLeftWheelString("left");
    viewer->setBottomWheelString("bottom");
    BOOST_CHECK_EQUAL(labelOf(panel, "left wheel label"), "left");
    BOOST_CHECK_EQUAL(labelOf(panel, "bottom wheel label"), "bottom");

    delete viewer;
    frame->Destroy();
}

static void
clickButton(wxWindow * button) {
    wxCommandEvent event(wxEVT_BUTTON, button->GetId());
    event.SetEventObject(button);
    button->GetEventHandler()->ProcessEvent(event);
}

// The viewer buttons must not react to the buttons of the application.
BOOST_AUTO_TEST_CASE(shouldReactOnlyToItsOwnButtons) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "viewer");
    wxPanel * panel = new wxPanel(frame);
    TestViewer * viewer = new TestViewer(panel);

    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);
    SoCamera * camera = viewer->getCamera();
    BOOST_REQUIRE(camera != NULL);
    viewer->saveHomePosition();
    const SbVec3f home = camera->position.getValue();

    // an application button with the id that the "home" button had (2)
    wxButton * appbutton = new wxButton(panel, 2, "app");
    camera->position.setValue(home + SbVec3f(10, 0, 0));
    clickButton(appbutton);
    BOOST_CHECK(camera->position.getValue() != home);

    // the real "home" button
    wxWindow * homebutton = wxWindow::FindWindowByName("HOME", panel);
    BOOST_REQUIRE(homebutton != NULL);
    clickButton(homebutton);
    BOOST_CHECK(camera->position.getValue() == home);

    delete viewer;
    root->unref();

    // The viewer windows outlive the viewer (they belong to the panel of
    // the application): their handlers must have been unbound.
    homebutton = wxWindow::FindWindowByName("HOME", panel);
    if (homebutton) {
        clickButton(homebutton);
    }
    frame->Destroy();
}

// The viewer builds its widgets in a panel of its own (BUGS.txt): the
// window of the application keeps its name and its sizer.
BOOST_AUTO_TEST_CASE(shouldBuildInAPanelOfItsOwn) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "viewer");

    // a parent without sizer: the viewer fills it
    wxPanel * panel = new wxPanel(frame, wxID_ANY, wxDefaultPosition,
                                  wxDefaultSize, wxTAB_TRAVERSAL, "app_panel");
    TestViewer * viewer = new TestViewer(panel);
    BOOST_REQUIRE(viewer->getWidget() != NULL);
    BOOST_CHECK(viewer->getWidget() != panel);
    BOOST_CHECK(viewer->getWidget()->GetParent() == panel);
    BOOST_REQUIRE(panel->GetSizer() != NULL);
    BOOST_CHECK(panel->GetSizer()->GetItem(viewer->getWidget()) != NULL);
    BOOST_CHECK_EQUAL(panel->GetName(), "app_panel");

    // deleting the viewer removes its widgets from the panel
    delete viewer;
    BOOST_CHECK(panel->GetChildren().empty());

    // a parent with a sizer: the application adds the viewer itself
    wxPanel * other = new wxPanel(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    other->SetSizer(sizer);
    viewer = new TestViewer(other);
    BOOST_CHECK(other->GetSizer() == sizer);
    BOOST_CHECK(sizer->GetItem(viewer->getWidget()) == NULL);
    delete viewer;

    frame->Destroy();
}

// The buttons of the application: a column in the left decoration.
BOOST_AUTO_TEST_CASE(shouldManageTheAppPushButtons) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "viewer");
    wxPanel * panel = new wxPanel(frame);
    TestViewer * viewer = new TestViewer(panel);

    wxWindow * parent = viewer->getAppPushButtonParent();
    BOOST_REQUIRE(parent != NULL);
    BOOST_CHECK(wxWindow::FindWindowByName("leftTrim", panel)->IsDescendant(parent));
    BOOST_CHECK_EQUAL(viewer->lengthAppPushButton(), 0);

    wxButton * a = new wxButton(parent, wxID_ANY, "a");
    wxButton * b = new wxButton(panel, wxID_ANY, "b");   // another parent
    wxButton * c = new wxButton(parent, wxID_ANY, "c");
    viewer->addAppPushButton(a);
    viewer->addAppPushButton(b);
    viewer->insertAppPushButton(c, 0);
    BOOST_CHECK_EQUAL(viewer->lengthAppPushButton(), 3);
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(c), 0);
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(a), 1);
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(b), 2);
    BOOST_CHECK(b->GetParent() == parent);
    // in the order of the list, top to bottom
    parent->Layout();
    BOOST_CHECK(c->GetPosition().y < a->GetPosition().y);
    BOOST_CHECK(a->GetPosition().y < b->GetPosition().y);

    viewer->removeAppPushButton(a);
    BOOST_CHECK_EQUAL(viewer->lengthAppPushButton(), 2);
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(a), -1);
    BOOST_CHECK(!a->IsShown());
    BOOST_CHECK_EQUAL(viewer->findAppPushButton(b), 1);

    delete viewer;
    frame->Destroy();
}

BOOST_AUTO_TEST_SUITE_END()
