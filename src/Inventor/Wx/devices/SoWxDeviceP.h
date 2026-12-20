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
#ifndef SOWX_SOWXDEVICEP_H
#define SOWX_SOWXDEVICEP_H

#include "Inventor/Wx/devices/SoGuiDeviceP.h"
#include <Inventor/Wx/devices/SoWxDevice.h>

#include <wx/event.h>
#include <wx/window.h>

#include <vector>

class SoWxDeviceP : public SoGuiDeviceP {
public:
    explicit SoWxDeviceP(SoWxDevice *p)  : SoGuiDeviceP(p) { }

    SbVec2s widgetsize;
};

class wxWindow;

// The handlers registered with enable() by the devices of SoWx, by widget.
// A device delivers to them the events it binds on the widget (bind()):
// each event goes to the handlers of the widget that received it. The
// 6DOF devices send their own events to all the handlers (invokeAll()).
// The base class (SoGuiDeviceP) keeps one list without lookup by widget,
// and cannot remove all the handlers of a widget, as
// SoWxRenderArea::unregisterDevice() asks with a NULL handler.
class SoWxDeviceHandlers : public wxEvtHandler {
public:
    void add(wxWindow * widget, SoWxEventHandler * handler, void * closure);
    // A NULL handler removes all the handlers of widget. The events of a
    // widget without handlers are unbound.
    void remove(wxWindow * widget, SoWxEventHandler * handler, void * closure);
    // Delivers the events of the given types received by widget to its
    // handlers (bound once per widget).
    void bind(wxWindow * widget, const std::vector<wxEventType> & types);
    // Delivers event to every handler.
    void invokeAll(wxEvent & event);

    bool empty(void) const { return this->handlers.empty(); }
    wxWindow * firstWidget(void) const {
        return this->handlers.empty() ? NULL : this->handlers.front().widget;
    }

private:
    struct Handler {
        wxWindow * widget;
        SoWxEventHandler * handler;
        void * closure;
    };
    struct Binding {
        wxWindow * widget;
        std::vector<wxEventType> types;
    };

    void onEvent(wxEvent & event);
    void onDestroy(wxWindowDestroyEvent & event);
    static void call(const Handler & h, wxEvent & event);

    std::vector<Handler> handlers;
    std::vector<Binding> bindings;
};

// Position of the last mouse event received by a window, in window
// coordinates (not scaled). The key events take their position from it:
// wxKeyEvent::GetX()/GetY() ask the windowing system for the pointer
// position (wxGetMousePosition()), which crashes in GDK when there is no
// pointer (Wayland compositor without seat) and is not reliable on Wayland.
// The window is only compared, never dereferenced.
namespace SoWxPointer {
    void setLastPosition(const wxWindow * window, int x, int y);
    // false (and 0, 0) if no mouse event was received by the window
    bool getLastPosition(const wxWindow * window, int & x, int & y);
}


#endif //SOWX_SOWXDEVICEP_H
