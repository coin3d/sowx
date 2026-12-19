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

// Regression tests for the translation of wxWidgets events into Coin events.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "config.h" // HAVE_SOMOUSEBUTTONEVENT_BUTTON5

#include <Inventor/Wx/devices/SoWxDevice.h>
#include <Inventor/Wx/devices/SoWxKeyboard.h>
#include <Inventor/Wx/devices/SoWxMouse.h>
#include <Inventor/Wx/devices/SoWxInputFocus.h>
#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/events/SoMouseButtonEvent.h>
#include <Inventor/events/SoLocation2Event.h>

#include <vector>

#include <wx/event.h>
#include <wx/frame.h>
#include <wx/panel.h>

BOOST_AUTO_TEST_SUITE(TestSoWxDevices)

static wxKeyEvent
makeKeyEvent(wxEventType type, int keycode, bool shift = false) {
    wxKeyEvent event(type);
    event.m_keyCode = keycode;
    event.SetShiftDown(shift);
    return event;
}

BOOST_AUTO_TEST_CASE(shouldTranslateLetters) {
    SoWxKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));

    wxKeyEvent down = makeKeyEvent(wxEVT_KEY_DOWN, 'S');
    const SoEvent * ev = keyboard.translateEvent(down);
    BOOST_REQUIRE(ev != NULL);
    BOOST_REQUIRE(ev->isOfType(SoKeyboardEvent::getClassTypeId()));
    const SoKeyboardEvent * kev = static_cast<const SoKeyboardEvent *>(ev);
    BOOST_CHECK(kev->getKey() == SoKeyboardEvent::S);
    BOOST_CHECK(kev->getState() == SoButtonEvent::DOWN);
#ifndef HAVE_OIV
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 's');
#endif

    wxKeyEvent shifted = makeKeyEvent(wxEVT_KEY_DOWN, 'S', true);
    kev = static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(shifted));
    BOOST_REQUIRE(kev != NULL);
    BOOST_CHECK(kev->wasShiftDown());
#ifndef HAVE_OIV
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 'S');
#endif

    wxKeyEvent up = makeKeyEvent(wxEVT_KEY_UP, 'S');
    kev = static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(up));
    BOOST_REQUIRE(kev != NULL);
    BOOST_CHECK(kev->getState() == SoButtonEvent::UP);
}

BOOST_AUTO_TEST_CASE(shouldTranslateDigitsPunctuationAndKeypad) {
    SoWxKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));

    struct { int wx; SoKeyboardEvent::Key so; } keys[] = {
        { '7', SoKeyboardEvent::NUMBER_7 },
        { ' ', SoKeyboardEvent::SPACE },
        { ',', SoKeyboardEvent::COMMA },
        { '/', SoKeyboardEvent::SLASH },
        { WXK_NUMPAD5, SoKeyboardEvent::PAD_5 },
        { WXK_NUMPAD_ADD, SoKeyboardEvent::PAD_ADD },
        { WXK_LEFT, SoKeyboardEvent::LEFT_ARROW },
        { WXK_ESCAPE, SoKeyboardEvent::ESCAPE },
        { WXK_F5, SoKeyboardEvent::F5 },
        { WXK_CAPITAL, SoKeyboardEvent::CAPS_LOCK },
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        wxKeyEvent event = makeKeyEvent(wxEVT_KEY_DOWN, keys[i].wx);
        const SoKeyboardEvent * kev =
            static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(event));
        BOOST_REQUIRE_MESSAGE(kev != NULL, "no event for key code " << keys[i].wx);
        BOOST_CHECK_MESSAGE(kev->getKey() == keys[i].so, "wrong key for key code " << keys[i].wx);
    }
#ifndef HAVE_OIV
    wxKeyEvent escape = makeKeyEvent(wxEVT_KEY_DOWN, WXK_ESCAPE);
    const SoKeyboardEvent * kev =
        static_cast<const SoKeyboardEvent *>(keyboard.translateEvent(escape));
    BOOST_REQUIRE(kev != NULL);
    BOOST_CHECK_EQUAL(kev->getPrintableCharacter(), 0);
#endif
}

BOOST_AUTO_TEST_CASE(shouldIgnoreNonKeyEvents) {
    SoWxKeyboard keyboard;
    wxMouseEvent mouse(wxEVT_LEFT_DOWN);
    BOOST_CHECK(keyboard.translateEvent(mouse) == NULL);
    wxKeyEvent unknown = makeKeyEvent(wxEVT_KEY_DOWN, 0);
    BOOST_CHECK(keyboard.translateEvent(unknown) == NULL);
}

// The position of a key event is the one of the last mouse event received
// by the same window: wxKeyEvent::GetX()/GetY() would ask the windowing
// system for the pointer, which crashes in GDK on a Wayland compositor
// without pointer (and is not reliable on Wayland).
BOOST_AUTO_TEST_CASE(shouldTakeTheKeyPositionFromTheLastMouseEvent) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "keys");
    wxFrame * other = new wxFrame(NULL, wxID_ANY, "other");
    const double scale = frame->GetContentScaleFactor();

    SoWxMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));
    SoWxKeyboard keyboard;
    keyboard.setWindowSize(SbVec2s(100, 100));

    wxMouseEvent motion(wxEVT_MOTION);
    motion.m_x = 30;
    motion.m_y = 40;
    motion.SetEventObject(frame);
    BOOST_REQUIRE(mouse.translateEvent(motion) != NULL);

    wxKeyEvent key = makeKeyEvent(wxEVT_KEY_DOWN, 'A');
    key.SetEventObject(frame);
    const SoEvent * ev = keyboard.translateEvent(key);
    BOOST_REQUIRE(ev != NULL);
    BOOST_CHECK_EQUAL(ev->getPosition()[0], (int) (30 * scale));
    BOOST_CHECK_EQUAL(ev->getPosition()[1], 100 - (int) (40 * scale) - 1);

    // no mouse event in that window yet: the origin (upper left corner)
    key.SetEventObject(other);
    ev = keyboard.translateEvent(key);
    BOOST_REQUIRE(ev != NULL);
    BOOST_CHECK_EQUAL(ev->getPosition()[0], 0);
    BOOST_CHECK_EQUAL(ev->getPosition()[1], 100 - 1);

    frame->Destroy();
    other->Destroy();
}

static const SoMouseButtonEvent *
asButton(const SoEvent * ev) {
    if (!ev || !ev->isOfType(SoMouseButtonEvent::getClassTypeId())) return NULL;
    return static_cast<const SoMouseButtonEvent *>(ev);
}

BOOST_AUTO_TEST_CASE(shouldHonourTheKeyboardEventMask) {
    SoWxKeyboard pressonly(SoWxKeyboard::KEY_PRESS);
    wxKeyEvent down = makeKeyEvent(wxEVT_KEY_DOWN, 'A');
    wxKeyEvent up = makeKeyEvent(wxEVT_KEY_UP, 'A');
    BOOST_CHECK(pressonly.translateEvent(down) != NULL);
    BOOST_CHECK(pressonly.translateEvent(up) == NULL);
}

BOOST_AUTO_TEST_CASE(shouldTranslateMouseButtons) {
    SoWxMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    wxMouseEvent middle(wxEVT_MIDDLE_DOWN);
    const SoMouseButtonEvent * bev = asButton(mouse.translateEvent(middle));
    BOOST_REQUIRE(bev != NULL);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON3);
    BOOST_CHECK(bev->getState() == SoButtonEvent::DOWN);

    // a double click is delivered as a press
    wxMouseEvent dclick(wxEVT_LEFT_DCLICK);
    bev = asButton(mouse.translateEvent(dclick));
    BOOST_REQUIRE(bev != NULL);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON1);
    BOOST_CHECK(bev->getState() == SoButtonEvent::DOWN);

    wxMouseEvent up(wxEVT_RIGHT_UP);
    bev = asButton(mouse.translateEvent(up));
    BOOST_REQUIRE(bev != NULL);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON2);
    BOOST_CHECK(bev->getState() == SoButtonEvent::UP);
}

BOOST_AUTO_TEST_CASE(shouldTranslateMotionAndPosition) {
    SoWxMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    wxMouseEvent motion(wxEVT_MOTION);
    motion.m_x = 10;
    motion.m_y = 20;
    const SoEvent * ev = mouse.translateEvent(motion);
    BOOST_REQUIRE(ev != NULL);
    BOOST_CHECK(ev->isOfType(SoLocation2Event::getClassTypeId()));
    // Coin's origin is the lower left corner
    const SbVec2s pos = ev->getPosition();
    BOOST_CHECK_EQUAL(pos[0], 10);
    BOOST_CHECK_EQUAL(pos[1], 100 - 20 - 1);
}

#ifdef HAVE_SOMOUSEBUTTONEVENT_BUTTON5
BOOST_AUTO_TEST_CASE(shouldTranslateOnlyVerticalWheel) {
    SoWxMouse mouse;
    mouse.setWindowSize(SbVec2s(100, 100));

    wxMouseEvent wheelup(wxEVT_MOUSEWHEEL);
    wheelup.m_wheelRotation = 120;
    wheelup.m_wheelDelta = 120;
    const SoMouseButtonEvent * bev = asButton(mouse.translateEvent(wheelup));
    BOOST_REQUIRE(bev != NULL);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON4);

    wxMouseEvent wheeldown(wxEVT_MOUSEWHEEL);
    wheeldown.m_wheelRotation = -120;
    wheeldown.m_wheelDelta = 120;
    bev = asButton(mouse.translateEvent(wheeldown));
    BOOST_REQUIRE(bev != NULL);
    BOOST_CHECK(bev->getButton() == SoMouseButtonEvent::BUTTON5);

    wxMouseEvent horizontal(wxEVT_MOUSEWHEEL);
    horizontal.m_wheelRotation = 120;
    horizontal.m_wheelDelta = 120;
    horizontal.m_wheelAxis = wxMOUSE_WHEEL_HORIZONTAL;
    BOOST_CHECK(mouse.translateEvent(horizontal) == NULL);
}
#endif // HAVE_SOMOUSEBUTTONEVENT_BUTTON5

// A device made by the application dispatches the events to the handlers
// registered with addEventHandler() through invokeHandlers().
namespace {
    class MyDevice : public SoWxDevice {
    public:
        void enable(wxWindow * w, SoWxEventHandler * h, void * c) override {
            this->addEventHandler(w, h, c);
        }
        void disable(wxWindow * w, SoWxEventHandler * h, void * c) override {
            this->removeEventHandler(w, h, c);
        }
        const SoEvent * translateEvent(wxEvent &) override { return NULL; }
        void dispatch(wxEvent & event) { this->invokeHandlers(event); }
    };

    std::vector<int> received;
    wxWindow * receivedWindow = NULL;

    void
    handler(wxWindow * w, void * closure, wxEvent & event, bool *)
    {
        received.push_back(static_cast<int>(event.GetEventType() == wxEVT_KEY_DOWN) +
                           *static_cast<int *>(closure));
        receivedWindow = w;
    }
}

BOOST_AUTO_TEST_CASE(shouldInvokeTheRegisteredHandlers) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "device");
    MyDevice device;
    int first = 0, second = 1000;
    device.enable(frame, handler, &first);
    device.enable(frame, handler, &second);
    wxKeyEvent down = makeKeyEvent(wxEVT_KEY_DOWN, 'A');
    device.dispatch(down);
    BOOST_REQUIRE_EQUAL(received.size(), 2u);
    BOOST_CHECK_EQUAL(received[0], 1);
    BOOST_CHECK_EQUAL(received[1], 1001);
    BOOST_CHECK(receivedWindow == frame);

    device.disable(frame, handler, &second);
    received.clear();
    wxKeyEvent up = makeKeyEvent(wxEVT_KEY_UP, 'A');
    device.dispatch(up);
    BOOST_REQUIRE_EQUAL(received.size(), 1u);
    BOOST_CHECK_EQUAL(received[0], 0);
    device.disable(frame, handler, &first);
    frame->Destroy();
}

namespace {

struct Delivered {
    SoWxDevice * device;
    int events;
    int translated;
    wxWindow * window;
};

void
countHandler(wxWindow * w, void * closure, wxEvent & event, bool *) {
    Delivered * d = static_cast<Delivered *>(closure);
    ++d->events;
    if (d->device->translateEvent(event)) ++d->translated;
    d->window = w;
}

// what the window system does: an event received by window
template <class E>
void
send(wxWindow * window, E event) {
    event.SetEventObject(window);
    window->GetEventHandler()->ProcessEvent(event);
}

} // namespace

// The devices enabled on a window of the application receive its events;
// disable() with a NULL handler (as SoWxRenderArea::unregisterDevice())
// removes all the handlers of the window.
BOOST_AUTO_TEST_CASE(keyboardAndMouseDeliverTheEventsOfAWindow) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "devices");
    wxPanel * panel = new wxPanel(frame);

    SoWxKeyboard keyboard;
    Delivered keys = { &keyboard, 0, 0, NULL };
    keyboard.enable(panel, countHandler, &keys);
    send(panel, makeKeyEvent(wxEVT_KEY_DOWN, 'A'));
    send(panel, makeKeyEvent(wxEVT_KEY_UP, 'A'));
    BOOST_CHECK_EQUAL(keys.events, 2);
    BOOST_CHECK_EQUAL(keys.translated, 2);
    BOOST_CHECK(keys.window == panel);
    keyboard.disable(panel, NULL, NULL);
    send(panel, makeKeyEvent(wxEVT_KEY_DOWN, 'A'));
    BOOST_CHECK_EQUAL(keys.events, 2);

    SoWxMouse mouse;
    Delivered clicks = { &mouse, 0, 0, NULL };
    mouse.enable(panel, countHandler, &clicks);
    wxMouseEvent down(wxEVT_LEFT_DOWN);
    down.m_leftDown = true;
    send(panel, down);
    BOOST_CHECK_EQUAL(clicks.events, 1);
    BOOST_CHECK_EQUAL(clicks.translated, 1);
    mouse.disable(panel, countHandler, &clicks);
    send(panel, down);
    BOOST_CHECK_EQUAL(clicks.events, 1);

    frame->Destroy();
}

// A GL area of SoWx delivers its mouse and key events to its component
// itself: the devices must not deliver them a second time.
BOOST_AUTO_TEST_CASE(keyboardDoesNotBindAGLArea) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "devices");
    const int attributes[] = {WX_GL_RGBA, WX_GL_DOUBLEBUFFER, 0};
    SoWxGLArea * area = new SoWxGLArea(frame, SoWxGLArea::GLFormat(attributes, attributes + 3));
    SoWxKeyboard keyboard;
    Delivered keys = { &keyboard, 0, 0, NULL };
    keyboard.enable(area, countHandler, &keys);
    send(area, makeKeyEvent(wxEVT_KEY_DOWN, 'A'));
    BOOST_CHECK_EQUAL(keys.events, 0);
    keyboard.disable(area, NULL, NULL);
    frame->Destroy();
}

// The pointer entering and leaving a window: no Coin event, the handlers
// get the wxWidgets event; only the events of the mask.
BOOST_AUTO_TEST_CASE(inputFocusDeliversEnterAndLeave) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "devices");
    wxPanel * panel = new wxPanel(frame);

    SoWxInputFocus all;
    Delivered both = { &all, 0, 0, NULL };
    all.enable(panel, countHandler, &both);
    send(panel, wxMouseEvent(wxEVT_ENTER_WINDOW));
    send(panel, wxMouseEvent(wxEVT_LEAVE_WINDOW));
    BOOST_CHECK_EQUAL(both.events, 2);
    BOOST_CHECK_EQUAL(both.translated, 0);
    all.disable(panel, NULL, NULL);

    SoWxInputFocus enter(SoWxInputFocus::ENTER_WINDOW);
    Delivered entered = { &enter, 0, 0, NULL };
    enter.enable(panel, countHandler, &entered);
    send(panel, wxMouseEvent(wxEVT_ENTER_WINDOW));
    send(panel, wxMouseEvent(wxEVT_LEAVE_WINDOW));
    BOOST_CHECK_EQUAL(entered.events, 1);
    enter.disable(panel, countHandler, &entered);

    frame->Destroy();
}

// A destroyed window is forgotten: disable() afterwards does not touch it.
BOOST_AUTO_TEST_CASE(disableAfterTheWindowIsDestroyed) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "devices");
    wxPanel * panel = new wxPanel(frame);
    SoWxKeyboard keyboard;
    Delivered keys = { &keyboard, 0, 0, NULL };
    keyboard.enable(panel, countHandler, &keys);
    panel->Destroy();
    keyboard.disable(panel, NULL, NULL);
    frame->Destroy();
}

BOOST_AUTO_TEST_SUITE_END()
