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

// A joystick of the Linux joystick driver (linux/joystick.h): the device
// file is read without blocking by a timer, every 10 ms.

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <Inventor/Wx/devices/SoWxLinuxJoystick.h>
#include "6DOFEvents.h"
#include "SoWxDeviceP.h"

#include <Inventor/errors/SoDebugError.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>

#include <wx/timer.h>
#include <wx/window.h>

#include <cerrno>
#include <cstdlib>
#include <vector>

#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/ioctl.h>
#include <unistd.h>

SOWX_OBJECT_SOURCE(SoWxLinuxJoystick);

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

namespace {

const char *
deviceFile(void) {
    const char * env = std::getenv("SOWX_LINUX_JOYSTICK_DEVICE");
    return (env && *env) ? env : "/dev/input/js0";
}

} // namespace

class SoWxLinuxJoystickP : public wxTimer {
public:
    explicit SoWxLinuxJoystickP(SoWxLinuxJoystick * p)
            : pub(p), fd(-1), rotationscale(0.05f), translationscale(0.05f),
              focustowindow(FALSE) { }

    ~SoWxLinuxJoystickP() {
        this->Stop();
        this->closeDevice();
    }

    bool openDevice(void);
    void closeDevice(void);
    void Notify() override;
    void send(SoWx6DOFEvent & event);
    float axis(size_t i) const {
        return i < this->axes.size() ? this->axes[i] / 32767.0f : 0.0f;
    }

    SoWxLinuxJoystick * pub;
    int fd;
    float rotationscale;
    float translationscale;
    SbBool focustowindow;
    std::vector<int> axes;
    std::vector<bool> buttons;
    // the handlers of enable()
    SoWxDeviceHandlers handlers;
    SoMotion3Event motion;
    SoSpaceballButtonEvent button;
};

bool
SoWxLinuxJoystickP::openDevice(void) {
    if (this->fd >= 0) return true;
    this->fd = ::open(deviceFile(), O_RDONLY | O_NONBLOCK);
    if (this->fd < 0) {
        static bool warned = false;
        if (!warned) {
            SoDebugError::postWarning("SoWxLinuxJoystick",
                                      "cannot open %s: the joystick is not available",
                                      deviceFile());
            warned = true;
        }
        return false;
    }
    unsigned char count = 0;
    if (::ioctl(this->fd, JSIOCGAXES, &count) == 0) this->axes.assign(count, 0);
    count = 0;
    if (::ioctl(this->fd, JSIOCGBUTTONS, &count) == 0) this->buttons.assign(count, false);
    return true;
}

void
SoWxLinuxJoystickP::closeDevice(void) {
    if (this->fd >= 0) ::close(this->fd);
    this->fd = -1;
}

void
SoWxLinuxJoystickP::send(SoWx6DOFEvent & event) {
    if (this->handlers.empty()) return;
    wxWindow * widget = this->handlers.firstWidget();
    if (this->focustowindow) {
        wxWindow * focus = wxWindow::FindFocus();
        while (focus && focus != widget) focus = focus->GetParent();
        if (focus != widget) return;
    }
    event.SetEventObject(widget);
    this->handlers.invokeAll(event);
}

void
SoWxLinuxJoystickP::Notify() {
    if (this->fd < 0) return;

    std::vector<SoWx6DOFEvent> events;
    bool moved = false;
    struct js_event e;
    // EAGAIN: no more events; 0: a FIFO without writer
    while (::read(this->fd, &e, sizeof(e)) == (ssize_t) sizeof(e)) {
        const bool init = (e.type & JS_EVENT_INIT) != 0;
        const unsigned char type = e.type & ~JS_EVENT_INIT;
        if (type == JS_EVENT_AXIS) {
            if (e.number >= this->axes.size()) this->axes.resize(e.number + 1, 0);
            this->axes[e.number] = e.value;
            if (!init) moved = true;
        } else if (type == JS_EVENT_BUTTON) {
            if (e.number >= this->buttons.size()) this->buttons.resize(e.number + 1, false);
            this->buttons[e.number] = e.value != 0;
            if (!init) {
                SoWx6DOFEvent b(e.value ? SoWx6DOFEvent::BUTTON_PRESS
                                        : SoWx6DOFEvent::BUTTON_RELEASE);
                b.button = e.number;
                events.push_back(b);
            }
        }
    }

    if (moved) {
        SoWx6DOFEvent m(SoWx6DOFEvent::MOTION);
        const float ts = this->translationscale;
        const float rs = this->rotationscale;
        m.translation = SbVec3f(this->axis(0), -this->axis(1), -this->axis(2)) * ts;
        m.rotation = SbRotation(SbVec3f(1, 0, 0), this->axis(3) * rs) *
                     SbRotation(SbVec3f(0, 1, 0), this->axis(4) * rs) *
                     SbRotation(SbVec3f(0, 0, 1), this->axis(5) * rs);
        events.push_back(m);
    }

    for (size_t i = 0; i < events.size(); i++) this->send(events[i]);
}

SoWxLinuxJoystick::SoWxLinuxJoystick(int /*events*/) {
    PRIVATE(this) = new SoWxLinuxJoystickP(this);
}

SoWxLinuxJoystick::~SoWxLinuxJoystick() {
    delete PRIVATE(this);
}

void
SoWxLinuxJoystick::enable(wxWindow * widget, SoWxEventHandler * handler, void * closure) {
    if (!widget || !handler) return;
    PRIVATE(this)->handlers.add(widget, handler, closure);
    // no events to bind (the joystick is read by the timer): only the
    // destruction of the widget, which drops its handlers
    PRIVATE(this)->handlers.bind(widget, std::vector<wxEventType>());
    if (!PRIVATE(this)->openDevice()) return;
    if (!PRIVATE(this)->IsRunning()) PRIVATE(this)->Start(10);
}

// A NULL handler (SoWxRenderArea::unregisterDevice()) removes all the
// handlers of widget.
void
SoWxLinuxJoystick::disable(wxWindow * widget, SoWxEventHandler * handler, void * closure) {
    PRIVATE(this)->handlers.remove(widget, handler, closure);
    if (PRIVATE(this)->handlers.empty()) {
        PRIVATE(this)->Stop();
        PRIVATE(this)->closeDevice();
    }
}

const SoEvent *
SoWxLinuxJoystick::translateEvent(wxEvent & event) {
    if (event.GetEventType() != SOWX_6DOF_EVENT) return NULL;
    return static_cast<SoWx6DOFEvent &>(event).toSoEvent(PRIVATE(this)->motion,
                                                         PRIVATE(this)->button);
}

void
SoWxLinuxJoystick::setRotationScaleFactor(const float factor) {
    PRIVATE(this)->rotationscale = factor;
}

float
SoWxLinuxJoystick::getRotationScaleFactor(void) const {
    return PRIVATE(this)->rotationscale;
}

void
SoWxLinuxJoystick::setTranslationScaleFactor(const float factor) {
    PRIVATE(this)->translationscale = factor;
}

float
SoWxLinuxJoystick::getTranslationScaleFactor(void) const {
    return PRIVATE(this)->translationscale;
}

SbBool
SoWxLinuxJoystick::exists(void) {
    const int fd = ::open(deviceFile(), O_RDONLY | O_NONBLOCK);
    if (fd < 0) return FALSE;
    ::close(fd);
    return TRUE;
}

void
SoWxLinuxJoystick::setFocusToWindow(SbBool enable) {
    PRIVATE(this)->focustowindow = enable;
}

SbBool
SoWxLinuxJoystick::isFocusToWindow(void) const {
    return PRIVATE(this)->focustowindow;
}

int
SoWxLinuxJoystick::getNumButtons(void) const {
    return (int) PRIVATE(this)->buttons.size();
}

SbBool
SoWxLinuxJoystick::getButtonValue(const int button) const {
    if (button < 0 || button >= this->getNumButtons()) return FALSE;
    return PRIVATE(this)->buttons[button] ? TRUE : FALSE;
}

int
SoWxLinuxJoystick::getNumAxes(void) const {
    return (int) PRIVATE(this)->axes.size();
}

float
SoWxLinuxJoystick::getAxisValue(const int axis) const {
    if (axis < 0 || axis >= this->getNumAxes()) return 0.0f;
    return PRIVATE(this)->axis((size_t) axis);
}

#undef PRIVATE
#undef PUBLIC
