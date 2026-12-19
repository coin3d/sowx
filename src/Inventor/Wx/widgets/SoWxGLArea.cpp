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

#ifdef TEST_CANVAS
#define private public
#include "wx/glcanvas.h"
#undef private
#endif

#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include "Inventor/Wx/SoWxGLWidgetP.h"
#include "sowxdefs.h"

#include "wx/wx.h"
#include "wx/file.h"
#include "wx/dcclient.h"

#include "Inventor/Wx/common/gl.h"

#include <algorithm>
#include <map>

namespace {
    std::vector<SoWxGLArea*> & glAreas() {
        static std::vector<SoWxGLArea*> areas;
        return areas;
    }
    SoWxGLArea * currentGLArea = NULL;
}

const std::vector<SoWxGLArea*> &
SoWxGLArea::instances() {
    return glAreas();
}

SoWxGLArea *
SoWxGLArea::currentArea() {
    return currentGLArea;
}

void
SoWxGLArea::setCurrentArea(SoWxGLArea * area) {
    currentGLArea = area;
}

wxBEGIN_EVENT_TABLE(SoWxGLArea, wxGLCanvas)
                EVT_PAINT(SoWxGLArea::OnPaint)
                EVT_ERASE_BACKGROUND(SoWxGLArea::OnEraseBackground)
wxEND_EVENT_TABLE()

wxDEFINE_EVENT(SO_WX_GL_INIT, wxCommandEvent);
wxDEFINE_EVENT(SO_WX_GL_DRAW, wxCommandEvent);


SoWxGLArea::SoWxGLArea(wxWindow *parent,
                       const std::vector<int>& attributes)
        : wxGLCanvas(parent,
                     wxID_ANY,
                     &attributes[0],
                     wxDefaultPosition,
                     parent->GetClientSize(),
                     // receive also arrows, Tab and Enter as key events
                     wxWANTS_CHARS) {
    this->SetName("SoWxGLArea");

    gl_real_context = new wxGLContext(this);
#ifdef TEST_CANVAS
    SoDebugError::postInfo("SoWxGLArea::SoWxGLArea",
                           "wxGLContext: (%p,%p)",
                           gl_real_context,
                           gl_real_context->m_glContext);
#endif

    is_gl_initialized = false;
    gl_format = attributes;
    glAreas().push_back(this);
}


SoWxGLArea::~SoWxGLArea() {
    std::vector<SoWxGLArea*> & areas = glAreas();
    areas.erase(std::remove(areas.begin(), areas.end(), this), areas.end());
    if (currentGLArea == this) currentGLArea = NULL;
    delete gl_real_context;
}

void SoWxGLArea::OnPaint(wxPaintEvent& WXUNUSED(event) ) {
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLArea::OnPaint",
                           "size:%d %d",
                           GetSize().x,
                           GetSize().y);
#endif

    // must always be here
    wxPaintDC dc(this);

    InitGL();

    wxCommandEvent a_wx_event(SO_WX_GL_DRAW, GetId());
    a_wx_event.SetEventObject(this);
    a_wx_event.SetString("SO_WX_GL_DRAW");
    ProcessWindowEvent(a_wx_event);

    // The window has been painted: do not let the default handler run.
}

void SoWxGLArea::OnEraseBackground(wxEraseEvent& WXUNUSED(event)) {
    // Do nothing, to avoid flashing on MSW
}

void SoWxGLArea::InitGL() {
    if(!is_gl_initialized) {
        SetCurrent(*gl_real_context);
        currentGLArea = this;
        is_gl_initialized = true;

        wxCommandEvent a_wx_event(SO_WX_GL_INIT, GetId());
        a_wx_event.SetEventObject(this);
        a_wx_event.SetString("SO_WX_GL_INIT");
        ProcessWindowEvent(a_wx_event);
    } else {
        SetCurrent(*gl_real_context);
        currentGLArea = this;
    }
}

void SoWxGLArea::makeCurrent() {
    if(gl_real_context) {
        SetCurrent(*gl_real_context);
        currentGLArea = this;
    }
}

const wxGLContext *
SoWxGLArea::context() {
    return gl_real_context;
}

namespace {

bool
isBoolean(int value) {
    bool res = false;
    switch(value ) {
        case WX_GL_RGBA:
        case WX_GL_DOUBLEBUFFER:
        case WX_GL_STEREO:
            res = true;
            break;
        default:
            break;
    }
    return (res);
}

} // namespace

bool
SoWxGLArea::isGLFeatureAvailable(const SoWxGLArea::GLFormat& format,
                                 int feature) {
    bool res = false;

    if(format.empty())
        return (res);
    if(format[0] == 0)
        return (res);

    assert(format.size()>1);

    for ( int arg = 0; format[arg] != 0; arg++ ) {

        // get the value for parameters that have a value or 0 for the last one
        int v = format[arg + 1];

        if (format[arg] == feature) {
            res = true;
            break;
        } else if (!isBoolean(format[arg])) {
            ++arg;
        } else {
            if (!v) {
                res = false;
                break;
            }
        }
    }
    return (res);
}

namespace {

// The (attribute, value) pairs of a 0-terminated format, sorted; boolean
// attributes get the value 1.
std::vector<std::pair<int, int> >
attributePairs(const SoWxGLArea::GLFormat & format) {
    std::vector<std::pair<int, int> > pairs;
    for (size_t i = 0; i < format.size() && format[i] != 0; ++i) {
        const int attr = format[i];
        int value = 1;
        if (!isBoolean(attr)) {
            value = (i + 1 < format.size()) ? format[i + 1] : 0;
            ++i;
        }
        pairs.push_back(std::make_pair(attr, value));
    }
    std::sort(pairs.begin(), pairs.end());
    return (pairs);
}

} // namespace

bool
SoWxGLArea::areEqual(const SoWxGLArea::GLFormat & format1,
                     const SoWxGLArea::GLFormat & format2) {
    return (attributePairs(format1) == attributePairs(format2));
}

int
SoWxGLArea::getGLFeatureValue(const SoWxGLArea::GLFormat & format, int feature) {
    const std::vector<std::pair<int, int> > pairs = attributePairs(format);
    for (size_t i = 0; i < pairs.size(); i++) {
        if (pairs[i].first == feature) return pairs[i].second;
    }
    return 0;
}

void
SoWxGLArea::setGLFeature(SoWxGLArea::GLFormat & format,
                         int feature,
                         bool enable,
                         int value) {
    const bool boolean = isBoolean(feature);
    GLFormat result;
    for (size_t i = 0; i < format.size() && format[i] != 0; ++i) {
        const int attr = format[i];
        const bool hasvalue = !isBoolean(attr) && i + 1 < format.size();
        if (attr != feature) {
            result.push_back(attr);
            if (hasvalue) result.push_back(format[i + 1]);
        }
        if (hasvalue) ++i;
    }
    if (enable) {
        result.push_back(feature);
        if (!boolean) result.push_back(value);
    }
    result.push_back(0);
    format.swap(result);
}

bool ConvertWXAttrsWxGLFormat(const int *wxattrs,
                              SoWxGLArea::GLFormat  &format)
{
    // The format is a 0-terminated list of wxWidgets attributes, where
    // non-boolean attributes are followed by their value (the same layout
    // used by wxGLCanvas and by SoWxGLArea::isGLFeatureAvailable()).
    format.clear();

    if (wxattrs) {
        for ( int arg = 0; wxattrs[arg] != 0; arg++ )
        {
            const int attr = wxattrs[arg];
            switch ( attr )
            {
                // boolean attributes
                case WX_GL_RGBA:
                case WX_GL_DOUBLEBUFFER:
                case WX_GL_STEREO:
                    format.push_back(attr);
                    break;

                // not supported
                case WX_GL_BUFFER_SIZE:
                case WX_GL_AUX_BUFFERS:
                    format.clear();
                    format.push_back(0);
                    return false;

                // attributes with a value
                case WX_GL_LEVEL:
                case WX_GL_MIN_RED:
                case WX_GL_MIN_GREEN:
                case WX_GL_MIN_BLUE:
                case WX_GL_MIN_ALPHA:
                case WX_GL_DEPTH_SIZE:
                case WX_GL_STENCIL_SIZE:
                case WX_GL_MIN_ACCUM_RED:
                case WX_GL_MIN_ACCUM_GREEN:
                case WX_GL_MIN_ACCUM_BLUE:
                case WX_GL_MIN_ACCUM_ALPHA:
                case WX_GL_SAMPLE_BUFFERS:
                case WX_GL_SAMPLES:
                case WX_GL_MAJOR_VERSION:
                {
                    const int v = wxattrs[arg + 1];
                    if ( !v && attr != WX_GL_LEVEL ) {
                        // zero parameter
                        format.clear();
                        format.push_back(0);
                        return false;
                    }
                    format.push_back(attr);
                    format.push_back(v);
                    arg++;
                }
                    break;

                default:
                    wxLogDebug(wxT("Unsupported OpenGL attribute %d"), attr);
                    break;
            }
        }
    }

    format.push_back(0);
    return true;
}
