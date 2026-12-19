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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/widgets/SoWxGLArea.h"

BOOST_AUTO_TEST_SUITE(TestSoWxGLArea)

BOOST_AUTO_TEST_CASE(shouldFailIf_isGLFeatureAvailable_Empty) {
    SoWxGLArea::GLFormat format;
    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format,
                                                  WX_GL_DOUBLEBUFFER));
    format.push_back(0);
    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format,
                                                  WX_GL_DOUBLEBUFFER));
}

BOOST_AUTO_TEST_CASE(isGLFeatureAvailable) {
    SoWxGLArea::GLFormat format;
    format.push_back(WX_GL_DOUBLEBUFFER);
    format.push_back(0);
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format,
                                     WX_GL_DOUBLEBUFFER));

    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format,
                                                WX_GL_STEREO));
}

BOOST_AUTO_TEST_CASE(shouldFindFormatWithParameter) {
    SoWxGLArea::GLFormat format;
    format.push_back(WX_GL_DOUBLEBUFFER);
    format.push_back(WX_GL_BUFFER_SIZE);
    // Wrong I'm adding GL_STEREO as parameter for format BUFFER_SIZE
    // this is just for checking that does not confuse format with parameters
    format.push_back(WX_GL_STEREO);
    format.push_back(0);
    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format,
                                                  WX_GL_STEREO));
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format,
                                                  WX_GL_DOUBLEBUFFER));
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format,
                                                  WX_GL_BUFFER_SIZE));
}

// The converted format is a 0-terminated list of attributes, each
// non-boolean attribute followed by its value.
BOOST_AUTO_TEST_CASE(shouldConvertEmptyAttributes) {
    SoWxGLArea::GLFormat format;
    BOOST_CHECK(ConvertWXAttrsWxGLFormat(NULL, format));
    BOOST_REQUIRE_EQUAL(format.size(), 1u);
    BOOST_CHECK_EQUAL(format[0], 0);

    int gl_attr[] = {0};
    BOOST_CHECK(ConvertWXAttrsWxGLFormat(gl_attr, format));
    BOOST_REQUIRE_EQUAL(format.size(), 1u);
    BOOST_CHECK_EQUAL(format[0], 0);
}

BOOST_AUTO_TEST_CASE(shouldConvertAttributes) {
    int gl_attr[] = {WX_GL_RGBA, WX_GL_DEPTH_SIZE, 24, WX_GL_DOUBLEBUFFER,
                     WX_GL_STENCIL_SIZE, 8, 0};
    SoWxGLArea::GLFormat format;
    BOOST_CHECK(ConvertWXAttrsWxGLFormat(gl_attr, format));

    const int expected[] = {WX_GL_RGBA, WX_GL_DEPTH_SIZE, 24, WX_GL_DOUBLEBUFFER,
                            WX_GL_STENCIL_SIZE, 8, 0};
    BOOST_CHECK_EQUAL_COLLECTIONS(format.begin(), format.end(),
                                  expected, expected + sizeof(expected) / sizeof(expected[0]));

    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format, WX_GL_RGBA));
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format, WX_GL_DEPTH_SIZE));
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format, WX_GL_DOUBLEBUFFER));
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format, WX_GL_STENCIL_SIZE));
    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format, WX_GL_STEREO));
}

BOOST_AUTO_TEST_CASE(areEqualIgnoresTheOrder) {
    const int a[] = {WX_GL_DOUBLEBUFFER, WX_GL_DEPTH_SIZE, 24, WX_GL_RGBA, 0};
    const int b[] = {WX_GL_RGBA, WX_GL_DEPTH_SIZE, 24, WX_GL_DOUBLEBUFFER, 0};
    const int c[] = {WX_GL_RGBA, WX_GL_DEPTH_SIZE, 16, WX_GL_DOUBLEBUFFER, 0};
    const SoWxGLArea::GLFormat fa(a, a + 5), fb(b, b + 5), fc(c, c + 5);
    BOOST_CHECK(SoWxGLArea::areEqual(fa, fb));
    BOOST_CHECK(!SoWxGLArea::areEqual(fa, fc));
    BOOST_CHECK(!SoWxGLArea::areEqual(fa, SoWxGLArea::GLFormat(1, 0)));
}

BOOST_AUTO_TEST_CASE(setGLFeatureAddsAndRemoves) {
    const int a[] = {WX_GL_DEPTH_SIZE, 24, WX_GL_RGBA, 0};
    SoWxGLArea::GLFormat format(a, a + 4);

    SoWxGLArea::setGLFeature(format, WX_GL_DOUBLEBUFFER, true);
    BOOST_CHECK(SoWxGLArea::isGLFeatureAvailable(format, WX_GL_DOUBLEBUFFER));
    BOOST_CHECK_EQUAL(format.back(), 0);

    SoWxGLArea::setGLFeature(format, WX_GL_DOUBLEBUFFER, false);
    BOOST_CHECK(!SoWxGLArea::isGLFeatureAvailable(format, WX_GL_DOUBLEBUFFER));
    BOOST_CHECK_EQUAL_COLLECTIONS(format.begin(), format.end(), a, a + 4);

    // a feature with a value is stored once, with its value
    SoWxGLArea::setGLFeature(format, WX_GL_STENCIL_SIZE, true, 8);
    SoWxGLArea::setGLFeature(format, WX_GL_STENCIL_SIZE, true, 8);
    const int expected[] = {WX_GL_DEPTH_SIZE, 24, WX_GL_RGBA, WX_GL_STENCIL_SIZE, 8, 0};
    BOOST_CHECK_EQUAL_COLLECTIONS(format.begin(), format.end(), expected, expected + 6);

    // an empty format
    SoWxGLArea::GLFormat empty;
    SoWxGLArea::setGLFeature(empty, WX_GL_STEREO, false);
    BOOST_REQUIRE_EQUAL(empty.size(), 1u);
    BOOST_CHECK_EQUAL(empty[0], 0);
}

BOOST_AUTO_TEST_CASE(shouldRejectUnsupportedAttributes) {
    int gl_attr[] = {WX_GL_RGBA, WX_GL_BUFFER_SIZE, 32, 0};
    SoWxGLArea::GLFormat format;
    BOOST_CHECK(!ConvertWXAttrsWxGLFormat(gl_attr, format));

    int zero_value[] = {WX_GL_DEPTH_SIZE, 0, 0};
    BOOST_CHECK(!ConvertWXAttrsWxGLFormat(zero_value, format));
}

BOOST_AUTO_TEST_SUITE_END()
