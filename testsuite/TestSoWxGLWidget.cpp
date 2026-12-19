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

// The GL buffer setters of SoWxGLWidget rebuild the GL area (needs an
// OpenGL capable display).

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxRenderArea.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"

#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/frame.h>
#include <wx/sizer.h>
#include <wx/glcanvas.h>

#include "TestWidgets.h"

BOOST_AUTO_TEST_SUITE(TestSoWxGLWidget)

namespace {

// the format of the GL area of the render area, with feature set
bool
displaySupports(SoWxRenderArea * area, int feature, int value = 0) {
    const SoWxGLArea * gl = dynamic_cast<SoWxGLArea *>(area->getGLWidget());
    SoWxGLArea::GLFormat format = gl->format();
    SoWxGLArea::setGLFeature(format, feature, true, value);
    return wxGLCanvas::IsDisplaySupported(&format[0]);
}

struct Fixture {
    Fixture() {
        frame = new wxFrame(NULL, wxID_ANY, "GL widget", wxDefaultPosition, wxSize(300, 300));
        area = new SoWxRenderArea(frame);
        root = new SoSeparator;
        root->ref();
        root->addChild(new SoCone);
        area->setSceneGraph(root);
        frame->Show();
        testwidgets::processEvents(10, 10);
    }
    ~Fixture() {
        delete area;
        root->unref();
        frame->Destroy();
        testwidgets::processEvents();
    }
    wxFrame * frame;
    SoWxRenderArea * area;
    SoSeparator * root;
};

} // namespace

BOOST_FIXTURE_TEST_CASE(setDoubleBufferRebuildsAndReusesTheGLArea, Fixture) {
    BOOST_REQUIRE(area->isDoubleBuffer());
    wxWindow * original = area->getGLWidget();
    BOOST_REQUIRE(original != NULL);

    area->setDoubleBuffer(FALSE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK(!area->isDoubleBuffer());
    wxWindow * single = area->getGLWidget();
    BOOST_REQUIRE(single != NULL);
    BOOST_CHECK(single != original);
    BOOST_CHECK(single->IsShown());
    BOOST_CHECK(!original->IsShown());

    area->setDoubleBuffer(TRUE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK(area->isDoubleBuffer());
    BOOST_CHECK(area->getGLWidget() == original);
    BOOST_CHECK(original->IsShown());
    BOOST_CHECK(!single->IsShown());
}

BOOST_FIXTURE_TEST_CASE(setStencilBufferFollowsTheDisplay, Fixture) {
    const bool supported = displaySupports(area, WX_GL_STENCIL_SIZE, 8);
    area->setStencilBuffer(TRUE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK_EQUAL(area->getStencilBuffer() ? true : false, supported);

    area->setStencilBuffer(FALSE);
    BOOST_CHECK(!area->getStencilBuffer());
}

BOOST_FIXTURE_TEST_CASE(unsupportedStereoLeavesTheGLArea, Fixture) {
    if (displaySupports(area, WX_GL_STEREO)) {
        area->setQuadBufferStereo(TRUE);
        BOOST_CHECK(area->isQuadBufferStereo());
        area->setQuadBufferStereo(FALSE);
        BOOST_CHECK(!area->isQuadBufferStereo());
        return;
    }
    wxWindow * before = area->getGLWidget();
    area->setQuadBufferStereo(TRUE);
    BOOST_CHECK(!area->isQuadBufferStereo());
    BOOST_CHECK(area->getGLWidget() == before);
}

BOOST_FIXTURE_TEST_CASE(setAlphaChannelFollowsTheDisplay, Fixture) {
    const bool supported = displaySupports(area, WX_GL_MIN_ALPHA, 8);
    area->setAlphaChannel(TRUE);
    BOOST_CHECK_EQUAL(area->getAlphaChannel() ? true : false, supported);
    area->setAlphaChannel(FALSE);
    BOOST_CHECK(!area->getAlphaChannel());
}

BOOST_FIXTURE_TEST_CASE(setSampleBuffersFollowsTheDisplay, Fixture) {
    BOOST_CHECK_EQUAL(area->getSampleBuffers(), 0);
    const SoWxGLArea * gl = dynamic_cast<SoWxGLArea *>(area->getGLWidget());
    SoWxGLArea::GLFormat format = gl->format();
    SoWxGLArea::setGLFeature(format, WX_GL_SAMPLE_BUFFERS, true, 1);
    SoWxGLArea::setGLFeature(format, WX_GL_SAMPLES, true, 4);
    const bool supported = wxGLCanvas::IsDisplaySupported(&format[0]);
    area->setSampleBuffers(4);
    BOOST_CHECK_EQUAL(area->getSampleBuffers(), supported ? 4 : 0);
    area->setSampleBuffers(0);
    BOOST_CHECK_EQUAL(area->getSampleBuffers(), 0);
}

// Overlay planes are not supported: the request is refused.
BOOST_FIXTURE_TEST_CASE(overlayIsNotSupported, Fixture) {
    area->setOverlayRender(TRUE);
    BOOST_CHECK(!area->isOverlayRender());
    BOOST_CHECK(!area->hasOverlayGLArea());
    BOOST_CHECK(area->getOverlayWidget() == NULL);
    // the overlay scene graph is kept, not drawn
    SoSeparator * overlay = new SoSeparator;
    area->setOverlaySceneGraph(overlay);
    BOOST_CHECK(area->getOverlaySceneGraph() == overlay);
    area->scheduleOverlayRedraw();
    testwidgets::processEvents(5, 10);
    area->setOverlaySceneGraph(NULL);
}

// The border is the space around the GL area in the sizer of the parent.
BOOST_FIXTURE_TEST_CASE(setBorderAddsSpaceAroundTheGLArea, Fixture) {
    BOOST_CHECK(!area->isBorder());
    wxWindow * gl = area->getGLWidget();
    area->setBorder(TRUE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK(area->isBorder());
    wxSizer * sizer = gl->GetContainingSizer();
    BOOST_REQUIRE(sizer != NULL);
    BOOST_CHECK_EQUAL(sizer->GetItem(gl)->GetBorder(), 2);
    BOOST_CHECK(gl->GetPosition() == wxPoint(2, 2));
    BOOST_CHECK_EQUAL(gl->GetSize().GetWidth(), frame->GetClientSize().GetWidth() - 4);

    // kept by a new GL area
    area->setDoubleBuffer(FALSE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK(area->getGLWidget()->GetPosition() == wxPoint(2, 2));
    area->setDoubleBuffer(TRUE);

    area->setBorder(FALSE);
    testwidgets::processEvents(5, 10);
    BOOST_CHECK(!area->isBorder());
    BOOST_CHECK(gl->GetPosition() == wxPoint(0, 0));
}

BOOST_AUTO_TEST_SUITE_END()
