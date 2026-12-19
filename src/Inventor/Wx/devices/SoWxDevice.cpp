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

#include "Inventor/Wx/devices/SoWxDevice.h"
#include "SoWxDeviceP.h"
#include "6DOFEvents.h"

#include <Inventor/SbTime.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>

// The internals (not in the documentation): the 6DOF event, the position
// of the pointer, the dispatching to the handlers.
#ifndef DOXYGEN_SKIP_THIS

wxDEFINE_EVENT(SOWX_6DOF_EVENT, SoWx6DOFEvent);

SoWx6DOFEvent::SoWx6DOFEvent(Kind k)
        : wxEvent(wxID_ANY, SOWX_6DOF_EVENT),
          kind(k),
          translation(0.0f, 0.0f, 0.0f),
          rotation(SbRotation::identity()),
          button(0) {
}

wxEvent *
SoWx6DOFEvent::Clone() const {
    return new SoWx6DOFEvent(*this);
}

const SoEvent *
SoWx6DOFEvent::toSoEvent(SoMotion3Event & motion,
                         SoSpaceballButtonEvent & buttonevent) const {
    if (this->kind == MOTION) {
        motion.setTranslation(this->translation);
        motion.setRotation(this->rotation);
        motion.setTime(SbTime::getTimeOfDay());
        return &motion;
    }
    buttonevent.setButton(this->button >= 0 && this->button < 8 ?
                          (SoSpaceballButtonEvent::Button)
                          (SoSpaceballButtonEvent::BUTTON1 + this->button) :
                          SoSpaceballButtonEvent::ANY);
    buttonevent.setState(this->kind == BUTTON_PRESS ? SoButtonEvent::DOWN : SoButtonEvent::UP);
    buttonevent.setTime(SbTime::getTimeOfDay());
    return &buttonevent;
}

void
SoWxDeviceHandlers::add(wxWindow * widget, SoWxEventHandler * handler, void * closure) {
    Handler h = { widget, handler, closure };
    this->handlers.push_back(h);
}

void
SoWxDeviceHandlers::remove(wxWindow * widget, SoWxEventHandler * handler, void * closure) {
    for (size_t i = this->handlers.size(); i-- > 0;) {
        const Handler & h = this->handlers[i];
        if (h.widget == widget &&
            (handler == NULL || (h.handler == handler && h.closure == closure))) {
            this->handlers.erase(this->handlers.begin() + i);
        }
    }
    for (size_t i = 0; i < this->handlers.size(); i++) {
        if (this->handlers[i].widget == widget) return;
    }
    for (size_t b = 0; b < this->bindings.size(); b++) {
        if (this->bindings[b].widget != widget) continue;
        for (size_t t = 0; t < this->bindings[b].types.size(); t++) {
            widget->Unbind(wxEventTypeTag<wxEvent>(this->bindings[b].types[t]),
                           &SoWxDeviceHandlers::onEvent, this);
        }
        widget->Unbind(wxEVT_DESTROY, &SoWxDeviceHandlers::onDestroy, this);
        this->bindings.erase(this->bindings.begin() + b);
        return;
    }
}

void
SoWxDeviceHandlers::bind(wxWindow * widget, const std::vector<wxEventType> & types) {
    for (size_t b = 0; b < this->bindings.size(); b++) {
        if (this->bindings[b].widget == widget) return;
    }
    for (size_t t = 0; t < types.size(); t++) {
        widget->Bind(wxEventTypeTag<wxEvent>(types[t]), &SoWxDeviceHandlers::onEvent, this);
    }
    widget->Bind(wxEVT_DESTROY, &SoWxDeviceHandlers::onDestroy, this);
    Binding binding = { widget, types };
    this->bindings.push_back(binding);
}

// A destroyed widget has no bindings left: remove() must not unbind it.
// Its handlers go too: invokeAll() and firstWidget() must not hand the
// destroyed widget to anyone.
void
SoWxDeviceHandlers::onDestroy(wxWindowDestroyEvent & event) {
    event.Skip();
    for (size_t i = this->handlers.size(); i-- > 0;) {
        if (this->handlers[i].widget == event.GetEventObject())
            this->handlers.erase(this->handlers.begin() + i);
    }
    for (size_t b = 0; b < this->bindings.size(); b++) {
        if (this->bindings[b].widget == event.GetEventObject()) {
            this->bindings.erase(this->bindings.begin() + b);
            return;
        }
    }
}

void
SoWxDeviceHandlers::call(const Handler & h, wxEvent & event) {
    bool dispatch = true;
    h.handler(h.widget, h.closure, event, &dispatch);
}

void
SoWxDeviceHandlers::invokeAll(wxEvent & event) {
    // a handler may disable the device: iterate over a copy
    const std::vector<Handler> current = this->handlers;
    for (size_t i = 0; i < current.size(); i++) call(current[i], event);
}

void
SoWxDeviceHandlers::onEvent(wxEvent & event) {
    // the other handlers of the window (and its default processing) run too
    event.Skip();
    const wxObject * widget = event.GetEventObject();
    const std::vector<Handler> current = this->handlers;
    for (size_t i = 0; i < current.size(); i++) {
        if (current[i].widget == widget) call(current[i], event);
    }
}

namespace {
    const wxWindow * lastwindow = NULL;
    int lastx = 0;
    int lasty = 0;
}

void
SoWxPointer::setLastPosition(const wxWindow * window, int x, int y) {
    lastwindow = window;
    lastx = x;
    lasty = y;
}

bool
SoWxPointer::getLastPosition(const wxWindow * window, int & x, int & y) {
    const bool found = window != NULL && window == lastwindow;
    x = found ? lastx : 0;
    y = found ? lasty : 0;
    return found;
}

#define PRIVATE(p) (p->pimpl)
#define PUBLIC(p) (p->pub)

SoWxDevice::SoWxDevice() {
    PRIVATE(this) = new SoWxDeviceP(this);

}

SoWxDevice::~SoWxDevice() {
    delete PRIVATE(this);
}

namespace {
    // Invokes one handler registered with addEventHandler(); the handler
    // can set its last argument to stop the dispatching, which wxWidgets
    // does not need (the return value is ignored, as in SoXt).
    SbBool
    invokeHandlerCB(SoWxEventHandler * handler, wxWindow * widget,
                    wxEvent & event, void * closure)
    {
        bool dispatch = true;
        handler(widget, closure, event, &dispatch);
        return dispatch ? TRUE : FALSE;
    }
}

#endif // DOXYGEN_SKIP_THIS

// Declared by SoWxDevice, it was not defined: a device made by the
// application did not link.
void
SoWxDevice::invokeHandlers(wxEvent & event)
{
    PRIVATE(this)->invokeHandlers(invokeHandlerCB, event);
}

