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

// Minimal GL scene hold-open test: shows an embedded Examiner Viewer with a
// cone and keeps the window open so the OpenGL context / rendered scene can
// be captured (screenshot / video). The viewer is destroyed after HOLD_S
// seconds to exercise the teardown path while the window is observed.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/frame.h>
#include <wx/timer.h>

#include <cstdio>

static const int HOLD_MS = 12000;

static SoWxExaminerViewer * viewer = NULL;
static SoSeparator * root = NULL;

static void
teardown()
{
    std::printf("glshot: tearing down viewer after %.1f s\n", HOLD_MS / 1000.0);
    std::fflush(stdout);
    delete viewer;
    if (root) root->unref();
    viewer = NULL;
    root = NULL;
    SoWx::exitMainLoop();
}

int
main(int, char ** argv)
{
    wxWindow * top = SoWx::init(argv[0]);
    if (!top) return 2;
    top->SetSize(640, 480);
    if (wxTopLevelWindow * frame = dynamic_cast<wxTopLevelWindow *>(top))
        frame->SetTitle("glshot: examiner viewer + cone");

    viewer = new SoWxExaminerViewer(top);
    root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    viewer->setSceneGraph(root);

    // A clearly visible, non-default background so the GL surface is obvious.
    viewer->setBackgroundColor(SbColor(0.10f, 0.25f, 0.45f));

    viewer->show();
    SoWx::show(top);
    std::printf("glshot: scene up, holding %.1f s\n", HOLD_MS / 1000.0);
    std::fflush(stdout);

    wxTimer timer;
    timer.Bind(wxEVT_TIMER, [](wxTimerEvent &) { teardown(); });
    timer.StartOnce(HOLD_MS);
    SoWx::mainLoop();

    std::printf("glshot: done\n");
    return 0;
}
