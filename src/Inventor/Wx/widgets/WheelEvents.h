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

#ifndef SOWX_WHEELEVENTS_H
#define SOWX_WHEELEVENTS_H

// The events of SoWxThumbWheel, sent to the wheel and propagated to its
// parents (wxCommandEvent): bind them on the wheel or on a parent.
//   SO_WX_MOUSE_WHEEL_PRESSED   the user starts turning the wheel
//   SO_WX_MOUSE_WHEEL_MOVED     the value changed while turning
//   SO_WX_MOUSE_WHEEL_RELEASED  the user stops turning the wheel
// GetEventObject() is the wheel; GetClientData() points to the current
// value (a float, valid during the handler).

#include <Inventor/Wx/SoWxBasic.h>
#include <wx/event.h>

wxDECLARE_EXPORTED_EVENT(SOWX_DLL_API, SO_WX_MOUSE_WHEEL_PRESSED, wxCommandEvent);
wxDECLARE_EXPORTED_EVENT(SOWX_DLL_API, SO_WX_MOUSE_WHEEL_RELEASED, wxCommandEvent);
wxDECLARE_EXPORTED_EVENT(SOWX_DLL_API, SO_WX_MOUSE_WHEEL_MOVED, wxCommandEvent);

#endif //SOWX_WHEELEVENTS_H
