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

#include <Inventor/SbTime.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/errors/SoDebugError.h>

#include "Inventor/Wx/devices/SoWxKeyboard.h"
#include "SoWxKeyboardP.h"
#include "SoWxDeviceP.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include "sowxdefs.h"

#include <wx/window.h>

#define PRIVATE(p) (p->pimpl)
#define PUBLIC(p) (p->pub)

// *************************************************************************


SoWxKeyboard::SoWxKeyboard(int eventmask ) {
    PRIVATE(this) = new SoWxKeyboardP;
    PRIVATE(this)->eventmask = eventmask;
    PRIVATE(this)->handlers = new SoWxDeviceHandlers;
}

SoWxKeyboard::~SoWxKeyboard(void) {
    delete PRIVATE(this)->handlers;
    delete PRIVATE(this);
}

// The key events of a GL area of SoWx already reach its component
// (SoWxGLWidgetP binds them): only the other windows are bound here.
void
SoWxKeyboard::enable(wxWindow* widget, SoWxEventHandler * handler, void * closure) {
    if (!widget || !handler) return;
    PRIVATE(this)->handlers->add(widget, handler, closure);
    if (dynamic_cast<SoWxGLArea *>(widget)) return;
    std::vector<wxEventType> types;
    types.push_back(wxEVT_KEY_DOWN);
    types.push_back(wxEVT_KEY_UP);
    PRIVATE(this)->handlers->bind(widget, types);
}

// A NULL handler (SoWxRenderArea::unregisterDevice()) removes all the
// handlers of widget.
void
SoWxKeyboard::disable(wxWindow* widget, SoWxEventHandler * handler, void * closure) {
    PRIVATE(this)->handlers->remove(widget, handler, closure);
}

const SoEvent *
SoWxKeyboard::translateEvent(wxEvent& event) {

    wxKeyEvent* key_event = dynamic_cast<wxKeyEvent*>(&event);

    // the render area asks every device: other events are not for us
    if(!key_event) {
        return (0);
    }

    SbBool keypress = key_event->GetEventType() == wxEVT_KEY_DOWN;
    SbBool keyrelease = key_event->GetEventType() == wxEVT_KEY_UP;

    // only the events of the mask
    if ((keypress && (PRIVATE(this)->eventmask & KEY_PRESS)) ||
        (keyrelease && (PRIVATE(this)->eventmask & KEY_RELEASE))) {

        if (!SoWxKeyboardP::translatetable)
            SoWxKeyboardP::make_translation_table();

        int key = key_event->GetKeyCode();
        // Key code / sequence unknown.
        if (key == 0) return NULL;

        // Allocate system-neutral event object once and reuse.
        if (!PRIVATE(this)->kbdevent) PRIVATE(this)->kbdevent = new SoKeyboardEvent;

        // Translate keycode wx -> So
        void *table;
        if (SoWxKeyboardP::translatetable->find(key, table)) {
            struct SoWxKeyboardP::key1map *map = (struct SoWxKeyboardP::key1map *) table;
            PRIVATE(this)->kbdevent->setKey(map->to);
#ifndef HAVE_OIV
            char printable = map->printable;
            if (printable >= 'a' && printable <= 'z' && key_event->ShiftDown()) {
                printable = printable - 'a' + 'A';
            }
            PRIVATE(this)->kbdevent->setPrintableCharacter(printable);
#endif
        } else {
            return NULL;
        }

        // Press or release?
        if (keyrelease) PRIVATE(this)->kbdevent->setState(SoButtonEvent::UP);
        else
            PRIVATE(this)->kbdevent->setState(SoButtonEvent::DOWN);

        PRIVATE(this)->kbdevent->setShiftDown( key_event->ShiftDown());
        PRIVATE(this)->kbdevent->setCtrlDown( key_event->ControlDown());
        PRIVATE(this)->kbdevent->setAltDown( key_event->AltDown());

        // Coin works in physical pixels (see SoWxGLWidgetP::gl_reshape()).
        double scale = 1.0;
        wxWindow * window = dynamic_cast<wxWindow *>(key_event->GetEventObject());
        if (window) scale = window->GetContentScaleFactor();
        // Not key_event->GetX()/GetY(): see SoWxPointer in SoWxDeviceP.h
        int x, y;
        SoWxPointer::getLastPosition(window, x, y);
        this->setEventPosition(PRIVATE(this)->kbdevent,
                               (int) (x * scale),
                               (int) (y * scale));

        PRIVATE(this)->kbdevent->setTime(SbTime::getTimeOfDay());
        return PRIVATE(this)->kbdevent;
    }

    return (NULL);
}
