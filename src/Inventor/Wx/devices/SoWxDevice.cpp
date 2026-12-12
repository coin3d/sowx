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

// Declared by SoWxDevice, it was not defined: a device made by the
// application did not link.
void
SoWxDevice::invokeHandlers(wxEvent & event)
{
    PRIVATE(this)->invokeHandlers(invokeHandlerCB, event);
}

