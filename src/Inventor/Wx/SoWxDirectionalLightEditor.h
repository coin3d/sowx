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

#ifndef SOWX_SOWXDIRECTIONALLIGHTEDITOR_H
#define SOWX_SOWXDIRECTIONALLIGHTEDITOR_H

#include <Inventor/SoPath.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/Wx/SoWxComponent.h>

class SoPath;
class SoPathList;
class SoSeparator;
class SoCamera;
class SoPerspectiveCamera;
class SoNodeSensor;
class SoSensor;
class SoDragger;
class SoDirectionalLightManip;
class SoCallbackList;
class SoWxClipboard;
class SoWxRenderArea;
class SoWxColorEditor;
class SbColor;
class wxSlider;
class wxStaticText;
class wxCommandEvent;

// *************************************************************************

typedef void SoWxDirectionalLightEditorCB(
        void * user, const SoDirectionalLight * light);

/*!
  Component to edit a directional light: its direction (dragging the arrow
  in the preview), its intensity (slider) and its color (color editor,
  opened with the "Color..." button).

  The editor works on a local copy of the light: attach() it to a path to
  the light to edit, or use setLight()/getLight() and the light changed
  callbacks. The "Edit" menu copies the light to the clipboard and pastes
  a directional light from it (SoWxClipboard).
*/
class SOWX_DLL_API SoWxDirectionalLightEditor : public SoWxComponent {

SOWX_OBJECT_HEADER(SoWxDirectionalLightEditor, SoWxComponent);

public:
    SoWxDirectionalLightEditor(
            wxWindow* parent = NULL,
            const char * const name = NULL,
            SbBool embed = TRUE);
    ~SoWxDirectionalLightEditor();

    void attach(SoPath * pathToLight);
    void detach(void);
    SbBool isAttached(void);

    void setLight(const SoDirectionalLight & light);
    const SoDirectionalLight & getLight(void) const;

    void addLightChangedCallback(
            SoWxDirectionalLightEditorCB * callback, void * user = NULL);
    void removeLightChangedCallback(
            SoWxDirectionalLightEditorCB * callback, void * user = NULL);

    virtual void show(void);
    virtual void hide(void);

protected:
    SoWxDirectionalLightEditor(
            wxWindow* parent,
            const char * const name,
            SbBool embed,
            SbBool build);

    virtual const char * getDefaultWidgetName(void) const;
    virtual const char * getDefaultTitle(void) const;
    virtual const char * getDefaultIconTitle(void) const;

    SoDirectionalLight * dirLight;
    SoSeparator * root;
    SoSeparator * litStuff;

    SoPerspectiveCamera * myCamera;
    SoCamera * cameraToWatch;

    SoWxColorEditor * colorEditor;
    wxSlider * intensitySlider;
    SoWxRenderArea * renderArea;
    SoNodeSensor * lightSensor;
    SoNodeSensor * cameraSensor;
    SoDirectionalLightManip * dirLightManip;
    static char * geomBuffer;
    SbBool ignoreCallback;
    SoCallbackList * callbackList;

    SoWxClipboard * clipboard;

    void copyLight(SoDirectionalLight * dst, const SoDirectionalLight * src);
    void updateLocalComponents(void);

    wxWindow* buildWidget(wxWindow* parent);

private:
    friend class SoWxEditorEvents;

    // The form with the controls was destroyed by wx (see buildWidget):
    // drop the pointers into it.
    void widgetDestroyed(void);

    void constructor(SbBool build);
    void activate(void);
    void deactivate(void);
    void invokeCallbacks(void);
    void updateIntensityLabel(void);
    void onIntensity(wxCommandEvent & event);
    void onColorButton(wxCommandEvent & event);
    void onEditMenu(wxCommandEvent & event);
    void copyToClipboard(void);
    void pasteFromClipboard(void);
    static void pasteDoneCB(void * user, SoPathList * pathList);

    static void visibilityChangeCB(void * user, SbBool visible);
    static void lightSensorCB(void * user, SoSensor * sensor);
    static void cameraSensorCB(void * user, SoSensor * sensor);
    static void dirLightManipCB(void * user, SoDragger * dragger);
    static void colorEditorCB(void * user, const SbColor * color);
    static void colorEditorClosedCB(void * user, SoWxComponent * component);

    wxWindow * form; // the built form (base widget), owned by its parent
    class SoWxEditorEvents * events; // owned; routes the control events

    wxStaticText * intensityValue;
    SbBool colorEditorVisible;
    SbBool colorEditorClosed;
}; // class SoWxDirectionalLightEditor

#endif //SOWX_SOWXDIRECTIONALLIGHTEDITOR_H
