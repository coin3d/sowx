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
#ifndef SOWX_SOWXGLWIDGETP_H
#define SOWX_SOWXGLWIDGETP_H

#include "Inventor/Wx/SoGuiGLWidgetP.h"
#include "Inventor/Wx/SoWxGLWidget.h"

#include <Inventor/SbLinear.h>

#include <wx/glcanvas.h>
#include <wx/wx.h>
#include <wx/timer.h>
#include <wx/weakref.h>

#include "Inventor/Wx/widgets/SoWxGLArea.h"

#include <set>
#include <vector>

class SoWxGLArea;

// Derived from wxEvtHandler: the event handlers bound to the GL areas are
// automatically unbound when this object is destroyed.
class SoWxGLWidgetP :  public SoGuiGLWidgetP, public wxEvtHandler
{
public:

    explicit SoWxGLWidgetP(SoWxGLWidget * publ);

    virtual ~SoWxGLWidgetP();

    void initGLModes(int);

    std::vector<int> gl_attributes;
    SoWxGLArea* buildGLWidget();
    // Switches to a GL area with the given format: rebuilds (or reuses the
    // previous area) only if the format changed and the display supports it.
    void changeGLFormat(const SoWxGLArea::GLFormat & format);

    SbVec2s glSize;
    SbVec2s glSizeUnscaled;
    SbBool wasresized;

    // One weak reference per role: wxWidgets can destroy the GL areas
    // (with their parent window) before the component is deleted, and a
    // wxWeakRef turns NULL when that happens (MEM-01).
    wxWeakRef<wxWindow> currentglwidget;
    wxWeakRef<wxWindow> previousglwidget;
    wxWeakRef<SoWxGLArea> currentglarea;
    wxWeakRef<SoWxGLArea> previousglarea;
    wxWindow * glparent;

    int borderthickness;

    const wxGLContext * oldcontext;

    // TRUE while this component is registered in SoAny (registerGLContext):
    // the GL areas can be destroyed by wxWidgets before the component.
    bool glcontextregistered;

    void gl_init(wxCommandEvent&);
    void gl_reshape(wxSizeEvent&);
    void gl_exposed(wxCommandEvent&);
    void onMouse(wxMouseEvent&);
    void onMouseCaptureLost(wxMouseCaptureLostEvent&);
    void onKey(wxKeyEvent&);
    void bindGLAreaEvents(SoWxGLArea*);

    static bool isAPanel(wxWindow*);
    void addSizer();

    // the border of setBorder(TRUE), in pixels
    static const int BORDER_THICKNESS;
    // Shows the border (borderthickness) around the current GL area.
    void applyBorder();
    // A sizer for area in glparent, if glparent is a top-level window
    // without sizer (else NULL).
    wxSizer * frameSizer(SoWxGLArea * area);

    bool hasZBuffer() const;
    bool hasOverlay() const;

    // Required by the common code
    static void eventHandler(wxWindow*, void*, wxEvent&, bool*);

protected:
    virtual SbBool isDirectRendering(void);

    const wxGLContext *getOverlayContext(void);
    const wxGLContext *getNormalContext(void);
};


#endif //SOWX_SOWXGLWIDGETP_H
