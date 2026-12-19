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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "Inventor/Wx/SoWxImageReader.h"

#include <Inventor/SbLinear.h>

#include <wx/filename.h>
#include <wx/image.h>
#include <wx/log.h>

#include <cstring>

/* __COIN__ is also defined by thirdparty/Inventor/C/basic.h in OIV builds */
#if defined(__COIN__) && !defined(HAVE_OIV)
#define SOWX_HAVE_READIMAGE_CALLBACK 1
#else
#define SOWX_HAVE_READIMAGE_CALLBACK 0
#endif

// SGI Open Inventor has no SbImage
#if SOWX_HAVE_READIMAGE_CALLBACK
#include <Inventor/SbImage.h>
#endif

SoWxImageReader::SoWxImageReader(void) {
#if SOWX_HAVE_READIMAGE_CALLBACK
    SbImage::addReadImageCB(SoWxImageReader::readImageCB, this);
#endif
}

SoWxImageReader::~SoWxImageReader() {
#if SOWX_HAVE_READIMAGE_CALLBACK
    SbImage::removeReadImageCB(SoWxImageReader::readImageCB, this);
#endif
}

SbBool
SoWxImageReader::readImage(const SbString & filename, SbImage & image) const {
#if SOWX_HAVE_READIMAGE_CALLBACK
    const wxString name = wxString::FromUTF8(filename.getString());
    const wxString ext = wxFileName(name).GetExt().Lower();
    if (wxImage::FindHandler(ext, wxBITMAP_TYPE_ANY) == NULL) wxInitAllImageHandlers();

    // no handler or not an image: Coin tries the next reader (simage)
    if (!wxFileName::FileExists(name)) return FALSE;
    wxImage img;
    {
        wxLogNull nolog; // a file that is not an image is not an error here
        if (!img.LoadFile(name)) return FALSE;
    }

    const int w = img.GetWidth();
    const int h = img.GetHeight();
    const int nc = img.HasAlpha() ? 4 : 3;
    const unsigned char * rgb = img.GetData();
    const unsigned char * alpha = img.HasAlpha() ? img.GetAlpha() : NULL;
    unsigned char * buffer = new unsigned char[(size_t) w * h * nc];
    // the origin of an Inventor image is bottom-left: flip the rows
    for (int y = 0; y < h; y++) {
        const int src = (h - 1 - y) * w;
        unsigned char * dst = buffer + (size_t) y * w * nc;
        for (int x = 0; x < w; x++) {
            dst[x * nc + 0] = rgb[(src + x) * 3 + 0];
            dst[x * nc + 1] = rgb[(src + x) * 3 + 1];
            dst[x * nc + 2] = rgb[(src + x) * 3 + 2];
            if (alpha) dst[x * nc + 3] = alpha[src + x];
        }
    }
    image.setValue(SbVec2s((short) w, (short) h), nc, buffer);
    delete[] buffer;
    return TRUE;
#else
    (void) filename;
    (void) image;
    return FALSE;
#endif
}

SbBool
SoWxImageReader::readImageCB(const SbString & filename, SbImage * image, void * closure) {
    return static_cast<SoWxImageReader *>(closure)->readImage(filename, *image);
}
