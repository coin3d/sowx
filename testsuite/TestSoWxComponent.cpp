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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxComponent.h"
#include "Inventor/Wx/SoWxCursor.h"

#include "Inventor/Wx/SoWxColorEditor.h"
#include "Inventor/Wx/SoWxMaterialEditor.h"
#include "Inventor/Wx/SoWxRenderArea.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"
#include "Inventor/Wx/viewers/SoWxPlaneViewer.h"
#include "Inventor/Wx/viewers/SoWxWalkViewer.h"

#include <string>

#include <wx/frame.h>
#include <wx/dialog.h>
#include <wx/panel.h>

// SoWx is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxComponent)


class MyComponent : public SoWxComponent {
public:
    // make visible protected c'tor
    MyComponent(wxWindow* const parent = NULL,
                const char * const name = NULL,
                const SbBool embed = TRUE)
        : SoWxComponent(parent, name, embed) {
    }

    const char * getDefaultWidgetName() const override { return "MyComponent"; }
    const char * getDefaultTitle() const override { return "My Component"; }

    using SoWxComponent::getDefaultIconTitle;
    using SoWxComponent::addVisibilityChangeCallback;
    using SoWxComponent::removeVisibilityChangeCallback;

    // give the component a base widget, as the real components do
    void build() {
        this->setBaseWidget(new wxPanel(this->getParentWidget()));
    }
};

void windowCloseCallback(void * user,
                         SoWxComponent * /*component*/) {
    bool* value = static_cast<bool*>(user);
    BOOST_REQUIRE(value != 0);
    BOOST_CHECK(*value == false);
    *value = true;
}

BOOST_AUTO_TEST_CASE(shouldCallFinishCallback) {
    MyComponent* component = new MyComponent;
    bool status = false;
    component->setWindowCloseCallback(windowCloseCallback,
                                      &status);
    delete component;
    BOOST_CHECK(status == true);
}

static void
countCloseCallback(void * user, SoWxComponent *) {
    ++*static_cast<int*>(user);
}

// The frame built by a non embedded component can be destroyed by
// wxWidgets (e.g. closed by the user) before the component is deleted.
BOOST_AUTO_TEST_CASE(shouldNotDeleteFrameDestroyedByWx) {
    MyComponent* component = new MyComponent;
    component->build();
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);

    wxWindow * frame = component->getParentWidget();
    BOOST_REQUIRE(frame != NULL);
    delete frame;
    BOOST_CHECK_EQUAL(calls, 1);
    BOOST_CHECK(component->getParentWidget() == NULL);
    BOOST_CHECK(component->getWidget() == NULL);

    // must neither delete the frame again nor call the callback again
    component->show();
    component->hide();
    delete component;
    BOOST_CHECK_EQUAL(calls, 1);
}

// Destroying a child of the parent window is not closing the component.
BOOST_AUTO_TEST_CASE(shouldIgnoreDestroyedChildren) {
    MyComponent* component = new MyComponent;
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);

    wxWindow * child = new wxPanel(component->getParentWidget());
    delete child;
    BOOST_CHECK_EQUAL(calls, 0);

    delete component;
    BOOST_CHECK_EQUAL(calls, 1);
}

// An embedded component must not leave a handler on a parent that
// outlives it.
BOOST_AUTO_TEST_CASE(shouldUnbindEmbeddedParent) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "parent");
    MyComponent* component = new MyComponent(frame);
    int calls = 0;
    component->setWindowCloseCallback(countCloseCallback, &calls);
    delete component;
    BOOST_CHECK_EQUAL(calls, 0);

    // the destroy handler of the deleted component must not be invoked
    delete frame;
    BOOST_CHECK_EQUAL(calls, 0);
}

// show() must show the frame of a non embedded component also in release
// builds.
BOOST_AUTO_TEST_CASE(shouldShowNonEmbeddedFrame) {
    MyComponent* component = new MyComponent;
    component->build();
    component->setSize(SbVec2s(200, 100));
    component->show();
    BOOST_CHECK(component->getParentWidget()->IsShown());
    BOOST_CHECK(component->getWidget()->IsShown());
    component->hide();
    BOOST_CHECK(!component->getWidget()->IsShown());
    delete component;
}

static int visibleCalls[2] = { 0, 0 };
static SbBool lastVisibility = FALSE;

static void
visibilityCallback(void * user, SbBool visible) {
    ++visibleCalls[*static_cast<int*>(user)];
    lastVisibility = visible;
}

BOOST_AUTO_TEST_CASE(shouldInvokeAndRemoveVisibilityCallbacks) {
    MyComponent* component = new MyComponent;
    component->build();
    int first = 0, second = 1;
    component->addVisibilityChangeCallback(visibilityCallback, &first);
    component->addVisibilityChangeCallback(visibilityCallback, &second);
    // removes the pair (function, user data), not the first match
    component->removeVisibilityChangeCallback(visibilityCallback, &second);

    component->show();
    BOOST_CHECK_EQUAL(visibleCalls[0], 1);
    BOOST_CHECK_EQUAL(visibleCalls[1], 0);
    BOOST_CHECK(lastVisibility == TRUE);

    component->hide();
    BOOST_CHECK_EQUAL(visibleCalls[0], 2);
    BOOST_CHECK(lastVisibility == FALSE);

    component->removeVisibilityChangeCallback(visibilityCallback, &first);
    component->show();
    BOOST_CHECK_EQUAL(visibleCalls[0], 2);
    delete component;
}

BOOST_AUTO_TEST_CASE(shouldIgnoreSecondInit) {
    wxAppConsole * app = wxApp::GetInstance();
    SoWx::init(static_cast<wxWindow*>(0));
    BOOST_CHECK(wxApp::GetInstance() == app);
}

// Any top-level window is a shell, not only wxFrame.
BOOST_AUTO_TEST_CASE(shouldFindDialogAsShell) {
    wxDialog * dialog = new wxDialog(NULL, wxID_ANY, "dialog");
    wxPanel * panel = new wxPanel(dialog);
    BOOST_CHECK(SoWx::getShellWidget(panel) == dialog);
    BOOST_CHECK(SoWx::getShellWidget(NULL) == NULL);
    dialog->Destroy();
}

// The window built by the component gets the default title of the
// component; a window of the application keeps its own.
BOOST_AUTO_TEST_CASE(shouldTitleTheOwnShell) {
    MyComponent * component = new MyComponent;
    component->build();
    BOOST_CHECK_EQUAL(std::string(component->getTitle()), "My Component");
    component->setTitle("Changed");
    BOOST_CHECK_EQUAL(std::string(component->getTitle()), "Changed");
    BOOST_CHECK_EQUAL(component->getParentWidget()->GetLabel().ToStdString(), "Changed");
    delete component;

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "application");
    MyComponent * embedded = new MyComponent(frame);
    embedded->build();
    BOOST_CHECK_EQUAL(frame->GetTitle().ToStdString(), "application");
    delete embedded;
    frame->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldKeepTheIconTitle) {
    MyComponent * component = new MyComponent;
    component->build();
    BOOST_CHECK_EQUAL(std::string(component->getIconTitle()),
                      std::string(component->getDefaultIconTitle()));
    component->setIconTitle("icon");
    BOOST_CHECK_EQUAL(std::string(component->getIconTitle()), "icon");
    // applied to the native window when it is shown
    component->show();
    BOOST_CHECK_EQUAL(std::string(component->getIconTitle()), "icon");
    component->setIconTitle(NULL);
    BOOST_CHECK_EQUAL(std::string(component->getIconTitle()), "");
    delete component;
}

// The cursor of a window is the one asked, also when asked again.
BOOST_AUTO_TEST_CASE(shouldSetTheWidgetCursor) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "cursor");
    SoWxComponent::setWidgetCursor(frame, SoWxCursor(SoWxCursor::CROSSHAIR));
    BOOST_CHECK(frame->GetCursor().IsSameAs(*wxCROSS_CURSOR));
    SoWxComponent::setWidgetCursor(frame, SoWxCursor(SoWxCursor::CROSSHAIR));
    BOOST_CHECK(frame->GetCursor().IsSameAs(*wxCROSS_CURSOR));
    SoWxComponent::setWidgetCursor(frame, SoWxCursor(SoWxCursor::BUSY));
    BOOST_CHECK(frame->GetCursor().IsSameAs(*wxHOURGLASS_CURSOR));
    SoWxComponent::setWidgetCursor(frame, SoWxCursor(SoWxCursor::DEFAULT));
    BOOST_CHECK(frame->GetCursor().IsSameAs(*wxSTANDARD_CURSOR));
    frame->Destroy();
}

// The type system knows the components (isOfType() asserted for the
// classes that were not registered).
BOOST_AUTO_TEST_CASE(shouldRegisterTheComponentClasses) {
    const SoType component = SoWxComponent::getClassTypeId();
    BOOST_CHECK(component != SoType::badType());
    const SoType types[] = {
        SoWxGLWidget::getClassTypeId(),
        SoWxRenderArea::getClassTypeId(),
        SoWxViewer::getClassTypeId(),
        SoWxFullViewer::getClassTypeId(),
        SoWxExaminerViewer::getClassTypeId(),
        SoWxPlaneViewer::getClassTypeId(),
        SoWxWalkViewer::getClassTypeId(),
        SoWxColorEditor::getClassTypeId(),
        SoWxMaterialEditor::getClassTypeId(),
    };
    for (const SoType & type : types) {
        BOOST_CHECK(type != SoType::badType());
        BOOST_CHECK(type.isDerivedFrom(component));
    }
}

BOOST_AUTO_TEST_SUITE_END()
