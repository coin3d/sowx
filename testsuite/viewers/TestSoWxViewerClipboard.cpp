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

// copyView()/pasteView(): the camera of a viewer through the clipboard
// (needs an OpenGL capable display).

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxClipboard.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"
#include "Inventor/Wx/viewers/SoWxViewerClipboard.h"

#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sizer.h>

BOOST_AUTO_TEST_SUITE(TestSoWxViewerClipboard)

BOOST_AUTO_TEST_CASE(pasteViewAppliesTheCopiedCamera) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "clipboard");
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    frame->SetSizer(sizer);
    wxPanel * left = new wxPanel(frame);
    wxPanel * right = new wxPanel(frame);
    sizer->Add(left, 1, wxEXPAND);
    sizer->Add(right, 1, wxEXPAND);

    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    SoWxExaminerViewer * a = new SoWxExaminerViewer(left);
    SoWxExaminerViewer * b = new SoWxExaminerViewer(right);
    a->setCameraType(SoOrthographicCamera::getClassTypeId());
    b->setCameraType(SoPerspectiveCamera::getClassTypeId());
    a->setSceneGraph(root);
    b->setSceneGraph(root);
    BOOST_REQUIRE(a->getCamera() && b->getCamera());
    BOOST_REQUIRE(b->getCamera()->isOfType(SoPerspectiveCamera::getClassTypeId()));

    const SbVec3f position(1, 2, 3);
    const SbRotation orientation(SbVec3f(0, 1, 0), 0.7f);
    a->getCamera()->position = position;
    a->getCamera()->orientation = orientation;

    SoWxViewerClipboard::copyView(a);
    SoWxViewerClipboard::pasteView(b);
    BOOST_REQUIRE(b->getCamera() != NULL);
    BOOST_CHECK(b->getCamera()->isOfType(SoOrthographicCamera::getClassTypeId()));
    BOOST_CHECK(b->getCamera()->position.getValue().equals(position, 1e-5f));
    BOOST_CHECK(b->getCamera()->orientation.getValue().equals(orientation, 1e-5f));

    // a clipboard without camera changes nothing
    {
        SoWxClipboard clipboard(a->getWidget());
        SoCube * cube = new SoCube;
        cube->ref();
        clipboard.copy(cube);
        cube->unref();
    }
    b->getCamera()->position = SbVec3f(4, 5, 6);
    SoWxViewerClipboard::pasteView(b);
    BOOST_CHECK(b->getCamera()->isOfType(SoOrthographicCamera::getClassTypeId()));
    BOOST_CHECK(b->getCamera()->position.getValue().equals(SbVec3f(4, 5, 6), 1e-5f));

    delete a;
    delete b;
    root->unref();
    frame->Destroy();
}

BOOST_AUTO_TEST_SUITE_END()
