/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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

// Every installed header must compile on its own in an application (an
// installed header that includes a header that is not installed breaks
// the applications), and the events of the thumbwheel must be usable.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxBasic.h>
#include <Inventor/Wx/SoWxClipboard.h>
#include <Inventor/Wx/SoWxColorEditor.h>
#include <Inventor/Wx/SoWxComponent.h>
#include <Inventor/Wx/SoWxCursor.h>
#include <Inventor/Wx/SoWxDirectionalLightEditor.h>
#include <Inventor/Wx/SoWxGLWidget.h>
#include <Inventor/Wx/SoWxGraphEditor.h>
#include <Inventor/Wx/SoWxLightSliderSet.h>
#include <Inventor/Wx/SoWxMaterialEditor.h>
#include <Inventor/Wx/SoWxMaterialList.h>
#include <Inventor/Wx/SoWxMaterialSliderSet.h>
#include <Inventor/Wx/SoWxObject.h>
#include <Inventor/Wx/SoWxPrintDialog.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/Wx/SoWxResource.h>
#include <Inventor/Wx/SoWxSlider.h>
#include <Inventor/Wx/SoWxSliderSet.h>
#include <Inventor/Wx/SoWxSliderSetBase.h>
#include <Inventor/Wx/SoWxTransformSliderSet.h>
#include <Inventor/Wx/devices/SoWxDevice.h>
#include <Inventor/Wx/devices/SoWxInputFocus.h>
#include <Inventor/Wx/devices/SoWxKeyboard.h>
#include <Inventor/Wx/devices/SoWxMouse.h>
#include <Inventor/Wx/devices/SoWxSpacenavDevice.h>
#include <Inventor/Wx/viewers/SoWxConstrainedViewer.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/Wx/viewers/SoWxFlyViewer.h>
#include <Inventor/Wx/viewers/SoWxFullViewer.h>
#include <Inventor/Wx/viewers/SoWxPlaneViewer.h>
#include <Inventor/Wx/viewers/SoWxViewer.h>
#include <Inventor/Wx/viewers/SoWxViewerClipboard.h>
#include <Inventor/Wx/viewers/SoWxWalkViewer.h>
#include <Inventor/Wx/widgets/SoWxPopupMenu.h>
#include <Inventor/Wx/widgets/SoWxThumbWheel.h>
#include <Inventor/Wx/widgets/WheelEvents.h>

static void
onWheelMoved(wxCommandEvent & event)
{
  (void) *static_cast<float *>(event.GetClientData());
}

// Not called: it only has to compile and link.
void
smokeThumbWheel(wxWindow * parent)
{
  SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Vertical, parent);
  wheel->Bind(SO_WX_MOUSE_WHEEL_MOVED, onWheelMoved);
  wheel->Bind(SO_WX_MOUSE_WHEEL_PRESSED, [](wxCommandEvent &) {});
  wheel->Bind(SO_WX_MOUSE_WHEEL_RELEASED, [](wxCommandEvent &) {});
  wheel->setValue(wheel->value());
}
