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

#ifndef SOWX_6DOFEVENTS_H
#define SOWX_6DOFEVENTS_H

// The event sent by the 6DOF input devices (SoWxLinuxJoystick,
// SoWxSpacenavDevice) to the handlers registered with enable(): the motion
// or the button of the device, translated by translateEvent() into an
// SoMotion3Event or an SoSpaceballButtonEvent.

#include <Inventor/SbLinear.h>
#include <wx/event.h>

class SoEvent;
class SoMotion3Event;
class SoSpaceballButtonEvent;

class SoWx6DOFEvent : public wxEvent {
public:
    enum Kind { MOTION, BUTTON_PRESS, BUTTON_RELEASE };

    explicit SoWx6DOFEvent(Kind kind = MOTION);

    Kind kind;
    SbVec3f translation;
    SbRotation rotation;
    int button; // 0-based

    wxEvent * Clone() const override;

    // Fills motion (MOTION) or buttonevent (BUTTON_*), with the current
    // time, and returns it.
    const SoEvent * toSoEvent(SoMotion3Event & motion,
                              SoSpaceballButtonEvent & buttonevent) const;
};

wxDECLARE_EVENT(SOWX_6DOF_EVENT, SoWx6DOFEvent);

#endif // SOWX_6DOFEVENTS_H
