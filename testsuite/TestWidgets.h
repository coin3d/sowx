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

#ifndef SOWX_TESTWIDGETS_H
#define SOWX_TESTWIDGETS_H

// Helpers of the tests of the components made of wxWidgets controls: find
// a control by name, act on it as the user would (the event reaches the
// handler of the control) and run the event loop of the application.

#include <Inventor/SbColor.h>
#include <Inventor/SoDB.h>
#include <Inventor/Wx/SoWxComponent.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/utils.h>
#include <wx/window.h>

namespace testwidgets {

// The wxWidgets event loop and the sensors of Coin: what happens between
// the actions of the user.
inline void
processEvents(int rounds = 5, int sleepMs = 0) {
    for (int i = 0; i < rounds; i++) {
        if (wxTheApp) wxTheApp->Yield(true);
        SoDB::getSensorManager()->processTimerQueue();
        SoDB::getSensorManager()->processDelayQueue(TRUE);
        if (sleepMs > 0) wxMilliSleep(sleepMs);
    }
}

// The control of type T named name inside the widget of the component.
template <class T>
T *
find(SoWxComponent * component, const wxString & name) {
    return dynamic_cast<T *>(wxWindow::FindWindowByName(name, component->getWidget()));
}

// what the user does: move the slider
inline void
moveSlider(wxSlider * slider, int value) {
    slider->SetValue(value);
    wxCommandEvent event(wxEVT_SLIDER, slider->GetId());
    event.SetEventObject(slider);
    event.SetInt(value);
    slider->HandleWindowEvent(event);
}

// what the user does: type a value in a numeric field
inline void
typeValue(wxSpinCtrlDouble * spin, double value) {
    spin->SetValue(value);
    wxSpinDoubleEvent event(wxEVT_SPINCTRLDOUBLE, spin->GetId(), value);
    event.SetEventObject(spin);
    spin->HandleWindowEvent(event);
}

// what the user does: click on a button
inline void
click(wxButton * button) {
    wxCommandEvent event(wxEVT_BUTTON, button->GetId());
    event.SetEventObject(button);
    button->HandleWindowEvent(event);
}

// what the user does: set or clear a check box
inline void
toggle(wxCheckBox * check, bool value) {
    check->SetValue(value);
    wxCommandEvent event(wxEVT_CHECKBOX, check->GetId());
    event.SetEventObject(check);
    event.SetInt(value);
    check->HandleWindowEvent(event);
}

inline bool
sameColor(const SbColor & a, const SbColor & b, float tolerance = 2e-3f) {
    return a.equals(b, tolerance);
}

} // namespace testwidgets

#endif // SOWX_TESTWIDGETS_H
