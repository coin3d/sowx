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

#include "Inventor/Wx/widgets/SoWxThumbWheel.h"
#include "Inventor/Wx/widgets/WheelEvents.h"

#include <wx/frame.h>

#include <string>

namespace {

const wxSize HORIZONTAL_SIZE(122, 24);
const wxSize VERTICAL_SIZE(24, 122);

// Records the wheel events sent by a thumbwheel.
struct EventRecorder {
    std::string events;
    void pressed(wxCommandEvent &) { events += "P"; }
    void moved(wxCommandEvent &) { events += "M"; }
    void released(wxCommandEvent &) { events += "R"; }
};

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

BOOST_AUTO_TEST_SUITE_END()
