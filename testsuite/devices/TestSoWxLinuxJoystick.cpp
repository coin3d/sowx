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

// SoWxLinuxJoystick reads the events of a FIFO that stands for the device
// file of the Linux joystick driver.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include <Inventor/Wx/devices/SoWxLinuxJoystick.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>
#include <Inventor/SoDB.h>

#include <wx/app.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/utils.h>

#include <cmath>
#include <cstdlib>
#include <string>

#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/stat.h>
#include <unistd.h>

BOOST_AUTO_TEST_SUITE(TestSoWxLinuxJoystick)

namespace {

struct Received {
    SoWxLinuxJoystick * joystick;
    bool motion;
    SbVec3f translation;
    bool button;
    int buttonid;
    int state;
};

void
handler(wxWindow *, void * closure, wxEvent & event, bool *) {
    Received * r = static_cast<Received *>(closure);
    const SoEvent * ev = r->joystick->translateEvent(event);
    if (!ev) return;
    if (ev->isOfType(SoMotion3Event::getClassTypeId())) {
        r->motion = true;
        r->translation = static_cast<const SoMotion3Event *>(ev)->getTranslation();
    } else if (ev->isOfType(SoSpaceballButtonEvent::getClassTypeId())) {
        const SoSpaceballButtonEvent * b = static_cast<const SoSpaceballButtonEvent *>(ev);
        r->button = true;
        r->buttonid = b->getButton();
        r->state = b->getState();
    }
}

void
writeEvent(int fd, unsigned char type, unsigned char number, short value) {
    struct js_event e;
    e.time = 0;
    e.type = type;
    e.number = number;
    e.value = value;
    BOOST_REQUIRE_EQUAL(::write(fd, &e, sizeof(e)), (ssize_t) sizeof(e));
}

} // namespace

BOOST_AUTO_TEST_CASE(readsAxesAndButtonsOfTheDevice) {
    char dir[] = "/tmp/sowx-joystickXXXXXX";
    BOOST_REQUIRE(::mkdtemp(dir) != NULL);
    const std::string path = std::string(dir) + "/js0";
    BOOST_REQUIRE_EQUAL(::mkfifo(path.c_str(), 0600), 0);
    ::setenv("SOWX_LINUX_JOYSTICK_DEVICE", path.c_str(), 1);

    BOOST_CHECK(SoWxLinuxJoystick::exists());

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "joystick");
    SoWxLinuxJoystick * joystick = new SoWxLinuxJoystick;
    Received received = { joystick, false, SbVec3f(0, 0, 0), false, -1, -1 };
    joystick->enable(frame, &handler, &received);

    const int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK);
    BOOST_REQUIRE(fd >= 0);
    writeEvent(fd, JS_EVENT_AXIS, 0, 32767);
    writeEvent(fd, JS_EVENT_BUTTON, 1, 1);

    for (int i = 0; i < 200 && !(received.motion && received.button); i++) {
        wxTheApp->Yield(true);
        wxMilliSleep(10);
    }

    BOOST_CHECK(received.motion);
    BOOST_CHECK_CLOSE(received.translation[0], 0.05f, 1e-3f);
    BOOST_CHECK(received.button);
    BOOST_CHECK_EQUAL(received.buttonid, (int) SoSpaceballButtonEvent::BUTTON2);
    BOOST_CHECK_EQUAL(received.state, (int) SoButtonEvent::DOWN);
    BOOST_CHECK_CLOSE(joystick->getAxisValue(0), 1.0f, 1e-3f);
    BOOST_CHECK(joystick->getButtonValue(1));

    joystick->disable(frame, NULL, NULL);
    ::close(fd);
    delete joystick;
    frame->Destroy();
    ::unsetenv("SOWX_LINUX_JOYSTICK_DEVICE");
    ::unlink(path.c_str());
    ::rmdir(dir);
}

namespace {

// the calls of a handler: how many, and the widgets it was given
struct Calls {
    int count;
    wxWindow * widget;
    wxObject * object;
};

void
countingHandler(wxWindow * widget, void * closure, wxEvent & event, bool *) {
    Calls * calls = static_cast<Calls *>(closure);
    ++calls->count;
    calls->widget = widget;
    calls->object = event.GetEventObject();
}

} // namespace

// Regression: a widget destroyed while the joystick is enabled on it (a GL
// area replaced by setDoubleBuffer(), a window closed by the application)
// must drop out: its handler is not called any more, and the events are
// not sent with the destroyed widget as event object.
BOOST_AUTO_TEST_CASE(dropsTheHandlersOfADestroyedWidget) {
    char dir[] = "/tmp/sowx-joystickXXXXXX";
    BOOST_REQUIRE(::mkdtemp(dir) != NULL);
    const std::string path = std::string(dir) + "/js0";
    BOOST_REQUIRE_EQUAL(::mkfifo(path.c_str(), 0600), 0);
    ::setenv("SOWX_LINUX_JOYSTICK_DEVICE", path.c_str(), 1);

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "joystick");
    wxPanel * gone = new wxPanel(frame);
    wxPanel * alive = new wxPanel(frame);
    SoWxLinuxJoystick * joystick = new SoWxLinuxJoystick;
    Calls goneCalls = { 0, NULL, NULL };
    Calls aliveCalls = { 0, NULL, NULL };
    // the destroyed widget first: it was the one the events were sent with
    joystick->enable(gone, &countingHandler, &goneCalls);
    joystick->enable(alive, &countingHandler, &aliveCalls);
    delete gone;   // wxEVT_DESTROY now

    const int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK);
    BOOST_REQUIRE(fd >= 0);
    writeEvent(fd, JS_EVENT_BUTTON, 0, 1);
    for (int i = 0; i < 200 && aliveCalls.count == 0; i++) {
        wxTheApp->Yield(true);
        wxMilliSleep(10);
    }

    BOOST_CHECK_EQUAL(goneCalls.count, 0);
    BOOST_CHECK_EQUAL(aliveCalls.count, 1);
    BOOST_CHECK(aliveCalls.widget == alive);
    BOOST_CHECK(aliveCalls.object == alive);

    // disabling the destroyed widget afterwards is harmless
    joystick->disable(gone, NULL, NULL);
    joystick->disable(alive, NULL, NULL);
    ::close(fd);
    delete joystick;
    frame->Destroy();
    ::unsetenv("SOWX_LINUX_JOYSTICK_DEVICE");
    ::unlink(path.c_str());
    ::rmdir(dir);
}

BOOST_AUTO_TEST_SUITE_END()
