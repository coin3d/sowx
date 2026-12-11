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

#ifndef SOWX_COLOREDITOR_H
#define SOWX_COLOREDITOR_H

// Native wxWidgets color editor. It replaces the editor generated from
// sogui (common/editors/SoGuiColorEditor.h.in), which drew its sliders
// with Coin in an OpenGL render area: src/CMakeLists.txt copies this
// header over the generated one.

#include <Inventor/Wx/SoWxComponent.h>
#include <Inventor/Wx/nodes/SoGuiColorEditor.h>

typedef void SoWxColorEditorCB(void * closure, const SbColor * color);

class SbColor;
class SoBase;
class SoSFColor;
class SoMFColor;
class SoMFUInt32;

/*!
  Component to edit a color, with the API of SoXtColorEditor. It can live
  in its own window (no parent, or embed FALSE) or be embedded in a window
  of the application (parent given and embed TRUE).
*/
class SOWX_DLL_API SoWxColorEditor : public SoWxComponent {
  SOWX_OBJECT_HEADER(SoWxColorEditor, SoWxComponent);

public:
  SoWxColorEditor(wxWindow * parent = NULL, const char * name = NULL,
                  SbBool embed = TRUE);
  ~SoWxColorEditor(void);

  enum Sliders {
    NONE = SoGuiColorEditor::NONE,
    INTENSITY = SoGuiColorEditor::INTENSITY,
    RGB = SoGuiColorEditor::RGB,
    HSV = SoGuiColorEditor::HSV,
    RGB_V = SoGuiColorEditor::RGB_V,
    RGB_HSV = SoGuiColorEditor::RGB_HSV
  };

  enum UpdateFrequency {
    CONTINUOUS = SoGuiColorEditor::CONTINUOUS,
    AFTER_ACCEPT = SoGuiColorEditor::AFTER_ACCEPT
  };

  void attach(SoSFColor * color, SoBase * node = NULL);
  void attach(SoMFColor * color, int idx = 0, SoBase * node = NULL);
  void attach(SoMFUInt32 * color, int idx = 0, SoBase * node = NULL);
  void detach(void);
  SbBool isAttached(void) const;

  void addColorChangedCallback(SoWxColorEditorCB * cb, void * closure = NULL);
  void removeColorChangedCallback(SoWxColorEditorCB * cb, void * closure = NULL);

  void setColor(const SbColor & color);
  const SbColor & getColor(void) const;

  void setWYSIWYG(SbBool enable);
  SbBool isWYSIWYG(void) const;

  void setCurrentSliders(Sliders which);
  Sliders getCurrentSliders(void) const;

  void setUpdateFrequency(UpdateFrequency freq);
  UpdateFrequency getUpdateFrequency(void) const;

  // A node that follows the editor, created at the first call (the
  // material editor of sogui watches its color field). NULL with SGI Open
  // Inventor.
  SoGuiColorEditor * getEditor(void) const;

protected:
  SoWxColorEditor(wxWindow * parent, const char * name, SbBool embed,
                  SbBool build);
  wxWindow * buildWidget(wxWindow * parent);

  virtual const char * getDefaultWidgetName(void) const;
  virtual const char * getDefaultTitle(void) const;
  virtual const char * getDefaultIconTitle(void) const;

private:
  void constructor(SbBool build);
  class SoWxColorEditorP * pimpl;
  friend class SoWxColorEditorP;
};

#endif // !SOWX_COLOREDITOR_H
