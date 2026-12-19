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

#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxP.h"

#include "Inventor/Wx/SoWxInternal.h"
#include "Inventor/Wx/SoWxOffscreen.h"
#include "Inventor/Wx/SoWxImageReader.h"
#include "sowxdefs.h"

#include <wx/filename.h>
#include <wx/event.h>
#include <wx/msgdlg.h>

/*!
  \mainpage

  %SoWx is a library which provides the glue between the \COIN
  high-level 3D visualization library and the
  <a href="https://www.wxwidgets.org"><b>wxWidgets</b></a> 2D user
  interface library.

  wxWidgets is a C++ toolkit for multi platform development of 2D user
  interfaces which, unlike most other toolkits, uses the native
  controls of each platform, so applications get a truly native look
  and feel. wxWidgets is currently available on Microsoft Windows,
  Linux and other UNIX-like systems (with the GTK, X11 and Qt ports)
  and macOS.

  For more information on the wxWidgets toolkit, see its web site:
  <https://www.wxwidgets.org>.

  By using the combination of \COIN, wxWidgets and %SoWx for your 3D
  applications, you have a framework for writing portable software
  across Microsoft Windows, Linux and other UNIX-like operating
  systems. \COIN, wxWidgets and %SoWx make this possible from a 100%
  common code base, which means there is a minimum of hassle for
  developers when working on multi platform software.

  %SoWx, like \COIN and wxWidgets, provides the programmer with a
  high-level Application Programming Interface (API) in C++. The
  library primarily includes a class hierarchy of viewer components of
  varying functionality and complexity, with various modes for the
  end-user to control the 3D-scene camera interaction.

  For a small, completely stand-alone usage example on how to
  initialize the library and set up a viewer instance window, see the
  following code (test-code/docexamples/sowx.cpp):

  \code
  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoBaseColor.h>
  #include <Inventor/nodes/SoCone.h>
  #include <Inventor/nodes/SoSeparator.h>

  int
  main(int argc, char ** argv)
  {
    // Initializes SoWx library (and implicitly also the Coin and
    // wxWidgets libraries). Returns a top-level wxWidgets window to use.
    wxWindow * mainwin = SoWx::init(argc, argv, argv[0]);
    if (mainwin == NULL) return 1;

    // Make a dead simple scene graph by using the Coin library, only
    // containing a single yellow cone under the scene graph root.
    SoSeparator * root = new SoSeparator;
    root->ref();

    SoBaseColor * col = new SoBaseColor;
    col->rgb = SbColor(1, 1, 0);
    root->addChild(col);

    root->addChild(new SoCone);

    // Use one of the convenient SoWx viewer classes.
    SoWxExaminerViewer * eviewer = new SoWxExaminerViewer(mainwin);
    eviewer->setSceneGraph(root);
    eviewer->show();

    // Pop up the main window.
    SoWx::show(mainwin);
    // Loop until exit.
    SoWx::mainLoop();

    // Clean up resources.
    delete eviewer;
    root->unref();
    SoWx::done();

    return 0;
  }
  \endcode

  As compiled and run, this example provides the end-user with a full
  fledged 3D viewer. The viewer automatically contains mouse
  interaction handling logic to let the end-user "examine" the
  3D-model / scene (since this is the SoWxExaminerViewer class), plus
  toolbar controls on the right-side decorations border for often used
  controls:

  \image html sogui-class-example.png

  The %SoWx library contains several such high-level classes as the
  SoWxExaminerViewer used in the above example. These are primarily
  used for doing Rapid Application Development (RAD) of new concepts
  and ideas for your 3D system. The "real" application will typically
  use one of the lower-complexity classes higher up in the inheritance
  hierarchy, such as the SoWxRenderArea, which provides the
  application programmer with full control over the user interface
  components and general layout to present for the end-user, as
  suitable for the specific application needs.

  This is how the %SoWx library fits in with the other system
  components:

  \htmlonly
  <table style="margin: 1em auto; border-collapse: separate; border-spacing: 4px; text-align: center; min-width: 26em;">
    <tr><td colspan="2" style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px; background: var(--side-nav-background, #f5f5f5);">Application</td></tr>
    <tr><td colspan="2" style="padding: 0.6em; border: 1px solid var(--primary-color, #1779c4); border-radius: 6px; font-weight: bold;">SoWx</td></tr>
    <tr>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">Coin<br/><small>3D scene graph</small></td>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">wxWidgets<br/><small>2D user interface</small></td>
    </tr>
    <tr>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">OpenGL</td>
      <td style="padding: 0.6em; border: 1px solid var(--separator-color, #ccc); border-radius: 6px;">Native toolkit<br/><small>Win32, GTK, X11, Qt, Cocoa</small></td>
    </tr>
  </table>
  \endhtmlonly

  As can be seen from the above figure, %SoWx builds on the \COIN
  library for the 3D graphics, and the wxWidgets library for the 2D
  user interface components and the OpenGL canvas binding.

  The additional functionality provided by %SoWx over \COIN and
  wxWidgets is:

  <ul>

  <li>The most convenient management of OpenGL context types, such as
  single buffered versus double buffered rendering, the use of overlay
  planes, stereo rendering, etc. This is handled through the
  SoWxGLWidget class, which builds on the wxGLCanvas class of
  wxWidgets, and through the SoWxRenderArea class (which contains the
  main binding into the \COIN library's main data structures).</li>

  <li>The translation of native wxWidgets interaction device events
  (from e.g. the mouse or the keyboard) into the \COIN library's event
  types. The translation is done by the SoWxDevice classes, controlled
  by the SoWxRenderArea.

  These "generic" \COIN events are then passed into the 3D scene graph
  for further processing, for instance by \COIN's 3D user interaction
  components -- like this "trackball manipulator" attached to a simple
  cone:

  \image html trackball-cone.png
  </li>

  <li>Some abstract viewer classes, like the SoWxViewer and
  SoWxFullViewer, which provides additional services on top of the
  SoWxRenderArea for assisting the application programmer in
  convenient handling of cameras and light sources in the 3D scene (by
  the SoWxViewer), plus adding the basic, common user interface
  components (by the SoWxFullViewer).</li>

  <li>A set of high-level viewer classes, as has been presented by the
  SoWxExaminerViewer in the above source code example. There are
  currently three different non-abstract viewer classes to choose
  from: the SoWxExaminerViewer (a plain model viewer), the
  SoWxFlyViewer (for fly-throughs in larger 3D scenes) and the
  SoWxPlaneViewer (for CAD-style viewing and interaction along the 3
  principal axes).</li>

  </ul>

  %SoWx is released publicly under the 3-clause BSD license.

  For those who are using the SGI implementation of the Inventor API,
  we would like to point out that %SoWx can also be used on top of
  that library instead of the \COIN library (configure with
  <tt>-DSOWX_USE_OIV=ON</tt>).

  The %SoWx API is based on and closely matches the InventorXt library
  API, originally developed by SGI, and the API of its sibling
  libraries SoQt, SoWin and SoXt. This should make it straightforward
  to port existing code over to %SoWx.

  \sa The documentation for the \COIN library: <https://coin3d.github.io/coin/>.
  \sa The source code and issue tracker: <https://github.com/coin3d/sowx>.
*/

// The reader of the images for Coin (SoWx::init() to SoWx::done()).
static SoWxImageReader * imagereader = NULL;

// Initializes Coin and the SoWx classes once: init() can be called again
// after a failure, and the class types cannot be registered twice.
static void
commonInitOnce(void)
{
    static bool done = false;
    if (!done) {
        SoWxP::commonInit();
        done = true;
    }
}

// Creates the SoWx wxApp and starts wxWidgets. Returns false, after
// undoing what was done, when wxWidgets cannot be initialized: e.g. on
// wxGTK without a display (no DISPLAY, or GDK_BACKEND=wayland without
// access to the compositor). In that case wxEntryStart() has already
// deleted the application object and reset wxTheApp to NULL.
static bool
startWxApp(int & argc, char ** argv)
{
    SoWxP * p = SoWxP::instance();
    p->buildWxApp();
    wxApp::SetInstance(p->main_app);

    bool started = wxEntryStart(argc, argv);
    if (started && !wxTheApp->CallOnInit()) {
        wxEntryCleanup();
        started = false;
    }
    if (!started) {
        SoDebugError::post("SoWx::init",
                           "wxWidgets could not be initialized "
                           "(is a display available?)");
        p->setWxApp(NULL);
        p->is_a_sowx_app = false;
        wxApp::SetInstance(NULL);
        SoWxOffscreen::uninstall();
    }
    return started;
}

wxWindow*
SoWx::init(int & argc,
           char ** argv,
           const char * appname,
           const char * /*classname*/) {

    // retrieve the instance
    SoWxP::instance();

    if (SoWxP::instance()->isInitialized()) {
        if (SOWX_DEBUG) {
            SoDebugError::postWarning("SoWx::init",
                                      "This method should be called only once.");
        }
        return SoWxP::instance()->getMainFrame();
    }

    // Call all the code for initializing Coin data
    commonInitOnce();
    // offscreen GL contexts for Coin made with wxWidgets
    SoWxOffscreen::install();
    // images (textures) read by wxWidgets
    if (!imagereader) imagereader = new SoWxImageReader;

    // if wxApp is not already created
    if (wxApp::GetInstance() == NULL) {
        // Set up the wxApp instance which we have derived into a
        // subclass to catch spaceball events.
        if (!startWxApp(argc, argv)) {
            return NULL;
        }
    }
    else {
        // The user already set one up for us.
        // so nothing to do
        SoWxP::instance()->setWxApp(wxApp::GetInstance());
    }

    // The applications pass argv[0] as appname: the main window title is
    // the executable name, without directories (and without the
    // extension, ".exe" on Windows).
    const wxString title = appname ? wxFileName(wxString(appname)).GetName()
                                   : wxString();
    if (!title.empty() && wxTheApp && wxTheApp->GetAppName().empty())
        wxTheApp->SetAppName(title);
    SoWxP::instance()->setMainFrame( new wxFrame(0,
                                                 wxID_ANY,
                                                 title));

    assert(SoWxP::instance());
    assert(wxTheApp);
    wxTheApp->Bind(wxEVT_IDLE, &SoWxP::onIdle,  SoWxP::instance());
    SoWxP::instance()->getMainFrame()->Bind(wxEVT_CLOSE_WINDOW, &SoWxP::onClose,  SoWxP::instance());

    SoDB::getSensorManager()->setChangedCallback(SoGuiP::sensorQueueChanged,
                                                 NULL);

    SoWxP::instance()->setInitialize(true);
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWx::init",
                           "%s",
                           dumpWindowData(SoWxP::instance()->getMainFrame()).c_str());
#endif
    return (SoWxP::instance()->getMainFrame());
}

void
SoWx::init(wxWindow* toplevelwidget) {

    if (SoWxP::instance()->isInitialized()) {
        if (SOWX_DEBUG) {
            SoDebugError::postWarning("SoWx::init",
                                      "This method should be called only once.");
        }
        return;
    }

    // Call all the code for initializing Coin data
    commonInitOnce();
    // offscreen GL contexts for Coin made with wxWidgets
    SoWxOffscreen::install();
    // images (textures) read by wxWidgets
    if (!imagereader) imagereader = new SoWxImageReader;

    // if wxApp is not already created
    if (wxApp::GetInstance() == NULL) {
        static const char * dummyargv[1];
        dummyargv[0] = "SoWx";
        int argc = 1;
        if (!startWxApp(argc, (char **)dummyargv)) {
            return;
        }
    }
    else {
        // The user already set one up for us.
        // so nothing to do
        SoWxP::instance()->setWxApp(wxApp::GetInstance());
    }

    wxTheApp->Bind(wxEVT_IDLE, &SoWxP::onIdle,  SoWxP::instance());
    if(toplevelwidget) {
        SoWxP::instance()->setMainFrame(toplevelwidget);
        SoWxP::instance()->getMainFrame()->Bind(wxEVT_CLOSE_WINDOW, &SoWxP::onClose, SoWxP::instance());
    }
    SoDB::getSensorManager()->setChangedCallback(SoGuiP::sensorQueueChanged,
                                                 NULL);

    SoWxP::instance()->setInitialize(true);
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWx::init",
                           "%s",
                           dumpWindowData(SoWxP::instance()->getMainFrame()).c_str());
#endif
}

/**
 * mainLoop is required only if an external app is not available
 * (embedded in already existing window).
 */
void
SoWx::mainLoop(void) {
    if (wxTheApp) {
        wxTheApp->OnRun();
    }
}


void
SoWx::exitMainLoop(void)  {
    // Leave the event loop and return from SoWx::mainLoop(), so that the
    // application can still clean up (wxExit() would terminate the process).
    if (wxTheApp) {
        wxTheApp->ExitMainLoop();
    }
}

void
SoWx::done() {
    SoWxP::instance()->finish();
    delete imagereader;
    imagereader = NULL;
    SoWxOffscreen::uninstall();

#ifndef HAVE_OIV
    SoDB::finish();
#endif
}

void
SoWx::show(wxWindow* const widget) {
    widget->Show();
}

void
SoWx::hide(wxWindow* const widget) {
    widget->Hide();
}

void
SoWx::createSimpleErrorDialog(wxWindow* widget,
                              const char * title,
                              const char * string1,
                              const char * string2 ) {
    if (SOWX_DEBUG && !title) {
        SoDebugError::postWarning("SoWx::createSimpleErrorDialog",
                                  "Called with NULL title pointer.");
    }
    if (SOWX_DEBUG && !string1) {
        SoDebugError::postWarning("SoWx::createSimpleErrorDialog",
                                  "Called with NULL error string pointer.");
    }

    SbString t(title ? title : "");
    SbString errstr(string1 ? string1 : "");

    if (string2) {
        errstr += '\n';
        errstr += string2;
    }

    wxMessageDialog errorDialog(widget,
                    errstr.getString(),
                    t.getString(),
                                wxICON_ERROR | wxOK | wxCENTRE);
    errorDialog.ShowModal();
}

wxWindow*
SoWx::getTopLevelWidget(void) {
    // No wxApp before init() or after a failed init()
    return (wxTheApp ? wxTheApp->GetTopWindow() : NULL);
}

wxWindow*
SoWx::getShellWidget(const wxWindow* w) {
    // Any top-level window (wxFrame, wxDialog, ...) is a shell.
    wxWindow* p = w ? wxGetTopLevelParent(const_cast<wxWindow*>(w)) : NULL;
#if SOWX_DEBUG
    if(p) {
        SoDebugError::postInfo("SoWx::getShellWidget",
                               "found shell widget %p for %p", p, w);
    } else {
        SoDebugError::postInfo("SoWx::getShellWidget",
                               "couldn't find shell for widget %p", w);
    }
#endif // debug
    return (p);
}

void
SoWx::setWidgetSize(wxWindow* const widget, const SbVec2s size) {
    assert(widget != 0 && "widget can not be null");
    if ( widget ) {
        widget->SetSize(size[0], size[1]);
    }
#if SOWX_DEBUG
    else  {
        SoDebugError::postWarning("SoWx::setWidgetSize",
                                  "null widget on setting: <%d, %d>.",
                                  size[0], size[1]);
    }
#endif // SOWX_DEBUG
}

SbVec2s
SoWx::getWidgetSize(const wxWindow* widget) {
    assert(widget != 0 && "widget can not be null");
    SbVec2s size(-1,-1);
    if ( widget ) {
        wxSize wx_size = widget->GetSize();
        size[0] = wx_size.GetWidth();
        size[1] = wx_size.GetHeight();
    }
#if SOWX_DEBUG
    else  {
        SoDebugError::postWarning("SoWx::getWidgetSize",
                                  "null widget");
    }
#endif // SOWX_DEBUG
    return (size);
}
