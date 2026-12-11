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


#ifndef SOWX_WALKVIEWER_H
#define SOWX_WALKVIEWER_H

// Walk viewer, with the API of SoXtWalkViewer of SGI Open Inventor. Written
// for SoWx (sogui has no walk viewer), on the model of SoWxFlyViewer.

#include <Inventor/Wx/viewers/SoWxConstrainedViewer.h>

/*!
  Viewer that moves the camera as a person walking on a plane perpendicular
  to the up direction (SoWxConstrainedViewer::setUpDirection()).
*/
class SOWX_DLL_API SoWxWalkViewer : public SoWxConstrainedViewer {
  SOWX_OBJECT_HEADER(SoWxWalkViewer, SoWxConstrainedViewer);

public:
  SoWxWalkViewer(wxWindow * parent = NULL,
                 const char * name = NULL,
                 SbBool embed = TRUE,
                 SoWxFullViewer::BuildFlag flag = BUILD_ALL,
                 SoWxViewer::Type type = BROWSER);
  ~SoWxWalkViewer();

  virtual void setViewing(SbBool enable);
  virtual void setCamera(SoCamera * camera);
  virtual void setCursorEnabled(SbBool enable);
  virtual void setCameraType(SoType type);
  virtual void viewAll(void);
  virtual void resetToHomePosition(void);

protected:
  SoWxWalkViewer(wxWindow * parent,
                 const char * const name,
                 SbBool embed,
                 SoWxFullViewer::BuildFlag flag,
                 SoWxViewer::Type type,
                 SbBool build);

  virtual const char * getDefaultWidgetName(void) const;
  virtual const char * getDefaultTitle(void) const;
  virtual const char * getDefaultIconTitle(void) const;

  virtual SbBool processSoEvent(const SoEvent * const event);
  virtual void setSeekMode(SbBool enable);
  virtual void actualRedraw(void);
  virtual void rightWheelStart(void);
  virtual void rightWheelMotion(float value);
  virtual wxWindow * buildLeftTrim(wxWindow * parent);
  virtual void afterRealizeHook(void);

  // The extra thumb wheel of the left trim: moves the camera along the up
  // direction.
  virtual void heightWheelStart(void);
  virtual void heightWheelMotion(float value);
  virtual void heightWheelFinish(void);
  float getHeightWheelValue(void) const;

private:
  void constructor(SbBool build);
  class SoWxWalkViewerP * pimpl;
  friend class SoWxWalkViewerP;
};

#endif // ! SOWX_WALKVIEWER_H
