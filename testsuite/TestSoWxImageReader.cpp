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

// SoWxImageReader: Coin reads the images with the handlers of wxWidgets.

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxImageReader.h"

#include <Inventor/SbLinear.h>
#ifndef HAVE_OIV
#include <Inventor/SbImage.h> // Coin only: SGI Open Inventor has no SbImage
#endif

#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/image.h>

// SoWx (and its image reader) is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxImageReader)

// The reader is installed with SbImage::addReadImageCB(), Coin only (SGI
// Open Inventor has no SbImage).
#ifndef HAVE_OIV

BOOST_AUTO_TEST_CASE(readsAPngBottomUp) {
    if (!wxImage::FindHandler(wxBITMAP_TYPE_PNG)) wxImage::AddHandler(new wxPNGHandler);
    // top row red, bottom row blue
    wxImage png(2, 2);
    png.SetRGB(0, 0, 255, 0, 0);
    png.SetRGB(1, 0, 255, 0, 0);
    png.SetRGB(0, 1, 0, 0, 255);
    png.SetRGB(1, 1, 0, 0, 255);
    const wxString dir = wxFileName::CreateTempFileName("sowx-image");
    wxRemoveFile(dir);
    BOOST_REQUIRE(wxMkdir(dir));
    const wxString path = dir + wxFileName::GetPathSeparator() + "image.png";
    BOOST_REQUIRE(png.SaveFile(path, wxBITMAP_TYPE_PNG));

    SbImage image;
    BOOST_REQUIRE(image.readFile(SbString(path.utf8_str())));
    SbVec2s size;
    int nc = 0;
    const unsigned char * bytes = image.getValue(size, nc);
    BOOST_REQUIRE(bytes != NULL);
    BOOST_CHECK(size == SbVec2s(2, 2));
    BOOST_CHECK_EQUAL(nc, 3);
    // row 0 of an SbImage is the bottom row: blue
    BOOST_CHECK_EQUAL((int) bytes[0], 0);
    BOOST_CHECK_EQUAL((int) bytes[2], 255);
    // row 1 is the top row: red
    BOOST_CHECK_EQUAL((int) bytes[2 * nc + 0], 255);
    BOOST_CHECK_EQUAL((int) bytes[2 * nc + 2], 0);

    SbImage missing;
    BOOST_CHECK(!missing.readFile(SbString((dir + "/missing.png").utf8_str())));

    // the reader itself (Coin may also read PNG with simage)
    SoWxImageReader reader;
    SbImage direct;
    BOOST_REQUIRE(reader.readImage(SbString(path.utf8_str()), direct));
    bytes = direct.getValue(size, nc);
    BOOST_CHECK(size == SbVec2s(2, 2));
    BOOST_CHECK_EQUAL(nc, 3);
    BOOST_CHECK_EQUAL((int) bytes[2], 255);
    BOOST_CHECK_EQUAL((int) bytes[2 * nc + 0], 255);
    BOOST_CHECK(!reader.readImage(SbString((dir + "/missing.png").utf8_str()), direct));

    wxRemoveFile(path);
    wxRmdir(dir);
}

#endif // HAVE_OIV

BOOST_AUTO_TEST_SUITE_END()
