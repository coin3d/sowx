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

#include "Inventor/Wx/SoWxComponent.h"
#include "Inventor/Wx/SoWxComponentP.h"
#include "Inventor/Wx/SoAny.h"
#include "Inventor/Wx/SoWxGLWidget.h"
#include "Inventor/Wx/SoWxRenderArea.h"
#include "Inventor/Wx/SoWxCursor.h"

#include "Inventor/Wx/viewers/SoWxViewer.h"
#include "Inventor/Wx/viewers/SoWxFullViewer.h"
#include "Inventor/Wx/viewers/SoWxExaminerViewer.h"
#include "Inventor/Wx/viewers/SoWxPlaneViewer.h"
#include "Inventor/Wx/viewers/SoWxConstrainedViewer.h"
#include "Inventor/Wx/viewers/SoWxFlyViewer.h"
#include "Inventor/Wx/viewers/SoWxWalkViewer.h"
#include "Inventor/Wx/editors/SoWxColorEditor.h"
#include "Inventor/Wx/editors/SoWxMaterialEditor.h"
#include "Inventor/Wx/SoWxDirectionalLightEditor.h"
#include "Inventor/Wx/SoWxMaterialList.h"
#include "Inventor/Wx/SoWxGraphEditor.h"
#include "Inventor/Wx/SoWxLightSliderSet.h"
#include "Inventor/Wx/SoWxPrintDialog.h"
#include "Inventor/Wx/SoWxMaterialSliderSet.h"
#include "Inventor/Wx/SoWxTransformSliderSet.h"

#include <wx/toplevel.h>
#include "Inventor/Wx/SoWxInternal.h"

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#if defined(__WXGTK__) && defined(HAVE_DLFCN_H)
#include <dlfcn.h>
#endif

#include "sowxdefs.h"
#include "SoWxP.h"

#define SOWXCOMP_RESIZE_DEBUG 0

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SOWX_OBJECT_ABSTRACT_SOURCE(SoWxComponent);

static const char null_string[] = "(null)";

#ifndef DOXYGEN_SKIP_THIS
namespace {
    void
    invokeVisibilityChangeCallbacks(SbPList * cbs, SbBool visible) {
        if (!cbs) return;
        for (int i = 0; i + 1 < cbs->getLength(); i += 2) {
            SoWxComponentVisibilityCB * cb = (SoWxComponentVisibilityCB *) (*cbs)[i];
            cb((*cbs)[i + 1], visible);
        }
    }
}
#endif // DOXYGEN_SKIP_THIS

#ifndef DOXYGEN_SKIP_THIS
// The icon title of the shell (shown by the window manager for the
// minimized window). wxWidgets has no such property: on wxGTK it is set
// through GDK (X11), looked up at run time as in SoWxClipboard, so SoWx
// needs no GTK headers. Elsewhere the window systems show the title of the
// window for its icon too: the icon title is only kept.
void
SoWxComponentP::applyIconTitle(void) {
    if (!this->icontitleset || !this->widget) return;
#if defined(__WXGTK__) && defined(HAVE_DLFCN_H)
    wxTopLevelWindow * shell = dynamic_cast<wxTopLevelWindow *>(SoWx::getShellWidget(this->widget));
    if (!shell || !shell->GetHandle()) return;
    typedef void * (*GetWindow)(void *);
    typedef void (*SetIconName)(void *, const char *);
    static GetWindow getWindow = (GetWindow) dlsym(RTLD_DEFAULT, "gtk_widget_get_window");
    static SetIconName setIconName = (SetIconName) dlsym(RTLD_DEFAULT, "gdk_window_set_icon_name");
    if (!getWindow || !setIconName) return;
    void * gdkwindow = getWindow((void *) shell->GetHandle());
    if (gdkwindow) setIconName(gdkwindow, this->icontitle.c_str());
#endif
}
#endif // DOXYGEN_SKIP_THIS

SoWxComponent::SoWxComponent(wxWindow* const parent,
                             const char * const name,
                             const SbBool embed) {
    PRIVATE(this) = new SoWxComponentP(this);

    PRIVATE(this)->realized = false;
    PRIVATE(this)->shelled = false;
    PRIVATE(this)->widget = NULL;
    PRIVATE(this)->parent = parent;
    PRIVATE(this)->closeCB = NULL;
    PRIVATE(this)->closeCBdata = NULL;
    PRIVATE(this)->visibilitychangeCBs = NULL;
    PRIVATE(this)->fullscreen = false;

    this->setClassName("SoWxComponent");

    PRIVATE(this)->storesize.setValue(-1, -1);

    SoAny::si()->addInternalFatalErrorHandler(SoWxComponentP::fatalerrorHandler,
                                              PRIVATE(this));

    PRIVATE(this)->widgetname = (name ? name :
                                 this->getDefaultWidgetName());

    if (!parent || !embed) {
        // without parent or not embedded build a frame
        PRIVATE(this)->parent = new wxFrame(NULL, wxID_ANY, name ? name : "");
        PRIVATE(this)->embedded = false;
        PRIVATE(this)->shelled = true;
    }
    else {
        PRIVATE(this)->parent = parent;
        PRIVATE(this)->embedded = true;
    }

    PRIVATE(this)->parent->Bind(wxEVT_DESTROY, &SoWxComponentP::widgetClosed, PRIVATE(this));
}

SoWxComponent::~SoWxComponent(){
    if (PRIVATE(this)->widget) {
        this->unregisterWidget(PRIVATE(this)->widget);
    }

    delete PRIVATE(this)->visibilitychangeCBs;

    // parent is NULL when wxWidgets has already destroyed it (see
    // SoWxComponentP::widgetClosed()).
    if (PRIVATE(this)->parent) {
        if (!PRIVATE(this)->embedded && PRIVATE(this)->shelled) {
            // If we've got a toplevel widget on our hands it won't
            // automatically be deallocated (there's no real parent widget).
            // It is deleted synchronously, while the destroy handler is
            // still bound, so that the window close callback is invoked.
            wxWindow * frame = PRIVATE(this)->parent;
            delete frame;
            if (PRIVATE(this)->parent) {
                PRIVATE(this)->parent->Unbind(wxEVT_DESTROY, &SoWxComponentP::widgetClosed, PRIVATE(this));
            }
        } else {
            PRIVATE(this)->parent->Unbind(wxEVT_DESTROY, &SoWxComponentP::widgetClosed, PRIVATE(this));
        }
    }

    delete PRIVATE(this);
}

void  SoWxComponent::initClasses(void) {
    SoWxComponent::initClass();
    SoWxGLWidget::initClass();
    SoWxRenderArea::initClass();
    SoWxColorEditor::initClass();
    SoWxMaterialEditor::initClass();
    SoWxDirectionalLightEditor::initClass();
    SoWxMaterialList::initClass();
    SoWxGraphEditor::initClass();
    SoWxPrintDialog::initClass();
    SoWxSliderSetBase::initClass();
    SoWxSliderSet::initClass();
    SoWxLightSliderSet::initClass();
    SoWxMaterialSliderSet::initClass();
    SoWxTransformSliderSet::initClass();
    // a class after its parent: initClass() reads the parent type
    SoWxViewer::initClass();
    SoWxFullViewer::initClass();
    SoWxExaminerViewer::initClass();
    SoWxPlaneViewer::initClass();
    SoWxConstrainedViewer::initClass();
    SoWxFlyViewer::initClass();
    SoWxWalkViewer::initClass();
}

void
SoWxComponent::afterRealizeHook(void) {
    // do nothing
}

void
SoWxComponent::setClassName(const char * const name) {
    PRIVATE(this)->classname = name;
}

void
SoWxComponent::setBaseWidget(wxWindow* w) {

#if SOWX_DEBUG
    SoDebugError::postInfo("SoWx::setBaseWidget",
                           "%s",
                           dumpWindowData(w).c_str());
#endif

    std::string iconText = this->getDefaultIconTitle();
    std::string widgetName = PRIVATE(this)->widgetname;

    assert(w);

    if (PRIVATE(this)->widget) {
        widgetName = (PRIVATE(this)->widget->GetName().IsEmpty() ?
                      widgetName :
                      PRIVATE(this)->widget->GetName().ToStdString());

        this->unregisterWidget(PRIVATE(this)->widget);
    }

    PRIVATE(this)->widget = w;

    this->registerWidget(PRIVATE(this)->widget);

    if (!PRIVATE(this)->parent || PRIVATE(this)->parent->IsTopLevel()) {

        // the frame made by the component (no parent, or not embedded)
        // gets the default title, unless it was named in the constructor
        if (PRIVATE(this)->shelled) {
            wxTopLevelWindow * frame =
                dynamic_cast<wxTopLevelWindow *>(PRIVATE(this)->parent);
            if (frame && frame->GetTitle().empty())
                this->setTitle(this->getDefaultTitle());
        }

        wxWindow * shell = SoWx::getShellWidget(this->getWidget());
        if (shell) {
            shell->SetName(iconText);
        }
    }
    PRIVATE(this)->widget->SetName(widgetName);
}

void
SoWxComponent::show(void) {
    if (!PRIVATE(this)->widget || !PRIVATE(this)->parent) {
        if (SOWX_DEBUG) {
            SoDebugError::postWarning("SoWxComponent::show",
                                      "Called while no wxWindow has been set.");
        }
        return;
    }

    if (SOWXCOMP_RESIZE_DEBUG) {  // debug
        SoDebugError::postInfo("SoWxComponent::show-1",
                               "resizing %p: (%d, %d)",
                               PRIVATE(this)->widget,
                               PRIVATE(this)->storesize[0],
                               PRIVATE(this)->storesize[1]);
    }

    // only parent has power for setting the correct size; no size set
    // (an embedded component): leave the parent as it is. An embedded
    // component must not resize the container of the application either
    // (VW-06, ED-10): only a shell is sized on show.
    if (!PRIVATE(this)->embedded && PRIVATE(this)->shelled &&
        PRIVATE(this)->storesize[0] > 0 && PRIVATE(this)->storesize[1] > 0) {
        PRIVATE(this)->parent->SetClientSize(PRIVATE(this)->storesize[0],
                                             PRIVATE(this)->storesize[1]);
    }

    if (SOWXCOMP_RESIZE_DEBUG) {  // debug
        SoDebugError::postInfo("SoWxComponent::show-2",
                               "resized %p: (%d, %d)",
                               PRIVATE(this)->widget,
                               PRIVATE(this)->widget->GetSize().GetX(),
                               PRIVATE(this)->widget->GetSize().GetY());
    }

    if(! PRIVATE(this)->embedded && PRIVATE(this)->shelled) {
#if SOWX_DEBUG
        SoDebugError::postInfo("SoWxComponent::show",
                               "perform show if is not embedded and is shelled");
#endif
        PRIVATE(this)->parent->Show();
        // the native window exists now
        PRIVATE(this)->applyIconTitle();
        // the sogui contract is "de-iconifying and raising it if
        // necessary" (C-17); the shell of a component is a wxTopLevelWindow
        wxTopLevelWindow * tlw = dynamic_cast<wxTopLevelWindow *>(PRIVATE(this)->parent);
        if (tlw) {
            tlw->Iconize(false);
            tlw->Raise();
        }
    }
    PRIVATE(this)->widget->Show();

    this->sizeChanged(PRIVATE(this)->storesize);
    invokeVisibilityChangeCallbacks(PRIVATE(this)->visibilitychangeCBs, TRUE);
}

void
SoWxComponent::hide(void) {
    if (PRIVATE(this)->widget) {
        PRIVATE(this)->widget->Hide();
        // hide the shell too: otherwise a "Close" of the graph editor or
        // of the print dialog leaves an empty frame on screen (C-17)
        if (!PRIVATE(this)->embedded && PRIVATE(this)->shelled && PRIVATE(this)->parent) {
            PRIVATE(this)->parent->Hide();
        }
        invokeVisibilityChangeCallbacks(PRIVATE(this)->visibilitychangeCBs, FALSE);
    }
}

void
SoWxComponent::setComponentCursor(const SoWxCursor & cursor) {
    SoWxComponent::setWidgetCursor(this->getWidget(), cursor);
}

void
SoWxComponent::setWidgetCursor(wxWindow* w, const SoWxCursor & cursor) {

    if(!w) {
        return;
    }
    const wxCursor * target = wxSTANDARD_CURSOR;
    if (cursor.getShape() == SoWxCursor::CUSTOM_BITMAP) {
        const SoWxCursor::CustomCursor * cc = &cursor.getCustomCursor();
        wxCursor * native = SoWxComponentP::getNativeCursor(cc);
        if (native) target = native;
    }
    else {
        switch (cursor.getShape()) {
            case SoWxCursor::BUSY:
                target = wxHOURGLASS_CURSOR;
                break;

            case SoWxCursor::CROSSHAIR:
                target = wxCROSS_CURSOR;
                break;

            // wxWidgets has no up-arrow cursor: the standard arrow
            case SoWxCursor::UPARROW:
            case SoWxCursor::DEFAULT:
            default:
                target = wxSTANDARD_CURSOR;
                break;
        }
    }

    // The viewers set the cursor at every mouse motion while dragging:
    // change it only when it is another one. The stock and the custom
    // cursors (cached by getNativeCursor()) are shared objects, so the
    // same cursor has the same data.
    if (!w->GetCursor().IsSameAs(*target)) {
        w->SetCursor(*target);
    }
}

SbBool
SoWxComponent::isFullScreen(void) const {
    return (PRIVATE(this)->fullscreen);
}

SbBool
SoWxComponent::setFullScreen(const SbBool onoff) {
    wxWindow * w = this->getShellWidget();
    if (w == NULL) w = this->getParentWidget();
    if (w == NULL) w = this->getWidget();
    if (!w) { return false; }
    wxFrame* frame =  dynamic_cast<wxFrame*>(w);
    if(frame) {
        frame->ShowFullScreen(onoff);
    }
    else {
        return (false);
    }

    PRIVATE(this)->fullscreen = onoff;
    return (PRIVATE(this)->fullscreen);
}

SbBool
SoWxComponent::isVisible(void) {
    bool ret = false;
    if( PRIVATE(this)->widget ) {
        ret = PRIVATE(this)->widget->IsShownOnScreen();
    }
    return (ret);
}

SbBool
SoWxComponent::isTopLevelShell(void) const {
#if SOWX_DEBUG
    if (! PRIVATE(this)->widget) {
        SoDebugError::postWarning("SoWxComponent::isTopLevelShell",
                                  "Called while no wxWindow has been set.");
        return false;
    }
#endif // SOWX_DEBUG
    return PRIVATE(this)->embedded ? false : true;
}

wxWindow*
SoWxComponent::getWidget(void) const {
    return this->getBaseWidget();
}

wxWindow*
SoWxComponent::getBaseWidget(void) const {
    return PRIVATE(this)->widget;
}

wxWindow*
SoWxComponent::getParentWidget(void) const {
    return PRIVATE(this)->parent;
}

void
SoWxComponent::setSize(const SbVec2s size) {

#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxComponent::setSize",
                           " baseWidget %s",
                           dumpWindowData(this->getBaseWidget()).c_str());
    SoDebugError::postInfo("SoWxComponent::setSize",
                           " shellWidget %s",
                           dumpWindowData(this->getShellWidget()).c_str());
#endif

#if SOWX_DEBUG
    if((size[0] <= 0) || (size[1] <= 0)) {
        SoDebugError::postWarning("SoWxComponent::setSize",
                                  "Invalid size setting: <%d, %d>.",
                                  size[0], size[1]);
        return;
    }
#endif // SOWX_DEBUG

#if SOWXCOMP_RESIZE_DEBUG  // debug
    SoDebugError::postInfo("SoWxComponent::setSize",
                           "resize %p: (%d, %d)",
                           PRIVATE(this)->widget,
                           size[0], size[1]);
#endif // debug
    const SbBool yetbuilt = (this->getWidget() != NULL);
    if (yetbuilt) {
        wxWindow * shell = this->getShellWidget();
        if (shell) {
            shell->SetClientSize(wxSize(size[0], size[1]));
        }
    }
    PRIVATE(this)->storesize = size;
    this->sizeChanged(size);
}

SbVec2s
SoWxComponent::getSize(void) const {
    return (PRIVATE(this)->storesize);
}

void
SoWxComponent::setTitle(const char * const title) {
    wxTopLevelWindow* shell = dynamic_cast<wxTopLevelWindow*>(SoWx::getShellWidget(this->getWidget()));
    if(shell) {
        shell->SetTitle(title ? title : "");
    } else {
        SoDebugError::postWarning("SoWxComponent::setTitle",
                                  "can not set a title for null shell");
    }
}

const char *
SoWxComponent::getTitle(void) const {
    static std::string title = "";
    wxTopLevelWindow* shell = dynamic_cast<wxTopLevelWindow*>(SoWx::getShellWidget(this->getWidget()));
    if(shell) {
        title = shell->GetTitle().ToStdString();
    } else {
        SoDebugError::postWarning("SoWxComponent::getTitle",
                                  "can not get a title for null shell");
    }
    return (title.c_str());
}

void
SoWxComponent::setIconTitle(const char * const title) {
    PRIVATE(this)->icontitle = title ? title : "";
    PRIVATE(this)->icontitleset = TRUE;
    PRIVATE(this)->applyIconTitle();
}

const char *
SoWxComponent::getIconTitle(void) const {
    if (!PRIVATE(this)->icontitleset) return this->getDefaultIconTitle();
    return (PRIVATE(this)->icontitle.c_str());
}

const char *
SoWxComponent::getWidgetName(void) const{
    const char * result = null_string;

    if (!PRIVATE(this)->widgetname.empty()) {
        result = PRIVATE(this)->widgetname.c_str();
    }

    return result;
}

const char *
SoWxComponent::getClassName(void) const {
    const char * result = null_string;

    if (!PRIVATE(this)->classname.empty()) {
        result = PRIVATE(this)->classname.c_str();
    }

    return result;
}

void
SoWxComponent::setWindowCloseCallback(SoWxComponentCB * const func,
                                      void * const data ) {
    PRIVATE(this)->closeCB = func;
    PRIVATE(this)->closeCBdata = data;
}


void
SoWxComponent::sizeChanged(const SbVec2s & /*size*/) {
    // The default implementation does nothing.
}

void
SoWxComponent::addVisibilityChangeCallback(SoWxComponentVisibilityCB * const func,
                                           void * const user) {
    if (! PRIVATE(this)->visibilitychangeCBs)
        PRIVATE(this)->visibilitychangeCBs = new SbPList;

    PRIVATE(this)->visibilitychangeCBs->append((void *) func);
    PRIVATE(this)->visibilitychangeCBs->append(user);
}

void
SoWxComponent::removeVisibilityChangeCallback(SoWxComponentVisibilityCB * const func,
                                              void * const user){
    SbPList * cbs = PRIVATE(this)->visibilitychangeCBs;
    if (! cbs) {
#if SOWX_DEBUG
        SoDebugError::postWarning("SoWxComponent::removeVisibilityChangeCallback",
                                  "empty callback list");
#endif // SOWX_DEBUG
        return;
    }

    // The list holds (function, user data) pairs: only look at even indices.
    int idx = -1;
    for (int i = 0; i + 1 < cbs->getLength(); i += 2) {
        if ((*cbs)[i] == (void *) func && (*cbs)[i + 1] == user) {
            idx = i;
            break;
        }
    }
    if (idx != -1) {
        cbs->remove(idx);
        cbs->remove(idx);
    }
#if SOWX_DEBUG
    else {
        SoDebugError::postWarning("SoWxComponent::removeVisibilityChangeCallback",
                                  "tried to remove non-existent callback");
    }
#endif // SOWX_DEBUG

}

#undef PUBLIC
#undef PRIVATE
