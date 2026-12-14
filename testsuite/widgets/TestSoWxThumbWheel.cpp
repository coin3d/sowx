/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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

#include <wx/bitmap.h>
#include <wx/event.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <wx/panel.h>

#include <string>

#include "Inventor/Wx/SoWxBasic.h"
#include "Inventor/Wx/widgets/SoAnyThumbWheel.h"

#include "Inventor/Wx/widgets/SoWxThumbWheel.h"
#include "Inventor/Wx/widgets/WheelEvents.h"

// The pixmaps of the wheel are private: the tests look at them through
// this friend (redefining "private" breaks the link with MSVC, which
// mangles the access level into the symbol names).
struct SoWxThumbWheelTestAccess {
    static void initWheel(SoWxThumbWheel * wheel, int diameter, int width) {
        wheel->initWheel(diameter, width);
    }
    static int numPixmaps(const SoWxThumbWheel * wheel) { return wheel->numPixmaps; }
    static wxBitmap ** pixmaps(const SoWxThumbWheel * wheel) { return wheel->pixmaps; }
};

namespace {

const wxSize HORIZONTAL_SIZE(122, 24);
const wxSize VERTICAL_SIZE(24, 122);
// The size of the wheel (diameter x width) used to build the pixmaps
const int PIXMAP_LENGTH = 116;
const int PIXMAP_THICKNESS = 12;

// Records the wheel events sent by a thumbwheel.
struct EventRecorder {
    std::string events;
    void pressed(wxCommandEvent &) { events += "P"; }
    void moved(wxCommandEvent &) { events += "M"; }
    void released(wxCommandEvent &) { events += "R"; }
};


// The value of a wheel after a step of the mouse wheel over it, on the
// given axis (rotation > 0: up, or right).
float
valueAfterScroll(SoWxThumbWheel::Orientation orientation, int axis, int rotation) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * wheel = new SoWxThumbWheel(orientation, frame);
    wheel->SetSize(orientation == SoWxThumbWheel::Horizontal ? HORIZONTAL_SIZE : VERTICAL_SIZE);
    wxMouseEvent event(wxEVT_MOUSEWHEEL);
    event.SetEventObject(wheel);
    event.m_wheelDelta = 120;
    event.m_wheelRotation = rotation * 120;
    event.m_wheelAxis = static_cast<wxMouseWheelAxis>(axis);
    wheel->GetEventHandler()->ProcessEvent(event);
    const float value = wheel->value();
    frame->Destroy();
    return value;
}

}

BOOST_AUTO_TEST_SUITE(TestSoWxThumbWheel)

BOOST_AUTO_TEST_CASE(shouldHaveTheSizeOfItsOrientation) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * horizontal = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, frame);
    SoWxThumbWheel * vertical = new SoWxThumbWheel(SoWxThumbWheel::Vertical, frame);
    BOOST_CHECK(horizontal->sizeHint() == HORIZONTAL_SIZE);
    BOOST_CHECK(horizontal->GetMinSize() == HORIZONTAL_SIZE);
    BOOST_CHECK(vertical->sizeHint() == VERTICAL_SIZE);
    BOOST_CHECK(vertical->GetMinSize() == VERTICAL_SIZE);
    frame->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldFollowTheOrientationChange) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    // vertical by default, as in SoQt
    SoWxThumbWheel * wheel = new SoWxThumbWheel(frame);
    BOOST_CHECK(wheel->orientation() == SoWxThumbWheel::Vertical);
    BOOST_CHECK(wheel->sizeHint() == VERTICAL_SIZE);
    wheel->setOrientation(SoWxThumbWheel::Horizontal);
    BOOST_CHECK(wheel->orientation() == SoWxThumbWheel::Horizontal);
    BOOST_CHECK(wheel->sizeHint() == HORIZONTAL_SIZE);
    BOOST_CHECK(wheel->GetMinSize() == HORIZONTAL_SIZE);
    BOOST_CHECK(wheel->GetMaxSize() == HORIZONTAL_SIZE);
    frame->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldKeepValueAndBoundaryHandling) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, frame);
    wheel->setValue(1.5f);
    BOOST_CHECK_EQUAL(wheel->value(), 1.5f);
    const SoWxThumbWheel::boundaryHandling handlings[] = {
        SoWxThumbWheel::CLAMP, SoWxThumbWheel::MODULATE, SoWxThumbWheel::ACCUMULATE };
    for (int i = 0; i < 3; ++i) {
        wheel->setRangeBoundaryHandling(handlings[i]);
        BOOST_CHECK(wheel->getRangeBoundaryHandling() == handlings[i]);
    }
    wheel->setEnabled(false);
    BOOST_CHECK(!wheel->isEnabled());
    wheel->setEnabled(true);
    BOOST_CHECK(wheel->isEnabled());
    frame->Destroy();
}

// A step of the mouse wheel turns the thumbwheel as a complete
// press / move / release interaction (the viewers start and finish their
// interaction on press and release).
BOOST_AUTO_TEST_CASE(shouldTurnWithTheMouseWheel) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, frame);
    wheel->SetSize(HORIZONTAL_SIZE);
    EventRecorder recorder;
    wheel->Bind(SO_WX_MOUSE_WHEEL_PRESSED, &EventRecorder::pressed, &recorder);
    wheel->Bind(SO_WX_MOUSE_WHEEL_MOVED, &EventRecorder::moved, &recorder);
    wheel->Bind(SO_WX_MOUSE_WHEEL_RELEASED, &EventRecorder::released, &recorder);

    const float before = wheel->value();
    wxMouseEvent event(wxEVT_MOUSEWHEEL);
    event.SetEventObject(wheel);
    event.m_wheelDelta = 120;
    event.m_wheelRotation = 120;
    wheel->GetEventHandler()->ProcessEvent(event);
    BOOST_CHECK_EQUAL(recorder.events, "PMR");
    BOOST_CHECK(wheel->value() != before);

    // no rotation: nothing happens
    recorder.events.clear();
    event.m_wheelRotation = 0;
    wheel->GetEventHandler()->ProcessEvent(event);
    BOOST_CHECK_EQUAL(recorder.events, "");

    // a disabled wheel does not turn
    wheel->setEnabled(false);
    event.m_wheelRotation = 120;
    wheel->GetEventHandler()->ProcessEvent(event);
    BOOST_CHECK_EQUAL(recorder.events, "");
    frame->Destroy();
}

// A common mouse has only the vertical scroll: it turns the horizontal
// wheels too (RotY of the examiner viewer), up increasing the value.
BOOST_AUTO_TEST_CASE(shouldTurnEveryWheelWithTheVerticalScroll) {
    BOOST_CHECK_GT(valueAfterScroll(SoWxThumbWheel::Vertical, wxMOUSE_WHEEL_VERTICAL, 1), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoWxThumbWheel::Vertical, wxMOUSE_WHEEL_VERTICAL, -1), 0.0f);
    BOOST_CHECK_GT(valueAfterScroll(SoWxThumbWheel::Horizontal, wxMOUSE_WHEEL_VERTICAL, 1), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoWxThumbWheel::Horizontal, wxMOUSE_WHEEL_VERTICAL, -1), 0.0f);
}

// The horizontal scroll turns a horizontal wheel, right increasing it, and
// leaves the vertical wheels alone.
BOOST_AUTO_TEST_CASE(shouldTurnOnlyHorizontalWheelsWithTheHorizontalScroll) {
    BOOST_CHECK_GT(valueAfterScroll(SoWxThumbWheel::Horizontal, wxMOUSE_WHEEL_HORIZONTAL, 1), 0.0f);
    BOOST_CHECK_LT(valueAfterScroll(SoWxThumbWheel::Horizontal, wxMOUSE_WHEEL_HORIZONTAL, -1), 0.0f);
    BOOST_CHECK_EQUAL(valueAfterScroll(SoWxThumbWheel::Vertical, wxMOUSE_WHEEL_HORIZONTAL, 1), 0.0f);
}

// The pixmaps of the wheel are opaque gray: any other color would draw
// the wheel with a wrong color.
BOOST_AUTO_TEST_CASE(shouldDrawOpaqueGrayPixels) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, frame);
    SoWxThumbWheelTestAccess::initWheel(wheel, PIXMAP_LENGTH, PIXMAP_THICKNESS);
    BOOST_REQUIRE(SoWxThumbWheelTestAccess::numPixmaps(wheel) > 0);
    BOOST_REQUIRE(SoWxThumbWheelTestAccess::pixmaps(wheel) != NULL);
    wxImage image = SoWxThumbWheelTestAccess::pixmaps(wheel)[0]->ConvertToImage();
    BOOST_REQUIRE(image.IsOk());
    BOOST_CHECK(!image.HasAlpha());
    BOOST_CHECK_EQUAL(image.GetWidth(), PIXMAP_LENGTH);
    BOOST_CHECK_EQUAL(image.GetHeight(), PIXMAP_THICKNESS);
    const unsigned char * data = image.GetData();
    int wrong = 0;
    bool anylight = false;
    for (int i = 0; i < image.GetWidth() * image.GetHeight(); i++) {
        const unsigned char * px = data + i * 3;
        if (px[0] != px[1] || px[1] != px[2]) wrong++;
        if (px[0] > 128) anylight = true;
    }
    BOOST_CHECK_EQUAL(wrong, 0);
    BOOST_CHECK(anylight);
    frame->Destroy();
}

BOOST_AUTO_TEST_CASE(shouldRebuildThePixmapsWhenTheOrientationChanges) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "thumbwheel");
    SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, frame);
    SoWxThumbWheelTestAccess::initWheel(wheel, PIXMAP_LENGTH, PIXMAP_THICKNESS);
    BOOST_REQUIRE(SoWxThumbWheelTestAccess::pixmaps(wheel) != NULL);
    BOOST_CHECK_EQUAL(SoWxThumbWheelTestAccess::pixmaps(wheel)[0]->GetWidth(), PIXMAP_LENGTH);
    BOOST_CHECK_EQUAL(SoWxThumbWheelTestAccess::pixmaps(wheel)[0]->GetHeight(), PIXMAP_THICKNESS);
    wheel->setOrientation(SoWxThumbWheel::Vertical);
    BOOST_CHECK(SoWxThumbWheelTestAccess::pixmaps(wheel) == NULL);
    SoWxThumbWheelTestAccess::initWheel(wheel, PIXMAP_LENGTH, PIXMAP_THICKNESS);
    BOOST_REQUIRE(SoWxThumbWheelTestAccess::pixmaps(wheel) != NULL);
    BOOST_CHECK_EQUAL(SoWxThumbWheelTestAccess::pixmaps(wheel)[0]->GetWidth(), PIXMAP_THICKNESS);
    BOOST_CHECK_EQUAL(SoWxThumbWheelTestAccess::pixmaps(wheel)[0]->GetHeight(), PIXMAP_LENGTH);
    frame->Destroy();
}

BOOST_AUTO_TEST_SUITE_END()
