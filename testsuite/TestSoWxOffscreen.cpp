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
#include "Inventor/Wx/SoWxOffscreen.h"
#include "Inventor/Wx/SoWxRenderArea.h"
#include "Inventor/Wx/nodes/SoGuiSceneTexture2.h"

#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/frame.h>
#include <wx/utils.h>

#include "TestHold.h"

// SoWx is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxOffscreen)

// Not with SGI Open Inventor: SoWxOffscreen is Coin-only, and the GLX
// pixmap renderer of SGI fails on Xvfb/Mesa (see BUGS.txt).
#ifndef HAVE_OIV

namespace {

    void
    processEvents(int rounds) {
        for (int i = 0; i < rounds; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processTimerQueue();
            SoDB::getSensorManager()->processDelayQueue(TRUE);
            wxMilliSleep(10);
        }
    }

    // A red square filling the middle of the view, on black.
    SoSeparator *
    redSquare() {
        SoSeparator * root = new SoSeparator;
        SoOrthographicCamera * camera = new SoOrthographicCamera;
        camera->height = 4.0f;
        camera->position.setValue(0, 0, 5);
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        SoBaseColor * color = new SoBaseColor;
        color->rgb.setValue(1, 0, 0);
        root->addChild(camera);
        root->addChild(model);
        root->addChild(color);
        root->addChild(new SoCube);   // 2x2: half of the view
        return root;
    }

} // namespace

#if defined(__COIN__) && !defined(_WIN32)
BOOST_AUTO_TEST_CASE(shouldBeInstalledByInit) {
    BOOST_CHECK(SoWxOffscreen::isInstalled());
}
#endif

// SoOffscreenRenderer (used by the material and color editors) must render
// once a SoWx GL area is on screen: Coin's own GLX offscreen context fails
// on many systems (REVIEW_PLAN.txt C-14).
BOOST_AUTO_TEST_CASE(shouldRenderOffscreen) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "offscreen");
    SoWxRenderArea * area = new SoWxRenderArea(frame);
    SoSeparator * scene = redSquare();
    scene->ref();
    area->setSceneGraph(scene);
    area->show();
    frame->Show();
    processEvents(30);

    const short size = 64;
    SoOffscreenRenderer renderer(SbViewportRegion(size, size));
    renderer.setComponents(SoOffscreenRenderer::RGB);
    renderer.setBackgroundColor(SbColor(0, 0, 0));
    const SbBool ok = renderer.render(scene);
    BOOST_REQUIRE(ok);
    const unsigned char * buffer = renderer.getBuffer();
    BOOST_REQUIRE(buffer != NULL);

    int red = 0, black = 0;
    for (int i = 0; i < size * size; i++) {
        const unsigned char * p = buffer + 3 * i;
        if (p[0] > 200 && p[1] < 50 && p[2] < 50) ++red;
        else if (p[0] < 50 && p[1] < 50 && p[2] < 50) ++black;
    }
    // the square covers a quarter of the image (2x2 of a 4x4 view)
    BOOST_CHECK_GT(red, size * size / 8);
    BOOST_CHECK_GT(black, size * size / 4);
    // the center is red, a corner is black
    const unsigned char * center = buffer + 3 * ((size / 2) * size + size / 2);
    BOOST_CHECK_GT(center[0], 200);
    BOOST_CHECK_LT(buffer[0], 50);

    // the render area must still draw after the offscreen rendering
    area->render();
    processEvents(5);
    holdForInspection();

    delete area;
    frame->Destroy();
    processEvents(5);
    scene->unref();
}

// The preview sphere of the material editor is a SoGuiSceneTexture2: its
// image is rendered offscreen when the scene changes. With the Coin GLX
// code it stayed black ("render buffer is null"): the sphere was not shown
// (Mentor 14.2, 16.3).
BOOST_AUTO_TEST_CASE(shouldRenderSceneTexture) {
    // The window shows a square with the texture made by the node: the
    // red square on black of redSquare(), as in the material editor
    // preview. Before the fix it was black.
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "scene texture");
    SoWxRenderArea * area = new SoWxRenderArea(frame);
    SoSeparator * root = new SoSeparator;
    root->ref();
    SoOrthographicCamera * camera = new SoOrthographicCamera;
    camera->height = 2.5f;
    camera->position.setValue(0, 0, 5);
    SoLightModel * model = new SoLightModel;
    model->model = SoLightModel::BASE_COLOR;
    SoBaseColor * white = new SoBaseColor;
    white->rgb.setValue(1, 1, 1);
    SoGuiSceneTexture2 * texture = new SoGuiSceneTexture2;
    texture->ref();
    root->addChild(camera);
    root->addChild(model);
    root->addChild(white);
    root->addChild(texture);
    root->addChild(new SoCube);
    area->setSceneGraph(root);
    area->show();
    frame->Show();
    processEvents(30);

    texture->size.setValue(SbVec2f(32, 32));
    texture->scene = redSquare();
    processEvents(10);
    area->render();
    processEvents(5);

    SbVec2s size;
    int nc = 0;
    const unsigned char * bytes = texture->image.getValue(size, nc);
    BOOST_REQUIRE(bytes != NULL);
    BOOST_CHECK_EQUAL(size[0], 32);
    BOOST_CHECK_EQUAL(size[1], 32);
    const unsigned char * center = bytes + nc * (16 * size[0] + 16);
    BOOST_CHECK_GT(center[0], 200);
    BOOST_CHECK_LT(center[1], 50);

    holdForInspection();

    texture->unref();
    delete area;
    frame->Destroy();
    processEvents(5);
    root->unref();
}
#endif // !HAVE_OIV

BOOST_AUTO_TEST_SUITE_END()
