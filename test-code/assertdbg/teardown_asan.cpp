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

// ASan teardown check: create and destroy viewers repeatedly while the
// event loop is pumping (expose/draw events may arrive between the
// destruction of one viewer and the next). The exit code is the number
// of failures. Run under ASan: any use-after-free of a detached viewer
// (the GL window drawing after its viewer went away) aborts the process.
//
// TEARDOWN_ONLY=1..3 runs only that section.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/SbTime.h>

#include <wx/app.h>
#include <wx/timer.h>
#include <wx/window.h>

#include <cstdio>
#include <cstdlib>

static int failures = 0;

static void
check(bool ok, const char * what)
{
    std::printf("%s  %s\n", ok ? "OK  " : "FAIL", what);
    if (!ok) ++failures;
}

static void
pump(double t)
{
    const double end = SbTime::getTimeOfDay().getValue() + t;
    while (SbTime::getTimeOfDay().getValue() < end) {
        wxTheApp->Yield(true);
        wxMilliSleep(5);
    }
}

static const int CYCLES = 20;
static int onlySection = 0; // 0 = all; 1..3 = run that section only

static void
run(wxWindow * top)
{
    check(top != NULL, "main window from SoWx::init");

    // 1) Repeated create/show/destroy of an embedded viewer while the
    //    event loop runs.
    if (onlySection == 0 || onlySection == 1) {
        for (int i = 0; i < CYCLES; ++i) {
            SoWxExaminerViewer * viewer = new SoWxExaminerViewer(top);
            SoSeparator * root = new SoSeparator;
            root->ref();
            root->addChild(new SoCone);
            viewer->setSceneGraph(root);
            viewer->show();
            pump(0.05); // some exposes/draws while everything is alive
            delete viewer;
            root->unref();
            pump(0.05); // pending draws/events must find the detached area
        }
        check(true, "embedded viewer create/destroy cycles");
    }
    // 2) Same with a render area.
    if (onlySection == 0 || onlySection == 2) {
        for (int i = 0; i < CYCLES; ++i) {
            SoWxRenderArea * area = new SoWxRenderArea(top);
            SoSeparator * root = new SoSeparator;
            root->ref();
            root->addChild(new SoCone);
            area->setSceneGraph(root);
            area->show();
            pump(0.05);
            delete area;
            root->unref();
            pump(0.05);
        }
        check(true, "render area create/destroy cycles");
    }
    // 3) Viewer destroyed while a redraw is pending: resize, delete, then
    //    pump over the deferred-redraw window.
    if (onlySection == 0 || onlySection == 3) {
        for (int i = 0; i < CYCLES; ++i) {
            SoWxExaminerViewer * viewer = new SoWxExaminerViewer(top);
            SoSeparator * root = new SoSeparator;
            root->ref();
            root->addChild(new SoCone);
            viewer->setSceneGraph(root);
            viewer->show();
            pump(0.04);
            top->SetSize(top->GetSize().GetWidth() + 8, top->GetSize().GetHeight());
            delete viewer;
            root->unref();
            pump(0.08);
        }
        check(true, "viewer destroy with pending redraw");
    }

    std::printf("RESULT teardown-asan: %d failures\n", failures);
    SoWx::exitMainLoop();
}

int
main(int, char ** argv)
{
    wxWindow * top = SoWx::init(argv[0]);
    if (!top) return 2;
    SoWx::show(top);
    if (const char * env = std::getenv("TEARDOWN_ONLY")) onlySection = std::atoi(env);

    wxTimer start;
    start.Bind(wxEVT_TIMER, [top](wxTimerEvent &) { run(top); });
    start.StartOnce(500);
    wxTimer watchdog;
    watchdog.Bind(wxEVT_TIMER, [](wxTimerEvent &) {
        std::printf("FAIL  watchdog: checks not completed in 120 s\n");
        std::fflush(stdout);
        std::exit(2);
    });
    watchdog.StartOnce(120000);
    SoWx::mainLoop();
    std::printf("done\n");
    return failures ? 1 : 0;
}
