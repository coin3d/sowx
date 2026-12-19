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

#ifndef SOWX_SOWXRESOURCE_H
#define SOWX_SOWXRESOURCE_H

#include <Inventor/Wx/SoWxBasic.h>
#include <Inventor/SbBasic.h>
#include <Inventor/SbColor.h>

class wxWindow;

/*!
  \class SoWxResource SoWxResource.h Inventor/Wx/SoWxResource.h
  \brief The SoWxResource class reads the resources of a widget from the
  configuration of the application (wxConfigBase::Get(): a file on Unix,
  the registry on Windows).

  The resources of a widget are under the group \c /SoWx followed by the
  names (wxWindow::GetName()) of the windows from its top-level window down
  to the widget, '/' in a name replaced by '_'. A resource is looked up by
  name in that group, then in the groups of the parents up to \c /SoWx;
  then the same is done with the class.

  \code
  [SoWx]
  lineWidth=3
  [SoWx/frame/panel]
  background=0 0 1
  visible=no
  \endcode
*/
class SOWX_DLL_API SoWxResource {
public:
  SoWxResource(wxWindow * widget);
  ~SoWxResource();

  // Prints the groups searched, the most specific first (debugging).
  void DumpInternals(void) const;

  // Each getResource() returns TRUE and sets the last argument if the
  // resource is found and valid; otherwise it returns FALSE and leaves the
  // argument unchanged.
  // A color is "r g b" (floats in [0, 1]) or "#rrggbb".
  SbBool getResource(const char * resName, const char * resClass, SbColor & c) const;
  SbBool getResource(const char * resName, const char * resClass, short & i) const;
  SbBool getResource(const char * resName, const char * resClass, unsigned short & u) const;
  // The string belongs to the SoWxResource: valid until it is destroyed.
  SbBool getResource(const char * resName, const char * resClass, char *& s) const;
  // true/yes/on/1 or false/no/off/0, in any case
  SbBool getResource(const char * resName, const char * resClass, SbBool & b) const;
  SbBool getResource(const char * resName, const char * resClass, float & f) const;

private:
  class SoWxResourceP * pimpl;
};

#endif // SOWX_SOWXRESOURCE_H
