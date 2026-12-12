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
#include "Inventor/Wx/devices/SoWxKeyboardP.h"

#include <wx/defs.h>

BOOST_AUTO_TEST_SUITE(TestSoWxKeyboardP)

// SbDictKeyType is a Coin typedef: SGI Open Inventor uses unsigned long keys.
#ifdef HAVE_OIV
typedef unsigned long SbDictKeyType;
#endif

static int counter = 0;
void myData(SbDictKeyType , void * ) {
    ++counter ;
}

BOOST_AUTO_TEST_CASE(keyMapTest) {
    BOOST_CHECK_EQUAL(0,counter);
    SoWxKeyboardP::make_translation_table();
    SoWxKeyboardP::translatetable->applyToAll(myData);
    BOOST_CHECK(counter>0);

}

// The table maps wxWidgets key codes (not modifier flags).
BOOST_AUTO_TEST_CASE(keyMapLookup) {
    SoWxKeyboardP::make_translation_table();
    struct { int code; SoKeyboardEvent::Key key; char printable; } keys[] = {
        { WXK_F1, SoKeyboardEvent::F1, 0 },
        { WXK_F12, SoKeyboardEvent::F12, 0 },
        { WXK_SHIFT, SoKeyboardEvent::LEFT_SHIFT, 0 },
        { WXK_CONTROL, SoKeyboardEvent::LEFT_CONTROL, 0 },
        { 'A', SoKeyboardEvent::A, 'a' },
        { 'Z', SoKeyboardEvent::Z, 'z' },
        { '9', SoKeyboardEvent::NUMBER_9, '9' },
        { WXK_NUMPAD7, SoKeyboardEvent::PAD_7, '7' },
        { WXK_ESCAPE, SoKeyboardEvent::ESCAPE, 0 },
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        void * found = NULL;
        BOOST_REQUIRE_MESSAGE(SoWxKeyboardP::translatetable->find(keys[i].code, found),
                              "key code " << keys[i].code << " not in the table");
        const SoWxKeyboardP::key1map * map = static_cast<const SoWxKeyboardP::key1map *>(found);
        BOOST_CHECK(map->to == keys[i].key);
        BOOST_CHECK_EQUAL(map->printable, keys[i].printable);
    }

    // not a key code
    void * found = NULL;
    BOOST_CHECK(!SoWxKeyboardP::translatetable->find(0x12345, found));
}

BOOST_AUTO_TEST_SUITE_END()
