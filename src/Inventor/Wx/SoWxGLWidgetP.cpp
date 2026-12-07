/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023, Fabrizio Morciano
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

#include "Inventor/Wx/SoWxGLWidgetP.h"
#include "Inventor/Wx/SoWxGLWidget.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include "Inventor/Wx/SoAny.h"

#include <Inventor/SbTime.h>

#include "sowxdefs.h"

#include <wx/version.h>

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SoWxGLWidgetP::SoWxGLWidgetP(SoWxGLWidget * o)
        : SoGuiGLWidgetP(o) {
    this->borderthickness = 0;
    this->oldcontext = NULL;
}

SoWxGLWidgetP::~SoWxGLWidgetP() {
}

void
SoWxGLWidgetP::gl_init(wxCommandEvent& )
{
#if SOWX_DEBUG
    SoDebugError::postInfo("gl_init", "invoked");
#endif

    PUBLIC(this)->initGraphic();
}

void
SoWxGLWidgetP::gl_reshape(wxSizeEvent& event) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidgetP::gl_reshape",
                           "<%d, %d>",
                           event.GetSize().GetWidth(),
                           event.GetSize().GetHeight());
#endif

    // OpenGL works in physical pixels: on HiDPI displays (macOS, GTK with
    // scaling) the logical window size has to be scaled.
    const double scale = this->currentglarea ? this->currentglarea->GetContentScaleFactor() : 1.0;
    this->glSize = SbVec2s((short) (event.GetSize().GetWidth() * scale),
                           (short) (event.GetSize().GetHeight() * scale));
    this->wasresized = true;

    // The new size is propagated (sizeChanged()) on the next expose, as
    // SoQt does; the shell is not resized to the GL area. A repaint is
    // requested because shrinking a window does not always generate one.
    if (this->currentglarea) {
        this->currentglarea->Refresh(false);
    }

    // let wxGLCanvas update its drawable/context (needed on some ports)
    event.Skip();
}

void
SoWxGLWidgetP::gl_exposed(wxCommandEvent&) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidgetP::gl_exposed", "%f", SbTime::getTimeOfDay().getValue());
#endif

    if (PUBLIC(this)->waitForExpose) {
#if SOWX_DEBUG
        SoDebugError::postInfo("SoWxGLWidgetP::gl_exposed", "waitForExpose");
#endif
        PUBLIC(this)->waitForExpose = false; // Gets flipped from TRUE on first expose.
        PUBLIC(this)->setSize(PUBLIC(this)->getSize());
    }
    if (this->wasresized) {
#if SOWX_DEBUG
        SoDebugError::postInfo("SoWxGLWidgetP::gl_exposed", "wasresized");
#endif
        PUBLIC(this)->sizeChanged(this->glSize);
        this->wasresized = false;
    }

    if (!PUBLIC(this)->glScheduleRedraw()) {
        PUBLIC(this)->redraw();
    }
}

// The GL widget rebuilding has been written to remember the previous
// GL widget, which might be swapped back in if it fits the wanted
// format.
//
// There are two reasons for keeping track of both the current and the
// previous widget:
//
//  1) efficiency; often one swaps back and forth between only two
//  different visuals -- like single and double buffering, or stereo
//  mode on and off
//
//  2) robustness; killing off the previous widget in the build-method
//  below has nasty sideeffects (like "random" coredumps), since the
//  event loop might be using it
SoWxGLArea*
SoWxGLWidgetP::buildGLWidget(void) {

    try {
#if SOWX_DEBUG
        SoDebugError::postInfo("SoWxGLWidgetP::buildGLWidget",
                "%s, %s, %s, %s, %s",
                               PUBLIC(this)->isDoubleBuffer() ? "double" : "single",
                               this->hasZBuffer() ? "z-buffer" : "no z-buffer",
                               PUBLIC(this)->isRGBMode() ? "RGBA" : "colorindex",
                               PUBLIC(this)->isQuadBufferStereo() ? "stereo" : "mono",
                               this->hasOverlay() ? "overlay" : "no overlay");
#endif

        wxWindow *wascurrent = this->currentglwidget;
        wxWindow *wasprevious = this->previousglwidget;
        SoWxGLArea *wascurrentarea = this->currentglarea;
        SoWxGLArea *waspreviousarea = this->previousglarea;

        void *display = NULL;
        void *screen = NULL;

        if (wascurrent) {
            // Do _not_ turn off mousetracking or remove the eventfilter, as
            // we'd loose events after the switch has happened if the user is
            // already interacting with the canvas (e.g. when starting a drag
            // in BUFFER_INTERACTIVE mode).
            //TODO: QObject::disconnect(wascurrentarea, SIGNAL(expose_sig()), this, SLOT(gl_exposed()));
            //TODO: QObject::disconnect(wascurrentarea, SIGNAL(init_sig()), this, SLOT(gl_init()));
            //TODO: QObject::disconnect(wascurrentarea, SIGNAL(screenChanged(QScreen*)), this, SLOT(gl_changed()));
            //    QObject::disconnect(wascurrentarea, SIGNAL(reshape_sig()), this, SLOT(gl_reshape()));
            this->previousglwidget = wascurrent;
            this->previousglarea = wascurrentarea;
        }

        if (wasprevious
            // TODO: && QGLFormat_eq(*this->glformat, waspreviousarea->format())
                ) {
            // Re-enable the previous widget.
            if (this->currentglwidget) SoAny::si()->unregisterGLContext((void *) PUBLIC(this));
            this->currentglwidget = wasprevious;
            this->currentglarea = waspreviousarea;
            SoAny::si()->registerGLContext((void *) PUBLIC(this), display, screen);
#if SOWX_DEBUG
                SoDebugError::postInfo("SoWxGLWidgetP::buildGLWidget",
                                       "reused previously used GL widget");
#endif
        } else {
            if (this->currentglwidget)
                SoAny::si()->unregisterGLContext((void *) PUBLIC(this));

            this->currentglarea = new SoWxGLArea(
                    glparent,
                    gl_attributes);

            // a wxPanel need a sizer, look at: https://forums.wxwidgets.org/viewtopic.php?t=44252
            if( SoWxGLWidgetP::isAPanel(glparent)) {
                // new sizer remove the previous one (I'm sorry)
                addSizer();
            }

            this->currentglwidget = this->currentglarea;
            SoAny::si()->registerGLContext((void *) PUBLIC(this), display, screen);
            this->bindGLAreaEvents(this->currentglarea);
            // Send this one to the final hunting grounds (wx windows must be
            // destroyed with Destroy(): events might still be pending).
            if (wasprevious) {
                wasprevious->Destroy();
            }
        }

        // only the current GL widget has to be visible
        if (wascurrent && wascurrent != this->currentglwidget) {
            wascurrent->Hide();
            this->currentglwidget->Show();
        }

        if (SOWX_DEBUG) { // Warn about requested features that we didn't get.
            // TODO: QSurfaceFormat * w = this->glformat; // w(anted)
            // TODO: QSurfaceFormat g = this->currentglarea->format(); // g(ot)

#define GLWIDGET_FEATURECMP(_glformatfunc_, _cmpvalue_, _truestr_, _falsestr_) \
  do { \
    if (w->_glformatfunc_() != g._glformatfunc_()) { \
      SoDebugError::postWarning("SoWxGLWidgetP::buildGLWidget", \
                                "wanted %s, but that is not supported " \
                                "by the OpenGL driver", \
                                w->_glformatfunc_() == _cmpvalue_ ? _truestr_ : _falsestr_); \
    } \
  } while (0)

            // TODO: GLWIDGET_FEATURECMP(swapBehavior, QSurfaceFormat::DoubleBuffer, "doublebuffer visual", "singlebuffer visual");
            // TODO: GLWIDGET_FEATURECMP(depthBufferSize, 0, "visual without depthbuffer", "visual with depthbuffer");
            // TODO: //GLWIDGET_FEATURECMP(rgba, true, "RGBA buffer", "colorindex buffer");
            // TODO: GLWIDGET_FEATURECMP(stereo, true, "stereo buffers", "mono buffer");

#if HAVE_QT_SAMPLE_BUFFERS
            // TODO:     GLWIDGET_FEATURECMP(samples, 0, "no sample buffers", "sample buffers");
#endif

// TODO:
#if 0
            if (QGLFormat_hasOverlay(w) != QGLFormat_hasOverlay(&g)) {
                SoDebugError::postWarning("SoWxGLWidgetP::buildGLWidget",
                                          "wanted %s, but that is not supported "
                                          "by the OpenGL driver",
                                          QGLFormat_hasOverlay(w) ?
                                          "overlay plane(s)" :
                                          "visual without overlay plane(s)");
            }
#endif
        }
#undef GLWIDGET_FEATURECMP

        //TODO: this->glformat = this->currentglarea->format();

        // int frame = PUBLIC(this)->isBorder() ? this->borderthickness : 0;
        // TODO: this->currentglwidget->setGeometry(frame, frame,this->glSize[0] - 2*frame,this->glSize[1] - 2*frame);

        // Reset to avoid unnecessary scenegraph redraws.
        PUBLIC(this)->waitForExpose = true;

        // We've changed to a new widget, so notify subclasses through this
        // virtual method.
        PUBLIC(this)->widgetChanged(this->currentglwidget);
    }
    catch (std::exception& e) {
        SoDebugError::postWarning("SoWxGLWidgetP::buildGLWidget",
                                  "exception: %s",
                                  e.what());
    }
    catch(...) {
        SoDebugError::postWarning("SoWxGLWidgetP::buildGLWidget",
                                  "unknown exception");
    }
    return (this->currentglarea);
}

// Returns the normal GL context.
const wxGLContext *
SoWxGLWidgetP::getNormalContext(void) {
    SoWxGLArea * w = this->currentglarea;
    if (w) return w->context();
    return NULL;
}

// Returns the overlay GL context.
const wxGLContext *
SoWxGLWidgetP::getOverlayContext(void) {
    SOWX_STUB();
    /*
    SoWxGLArea * w = this->currentglarea;
    // TODO: if (w) { return QGLWidget_overlayContext(w); }
     */
    return NULL;
}

SbBool
SoWxGLWidgetP::isDirectRendering(void) {
    SbBool res = FALSE;
    // wxGLContextAttrs::x11Direct exists since wxWidgets 3.1.0; from 3.3.2
    // on it is only declared for GLX-based ports (wxHAS_GLX, i.e. GTK/X11),
    // so it is missing e.g. on macOS and Windows.
#if wxCHECK_VERSION(3, 1, 0) && (!wxCHECK_VERSION(3, 3, 2) || defined(wxHAS_GLX))
     if(this->currentglarea && this->currentglarea->GetGLCTXAttrs().x11Direct)
        res = TRUE;
#endif
    return (res);
}

void SoWxGLWidgetP::initGLModes(int glmodes) {

    gl_attributes.clear();
    if(glmodes & SO_GL_DOUBLE) {
        gl_attributes.push_back(WX_GL_DOUBLEBUFFER);
    }
    if(glmodes & SO_GL_ZBUFFER) {
        // 24 bit seems to be ok also on Windows
        gl_attributes.push_back(WX_GL_DEPTH_SIZE);
        gl_attributes.push_back(24);
    }
    if(glmodes & SO_GL_RGB) {
        gl_attributes.push_back(WX_GL_RGBA);
    }
    if(glmodes & SO_GL_STEREO) {
        gl_attributes.push_back(WX_GL_STEREO);
    }
#ifdef USE_EGL
    gl_attributes.push_back(WX_GL_ES2);
#endif
    gl_attributes.push_back(0);

    /*
    if(!SoWxGLArea::IsDisplaySupported(&gl_attributes[0])) {
        SoDebugError::postInfo("SoWxGLWidget::SoWxGLWidget",
                               "required GL modes are not supported!");
    }
     */
}

void
SoWxGLWidgetP::eventHandler(wxWindow * /*widget*/ , void *closure, wxEvent &event, bool *) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidgetP::eventHandler",
                           "");
#endif
    assert(closure != NULL);
    SoWxGLWidget * component = ((SoWxGLWidgetP *) closure)->pub;
    component->processEvent(event);
}

// Events are bound only once, when a GL area is created: a reused area
// keeps its bindings.
void
SoWxGLWidgetP::bindGLAreaEvents(SoWxGLArea * area) {
    area->Bind(wxEVT_SIZE, &SoWxGLWidgetP::gl_reshape, this);
    area->Bind(SO_WX_GL_INIT, &SoWxGLWidgetP::gl_init, this);
    area->Bind(SO_WX_GL_DRAW, &SoWxGLWidgetP::gl_exposed, this);

    area->Bind(wxEVT_LEFT_DOWN, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_LEFT_UP, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_LEFT_DCLICK, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MIDDLE_DOWN, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MIDDLE_UP, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MIDDLE_DCLICK, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_RIGHT_DOWN, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_RIGHT_UP, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_RIGHT_DCLICK, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MOTION, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MOUSEWHEEL, &SoWxGLWidgetP::onMouse, this);
    area->Bind(wxEVT_MOUSE_CAPTURE_LOST, &SoWxGLWidgetP::onMouseCaptureLost, this);

    area->Bind(wxEVT_KEY_DOWN, &SoWxGLWidgetP::onKey, this);
    area->Bind(wxEVT_KEY_UP, &SoWxGLWidgetP::onKey, this);
}

void
SoWxGLWidgetP::onMouse(wxMouseEvent &event) {
#if SOWX_DEBUG && 0
    SoDebugError::postInfo("SoWxGLWidgetP::onMouse",
                           "mouse event");
#endif
    wxWindow * area = dynamic_cast<wxWindow *>(event.GetEventObject());
    if (area && (event.ButtonDown() || event.ButtonDClick())) {
        // keyboard events are delivered only to the focused window
        area->SetFocus();
        // Keep receiving the events (and the release) while dragging outside
        // the window. The right button is excluded: it opens the popup menu,
        // which must not run with the mouse captured.
        if (!event.RightDown() && !event.RightDClick() && !area->HasCapture()) {
            area->CaptureMouse();
        }
    }

    PUBLIC(this)->processEvent(event);

    if (area && event.ButtonUp() && area->HasCapture() &&
        !event.LeftIsDown() && !event.MiddleIsDown()) {
        area->ReleaseMouse();
    }
}

void
SoWxGLWidgetP::onMouseCaptureLost(wxMouseCaptureLostEvent &) {
    // Nothing to do: wxWidgets requires this event to be handled when the
    // mouse is captured.
}

void
SoWxGLWidgetP::onKey(wxKeyEvent &event) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidgetP::onKey",
                           "key event");
#endif
    PUBLIC(this)->processEvent(event);
}

bool
SoWxGLWidgetP::isAPanel(wxWindow* window) {
    return (window->IsKindOf(wxCLASSINFO(wxPanel)));
}

void
SoWxGLWidgetP::addSizer() {

    if(glparent->GetSizer()) {
        SoDebugError::postWarning("SoWxGLWidgetP::addSizer",
                                  "panel holds a sizer, the old one will be removed");
    }

    wxFlexGridSizer* sizer = new wxFlexGridSizer(0);
    sizer->AddGrowableCol(0);
    sizer->AddGrowableRow(0);
    glparent->SetSizer(sizer);
    sizer->Add(this->currentglarea, 0, wxEXPAND | wxALL, 0);
    sizer->Layout();
}

bool
SoWxGLWidgetP::hasZBuffer() const {
    const bool z_buffer = SoWxGLArea::isGLFeatureAvailable(gl_attributes,
                                                           WX_GL_DEPTH_SIZE);
    return (z_buffer);
}

bool
SoWxGLWidgetP::hasOverlay() const {
    SOWX_STUB();
    return (false);
}

#undef PRIVATE
#undef PUBLIC
