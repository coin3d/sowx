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

#include "Inventor/Wx/SoWxComponentP.h"
#include "sowxdefs.h"
#include "Inventor/Wx/SoAny.h"

#include <wx/cursor.h>
#include <wx/image.h>

#define PRIVATE(obj) (obj)
#define PUBLIC(obj) ((obj)->pub)

SbDict * SoWxComponentP::cursordict = NULL;

SoWxComponentP::SoWxComponentP(SoWxComponent *o)
        : SoGuiComponentP(o)
        , classname("")
        , widgetname("")
        , icontitleset(FALSE) {

}

SoWxComponentP::~SoWxComponentP() {

}

static void
#ifdef HAVE_OIV
delete_dict_value(unsigned long /*key*/, void * value) {
#else
delete_dict_value(SbDictKeyType /*key*/, void* value) {
#endif
    delete (wxCursor*)value;
}

void
SoWxComponentP::atexit_cleanup() {
    if (SoWxComponentP::cursordict) {
        SoWxComponentP::cursordict->applyToAll(delete_dict_value);
        delete SoWxComponentP::cursordict;
        SoWxComponentP::cursordict = NULL;
    }
}

void
SoWxComponentP::fatalerrorHandler(void * /*userdata*/) {
    // unused for the time being
}

void
SoWxComponentP::widgetClosed(wxEvent& event) {
    // wxWindowDestroyEvent propagates upwards like a command event:
    // ignore the destruction of children (e.g. a rebuilt GL canvas).
    event.Skip();
    if (event.GetEventObject() != this->parent) {
        return;
    }
    // wxWidgets is destroying the window: do not touch it anymore.
    this->parent = NULL;
    if (this->widget) {
        PUBLIC(this)->unregisterWidget(this->widget);
        this->widget = NULL;
    }
    if (this->closeCB) {
        this->closeCB(this->closeCBdata, PUBLIC(this));
    }
}

wxCursor *
SoWxComponentP::getNativeCursor(const SoWxCursor::CustomCursor *cc) {
    if (SoWxComponentP::cursordict == NULL) { // first call, initialize
        SoWxComponentP::cursordict = new SbDict;
        SoAny::atexit((SoAny::atexit_f*)SoWxComponentP::atexit_cleanup, 0);
    }

    void * qc;
    SbBool b = SoWxComponentP::cursordict->find((uintptr_t)cc, qc);
    if (b) {
        return (wxCursor *)qc;
    }

    wxCursor* down_cursor = nullptr;

#ifdef __WXMSW__
    wxBitmap down_bitmap((const char *)cc->bitmap, cc->dim[0], cc->dim[1] );
    wxBitmap down_mask_bitmap((const char*)cc->mask, cc->dim[0], cc->dim[1]);
    down_bitmap.SetMask(new wxMask(down_mask_bitmap));
    wxImage down_image = down_bitmap.ConvertToImage();
    down_image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_X, cc->hotspot[0]);
    down_image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_Y, cc->hotspot[1]);
    down_cursor = new wxCursor(down_image);
#elif defined(__WXGTK__) || defined(__WXMOTIF__) || defined(__WXQT__)
    down_cursor = new wxCursor(reinterpret_cast<const char *>(cc->bitmap), cc->dim[0], cc->dim[1],
                               cc->hotspot[0], cc->hotspot[1],
                               reinterpret_cast<const char *>(cc->mask), wxWHITE, wxBLACK);
#else
    // Generic path (e.g. macOS): build an image from the 1-bit, LSB first
    // bitmap and mask; set bits are black, unmasked pixels are transparent.
    const int width = cc->dim[0];
    const int height = cc->dim[1];
    const int bytesperrow = (width + 7) / 8;
    wxImage down_image(width, height);
    down_image.SetAlpha();
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int byte = y * bytesperrow + x / 8;
            const int bit = 1 << (x % 8);
            const bool set = (cc->bitmap[byte] & bit) != 0;
            const bool opaque = (cc->mask[byte] & bit) != 0;
            const unsigned char c = set ? 0 : 255;
            down_image.SetRGB(x, y, c, c, c);
            down_image.SetAlpha(x, y, opaque ? 255 : 0);
        }
    }
    down_image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_X, cc->hotspot[0]);
    down_image.SetOption(wxIMAGE_OPTION_CUR_HOTSPOT_Y, cc->hotspot[1]);
    down_cursor = new wxCursor(down_image);
#endif
    SoWxComponentP::cursordict->enter((uintptr_t)cc, down_cursor);
    return (down_cursor);
}

#undef PRIVATE
#undef PUBLIC

