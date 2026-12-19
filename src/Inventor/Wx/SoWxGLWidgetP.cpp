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

#include "Inventor/Wx/SoWxGLWidgetP.h"
#include "Inventor/Wx/SoWxGLWidget.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include <wx/weakref.h>
#include <wx/app.h>
#include "Inventor/Wx/SoAny.h"
#include "Inventor/Wx/SoWxOffscreen.h"

#include <Inventor/SbTime.h>

#include "sowxdefs.h"

#include <wx/version.h>

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SoWxGLWidgetP::SoWxGLWidgetP(SoWxGLWidget * o)
        : SoGuiGLWidgetP(o) {
    this->borderthickness = 0;
    this->oldcontext = NULL;
    this->glcontextregistered = false;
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
    if (PUBLIC(this)->waitForExpose && this->currentglarea) {
        // Until the first expose the window system may not repaint the GL
        // area: repaint it once the pending events (show) are processed.
        wxWeakRef<SoWxGLArea> area(this->currentglarea);
        wxTheApp->CallAfter([area]() {
            if (area && area->IsShownOnScreen()) {
                area->Refresh();
                area->Update();
            }
        });
    }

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
        // The stored size is the one asked by the application (400x400 by
        // default): a GL area placed by a sizer, e.g. inside an editor, can
        // be smaller or larger. The viewport has to follow the canvas.
        if (this->currentglarea) {
            const wxSize size = this->currentglarea->GetClientSize();
            if (size.GetWidth() > 0 && size.GetHeight() > 0) {
                const double scale = this->currentglarea->GetContentScaleFactor();
                this->glSize = SbVec2s((short) (size.GetWidth() * scale),
                                       (short) (size.GetHeight() * scale));
                this->wasresized = true;
            }
        }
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
    SoWxOffscreen::areaShown();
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

        SoWxGLArea * old = this->currentglarea.get();
        SoWxGLArea * prev = this->previousglarea.get();

        SoWxGLArea * newarea = NULL;
        if (prev && SoWxGLArea::areEqual(prev->format(), gl_attributes)) {
            // Re-enable the previous area: its events are already bound.
            newarea = prev;
#if SOWX_DEBUG
            SoDebugError::postInfo("SoWxGLWidgetP::buildGLWidget",
                                   "reused previously used GL widget");
#endif
        } else {
            // The previous area is not current: no event loop runs on it,
            // it can go (wx windows are destroyed with Destroy(): events
            // might still be pending).
            if (prev) prev->Destroy();
            newarea = new SoWxGLArea(glparent, gl_attributes);
            this->bindGLAreaEvents(newarea);
        }

        if (old) {
            // The area that was current is only hidden, never destroyed:
            // the modal loop of the popup menu may be running on it.
            newarea->SetMinSize(old->GetMinSize());
            wxSizer * sizer = old->GetContainingSizer();
            if (sizer) {
                sizer->Replace(old, newarea, true);
            } else if (!this->frameSizer(newarea)) {
                newarea->SetSize(old->GetRect());
            }
            old->Hide();
            newarea->Show();
            this->previousglarea = old;
            this->previousglwidget = old;
        } else {
            this->previousglarea = NULL;
            this->previousglwidget = NULL;
        }

        // Coin shares the GL caches (display lists, VBOs, textures) among
        // the contexts registered with the same display and screen. Every
        // SoWxGLArea has its own wxGLContext, not sharing objects with the
        // others: register each context under its own key, or the second
        // viewer would use the display lists of the first and draw nothing.
        if (this->glcontextregistered)
            SoAny::si()->unregisterGLContext((void *) PUBLIC(this));
        this->currentglarea = newarea;
        this->currentglwidget = newarea;
        SoAny::si()->registerGLContext((void *) PUBLIC(this),
                                       (void *) newarea->context(), NULL);
        this->glcontextregistered = true;

        // a wxPanel need a sizer, look at: https://forums.wxwidgets.org/viewtopic.php?t=44252
        if (!old && SoWxGLWidgetP::isAPanel(glparent)) {
            addSizer();
        } else if (!old && this->borderthickness > 0) {
            this->applyBorder();
        }

        // Reset to avoid unnecessary scenegraph redraws.
        PUBLIC(this)->waitForExpose = true;

        // We've changed to a new widget, so notify subclasses through this
        // virtual method.
        PUBLIC(this)->widgetChanged(this->currentglwidget.get());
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

void
SoWxGLWidgetP::changeGLFormat(const SoWxGLArea::GLFormat & format) {
    if (SoWxGLArea::areEqual(format, this->gl_attributes)) return;

    if (!this->currentglarea.get()) {
        // not built yet: the format is used when the GL area is created
        this->gl_attributes = format;
        return;
    }

    if (!wxGLCanvas::IsDisplaySupported(&format[0])) {
        SoDebugError::postWarning("SoWxGLWidget",
                                  "OpenGL format not supported by the display: unchanged");
        return;
    }

    this->gl_attributes = format;
    this->buildGLWidget();
    if (this->glparent) this->glparent->Layout();
}

// Returns the normal GL context.
const wxGLContext *
SoWxGLWidgetP::getNormalContext(void) {
    SoWxGLArea * w = this->currentglarea;
    if (w) return w->context();
    return NULL;
}

// Returns the overlay GL context: none, overlay planes are not supported
// (see SoWxGLWidget::glLockOverlay()).
const wxGLContext *
SoWxGLWidgetP::getOverlayContext(void) {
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
    gl_attributes.push_back(0);
}

void
SoWxGLWidgetP::eventHandler(wxWindow * /*widget*/ , void *closure, wxEvent &event, bool *) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidgetP::eventHandler",
                           "");
#endif
    assert(closure != NULL);
    // the render area passes itself as closure (registerDevice())
    SoWxGLWidget * component = (SoWxGLWidget *) closure;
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
    sizer->Add(this->currentglarea, 0, wxEXPAND | wxALL, this->borderthickness);
    sizer->Layout();
}

bool
SoWxGLWidgetP::hasZBuffer() const {
    const bool z_buffer = SoWxGLArea::isGLFeatureAvailable(gl_attributes,
                                                           WX_GL_DEPTH_SIZE);
    return (z_buffer);
}

// overlay planes are not supported (see SoWxGLWidget::glLockOverlay())
bool
SoWxGLWidgetP::hasOverlay() const {
    return (false);
}

const int SoWxGLWidgetP::BORDER_THICKNESS = 2;

wxSizer *
SoWxGLWidgetP::frameSizer(SoWxGLArea * area) {
    if (!this->glparent->IsTopLevel() || this->glparent->GetSizer()) return NULL;
    // A wxFrame fills its client area only with a single child: a sizer
    // does it also with the hidden GL areas and with a border.
    wxBoxSizer * box = new wxBoxSizer(wxVERTICAL);
    box->Add(area, 1, wxEXPAND | wxALL, this->borderthickness);
    this->glparent->SetSizer(box);
    return box;
}

void
SoWxGLWidgetP::applyBorder() {
    SoWxGLArea * area = this->currentglarea.get();
    if (!area) return; // applied when the GL area is built
    wxSizer * sizer = area->GetContainingSizer();
    if (!sizer) sizer = this->frameSizer(area);
    if (!sizer) {
        SoDebugError::postWarning("SoWxGLWidget::setBorder",
                                  "the parent of the GL area has no sizer: "
                                  "the border is not shown");
        return;
    }
    wxSizerItem * item = sizer->GetItem(area);
    if (!item) return;
    item->SetFlag(item->GetFlag() | wxALL);
    item->SetBorder(this->borderthickness);
    this->glparent->Layout();
}

#undef PRIVATE
#undef PUBLIC
