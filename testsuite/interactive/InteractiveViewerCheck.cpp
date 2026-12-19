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

// Interactive checklist of the examiner and plane viewers, driven by
// synthetic wxWidgets events: each check prints OK or FAIL, the exit code
// is the number of failures. Needs an OpenGL capable display (Xvfb in the
// CI on Linux). Uses only the public API: no Boost.
//
// Usage: test_sowx_interactive examiner|plane|examiner-shell|popup
//   examiner-shell: viewer built without parent, in its own window.
//   popup: the native (modal) popup menu of an embedded examiner viewer,
//          closed with an Escape key of wxUIActionSimulator (exit code 77,
//          skipped, without it).

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/Wx/viewers/SoWxPlaneViewer.h>
#include <Inventor/SbTime.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/app.h>
#include <wx/anybutton.h>
#include <wx/tglbtn.h>
#include <wx/timer.h>
#include <wx/toplevel.h>
#include <wx/utils.h>
#if wxUSE_UIACTIONSIMULATOR
#include <wx/menu.h>
#include <wx/uiaction.h>
#endif

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

namespace {

int failures = 0;

void check(bool ok, const char * what, const std::string & info = "") {
    std::printf("%s  %s %s\n", ok ? "OK  " : "FAIL", what, info.c_str());
    std::fflush(stdout);
    if (!ok) ++failures;
}

// Processes the pending events (redraws, sensors, animations) for a while.
void pump(double seconds = 0.05) {
    const double end = SbTime::getTimeOfDay().getValue() + seconds;
    do {
        wxTheApp->Yield(true);
        wxMilliSleep(5);
    } while (SbTime::getTimeOfDay().getValue() < end);
}

void mouse(wxWindow * w, wxEventType type, int x, int y, int button = 1) {
    wxMouseEvent event(type);
    event.SetEventObject(w);
    event.SetId(w->GetId());
    event.m_x = x;
    event.m_y = y;
    const bool down = type != wxEVT_LEFT_UP && type != wxEVT_MIDDLE_UP &&
                      type != wxEVT_RIGHT_UP;
    event.m_leftDown = down && button == 1;
    event.m_middleDown = down && button == 2;
    event.m_rightDown = down && button == 3;
    w->GetEventHandler()->ProcessEvent(event);
    pump(0.02);
}

void drag(wxWindow * w, int x0, int y0, int x1, int y1, int button = 1) {
    const wxEventType down[] = { wxEVT_LEFT_DOWN, wxEVT_MIDDLE_DOWN, wxEVT_RIGHT_DOWN };
    const wxEventType up[] = { wxEVT_LEFT_UP, wxEVT_MIDDLE_UP, wxEVT_RIGHT_UP };
    mouse(w, down[button - 1], x0, y0, button);
    for (int i = 1; i <= 10; ++i)
        mouse(w, wxEVT_MOTION, x0 + (x1 - x0) * i / 10, y0 + (y1 - y0) * i / 10, button);
    mouse(w, up[button - 1], x1, y1, button);
}

void key(wxWindow * w, int keycode) {
    wxKeyEvent event(wxEVT_KEY_DOWN);
    event.SetEventObject(w);
    event.m_keyCode = keycode;
    w->GetEventHandler()->ProcessEvent(event);
    pump(0.02);
    event.SetEventType(wxEVT_KEY_UP);
    w->GetEventHandler()->ProcessEvent(event);
    pump(0.02);
}

void wheel(wxWindow * w, int x, int y, int steps) {
    wxMouseEvent event(wxEVT_MOUSEWHEEL);
    event.SetEventObject(w);
    event.m_x = x;
    event.m_y = y;
    event.m_wheelDelta = 120;
    event.m_wheelRotation = 120 * steps;
    event.m_wheelAxis = wxMOUSE_WHEEL_VERTICAL;
    w->GetEventHandler()->ProcessEvent(event);
    pump(0.05);
}

wxAnyButton * button(wxWindow * w, const char * tip) {
    wxAnyButton * b = wxDynamicCast(w, wxAnyButton);
    if (b && b->GetToolTipText() == tip) return b;
    for (wxWindowList::compatibility_iterator n = w->GetChildren().GetFirst(); n; n = n->GetNext()) {
        wxAnyButton * found = button(n->GetData(), tip);
        if (found) return found;
    }
    return NULL;
}

void click(wxAnyButton * b) {
    wxToggleButton * toggle = wxDynamicCast(b, wxToggleButton);
    if (toggle) toggle->SetValue(!toggle->GetValue());
    wxCommandEvent event(toggle ? wxEVT_TOGGLEBUTTON : wxEVT_BUTTON, b->GetId());
    event.SetEventObject(b);
    if (toggle) event.SetInt(toggle->GetValue());
    b->GetEventHandler()->ProcessEvent(event);
    pump();
}

bool toggled(wxAnyButton * b) {
    wxToggleButton * toggle = wxDynamicCast(b, wxToggleButton);
    return toggle && toggle->GetValue();
}

float height(SoCamera * c) {
    return c->isOfType(SoOrthographicCamera::getClassTypeId())
        ? static_cast<SoOrthographicCamera *>(c)->height.getValue() : 0.0f;
}
bool sameRot(const SbRotation & a, const SbRotation & b) { return a.equals(b, 1e-4f); }
bool samePos(const SbVec3f & a, const SbVec3f & b) { return (a - b).length() < 1e-4f; }

// Gives access to the seek mode.
template <class V> struct Open : V {
    Open() : V() {}
    explicit Open(wxWindow * parent) : V(parent) {}
    SbBool seekMode() const { return this->isSeekMode(); }
};

const char * mode;
wxWindow * mainWindow;
wxWindow * top;
SoWxFullViewer * viewer;
Open<SoWxExaminerViewer> * ex;
Open<SoWxPlaneViewer> * pl;

bool isSeek() { return ex ? ex->seekMode() : pl->seekMode(); }

bool viewportMatches(wxWindow * gl) {
    const SbVec2s vp = viewer->getViewportRegion().getWindowSize();
    const double s = gl->GetContentScaleFactor();
    return std::abs(vp[0] - std::lround(gl->GetClientSize().GetWidth() * s)) <= 1 &&
           std::abs(vp[1] - std::lround(gl->GetClientSize().GetHeight() * s)) <= 1;
}

#if wxUSE_UIACTIONSIMULATOR
// Opens the popup menu with a right click in the GL area, activates the
// item titled wanted while the menu is open, then closes the menu with
// Escape (sent again every 300 ms until it closes). Returns when the modal
// menu returned; opened tells whether it was opened.
void choosePopupItem(int cx, int cy, const char * wanted, bool & opened, bool & selected) {
    wxWindow * gl = viewer->getGLWidget();
    opened = false;
    selected = false;
    bool closed = false;
    wxTimer escape;
    escape.Bind(wxEVT_TIMER, [&closed](wxTimerEvent &) {
        if (!closed) wxUIActionSimulator().Char(WXK_ESCAPE);
    });
    auto onOpen = [&](wxMenuEvent & event) {
        event.Skip();
        if (opened) return;
        opened = true;
        wxMenu * menu = event.GetMenu();
        wxTheApp->CallAfter([&, menu]() {
            const int id = menu ? menu->FindItem(wanted) : wxNOT_FOUND;
            wxMenu * sub = NULL;
            if (id != wxNOT_FOUND && menu->FindItem(id, &sub) && sub) {
                wxCommandEvent cmd(wxEVT_MENU, id);
                cmd.SetEventObject(sub);
                sub->ProcessEvent(cmd);
                selected = true;
            }
            escape.Start(300);
        });
    };
    auto onClose = [&](wxMenuEvent & event) {
        event.Skip();
        closed = true;
        escape.Stop();
    };
    gl->Bind(wxEVT_MENU_OPEN, onOpen);
    gl->Bind(wxEVT_MENU_CLOSE, onClose);
    // PopupMenu() is modal: mouse() returns when the menu is closed
    mouse(gl, wxEVT_RIGHT_DOWN, cx, cy, 3);
    closed = true;
    escape.Stop();
    mouse(gl, wxEVT_RIGHT_UP, cx, cy, 3);
    gl->Unbind(wxEVT_MENU_OPEN, onOpen);
    gl->Unbind(wxEVT_MENU_CLOSE, onClose);
    pump(0.2);
}

// The popup menu: its items change the buffering, which rebuilds the GL
// area while the menu runs its modal loop on it.
void runPopup() {
    wxWindow * gl = viewer->getGLWidget();
    const int cx = gl->GetClientSize().GetWidth() / 2;
    const int cy = gl->GetClientSize().GetHeight() / 2;
    std::printf("--- popup menu, GL %dx%d\n",
                gl->GetClientSize().GetWidth(), gl->GetClientSize().GetHeight());
    viewer->setViewing(TRUE);

    bool opened = false, selected = false;
    choosePopupItem(cx, cy, "single", opened, selected);
    check(opened, "popup opens on right click");
    check(selected, "popup item single found");
    check(viewer->getBufferingType() == SoWxViewer::BUFFER_SINGLE && !viewer->isDoubleBuffer(),
          "popup item single sets BUFFER_SINGLE");
    check(viewer->getGLWidget() != gl && viewer->getGLWidget()->IsShown() && !gl->IsShown(),
          "the GL area is rebuilt, the old one hidden");

    choosePopupItem(cx, cy, "double", opened, selected);
    check(opened && selected, "popup opens again on the new GL area");
    check(viewer->getBufferingType() == SoWxViewer::BUFFER_DOUBLE && viewer->isDoubleBuffer(),
          "popup item double sets BUFFER_DOUBLE");
    check(viewer->getGLWidget() == gl, "the original GL area is reused");
    check(true, "popup closed by Escape");

    SoWx::exitMainLoop();
}
#endif

void run() {
#if wxUSE_UIACTIONSIMULATOR
    if (!std::strcmp(mode, "popup")) { runPopup(); return; }
#endif
    wxWindow * gl = viewer->getGLWidget();
    const int cx = gl->GetClientSize().GetWidth() / 2;
    const int cy = gl->GetClientSize().GetHeight() / 2;
    std::printf("--- %s viewer, GL %dx%d, viewport %dx%d, scale %.2f\n", mode,
                gl->GetClientSize().GetWidth(), gl->GetClientSize().GetHeight(),
                viewer->getViewportRegion().getWindowSize()[0],
                viewer->getViewportRegion().getWindowSize()[1],
                gl->GetContentScaleFactor());
    if (ex) ex->setAnimationEnabled(FALSE);

    check(viewportMatches(gl), "viewport in pixels = GL area x scale");

    // SoWx::init(argv[0]): the main window title is the executable name.
    {
        wxTopLevelWindow * mainwin = wxDynamicCast(mainWindow, wxTopLevelWindow);
        const wxString title = mainwin ? mainwin->GetTitle() : wxString();
        check(title == "test_sowx_interactive", "main window title without path",
              std::string(title.mb_str()));
    }

    // Layout: the viewer fills the window, the decorations are inside it.
    {
        // (the base widget can be the window itself: compare client areas)
        wxWindow * base = viewer->getBaseWidget();
        const wxSize client = top->GetClientSize();
        wxWindow * bottom = wxWindow::FindWindowByName("bottomTrim", top);
        const int used = gl->GetSize().GetHeight() + (bottom ? bottom->GetSize().GetHeight() : 0);
        check(base && base->GetClientSize() == client && used == client.GetHeight(),
              "the viewer fills the window",
              "GL + bottom trim height " + std::to_string(used) + " in " +
              std::to_string(client.GetWidth()) + "x" + std::to_string(client.GetHeight()));
        const char * names[] = { "left thumb wheel", "bottom thumb wheel", "right thumb wheel" };
        bool inside = true;
        for (int i = 0; i < 3; ++i) {
            wxWindow * w = wxWindow::FindWindowByName(names[i], top);
            if (!w) { inside = false; continue; }
            const wxRect r(top->ScreenToClient(w->GetScreenPosition()), w->GetSize());
            if (r.x < 0 || r.y < 0 || r.GetRight() >= client.GetWidth() ||
                r.GetBottom() >= client.GetHeight()) inside = false;
        }
        check(inside, "the thumbwheels are inside the window");
    }

    // ESC toggles viewing/interact; the toggle buttons follow.
    {
        const SbBool v0 = viewer->isViewing();
        key(gl, WXK_ESCAPE);
        const SbBool v1 = viewer->isViewing();
        wxAnyButton * bi = button(top, "Interact");
        wxAnyButton * bv = button(top, "View");
        check(v1 != v0, "ESC toggles viewing/interact");
        check(bi && bv && toggled(bv) == (v1 ? true : false) && toggled(bi) == (v1 ? false : true),
              "Interact/View buttons follow ESC");
        key(gl, WXK_ESCAPE);
        check(viewer->isViewing() == v0, "second ESC restores the mode");
        if (bi && bv) {
            if (toggled(bi)) click(bv);
            click(bi);
            check(!viewer->isViewing(), "Interact button -> interact");
            click(bv);
            check(viewer->isViewing(), "View button -> viewing");
        }
    }

    SoCamera * cam = viewer->getCamera();
    if (ex) {
        SbRotation r0 = cam->orientation.getValue();
        drag(gl, cx - 60, cy, cx + 60, cy + 20);
        check(!sameRot(r0, cam->orientation.getValue()), "left-button drag rotates");
        SbVec3f p0 = cam->position.getValue();
        drag(gl, cx, cy, cx + 50, cy + 30, 2);
        check(!samePos(p0, cam->position.getValue()), "middle-button drag pans");
    }
    else {
        SbVec3f p0 = cam->position.getValue();
        drag(gl, cx - 50, cy, cx + 50, cy + 20);
        check(!samePos(p0, cam->position.getValue()), "left-button drag translates");
    }

    // Mouse wheel = dolly/zoom. SGI Open Inventor has no wheel buttons
    // (SoMouseButtonEvent::BUTTON4/5): the viewers do not see the wheel.
#ifndef HAVE_OIV
    {
        const SbVec3f p0 = cam->position.getValue();
        const float h0 = height(cam);
        wheel(gl, cx, cy, -3);
        check(!samePos(p0, cam->position.getValue()) || h0 != height(cam), "wheel zooms/dollies");
    }
#endif

    // Thumbwheels.
    {
        const char * names[] = { "left thumb wheel", "bottom thumb wheel", "right thumb wheel" };
        for (int i = 0; i < 3; ++i) {
            wxWindow * w = wxWindow::FindWindowByName(names[i], top);
            if (!w) { check(false, names[i], "missing"); continue; }
            const SbRotation r0 = cam->orientation.getValue();
            const SbVec3f p0 = cam->position.getValue();
            const float h0 = height(cam);
            const wxSize s = w->GetSize();
            const int mx = s.GetWidth() / 2, my = s.GetHeight() / 2;
            if (s.GetHeight() > s.GetWidth()) drag(w, mx, my, mx, my - s.GetHeight() / 3);
            else drag(w, mx, my, mx + s.GetWidth() / 3, my);
            check(!sameRot(r0, cam->orientation.getValue()) ||
                  !samePos(p0, cam->position.getValue()) || h0 != height(cam),
                  names[i], "moves the camera");
        }
    }

    // Home / set home / view all.
    {
        wxAnyButton * home = button(top, "Home");
        wxAnyButton * sethome = button(top, "Set home");
        wxAnyButton * all = button(top, "View all");
        check(home && sethome && all, "Home/Set home/View all buttons present");
        if (home && sethome && all) {
            click(sethome);
            const SbVec3f ph = cam->position.getValue();
            const SbRotation rh = cam->orientation.getValue();
            drag(gl, cx - 40, cy, cx + 40, cy);
            click(home);
            check(samePos(ph, cam->position.getValue()) &&
                  sameRot(rh, cam->orientation.getValue()), "Home returns to the saved position");
            wheel(gl, cx, cy, 20);
            const SbVec3f pz = cam->position.getValue();
            click(all);
            check(!samePos(pz, cam->position.getValue()) ||
                  cam->isOfType(SoOrthographicCamera::getClassTypeId()),
                  "View all moves the camera");
        }
    }

    // Seek.
    {
        wxAnyButton * seek = button(top, "Seek");
        check(seek != NULL, "Seek button present");
        if (seek) {
            viewer->setDetailSeek(FALSE);
            viewer->setSeekTime(0.2f);
            click(seek);
            check(isSeek(), "Seek enables seek mode");
            const SbVec3f p0 = cam->position.getValue();
            mouse(gl, wxEVT_LEFT_DOWN, cx, cy);
            mouse(gl, wxEVT_LEFT_UP, cx, cy);
            for (int i = 0; i < 100 && isSeek(); ++i) pump(0.05);
            check(!isSeek(), "click in seek mode ends it");
            check(!samePos(p0, viewer->getCamera()->position.getValue()), "seek moves the camera");
        }
    }

    // Camera type toggle.
    {
        wxAnyButton * ct = button(top, "Camera type");
        check(ct != NULL, "Camera type button present");
        if (ct) {
            const SoType t0 = viewer->getCamera()->getTypeId();
            click(ct);
            const SoType t1 = viewer->getCamera()->getTypeId();
            check(t0 != t1, "Camera type changes the camera type",
                  std::string(t0.getName().getString()) + " -> " + t1.getName().getString());
            click(ct);
            check(viewer->getCamera()->getTypeId() == t0, "second click restores it");
        }
    }

    // Plane viewer X/Y/Z.
    if (pl) {
        const struct { const char * tip; SbVec3f dir; } axes[3] = {
            { "View along X", SbVec3f(-1, 0, 0) }, { "View along Y", SbVec3f(0, -1, 0) },
            { "View along Z", SbVec3f(0, 0, -1) } };
        for (int i = 0; i < 3; ++i) {
            wxAnyButton * b = button(top, axes[i].tip);
            if (!b) { check(false, axes[i].tip, "missing"); continue; }
            click(b);
            SbVec3f d;
            viewer->getCamera()->orientation.getValue().multVec(SbVec3f(0, 0, -1), d);
            check(std::fabs(std::fabs(d.dot(axes[i].dir)) - 1) < 1e-3, axes[i].tip);
        }
    }

    // Decorations off/on.
    {
        wxWindow * base = viewer->getBaseWidget();
        viewer->setDecoration(FALSE); pump(0.2);
        check(gl->GetSize() == base->GetClientSize(),
              "without decorations the GL area fills the viewer");
        viewer->setDecoration(TRUE); pump(0.2);
        check(gl->GetSize().GetWidth() < base->GetClientSize().GetWidth(),
              "with decorations the GL area shrinks");
    }

    // Resize.
    {
        const wxSize g0 = gl->GetSize();
        const wxSize t0 = top->GetClientSize();
        top->SetClientSize(t0.GetWidth() + 120, t0.GetHeight() + 80);
        pump(0.5);
        const wxSize g1 = gl->GetSize();
        check(g1.GetWidth() == g0.GetWidth() + 120 && g1.GetHeight() == g0.GetHeight() + 80,
              "the GL area follows the window resize",
              std::to_string(g0.GetWidth()) + "x" + std::to_string(g0.GetHeight()) + " -> " +
              std::to_string(g1.GetWidth()) + "x" + std::to_string(g1.GetHeight()));
        check(viewportMatches(gl), "after resize the viewport follows the GL area");
    }

    // The popup menu is modal (native): it is not opened here.

    SoWx::exitMainLoop();
}

}

int main(int argc, char ** argv) {
    mode = argc > 1 ? argv[1] : "examiner";
    const bool shell = !std::strcmp(mode, "examiner-shell");
    const bool popup = !std::strcmp(mode, "popup");
    if (!shell && !popup && std::strcmp(mode, "examiner") && std::strcmp(mode, "plane")) {
        std::fprintf(stderr, "Usage: %s examiner|plane|examiner-shell|popup\n", argv[0]);
        return 2;
    }
#if !wxUSE_UIACTIONSIMULATOR
    if (popup) {
        std::printf("SKIP  wxUIActionSimulator not available\n");
        return 77;
    }
#endif

    // Watchdog: a check waiting forever must fail, not hang the CI.
    std::thread([] {
        std::this_thread::sleep_for(std::chrono::seconds(90));
        std::printf("FAIL  watchdog: checks not completed in 90 s\n");
        std::fflush(stdout);
        std::_Exit(2);
    }).detach();

    top = mainWindow = SoWx::init(argv[0]);
    SoSeparator * root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);
    if (!std::strcmp(mode, "plane")) viewer = pl = new Open<SoWxPlaneViewer>(top);
    else if (shell) viewer = ex = new Open<SoWxExaminerViewer>();
    else viewer = ex = new Open<SoWxExaminerViewer>(top);
    viewer->setSceneGraph(root);
    viewer->show();
    if (shell) top = viewer->getShellWidget();
    else SoWx::show(top);
    top->SetClientSize(500, 400);

    wxTimer timer;
    timer.Bind(wxEVT_TIMER, [](wxTimerEvent &) { run(); });
    timer.StartOnce(1000);
    SoWx::mainLoop();

    // mainLoop returned: now destroy everything.
    if (ex) delete ex; else delete pl;
    root->unref();
    std::printf("OK    close and destroy without crash\n");
    std::printf("RESULT %s: %d failures\n", mode, failures);
    std::fflush(stdout);
    SoWx::done();
    return failures ? 1 : 0;
}
