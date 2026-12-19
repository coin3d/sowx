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

// Tests of the plane viewer, and regression tests of the GL area of the
// viewers (they need an OpenGL capable display).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"
#include "Inventor/Wx/viewers/SoWxPlaneViewer.h"

#include <Inventor/SbTime.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoCone.h>

#include <wx/app.h>
#include <wx/frame.h>
#include <wx/panel.h>

#include <cmath>

namespace {

// Processes the pending wxWidgets events for a while: the GL areas are
// sized and drawn only when the events are processed.
void pump(double seconds = 0.5) {
    const double end = SbTime::getTimeOfDay().getValue() + seconds;
    while (SbTime::getTimeOfDay().getValue() < end) {
        if (wxTheApp) wxTheApp->Yield(true);
        wxMilliSleep(10);
    }
}

}

BOOST_AUTO_TEST_SUITE(TestSoWxPlaneViewer)

BOOST_AUTO_TEST_CASE(shouldCreateViewer) {
    wxFrame * window = new wxFrame(NULL, wxID_ANY, "Test PlaneViewer");
    SoWxPlaneViewer * viewer = new SoWxPlaneViewer(window);
    BOOST_CHECK(viewer->getParentWidget() == window);
    BOOST_CHECK(viewer->getWidget() != NULL);
    delete viewer;
    window->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldHandleCameraType) {
    wxFrame * window = new wxFrame(NULL, wxID_ANY, "Test PlaneViewer Camera");
    SoWxPlaneViewer * viewer = new SoWxPlaneViewer(window);
    BOOST_CHECK(viewer->getCameraType().isDerivedFrom(SoCamera::getClassTypeId()));
    delete viewer;
    window->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldHandleDecoration) {
    wxFrame * window = new wxFrame(NULL, wxID_ANY, "Test PlaneViewer Decoration");
    SoWxPlaneViewer * viewer = new SoWxPlaneViewer(window);
    viewer->setDecoration(TRUE);
    BOOST_CHECK(viewer->isDecoration());
    viewer->setDecoration(FALSE);
    BOOST_CHECK(!viewer->isDecoration());
    delete viewer;
    window->Destroy();
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(TestSoWxViewerGLArea)

// A viewer built without parent (in its own window) used the size of the
// whole viewer, decorations included, as viewport: the scene was drawn
// shifted and partly outside the GL area.
BOOST_AUTO_TEST_CASE(shouldMatchTheViewportToTheGLArea) {
    SoCone * cone = new SoCone;
    cone->ref();
    SoWxExaminerViewer * viewer = new SoWxExaminerViewer();
    viewer->setSceneGraph(cone);
    viewer->show();
    pump();

    wxWindow * gl = viewer->getGLWidget();
    BOOST_REQUIRE(gl != NULL);
    const wxSize client = gl->GetClientSize();
    const double scale = gl->GetContentScaleFactor();
    const SbVec2s vp = viewer->getViewportRegion().getWindowSize();
    BOOST_TEST_MESSAGE("GL area " << client.GetWidth() << "x" << client.GetHeight()
                       << ", viewport " << vp[0] << "x" << vp[1]);
    BOOST_CHECK(std::abs(vp[0] - std::lround(client.GetWidth() * scale)) <= 1);
    BOOST_CHECK(std::abs(vp[1] - std::lround(client.GetHeight() * scale)) <= 1);

    delete viewer;
    cone->unref();
    pump(0.1);
}

// Two viewers drawing the same scene, one embedded in a frame and one in
// its own window: both must be shown and sized. Every GL area has its own
// wxGLContext, not sharing display lists with the others, so the two
// viewers must not share the Coin GL caches either, or the second one
// draws nothing (10.6.PickFilterTopLevel showed an empty viewer).
BOOST_AUTO_TEST_CASE(shouldDrawTwoViewersWithTheSameScene) {
    SoCone * cone = new SoCone;
    cone->ref();
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "two viewers");
    SoWxExaminerViewer * embedded = new SoWxExaminerViewer(frame);
    SoWxExaminerViewer * shelled = new SoWxExaminerViewer();
    embedded->setSceneGraph(cone);
    shelled->setSceneGraph(cone);
    embedded->show();
    shelled->show();
    frame->Show();
    pump();

    BOOST_CHECK(embedded->getGLWidget()->IsShown());
    BOOST_CHECK(shelled->getGLWidget()->IsShown());
    BOOST_CHECK(embedded->getViewportRegion().getWindowSize()[0] > 0);
    BOOST_CHECK(shelled->getViewportRegion().getWindowSize()[0] > 0);
    BOOST_CHECK_NE(embedded->getGLRenderAction()->getCacheContext(),
                   shelled->getGLRenderAction()->getCacheContext());

    delete shelled;
    delete embedded;
    frame->Destroy();
    cone->unref();
    pump(0.1);
}

BOOST_AUTO_TEST_SUITE_END()
