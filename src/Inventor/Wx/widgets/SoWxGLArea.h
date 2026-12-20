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

#ifndef SOWX_SOWXGLAREA_H
#define SOWX_SOWXGLAREA_H

#include <Inventor/Wx/SoWxBasic.h>
#include <wx/wx.h>
#include <wx/glcanvas.h>
#include <wx/timer.h>
#include <vector>
#include <utility>

class SoWxGLWidgetP;

class SOWX_DLL_API SoWxGLArea : public wxGLCanvas
{
public:

    typedef std::vector<int> GLFormat;

    SoWxGLArea(wxWindow *parent,
               const GLFormat& );

    virtual ~SoWxGLArea();

    const wxGLContext *context();

    void makeCurrent();

    // The GL areas that exist, and the one whose context SoWx made current
    // last (NULL if none, or if another context was made current since).
    // Used by the offscreen rendering (SoWxOffscreen.cpp), which borrows a
    // realized GL area to make its own context current.
    static const std::vector<SoWxGLArea*> & instances();
    static SoWxGLArea * currentArea();
    static void setCurrentArea(SoWxGLArea * area);

    static bool isGLFeatureAvailable(const GLFormat& ,
                                     int feature);

    // TRUE if both 0-terminated formats hold the same attributes with the
    // same values, in any order.
    static bool areEqual(const GLFormat& format1,
                         const GLFormat& format2);

    // Removes every occurrence of feature (with its value, if any) from
    // format and, if enable is true, appends it (followed by value when
    // the feature is not boolean). The format stays 0-terminated.
    static void setGLFeature(GLFormat & format,
                             int feature,
                             bool enable,
                             int value = 0);

    // The value of feature in format: 1 for a boolean feature that is
    // there, 0 if the feature is not there.
    static int getGLFeatureValue(const GLFormat & format, int feature);

    const GLFormat & format() const { return gl_format; }

protected:
    void OnPaint(wxPaintEvent& event);
    void OnEraseBackground(wxEraseEvent& event);

private:
    void InitGL();

    bool is_gl_initialized;
    wxGLContext* gl_real_context;
    GLFormat gl_format;

wxDECLARE_NO_COPY_CLASS(SoWxGLArea);
wxDECLARE_EVENT_TABLE();
};

wxDECLARE_EVENT(SO_WX_GL_INIT, wxCommandEvent);
wxDECLARE_EVENT(SO_WX_GL_DRAW, wxCommandEvent);

// Converts a 0-terminated list of wxWidgets GL attributes (WX_GL_*) into
// a SoWxGLArea::GLFormat. Returns false if an attribute is not supported.
// Exported because the test-code/widgets/glarea example uses it.
SOWX_DLL_API bool ConvertWXAttrsWxGLFormat(const int *wxattrs,
                                          SoWxGLArea::GLFormat &format);

#endif //SOWX_SOWXGLAREA_H
