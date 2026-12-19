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


/*!
  \class SoWxDirectionalLightEditor SoWxDirectionalLightEditor.h Inventor/Wx/SoWxDirectionalLightEditor.h
  \brief Component to edit a directional light.

  The window holds an "Edit" menu, a preview (a lit sphere and an arrow
  showing where the light comes from: drag the arrow to change the
  direction), a slider for the intensity and a button that opens a
  SoWxColorEditor for the color.

  The "Edit" menu works with SoWxClipboard: "Copy" puts the light (color,
  intensity and direction) on the clipboard as an Inventor file, "Paste"
  sets the light from the first directional light found in the data on
  the clipboard, so a light can be copied from one editor to another, or
  to another program. A paste without a directional light changes
  nothing.

  Same API and behaviour as SoXtDirectionalLightEditor of SGI Open
  Inventor.
*/

#include "Inventor/Wx/SoWxDirectionalLightEditor.h"

#include "sowxdefs.h"
#include "Inventor/Wx/SoWxClipboard.h"
#include "Inventor/Wx/SoWxRenderArea.h"
#include "Inventor/Wx/editors/SoWxColorEditor.h"

#include <Inventor/SoLists.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/draggers/SoDragger.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/misc/SoCallbackList.h>
#include <Inventor/manips/SoDirectionalLightManip.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoComplexity.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCylinder.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoEnvironment.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/sensors/SoNodeSensor.h>

#include <wx/button.h>
#include <wx/menu.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/stattext.h>

#include <cmath>
#include <cstdio>

SOWX_OBJECT_SOURCE(SoWxDirectionalLightEditor);

// Kept for compatibility with the SoXt API: the arrow is built in code.
char * SoWxDirectionalLightEditor::geomBuffer = NULL;

namespace {

    const short DEFAULT_WIDTH = 220;
    const short DEFAULT_HEIGHT = 280;

    // intensity slider: [0, 1] in steps of 0.01
    const int INTENSITY_STEPS = 100;

    SoSeparator *
    makeArrowPart(SoNode * shape, float sx, float sy, float sz, float z) {
        SoSeparator * sep = new SoSeparator;
        SoTransform * xf = new SoTransform;
        xf->scaleFactor.setValue(sx, sy, sz);
        // cones and cylinders are along +Y: turn them to -Z, the default
        // direction of a directional light
        xf->rotation.setValue(SbVec3f(1, 0, 0), float(-M_PI / 2.0));
        xf->translation.setValue(0, 0, z);
        sep->addChild(xf);
        sep->addChild(shape);
        return sep;
    }

    // Arrow that shows where the light comes from: shaft and tip in front
    // of the sphere (on +Z), pointing to it, and a small tail behind it.
    SoSeparator *
    makeArrow(const SbColor & color) {
        SoSeparator * arrow = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        SoBaseColor * base = new SoBaseColor;
        base->rgb.setValue(color);
        arrow->addChild(model);
        arrow->addChild(base);
        arrow->addChild(makeArrowPart(new SoCone, 0.2f, 0.2f, 0.2f, 1.2f));
        arrow->addChild(makeArrowPart(new SoCylinder, 0.08f, 0.3f, 0.08f, 1.7f));
        arrow->addChild(makeArrowPart(new SoCone, 0.1f, 0.1f, 0.1f, -1.1f));
        return arrow;
    }

} // namespace

/*!
  Public constructor: builds the component now.
*/
SoWxDirectionalLightEditor::SoWxDirectionalLightEditor(wxWindow * parent,
                                                       const char * const name,
                                                       SbBool embed)
        : SoWxComponent(parent, name, embed) {
    this->constructor(TRUE);
}

/*!
  Protected constructor: subclasses decide when to build the widget.
*/
SoWxDirectionalLightEditor::SoWxDirectionalLightEditor(wxWindow * parent,
                                                       const char * const name,
                                                       SbBool embed,
                                                       SbBool build)
        : SoWxComponent(parent, name, embed) {
    this->constructor(build);
}

void
SoWxDirectionalLightEditor::constructor(SbBool build) {
    this->setClassName("SoWxDirectionalLightEditor");
    this->addVisibilityChangeCallback(SoWxDirectionalLightEditor::visibilityChangeCB, this);

    this->dirLight = NULL;
    this->cameraToWatch = NULL;
    this->clipboard = new SoWxClipboard(this->getParentWidget());
    this->colorEditor = NULL;
    this->colorEditorClosed = FALSE;
    this->intensitySlider = NULL;
    this->intensityValue = NULL;
    this->renderArea = NULL;
    this->form = NULL;
    this->events = NULL;
    this->ignoreCallback = FALSE;
    this->colorEditorVisible = FALSE;
    this->callbackList = new SoCallbackList;

    // Local light, edited with a manipulator: only the rotator is used, with
    // an arrow as geometry; the translator parts are emptied.
    this->dirLightManip = new SoDirectionalLightManip;
    this->dirLightManip->ref();
    SoDragger * dragger = this->dirLightManip->getDragger();
    dragger->setPart("rotator.rotator", makeArrow(SbColor(0.6f, 0.6f, 0.6f)));
    dragger->setPart("rotator.rotatorActive", makeArrow(SbColor(0.9f, 0.9f, 0.0f)));
    static const char * const emptied[] = {
        "rotator.feedback", "rotator.feedbackActive",
        "translator.xTranslator.translator", "translator.xTranslator.translatorActive",
        "translator.yTranslator.translator", "translator.yTranslator.translatorActive",
        "translator.zTranslator.translator", "translator.zTranslator.translatorActive",
        "translator.xyTranslator.translator", "translator.xyTranslator.translatorActive",
        "translator.xzTranslator.translator", "translator.xzTranslator.translatorActive",
        "translator.yzTranslator.translator", "translator.yzTranslator.translatorActive",
        NULL
    };
    // one empty node per part: Coin refuses the same node twice under one
    // switch
    for (int i = 0; emptied[i]; i++) {
        dragger->setPart(emptied[i], new SoSeparator);
    }
    dragger->addValueChangedCallback(SoWxDirectionalLightEditor::dirLightManipCB, this);

    // the sensors tell when someone else changes the light or the camera
    // of its scene
    this->lightSensor = new SoNodeSensor(SoWxDirectionalLightEditor::lightSensorCB, this);
    this->cameraSensor = new SoNodeSensor(SoWxDirectionalLightEditor::cameraSensorCB, this);

    // Local scene: camera, light (the manip) and a lit sphere
    this->root = new SoSeparator;
    this->root->ref();
    this->myCamera = new SoPerspectiveCamera;
    this->litStuff = new SoSeparator;

    SoEnvironment * environment = new SoEnvironment;
    environment->ambientColor.setValue(1.0f, 1.0f, 1.0f);
    environment->ambientIntensity.setValue(0.5f);
    SoMaterial * material = new SoMaterial;
    material->ambientColor.setValue(0.2f, 0.2f, 0.2f);
    material->diffuseColor.setValue(0.55f, 0.55f, 0.55f);
    material->specularColor.setValue(0.7f, 0.7f, 0.7f);
    material->shininess.setValue(1.0f);
    SoComplexity * complexity = new SoComplexity;
    complexity->value.setValue(0.6f);

    this->litStuff->addChild(environment);
    this->litStuff->addChild(material);
    this->litStuff->addChild(complexity);
    this->litStuff->addChild(new SoSphere);

    this->root->addChild(this->myCamera);
    this->root->addChild(this->dirLightManip);
    this->root->addChild(this->litStuff);

    if (build) {
        wxWindow * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        this->setSize(SbVec2s(DEFAULT_WIDTH, DEFAULT_HEIGHT));
    }
}

// The events of the controls are received by this handler, owned by the
// component: deleting it unbinds everything from the controls, which may
// outlive the component (embedded in a window of the application, or the
// component deleted while its widgets are still in their parent). This is
// the pattern of SoWxGraphEditor/SoWxMaterialList. The class is a friend
// and the type of a member of the editor: at file scope, not anonymous.
//
// The definition must stay ABOVE the destructor: `delete this->events`
// needs the complete type, or the wxEvtHandler destructor (the one that
// unbinds the controls) is never run and the bindings dangle (C-01).
class SoWxEditorEvents : public wxEvtHandler {
public:
    SoWxEditorEvents(SoWxDirectionalLightEditor * api, wxWindow * form)
            : api(api), form(form) {}

    template <class Tag>
    void bind(wxWindow * control, const Tag & tag,
              void (SoWxEditorEvents::*method)(wxCommandEvent &)) {
        control->Bind(tag, method, this);
    }

    void bind(wxWindow * control, const wxEventTypeTag<wxWindowDestroyEvent> & tag,
              void (SoWxEditorEvents::*method)(wxWindowDestroyEvent &)) {
        control->Bind(tag, method, this);
    }

    void forward(wxCommandEvent & event,
                 void (SoWxDirectionalLightEditor::*method)(wxCommandEvent &)) {
        // The form is being deleted: its controls (and this handler) go
        // with it, and the widget pointers of the component were or will
        // be nulled by onFormDestroy.
        if (form->IsBeingDeleted() || this->gone) { event.Skip(); return; }
        (api->*method)(event);
    }

    void onColorButton(wxCommandEvent & event) {
        this->forward(event, &SoWxDirectionalLightEditor::onColorButton);
    }
    void onIntensity(wxCommandEvent & event) {
        this->forward(event, &SoWxDirectionalLightEditor::onIntensity);
    }
    void onEditMenu(wxCommandEvent & event) {
        this->forward(event, &SoWxDirectionalLightEditor::onEditMenu);
    }

    // The "Edit" button opens the menu; its items are sent to the button.
    void onEditButton(wxCommandEvent & event) {
        if (form->IsBeingDeleted() || this->gone) { event.Skip(); return; }
        wxWindow * button = static_cast<wxWindow *>(event.GetEventObject());
        wxMenu edit;
        edit.Append(wxID_COPY, "&Copy", "Copy the light to the clipboard");
        edit.Append(wxID_PASTE, "&Paste",
                    "Set the light from a directional light on the clipboard");
        button->PopupMenu(&edit, 0, button->GetSize().GetHeight());
    }

    // The widget pointers of the component dangle once the form is gone.
    void onFormDestroy(wxWindowDestroyEvent & event) {
        event.Skip();
        if (event.GetEventObject() != this->form) return;
        this->gone = true;
        api->widgetDestroyed();
    }

private:
    SoWxDirectionalLightEditor * api;
    wxWindow * form;
    bool gone = false;
};

SoWxDirectionalLightEditor::~SoWxDirectionalLightEditor() {
    // an attached light keeps a reference, and the sensors watch it
    this->detach();
    // the owned handler routes the events of the controls and is bound to
    // them: deleting it unbinds everything (the widgets may outlive the
    // component, C-01)
    delete this->events;
    delete this->colorEditor;
    delete this->clipboard;
    delete this->renderArea;
    delete this->lightSensor;
    delete this->cameraSensor;
    delete this->callbackList;
    this->root->unref();
    this->dirLightManip->unref();
}

/*!
  Builds the editor: the Edit menu and the Color button on top, the preview
  in the middle and the intensity slider at the bottom.
*/
wxWindow *
SoWxDirectionalLightEditor::buildWidget(wxWindow * parent) {
    wxPanel * form = new wxPanel(parent, wxID_ANY);
    this->form = form;
    form->SetName(this->getWidgetName());
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);

    // The component is not a wxEvtHandler: the events go through the owned
    // handler above, which also watches the destruction of the form
    // (C-01, C-02-DLE).
    SoWxEditorEvents * events = new SoWxEditorEvents(this, form);
    this->events = events;

    // A wxMenuBar can only belong to a frame, and the editor may be
    // embedded in a panel: the "Edit" menu is a button opening a popup
    // menu (as the "File" menu of SoWxGraphEditor).
    wxBoxSizer * topSizer = new wxBoxSizer(wxHORIZONTAL);
    wxButton * editButton = new wxButton(form, wxID_ANY, "Edit", wxDefaultPosition,
                                         wxDefaultSize, wxBU_EXACTFIT | wxBORDER_NONE);
    editButton->SetName("edit");
    editButton->SetToolTip("Copy the light to the clipboard, or paste one from it");
    events->bind(editButton, wxEVT_BUTTON, &SoWxEditorEvents::onEditButton);
    events->bind(editButton, wxEVT_MENU, &SoWxEditorEvents::onEditMenu);
    topSizer->Add(editButton, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);

    wxButton * colorButton = new wxButton(form, wxID_ANY, "Color...");
    colorButton->SetName("color");
    colorButton->SetToolTip("Open the color editor on the color of the light");
    events->bind(colorButton, wxEVT_BUTTON, &SoWxEditorEvents::onColorButton);
    topSizer->Add(colorButton, 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(topSizer, 0, wxALL, 2);

    // The render area replaces the sizer of its parent: give it a panel.
    wxPanel * previewPanel = new wxPanel(form, wxID_ANY);
    sizer->Add(previewPanel, 1, wxEXPAND);
    this->renderArea = new SoWxRenderArea(previewPanel);
    this->renderArea->setSceneGraph(this->root);
    this->myCamera->viewAll(this->litStuff,
                            SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);

    wxBoxSizer * intensitySizer = new wxBoxSizer(wxHORIZONTAL);
    wxStaticText * intensityLabel = new wxStaticText(form, wxID_ANY, "Inten");
    intensityLabel->SetToolTip("Intensity of the light, from 0 (off) to 1");
    intensitySizer->Add(intensityLabel, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, 4);
    this->intensitySlider = new wxSlider(form, wxID_ANY, 0, 0, INTENSITY_STEPS);
    this->intensitySlider->SetToolTip("Intensity of the light, from 0 (off) to 1");
    events->bind(this->intensitySlider, wxEVT_SLIDER, &SoWxEditorEvents::onIntensity);
    intensitySizer->Add(this->intensitySlider, 1, wxEXPAND);
    this->intensityValue = new wxStaticText(form, wxID_ANY, "1.00",
                                            wxDefaultPosition, wxDefaultSize,
                                            wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
    intensitySizer->Add(this->intensityValue, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, 4);
    sizer->Add(intensitySizer, 0, wxEXPAND | wxALL, 2);

    form->SetSizer(sizer);

    events->bind(form, wxEVT_DESTROY, &SoWxEditorEvents::onFormDestroy);

    this->renderArea->show();
    this->updateLocalComponents();
    return form;
}

/*!
  The form with the controls was destroyed by wxWidgets (see buildWidget):
  the pointers into it dangle from now on.
*/
void
SoWxDirectionalLightEditor::widgetDestroyed(void) {
    this->form = NULL;
    this->events = NULL; // the handler is going away with the form
    this->renderArea = NULL;
    this->intensitySlider = NULL;
    this->intensityValue = NULL;
}

/*!
  Attaches the editor to the directional light at the tail of \a pathToLight.
  If the path contains a camera, the preview follows its orientation.
*/
void
SoWxDirectionalLightEditor::attach(SoPath * pathToLight) {
    this->detach();
    if (pathToLight == NULL) return;

    pathToLight->ref();
    SoNode * tail = ((SoFullPath *) pathToLight)->getTail();
    if (tail->isOfType(SoDirectionalLight::getClassTypeId())) {
        this->dirLight = (SoDirectionalLight *) tail;
        this->dirLight->ref();

        this->ignoreCallback = TRUE;
        this->copyLight(this->dirLightManip, this->dirLight);
        this->ignoreCallback = FALSE;

        SoSearchAction search;
        search.setType(SoCamera::getClassTypeId());
        search.apply(pathToLight);
        if (search.getPath() != NULL) {
            this->cameraToWatch = (SoCamera *) ((SoFullPath *) search.getPath())->getTail();
            this->cameraToWatch->ref();
            SoWxDirectionalLightEditor::cameraSensorCB(this, NULL);
        }
        else {
            this->myCamera->orientation.setValue(0, 0, 0, 1);
            this->myCamera->position.setValue(0, 0, 0);
            this->myCamera->viewAll(this->litStuff,
                                    SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);
        }

        if (this->isVisible()) this->activate();
        else this->updateLocalComponents();
    }
#if SOWX_DEBUG
    else {
        SoDebugError::postWarning("SoWxDirectionalLightEditor::attach",
                                  "the tail of the path is not a directional light");
    }
#endif
    pathToLight->unref();
}

void
SoWxDirectionalLightEditor::detach(void) {
    if (!this->isAttached()) return;
    this->deactivate();
    if (this->cameraToWatch != NULL) {
        this->cameraToWatch->unref();
        this->cameraToWatch = NULL;
    }
    this->dirLight->unref();
    this->dirLight = NULL;
}

SbBool
SoWxDirectionalLightEditor::isAttached(void) {
    return (this->dirLight != NULL);
}

/*!
  Sets the values of the edited light (and of the attached one) and
  invokes the light changed callbacks.
*/
void
SoWxDirectionalLightEditor::setLight(const SoDirectionalLight & newLight) {
    if (this->dirLight != NULL) {
        this->lightSensor->detach();
        this->copyLight(this->dirLight, &newLight);
        if (this->isVisible()) this->lightSensor->attach(this->dirLight);
    }
    this->ignoreCallback = TRUE;
    this->copyLight(this->dirLightManip, &newLight);
    this->ignoreCallback = FALSE;
    this->updateLocalComponents();
    this->invokeCallbacks();
}

/*!
  Returns the light being edited (the local copy).
*/
const SoDirectionalLight &
SoWxDirectionalLightEditor::getLight(void) const {
    return (*this->dirLightManip);
}

void
SoWxDirectionalLightEditor::addLightChangedCallback(SoWxDirectionalLightEditorCB * f,
                                                    void * userData) {
    this->callbackList->addCallback((SoCallbackListCB *) f, userData);
}

void
SoWxDirectionalLightEditor::removeLightChangedCallback(SoWxDirectionalLightEditorCB * f,
                                                       void * userData) {
    this->callbackList->removeCallback((SoCallbackListCB *) f, userData);
}

void
SoWxDirectionalLightEditor::show(void) {
    SoWxComponent::show();
    if (this->colorEditor != NULL && this->colorEditorVisible)
        this->colorEditor->show();
}

void
SoWxDirectionalLightEditor::hide(void) {
    SoWxComponent::hide();
    if (this->colorEditor != NULL)
        this->colorEditor->hide();
}

void
SoWxDirectionalLightEditor::copyLight(SoDirectionalLight * dst,
                                      const SoDirectionalLight * src) {
    dst->color.setValue(src->color.getValue());
    dst->intensity.setValue(src->intensity.getValue());
    dst->direction.setValue(src->direction.getValue());
}

/*!
  Updates the intensity slider and the color editor from the local light.
*/
void
SoWxDirectionalLightEditor::updateLocalComponents(void) {
    this->ignoreCallback = TRUE;
    if (this->intensitySlider != NULL) {
        const float intensity = this->dirLightManip->intensity.getValue();
        this->intensitySlider->SetValue(int(intensity * INTENSITY_STEPS + 0.5f));
        this->updateIntensityLabel();
    }
    if (this->colorEditor != NULL) {
        this->colorEditor->setColor(this->dirLightManip->color.getValue());
    }
    this->ignoreCallback = FALSE;
}

void
SoWxDirectionalLightEditor::updateIntensityLabel(void) {
    if (this->intensityValue == NULL) return;
    char text[16];
    snprintf(text, sizeof(text), "%.2f", this->dirLightManip->intensity.getValue());
    this->intensityValue->SetLabel(text);
}

void
SoWxDirectionalLightEditor::invokeCallbacks(void) {
    this->callbackList->invokeCallbacks(this->dirLightManip);
}

// The sensors are attached only while the editor is visible.
void
SoWxDirectionalLightEditor::activate(void) {
    this->updateLocalComponents();
    if (this->dirLight == NULL) return;
    if (this->lightSensor->getAttachedNode() == NULL)
        this->lightSensor->attach(this->dirLight);
    if (this->cameraToWatch != NULL) {
        SoWxDirectionalLightEditor::cameraSensorCB(this, NULL);
        if (this->cameraSensor->getAttachedNode() == NULL)
            this->cameraSensor->attach(this->cameraToWatch);
    }
}

void
SoWxDirectionalLightEditor::deactivate(void) {
    this->lightSensor->detach();
    this->cameraSensor->detach();
}

void
SoWxDirectionalLightEditor::onIntensity(wxCommandEvent & event) {
    if (this->ignoreCallback || this->intensitySlider == NULL) return;
    const float intensity = float(event.GetInt()) / INTENSITY_STEPS;
    if (this->dirLight != NULL) {
        this->lightSensor->detach();
        this->dirLight->intensity.setValue(intensity);
        this->lightSensor->attach(this->dirLight);
    }
    this->ignoreCallback = TRUE;
    this->dirLightManip->intensity.setValue(intensity);
    this->ignoreCallback = FALSE;
    this->updateIntensityLabel();
    this->invokeCallbacks();
}

void
SoWxDirectionalLightEditor::onColorButton(wxCommandEvent & /*event*/) {
    // the color editor lives in its own window: once the user has closed
    // the window, the component is stale and is rebuilt (C-19)
    if (this->colorEditor != NULL && this->colorEditorClosed) {
        delete this->colorEditor;
        this->colorEditor = NULL;
    }
    if (this->colorEditor == NULL) {
        this->colorEditor = new SoWxColorEditor(NULL, NULL, FALSE);
        this->colorEditor->setTitle("Directional Light Color");
        this->colorEditor->setCurrentSliders(SoWxColorEditor::RGB_V);
        this->colorEditor->setWindowCloseCallback(
                SoWxDirectionalLightEditor::colorEditorClosedCB, this);
        this->ignoreCallback = TRUE;
        this->colorEditor->setColor(this->dirLightManip->color.getValue());
        this->ignoreCallback = FALSE;
        this->colorEditor->addColorChangedCallback(
                SoWxDirectionalLightEditor::colorEditorCB, this);
        this->colorEditorClosed = FALSE;
    }
    this->colorEditorVisible = TRUE;
    this->colorEditor->show();
}

void
SoWxDirectionalLightEditor::onEditMenu(wxCommandEvent & event) {
    if (event.GetId() == wxID_COPY) this->copyToClipboard();
    else if (event.GetId() == wxID_PASTE) this->pasteFromClipboard();
    else event.Skip();
}

// Edit > Copy: a plain directional light with the values of the edited one
// (the local light is a manip: its dragger must not go on the clipboard).
void
SoWxDirectionalLightEditor::copyToClipboard(void) {
    SoDirectionalLight * light = new SoDirectionalLight;
    light->ref();
    this->copyLight(light, this->dirLightManip);
    this->clipboard->copy(light);
    light->unref();
}

// Edit > Paste: the clipboard calls pasteDoneCB() before paste() returns.
void
SoWxDirectionalLightEditor::pasteFromClipboard(void) {
    this->clipboard->paste(SoWxDirectionalLightEditor::pasteDoneCB, this);
}

// The first directional light of the pasted data, in the order of the
// paths, becomes the edited light (setLight(): the attached light and the
// callbacks too). The list belongs to this callback.
void
SoWxDirectionalLightEditor::pasteDoneCB(void * user, SoPathList * pathList) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    SoSearchAction search;
    search.setType(SoDirectionalLight::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    for (int i = 0; i < pathList->getLength(); i++) {
        search.apply((*pathList)[i]->getTail());
        SoPath * found = search.getPath();
        if (found == NULL) continue;
        editor->setLight(*(SoDirectionalLight *) ((SoFullPath *) found)->getTail());
        break;
    }
    delete pathList;
}

// The user closed the window of the color editor: wxWidgets destroyed it,
// the component is stale and is rebuilt at the next "Color..." (C-19).
void
SoWxDirectionalLightEditor::colorEditorClosedCB(void * user, SoWxComponent *) {
    static_cast<SoWxDirectionalLightEditor *>(user)->colorEditorClosed = TRUE;
}

void
SoWxDirectionalLightEditor::colorEditorCB(void * user, const SbColor * color) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    if (editor->ignoreCallback) return;
    if (editor->dirLight != NULL) {
        editor->lightSensor->detach();
        editor->dirLight->color.setValue(*color);
        editor->lightSensor->attach(editor->dirLight);
    }
    editor->ignoreCallback = TRUE;
    editor->dirLightManip->color.setValue(*color);
    editor->ignoreCallback = FALSE;
    editor->invokeCallbacks();
}

// The light was changed by someone else: update the local copy.
void
SoWxDirectionalLightEditor::lightSensorCB(void * user, SoSensor *) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    if (editor->dirLight == NULL || !editor->isVisible()) return;
    editor->ignoreCallback = TRUE;
    editor->copyLight(editor->dirLightManip, editor->dirLight);
    editor->ignoreCallback = FALSE;
    editor->updateLocalComponents();
    editor->invokeCallbacks();
}

// Keep the preview oriented as the camera of the light's scene.
void
SoWxDirectionalLightEditor::cameraSensorCB(void * user, SoSensor *) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    if (editor->cameraToWatch == NULL) return;
    editor->myCamera->orientation.setValue(editor->cameraToWatch->orientation.getValue());
    editor->myCamera->viewAll(editor->litStuff,
                              SbViewportRegion(DEFAULT_WIDTH, DEFAULT_WIDTH), 2.0f);
}

// The arrow was dragged: update the attached light.
void
SoWxDirectionalLightEditor::dirLightManipCB(void * user, SoDragger *) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    if (editor->ignoreCallback) return;
    if (editor->dirLight != NULL) {
        editor->lightSensor->detach();
        editor->dirLight->direction.setValue(editor->dirLightManip->direction.getValue());
        editor->lightSensor->attach(editor->dirLight);
    }
    editor->invokeCallbacks();
}

void
SoWxDirectionalLightEditor::visibilityChangeCB(void * user, SbBool visible) {
    SoWxDirectionalLightEditor * editor = (SoWxDirectionalLightEditor *) user;
    if (visible) editor->activate();
    else editor->deactivate();
}

const char *
SoWxDirectionalLightEditor::getDefaultWidgetName(void) const {
    return "SoWxDirectionalLightEditor";
}

const char *
SoWxDirectionalLightEditor::getDefaultTitle(void) const {
    return "Dir Light Editor";
}

const char *
SoWxDirectionalLightEditor::getDefaultIconTitle(void) const {
    return "Dir Light Ed";
}
