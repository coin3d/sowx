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

#ifndef SOWX_SOWXSLIDERSET_H
#define SOWX_SOWXSLIDERSET_H

// Slider set: one SoWxSlider for each value of the node, in groups, as
// SoXtSliderSet. The light, material and transform slider sets derive from
// it.

#include <Inventor/Wx/SoWxSliderSetBase.h>

class SoWxSlider;

// Reads (get) and writes (set) the value number "which" of a node.
typedef float SoWxSliderSetGetFunc(SoNode * node, int which);
typedef void SoWxSliderSetSetFunc(SoNode * node, int which, float value);

class SOWX_DLL_API SoWxSliderSet : public SoWxSliderSetBase {
  SOWX_OBJECT_ABSTRACT_HEADER(SoWxSliderSet, SoWxSliderSetBase);

public:
  virtual void setNode(SoNode * newNode);

  // The sliders for the current node, in order; findSlider() by title.
  int getNumSliders(void) const;
  SoWxSlider * getSlider(int index) const;
  SoWxSlider * findSlider(const char * title) const;

  // Rebuilds the sliders (a new node) and fits the window.
  void updateLayout(void);

protected:
  SoWxSliderSet(wxWindow * parent, const char * name, SbBool embed,
                SoNode * editNode);
  ~SoWxSliderSet();

  wxWindow * buildWidget(wxWindow * parent);

  // Called for each node: adds the groups and the sliders of the node.
  virtual void buildSliders(SoNode * node) = 0;
  void addGroup(const char * title);
  SoWxSlider * addSlider(const char * title, float minimum, float maximum,
                         SoWxSliderSetGetFunc * get, SoWxSliderSetSetFunc * set,
                         int which);

  virtual void nodeChanged(void);

private:
  class SoWxSliderSetP * pimpl;
  friend class SoWxSliderSetP;
};

#endif // !SOWX_SOWXSLIDERSET_H
