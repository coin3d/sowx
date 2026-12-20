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

#ifndef SOWX_SOWXLINUXJOYSTICK_H
#define SOWX_SOWXLINUXJOYSTICK_H

#include <Inventor/Wx/devices/SoWxDevice.h>

/*!
  \class SoWxLinuxJoystick SoWxLinuxJoystick.h Inventor/Wx/devices/SoWxLinuxJoystick.h
  \brief The SoWxLinuxJoystick class translates the events of a joystick of
  the Linux joystick driver into 6DOF events.

  The device file is the one in the environment variable
  \c SOWX_LINUX_JOYSTICK_DEVICE, by default \c /dev/input/js0. The first
  three axes move (SoMotion3Event translation), the next three rotate
  around X, Y and Z; the buttons send SoSpaceballButtonEvent events.

  SoWxRenderArea registers a joystick by itself when exists() is TRUE.
*/
class SOWX_DLL_API SoWxLinuxJoystick : public SoWxDevice {
  SOWX_OBJECT_HEADER(SoWxLinuxJoystick, SoWxDevice);

public:
  enum Events {
    ALL_EVENTS = 0
  };

  SoWxLinuxJoystick(int events = ALL_EVENTS);
  virtual ~SoWxLinuxJoystick();

  virtual void enable(wxWindow * widget, SoWxEventHandler * handler, void * closure);
  virtual void disable(wxWindow * widget, SoWxEventHandler * handler, void * closure);

  virtual const SoEvent * translateEvent(wxEvent & event);

  void setRotationScaleFactor(const float factor);
  float getRotationScaleFactor(void) const;
  void setTranslationScaleFactor(const float factor);
  float getTranslationScaleFactor(void) const;

  static SbBool exists(void);

  void setFocusToWindow(SbBool enable);
  SbBool isFocusToWindow(void) const;

  int getNumButtons(void) const;
  SbBool getButtonValue(const int button) const;

  int getNumAxes(void) const;
  float getAxisValue(const int axis) const;

private:
  class SoWxLinuxJoystickP * pimpl;
  friend class SoWxLinuxJoystickP;
};

#endif // SOWX_SOWXLINUXJOYSTICK_H
