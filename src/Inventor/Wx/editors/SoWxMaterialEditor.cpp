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
  \class SoWxMaterialEditor Inventor/Wx/editors/SoWxMaterialEditor.h
  \brief The SoWxMaterialEditor class is a component to edit a material,
  made of native wxWidgets controls.
  \ingroup components editors

  On the left a preview: a sphere with the edited material in front of a
  striped backdrop, which shows the transparency. On the right one row for
  each color (ambient, diffuse, specular, emissive): a swatch, a slider and
  a numeric field with the intensity of the color (the V of its HSV value)
  and a "Color..." button that opens a SoWxColorEditor on that color. Then
  the rows of shininess and transparency, the Continuous switch and the
  Accept button. Every control has a tooltip.

  The editor of sogui was a render area with the same controls drawn by
  Coin; this one keeps its API and replaces the user interface. Its title
  is "Material Editor".

  With a parent and embed TRUE the editor is a panel inside the parent: if
  the parent has no sizer, the editor sets one that fills it, otherwise add
  getWidget() to the sizer of the application. Without parent, or with
  embed FALSE, it opens in its own window.

  The editor works on a material of its own (getMaterial()). attach()
  connects it to a SoMaterial (the values at \a index) or to a
  SoVRMLMaterial: the editor shows its values, follows its changes and
  writes the changes of the user into it.

  UpdateFrequency: with CONTINUOUS the attached material and the callbacks
  follow every change made in the editor; with AFTER_ACCEPT they are
  updated when the user presses Accept. setMaterial() updates the attached
  material and does not invoke the callbacks, as setColor() of
  SoWxColorEditor.

  Here is a simple, self-contained example (test-code/docexamples/materialeditor.cpp):

  \code
  // SoWxMaterialEditor: edits the material of a sphere, in its own window.
  // The sphere in the viewer changes while the sliders move.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxMaterialEditor.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoMaterial.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <Inventor/nodes/SoSphere.h>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoMaterial * material = new SoMaterial;
      material->diffuseColor.setValue(0.2f, 0.4f, 0.8f);
      root->addChild(material);
      root->addChild(new SoSphere);

      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->show();
      SoWx::show(window);

      SoWxMaterialEditor * editor = new SoWxMaterialEditor;
      editor->attach(material);   // CONTINUOUS: every change goes to the sphere
      editor->show();

      SoWx::mainLoop();

      delete editor;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxMaterialSliderSet, SoWxColorEditor, SoWxMaterialList
*/

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "Inventor/Wx/editors/SoWxMaterialEditor.h"
#include "Inventor/Wx/editors/SoWxColorEditor.h"
#include "Inventor/Wx/SoWxRenderArea.h"

#include "sowxdefs.h"

#include <Inventor/SbColor.h>
#include <Inventor/SoDB.h>
#include <Inventor/SbPList.h>
#include <Inventor/SbViewportRegion.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoComplexity.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoLightModel.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoOrthographicCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/sensors/SoFieldSensor.h>
#include <Inventor/sensors/SoNodeSensor.h>
#include <Inventor/sensors/SoSensorManager.h>
#ifdef HAVE_SOVRMLMATERIAL
#include <Inventor/VRMLnodes/SoVRMLMaterial.h>
#endif

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>

#include <cmath>

// *************************************************************************

namespace {

    // the rows of the editor
    enum Row { AMBIENT, DIFFUSE, SPECULAR, EMISSIVE, SHININESS, TRANSPARENCY, ROWS };
    const int COLORS = SHININESS;

    const char * const rowLabels[ROWS] = {
        "Ambient", "Diffuse", "Specular", "Emissive", "Shininess", "Transparency"
    };
    // widget names: "<name>", "<name>Value", "<name>Color", "<name>Swatch"
    const char * const rowNames[ROWS] = {
        "ambient", "diffuse", "specular", "emissive", "shininess", "transparency"
    };
    const char * const rowTips[ROWS] = {
        "Intensity of the ambient color: the light reflected from the ambient light",
        "Intensity of the diffuse color: the base color of the surface",
        "Intensity of the specular color: the color of the highlights",
        "Intensity of the emissive color: the light emitted by the surface",
        "Shininess: from wide, dull highlights (0) to small, sharp ones (1)",
        "Transparency: from opaque (0) to fully transparent (1)"
    };

    const int SLIDER_STEPS = 1000;
    const int PREVIEW_SIZE = 140;

    enum Attachment { DETACHED, MATERIAL, VRMLMATERIAL };

    wxColour
    toWx(const SbColor & color) {
        return wxColour((unsigned char) (color[0] * 255.0f + 0.5f),
                        (unsigned char) (color[1] * 255.0f + 0.5f),
                        (unsigned char) (color[2] * 255.0f + 0.5f));
    }

    float
    clamp01(float v) {
        return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    }

    // value at index of a field, or its last value (Open Inventor rule for
    // fields shorter than the others)
    template <class Field, class Value>
    Value
    valueAt(const Field & field, int index, const Value & fallback) {
        const int num = field.getNum();
        if (num == 0) return fallback;
        return field[index < num ? index : num - 1];
    }

    template <class Field, class Value>
    void
    setIfChanged(Field & field, int index, const Value & value) {
        const int num = field.getNum();
        if (index < num && field[index] == value) return;
        // an index past the end fills [num, index) with the value: Coin
        // would otherwise expand the array with uninitialized elements
        // (C-16, the "last value repeats" rule of the multi-value fields)
        if (index >= num) {
            const Value last = num > 0 ? field[num - 1] : value;
            for (int i = num; i < index; i++) field.set1Value(i, last);
        }
        field.set1Value(index, value);
    }
    // stripes behind the sphere: they show the transparency
    SoSeparator *
    makeBackdrop(void) {
        SoSeparator * backdrop = new SoSeparator;
        SoLightModel * model = new SoLightModel;
        model->model = SoLightModel::BASE_COLOR;
        backdrop->addChild(model);
        SoTranslation * start = new SoTranslation;
        start->translation.setValue(-1.05f, 0.0f, -2.0f);
        backdrop->addChild(start);
        for (int i = 0; i < 4; i++) {
            SoBaseColor * color = new SoBaseColor;
            const float gray = (i % 2) ? 0.85f : 0.25f;
            color->rgb.setValue(gray, gray, gray);
            SoCube * stripe = new SoCube;
            stripe->width = 0.7f;
            stripe->height = 3.0f;
            stripe->depth = 0.1f;
            backdrop->addChild(color);
            backdrop->addChild(stripe);
            SoTranslation * next = new SoTranslation;
            next->translation.setValue(0.7f, 0.0f, 0.0f);
            backdrop->addChild(next);
        }
        return backdrop;
    }

} // namespace

// *************************************************************************

class SoWxMaterialEditorP {
public:
    explicit SoWxMaterialEditorP(SoWxMaterialEditor * api);
    ~SoWxMaterialEditorP();

    SoWxMaterialEditor * api;
    // the edited material, also the one of the preview
    SoMaterial * material;
    int update;             // SoGuiMaterialEditor::UpdateFrequency
    bool embedded;
    // AFTER_ACCEPT: the editor holds a change not yet accepted
    bool pending;
    SbPList callbacks;

    Attachment attachment;
    SoNode * attached;      // SoMaterial or SoVRMLMaterial, ref'ed
    int index;
    SoNodeSensor * attachmentSensor;
    // the editor writes the attached material: ignore its sensor
    bool writing;

    // hue and saturation of each color, kept so that a color brought to
    // black by its slider gets them back
    float hue[COLORS];
    float saturation[COLORS];

    // getEditor()
    SoGuiMaterialEditor * node;
    void syncNode(void);

    // the color editor opened by the "Color..." buttons
    SoWxColorEditor * colorEditor;
    bool colorEditorClosed;
    int colorEditorRow;

    // the preview
    SoSeparator * root;
    SoOrthographicCamera * camera;
    SoWxRenderArea * renderArea;

    // widgets
    wxPanel * form;
    wxPanel * swatches[COLORS];
    wxSlider * sliders[ROWS];
    wxSpinCtrlDouble * spins[ROWS];
    wxButton * colorButtons[COLORS];
    wxCheckBox * continuous;
    wxButton * accept;

    wxWindow * build(wxWindow * parent);
    void updateWidgets(void);
    void updateLayout(void);
    float rowValue(int row) const;

    // the user changed the material
    void userChanged(void);
    void rowChanged(int row, float value);
    void readAttachment(void);
    void writeAttachment(void);
    void invokeCallbacks(void);
    void openColorEditor(int row);

    static void attachmentCB(void * closure, SoSensor * sensor);
    static void colorEditorCB(void * closure, const SbColor * color);
    static void colorEditorClosedCB(void * closure, SoWxComponent * component);

    void onSlider(wxCommandEvent & event);
    void onSpin(wxSpinDoubleEvent & event);
    void onColorButton(wxCommandEvent & event);
    void onSwatch(wxMouseEvent & event);
    void onContinuous(wxCommandEvent & event);
    void onAccept(wxCommandEvent & event);
    void onDestroy(wxWindowDestroyEvent & event);
};

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

SoWxMaterialEditorP::SoWxMaterialEditorP(SoWxMaterialEditor * api)
        : api(api), update(SoGuiMaterialEditor::CONTINUOUS), embedded(false),
          pending(false), attachment(DETACHED), attached(NULL), index(0),
          writing(false), node(NULL), colorEditor(NULL),
          colorEditorClosed(false), colorEditorRow(0), renderArea(NULL),
          form(NULL), continuous(NULL), accept(NULL) {
    for (int i = 0; i < ROWS; i++) {
        this->sliders[i] = NULL;
        this->spins[i] = NULL;
    }
    for (int i = 0; i < COLORS; i++) {
        this->swatches[i] = NULL;
        this->colorButtons[i] = NULL;
        this->hue[i] = 0.0f;
        this->saturation[i] = 0.0f;
    }
    this->material = new SoMaterial;
    this->material->ref();

    // priority 0: the editor follows a change of the material at once, not
    // at the next idle time
    this->attachmentSensor = new SoNodeSensor(SoWxMaterialEditorP::attachmentCB, this);
    this->attachmentSensor->setPriority(0);

    // the preview: a lit sphere in front of the backdrop
    this->root = new SoSeparator;
    this->root->ref();
    this->camera = new SoOrthographicCamera;
    this->camera->position.setValue(0.0f, 0.0f, 5.0f);
    this->camera->height = 2.6f;
    this->camera->nearDistance = 1.0f;
    this->camera->farDistance = 10.0f;
    SoDirectionalLight * light = new SoDirectionalLight;
    light->direction.setValue(-0.4f, -0.4f, -1.0f);
    SoComplexity * complexity = new SoComplexity;
    complexity->value = 0.8f;
    this->root->addChild(this->camera);
    this->root->addChild(light);
    this->root->addChild(makeBackdrop());
    this->root->addChild(complexity);
    this->root->addChild(this->material);
    this->root->addChild(new SoSphere);
}

SoWxMaterialEditorP::~SoWxMaterialEditorP() {
    delete this->colorEditor;
    delete this->renderArea;
    delete this->attachmentSensor;
    if (this->node) {
        // The node of sogui (common/nodes/MaterialEditor.cpp.in) does not
        // delete its sensors: one still in the delay queue would run on the
        // deleted node. Let them run while it lives.
        SoDB::getSensorManager()->processDelayQueue(FALSE);
        this->node->unref();
    }
    this->root->unref();
    this->material->unref();
}

void
SoWxMaterialEditorP::syncNode(void) {
    if (!this->node) return;
    // the material is not given to the node: it would copy its first
    // values to the attached material, whatever the index
    if (this->node->update.getValue() != this->update)
        this->node->update.setValue(this->update);
    if (this->node->index.getValue() != this->index)
        this->node->index.setValue((short) this->index);
}

wxWindow *
SoWxMaterialEditorP::build(wxWindow * parent) {
    this->form = new wxPanel(parent, wxID_ANY);
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);

    // The render area replaces the sizer of its parent: give it a panel.
    wxPanel * previewPanel = new wxPanel(this->form, wxID_ANY, wxDefaultPosition,
                                         wxSize(PREVIEW_SIZE, PREVIEW_SIZE));
    previewPanel->SetName("preview");
    previewPanel->SetMinSize(wxSize(PREVIEW_SIZE, PREVIEW_SIZE));
    // square, at the top: an embedded editor may be taller than its rows
    sizer->Add(previewPanel, 0, wxALIGN_TOP | wxALL, 4);
    this->renderArea = new SoWxRenderArea(previewPanel);
    this->renderArea->setTransparencyType(SoGLRenderAction::SORTED_OBJECT_BLEND);
    this->renderArea->setBackgroundColor(SbColor(0.5f, 0.5f, 0.5f));
    this->renderArea->setSceneGraph(this->root);
    this->renderArea->getWidget()->SetToolTip("Preview of the material");

    wxBoxSizer * controls = new wxBoxSizer(wxVERTICAL);
    wxFlexGridSizer * rows = new wxFlexGridSizer(5, 4, 6);
    rows->AddGrowableCol(2, 1);
    for (int i = 0; i < ROWS; i++) {
        wxStaticText * label = new wxStaticText(this->form, wxID_ANY, rowLabels[i]);
        label->SetToolTip(rowTips[i]);
        rows->Add(label, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

        if (i < COLORS) {
            this->swatches[i] = new wxPanel(this->form, wxID_ANY, wxDefaultPosition,
                                            wxSize(28, 20), wxBORDER_SUNKEN);
            this->swatches[i]->SetName(wxString(rowNames[i]) + "Swatch");
            this->swatches[i]->SetToolTip(wxString::Format(
                    "The %s color: click to edit it", wxString(rowNames[i])));
            this->swatches[i]->Bind(wxEVT_LEFT_DOWN, &SoWxMaterialEditorP::onSwatch, this);
            rows->Add(this->swatches[i], 0, wxALIGN_CENTER_VERTICAL);
        } else {
            rows->AddSpacer(0);
        }

        this->sliders[i] = new wxSlider(this->form, wxID_ANY, 0, 0, SLIDER_STEPS,
                                        wxDefaultPosition, wxSize(140, -1));
        this->sliders[i]->SetName(rowNames[i]);
        this->sliders[i]->SetToolTip(rowTips[i]);
        this->sliders[i]->Bind(wxEVT_SLIDER, &SoWxMaterialEditorP::onSlider, this);
        rows->Add(this->sliders[i], 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);

        this->spins[i] = new wxSpinCtrlDouble(this->form, wxID_ANY, wxEmptyString,
                                              wxDefaultPosition, wxDefaultSize,
                                              wxSP_ARROW_KEYS, 0.0, 1.0, 0.0, 0.01);
        this->spins[i]->SetDigits(3);
        this->spins[i]->SetName(wxString(rowNames[i]) + "Value");
        this->spins[i]->SetToolTip(rowTips[i]);
        this->spins[i]->Bind(wxEVT_SPINCTRLDOUBLE, &SoWxMaterialEditorP::onSpin, this);
        rows->Add(this->spins[i], 0, wxALIGN_CENTER_VERTICAL);

        if (i < COLORS) {
            this->colorButtons[i] = new wxButton(this->form, wxID_ANY, "Color...",
                                                 wxDefaultPosition, wxDefaultSize,
                                                 wxBU_EXACTFIT);
            this->colorButtons[i]->SetName(wxString(rowNames[i]) + "Color");
            this->colorButtons[i]->SetToolTip(wxString::Format(
                    "Open the color editor on the %s color", wxString(rowNames[i])));
            this->colorButtons[i]->Bind(wxEVT_BUTTON, &SoWxMaterialEditorP::onColorButton, this);
            rows->Add(this->colorButtons[i], 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        } else {
            rows->AddSpacer(0);
        }
    }
    controls->Add(rows, 0, wxEXPAND | wxTOP, 4);

    wxBoxSizer * buttons = new wxBoxSizer(wxHORIZONTAL);
    this->continuous = new wxCheckBox(this->form, wxID_ANY, "Continuous");
    this->continuous->SetName("continuous");
    this->continuous->SetToolTip("On: the material follows every change. "
                                 "Off: it changes when you press Accept");
    this->continuous->Bind(wxEVT_CHECKBOX, &SoWxMaterialEditorP::onContinuous, this);
    buttons->Add(this->continuous, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
    this->accept = new wxButton(this->form, wxID_ANY, "Accept");
    this->accept->SetName("accept");
    this->accept->SetToolTip("Apply the changes to the material");
    this->accept->Bind(wxEVT_BUTTON, &SoWxMaterialEditorP::onAccept, this);
    buttons->Add(this->accept, 0, wxALIGN_CENTER_VERTICAL);
    controls->Add(buttons, 0, wxALIGN_RIGHT | wxALL, 4);

    sizer->Add(controls, 0, wxEXPAND);
    this->form->SetSizer(sizer);
    // wxWidgets may destroy the panel (the user closes the window): the
    // editor stays usable without widgets
    this->form->Bind(wxEVT_DESTROY, &SoWxMaterialEditorP::onDestroy, this);

    // embedded in a parent without sizer: fill it
    if (this->embedded && parent->GetSizer() == NULL) {
        wxBoxSizer * parentSizer = new wxBoxSizer(wxVERTICAL);
        parentSizer->Add(this->form, 1, wxEXPAND);
        parent->SetSizer(parentSizer);
    }

    this->renderArea->show();
    this->updateLayout();
    this->updateWidgets();
    return this->form;
}

void
SoWxMaterialEditorP::updateLayout(void) {
    if (!this->form) return;
    const bool cont = this->update == SoGuiMaterialEditor::CONTINUOUS;
    this->continuous->SetValue(cont);
    this->accept->Enable(!cont);
    this->form->Layout();
    if (this->embedded && this->form->GetParent()) this->form->GetParent()->Layout();
}

float
SoWxMaterialEditorP::rowValue(int row) const {
    const SoMaterial * m = this->material;
    SbColor color;
    switch (row) {
        case AMBIENT: color = m->ambientColor[0]; break;
        case DIFFUSE: color = m->diffuseColor[0]; break;
        case SPECULAR: color = m->specularColor[0]; break;
        case EMISSIVE: color = m->emissiveColor[0]; break;
        case SHININESS: return m->shininess[0];
        case TRANSPARENCY:
        default: return m->transparency[0];
    }
    float h, s, v;
    color.getHSVValue(h, s, v);
    return v;
}

void
SoWxMaterialEditorP::updateWidgets(void) {
    const SoMFColor * colors[COLORS] = {
        &this->material->ambientColor, &this->material->diffuseColor,
        &this->material->specularColor, &this->material->emissiveColor
    };
    for (int i = 0; i < COLORS; i++) {
        // remember hue and saturation of the colors that have them
        float h, s, v;
        (*colors[i])[0].getHSVValue(h, s, v);
        if (v > 0.0f && s > 0.0f) this->hue[i] = h;
        if (v > 0.0f) this->saturation[i] = s;
    }
    if (!this->form) return;
    for (int i = 0; i < COLORS; i++) {
        this->swatches[i]->SetBackgroundColour(toWx((*colors[i])[0]));
        this->swatches[i]->Refresh();
    }
    for (int i = 0; i < ROWS; i++) {
        const float value = this->rowValue(i);
        // SetValue() of wxSlider and wxSpinCtrlDouble sends no event
        const int position = (int) std::floor(value * SLIDER_STEPS + 0.5f);
        if (this->sliders[i]->GetValue() != position) this->sliders[i]->SetValue(position);
        if (std::fabs(this->spins[i]->GetValue() - value) > 0.0005)
            this->spins[i]->SetValue(value);
    }
}

void
SoWxMaterialEditorP::userChanged(void) {
    this->updateWidgets();
    if (this->update == SoGuiMaterialEditor::CONTINUOUS) {
        this->writeAttachment();
        this->invokeCallbacks();
    } else {
        this->pending = true;
    }
}

void
SoWxMaterialEditorP::rowChanged(int row, float value) {
    value = clamp01(value);
    SoMaterial * m = this->material;
    if (row < COLORS) {
        SoMFColor * fields[COLORS] = {
            &m->ambientColor, &m->diffuseColor, &m->specularColor, &m->emissiveColor
        };
        SbColor color;
        color.setHSVValue(this->hue[row], this->saturation[row], value);
        if ((*fields[row])[0] == color) return;
        fields[row]->setValue(color);
    } else {
        SoMFFloat & field = (row == SHININESS) ? m->shininess : m->transparency;
        if (field[0] == value) return;
        field.setValue(value);
    }
    this->userChanged();
}

// The attached material into the one of the editor.
void
SoWxMaterialEditorP::readAttachment(void) {
    SoMaterial * m = this->material;
    if (this->attachment == MATERIAL) {
        const SoMaterial * a = (const SoMaterial *) this->attached;
        const int i = this->index;
        setIfChanged(m->ambientColor, 0, valueAt(a->ambientColor, i, SbColor(0.2f, 0.2f, 0.2f)));
        setIfChanged(m->diffuseColor, 0, valueAt(a->diffuseColor, i, SbColor(0.8f, 0.8f, 0.8f)));
        setIfChanged(m->specularColor, 0, valueAt(a->specularColor, i, SbColor(0, 0, 0)));
        setIfChanged(m->emissiveColor, 0, valueAt(a->emissiveColor, i, SbColor(0, 0, 0)));
        setIfChanged(m->shininess, 0, valueAt(a->shininess, i, 0.2f));
        setIfChanged(m->transparency, 0, valueAt(a->transparency, i, 0.0f));
    }
#ifdef HAVE_SOVRMLMATERIAL
    else if (this->attachment == VRMLMATERIAL) {
        const SoVRMLMaterial * a = (const SoVRMLMaterial *) this->attached;
        // VRML has an ambient intensity: a gray ambient color here
        const float ambient = a->ambientIntensity.getValue();
        setIfChanged(m->ambientColor, 0, SbColor(ambient, ambient, ambient));
        setIfChanged(m->diffuseColor, 0, a->diffuseColor.getValue());
        setIfChanged(m->specularColor, 0, a->specularColor.getValue());
        setIfChanged(m->emissiveColor, 0, a->emissiveColor.getValue());
        setIfChanged(m->shininess, 0, a->shininess.getValue());
        setIfChanged(m->transparency, 0, a->transparency.getValue());
    }
#endif
}

// The material of the editor into the attached one.
void
SoWxMaterialEditorP::writeAttachment(void) {
    const SoMaterial * m = this->material;
    this->writing = true;
    if (this->attachment == MATERIAL) {
        SoMaterial * a = (SoMaterial *) this->attached;
        const int i = this->index;
        setIfChanged(a->ambientColor, i, m->ambientColor[0]);
        setIfChanged(a->diffuseColor, i, m->diffuseColor[0]);
        setIfChanged(a->specularColor, i, m->specularColor[0]);
        setIfChanged(a->emissiveColor, i, m->emissiveColor[0]);
        setIfChanged(a->shininess, i, m->shininess[0]);
        setIfChanged(a->transparency, i, m->transparency[0]);
    }
#ifdef HAVE_SOVRMLMATERIAL
    else if (this->attachment == VRMLMATERIAL) {
        SoVRMLMaterial * a = (SoVRMLMaterial *) this->attached;
        float h, s, v;
        m->ambientColor[0].getHSVValue(h, s, v);
        if (a->ambientIntensity.getValue() != v) a->ambientIntensity = v;
        if (a->diffuseColor.getValue() != m->diffuseColor[0]) a->diffuseColor = m->diffuseColor[0];
        if (a->specularColor.getValue() != m->specularColor[0]) a->specularColor = m->specularColor[0];
        if (a->emissiveColor.getValue() != m->emissiveColor[0]) a->emissiveColor = m->emissiveColor[0];
        if (a->shininess.getValue() != m->shininess[0]) a->shininess = m->shininess[0];
        if (a->transparency.getValue() != m->transparency[0]) a->transparency = m->transparency[0];
    }
#endif
    this->writing = false;
}

void
SoWxMaterialEditorP::invokeCallbacks(void) {
    // a copy: a callback may remove itself
    SbPList list(this->callbacks);
    for (int i = 0; i + 1 < list.getLength(); i += 2) {
        SoWxMaterialEditorCB * cb = (SoWxMaterialEditorCB *) list[i];
        cb(list[i + 1], this->material);
    }
}

// The attached material changed: show its values.
void
SoWxMaterialEditorP::attachmentCB(void * closure, SoSensor *) {
    SoWxMaterialEditorP * me = static_cast<SoWxMaterialEditorP *>(closure);
    if (me->writing) return;
    me->readAttachment();
    me->updateWidgets();
}

// The color editor changed the color of the editor's material.
void
SoWxMaterialEditorP::colorEditorCB(void * closure, const SbColor *) {
    SoWxMaterialEditorP * me = static_cast<SoWxMaterialEditorP *>(closure);
    me->userChanged();
}

// The user closed the window of the color editor: wxWidgets destroys it,
// the component is deleted at the next opening.
void
SoWxMaterialEditorP::colorEditorClosedCB(void * closure, SoWxComponent *) {
    static_cast<SoWxMaterialEditorP *>(closure)->colorEditorClosed = true;
}

void
SoWxMaterialEditorP::openColorEditor(int row) {
    if (this->colorEditor && this->colorEditorClosed) {
        delete this->colorEditor;
        this->colorEditor = NULL;
    }
    if (this->colorEditor == NULL) {
        this->colorEditor = new SoWxColorEditor(NULL, NULL, FALSE);
        this->colorEditor->setWindowCloseCallback(SoWxMaterialEditorP::colorEditorClosedCB, this);
        this->colorEditor->addColorChangedCallback(SoWxMaterialEditorP::colorEditorCB, this);
        this->colorEditorClosed = false;
    }
    SoMaterial * m = this->material;
    SoMFColor * fields[COLORS] = {
        &m->ambientColor, &m->diffuseColor, &m->specularColor, &m->emissiveColor
    };
    this->colorEditorRow = row;
    // the color editor writes the color of the editor's material
    this->colorEditor->attach(fields[row], 0, m);
    SbString title(rowLabels[row]);
    title += " Color";
    this->colorEditor->setTitle(title.getString());
    this->colorEditor->show();
}

void
SoWxMaterialEditorP::onSlider(wxCommandEvent & event) {
    for (int i = 0; i < ROWS; i++) {
        if (event.GetEventObject() == this->sliders[i]) {
            this->rowChanged(i, float(event.GetInt()) / SLIDER_STEPS);
            return;
        }
    }
}

void
SoWxMaterialEditorP::onSpin(wxSpinDoubleEvent & event) {
    for (int i = 0; i < ROWS; i++) {
        if (event.GetEventObject() == this->spins[i]) {
            this->rowChanged(i, (float) event.GetValue());
            return;
        }
    }
}

void
SoWxMaterialEditorP::onColorButton(wxCommandEvent & event) {
    for (int i = 0; i < COLORS; i++) {
        if (event.GetEventObject() == this->colorButtons[i]) {
            this->openColorEditor(i);
            return;
        }
    }
}

void
SoWxMaterialEditorP::onSwatch(wxMouseEvent & event) {
    for (int i = 0; i < COLORS; i++) {
        if (event.GetEventObject() == this->swatches[i]) {
            this->openColorEditor(i);
            return;
        }
    }
    event.Skip();
}

void
SoWxMaterialEditorP::onContinuous(wxCommandEvent & event) {
    PUBLIC(this)->setUpdateFrequency(event.IsChecked() ?
                                     SoWxMaterialEditor::CONTINUOUS :
                                     SoWxMaterialEditor::AFTER_ACCEPT);
}

void
SoWxMaterialEditorP::onAccept(wxCommandEvent &) {
    this->writeAttachment();
    this->pending = false;
    this->invokeCallbacks();
}

void
SoWxMaterialEditorP::onDestroy(wxWindowDestroyEvent & event) {
    // the destruction of the children reaches the panel too
    event.Skip();
    if (event.GetEventObject() != this->form) return;
    this->form = NULL;
    for (int i = 0; i < ROWS; i++) {
        this->sliders[i] = NULL;
        this->spins[i] = NULL;
    }
    for (int i = 0; i < COLORS; i++) {
        this->swatches[i] = NULL;
        this->colorButtons[i] = NULL;
    }
    this->continuous = NULL;
    this->accept = NULL;
}

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxMaterialEditor);

/*!
  Constructor: the editor in \a parent (embedded) or in its own window.
*/
SoWxMaterialEditor::SoWxMaterialEditor(wxWindow * parent, const char * name, SbBool embed)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxMaterialEditorP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the derived classes: with \a build FALSE they
  build the widgets themselves.
*/
SoWxMaterialEditor::SoWxMaterialEditor(wxWindow * parent, const char * const name,
                                       SbBool embed, SbBool build)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxMaterialEditorP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(build);
}

/*!
  Common code of the constructors.
*/
void
SoWxMaterialEditor::constructor(SbBool build) {
    this->setClassName("SoWxMaterialEditor");
    if (build) {
        wxWindow * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        if (!PRIVATE(this)->embedded) {
            const wxSize size = w->GetSizer()->GetMinSize();
            this->setSize(SbVec2s((short) size.GetWidth(), (short) size.GetHeight()));
        }
    }
}

/*!
  Destructor. Detaches the editor; embedded, its panel is removed from the
  parent.
*/
SoWxMaterialEditor::~SoWxMaterialEditor(void) {
    this->detach();
    // the color editor and the preview first: they live in windows of
    // their own or inside the panel
    delete PRIVATE(this)->colorEditor;
    PRIVATE(this)->colorEditor = NULL;
    delete PRIVATE(this)->renderArea;
    PRIVATE(this)->renderArea = NULL;
    // Embedded: the panel lives in a window of the application, remove it
    // (its handlers point to this editor). In its own window the frame is
    // deleted by SoWxComponent.
    wxWindow * form = PRIVATE(this)->form;
    if (form != NULL) {
        form->Unbind(wxEVT_DESTROY, &SoWxMaterialEditorP::onDestroy, PRIVATE(this));
        PRIVATE(this)->form = NULL;   // no updates while it goes
        if (PRIVATE(this)->embedded) {
            wxWindow * parent = form->GetParent();
            form->Destroy();
            if (parent) parent->Layout();
        }
    }
    delete PRIVATE(this);
}

/*!
  Builds the controls of the editor in \a parent.
*/
wxWindow *
SoWxMaterialEditor::buildWidget(wxWindow * parent) {
    wxWindow * w = PRIVATE(this)->build(parent);
    w->SetName(this->getWidgetName());
    return w;
}

/*!
  Attaches the editor to the values at \a index of \a material: the editor
  shows them, follows their changes and writes the changes of the user.
*/
void
SoWxMaterialEditor::attach(SoMaterial * material, int index) {
    this->detach();
    if (material == NULL) return;
    material->ref();
    PRIVATE(this)->attachment = MATERIAL;
    PRIVATE(this)->attached = material;
    PRIVATE(this)->index = index < 0 ? 0 : index;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->attachmentSensor->attach(material);
    SoWxMaterialEditorP::attachmentCB(PRIVATE(this), NULL);
}

/*!
  Attaches the editor to a VRML material. Its ambient intensity is shown
  as a gray ambient color.
*/
void
SoWxMaterialEditor::attach(SoVRMLMaterial * material) {
    this->detach();
#ifdef HAVE_SOVRMLMATERIAL
    if (material == NULL) return;
    material->ref();
    PRIVATE(this)->attachment = VRMLMATERIAL;
    PRIVATE(this)->attached = material;
    PRIVATE(this)->index = 0;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->attachmentSensor->attach(material);
    SoWxMaterialEditorP::attachmentCB(PRIVATE(this), NULL);
#else
    (void) material;
#endif
}

/*!
  Detaches the editor from the attached material, if any.
*/
void
SoWxMaterialEditor::detach(void) {
    if (PRIVATE(this)->attachment == DETACHED) return;
    PRIVATE(this)->attachmentSensor->detach();
    SoNode * node = PRIVATE(this)->attached;
    PRIVATE(this)->attachment = DETACHED;
    PRIVATE(this)->attached = NULL;
    PRIVATE(this)->index = 0;
    PRIVATE(this)->pending = false;
    PRIVATE(this)->syncNode();
    node->unref();
}

/*!
  Returns TRUE if the editor is attached to a SoMaterial.
*/
SbBool
SoWxMaterialEditor::isAttached(void) {
    return PRIVATE(this)->attachment != DETACHED;
}

/*!
  Returns TRUE if the editor is attached to a SoVRMLMaterial.
*/
SbBool
SoWxMaterialEditor::isAttachedVRML(void) {
    return PRIVATE(this)->attachment == VRMLMATERIAL;
}

/*!
  Adds a callback invoked with \a userdata and the material of the editor
  when the user changes it (see setUpdateFrequency()).
*/
void
SoWxMaterialEditor::addMaterialChangedCallback(SoWxMaterialEditorCB * callback,
                                               void * closure) {
    PRIVATE(this)->callbacks.append((void *) callback);
    PRIVATE(this)->callbacks.append(closure);
}

/*!
  Removes a callback added with addMaterialChangedCallback().
*/
void
SoWxMaterialEditor::removeMaterialChangedCallback(SoWxMaterialEditorCB * callback,
                                                  void * closure) {
    SbPList & list = PRIVATE(this)->callbacks;
    for (int i = list.getLength() - 2; i >= 0; i -= 2) {
        if (list[i] == (void *) callback && list[i + 1] == closure) {
            list.remove(i + 1);
            list.remove(i);
        }
    }
}

/*!
  CONTINUOUS: the attached material and the callbacks follow every change.
  AFTER_ACCEPT: they are updated by the Accept button. Going back to
  CONTINUOUS applies a change not yet accepted.
*/
void
SoWxMaterialEditor::setUpdateFrequency(SoWxMaterialEditor::UpdateFrequency frequency) {
    PRIVATE(this)->update = (int) frequency;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    if (frequency == CONTINUOUS && PRIVATE(this)->pending) {
        PRIVATE(this)->pending = false;
        PRIVATE(this)->writeAttachment();
        PRIVATE(this)->invokeCallbacks();
    }
}

/*!
  Returns the update frequency (see setUpdateFrequency()).
*/
SoWxMaterialEditor::UpdateFrequency
SoWxMaterialEditor::getUpdateFrequency(void) const {
    return (UpdateFrequency) PRIVATE(this)->update;
}

/*!
  Sets the material shown by the editor (the first values of \a material)
  and of the attached material. The callbacks are not invoked.
*/
void
SoWxMaterialEditor::setMaterial(const SoMaterial & material) {
    SoMaterial * m = PRIVATE(this)->material;
    setIfChanged(m->ambientColor, 0, valueAt(material.ambientColor, 0, SbColor(0.2f, 0.2f, 0.2f)));
    setIfChanged(m->diffuseColor, 0, valueAt(material.diffuseColor, 0, SbColor(0.8f, 0.8f, 0.8f)));
    setIfChanged(m->specularColor, 0, valueAt(material.specularColor, 0, SbColor(0, 0, 0)));
    setIfChanged(m->emissiveColor, 0, valueAt(material.emissiveColor, 0, SbColor(0, 0, 0)));
    setIfChanged(m->shininess, 0, valueAt(material.shininess, 0, 0.2f));
    setIfChanged(m->transparency, 0, valueAt(material.transparency, 0, 0.0f));
    PRIVATE(this)->pending = false;
    PRIVATE(this)->writeAttachment();
    PRIVATE(this)->updateWidgets();
}

/*!
  Sets the material shown by the editor from a VRML material, whose
  ambient intensity becomes a gray ambient color.
*/
void
SoWxMaterialEditor::setMaterial(const SoVRMLMaterial & material) {
#ifdef HAVE_SOVRMLMATERIAL
    SoMaterial * copy = new SoMaterial;
    copy->ref();
    const float ambient = material.ambientIntensity.getValue();
    copy->ambientColor.setValue(ambient, ambient, ambient);
    copy->diffuseColor.setValue(material.diffuseColor.getValue());
    copy->specularColor.setValue(material.specularColor.getValue());
    copy->emissiveColor.setValue(material.emissiveColor.getValue());
    copy->shininess.setValue(material.shininess.getValue());
    copy->transparency.setValue(material.transparency.getValue());
    this->setMaterial(*copy);
    copy->unref();
#else
    (void) material;
#endif
}

/*!
  Returns the material shown by the editor.
*/
const SoMaterial &
SoWxMaterialEditor::getMaterial(void) const {
    return *PRIVATE(this)->material;
}

/*!
  Returns a SoGuiMaterialEditor node that follows the update frequency and
  the index of the editor. Created at the first call. The attached
  material is not given to the node: its own logic would write the first
  values of the material at the index of the editor.

  With SGI Open Inventor it returns NULL: the node of sogui does not work
  with it (its built-in scene and parts are Coin-only).
*/
SoGuiMaterialEditor *
SoWxMaterialEditor::getEditor(void) const {
#ifdef HAVE_OIV
    SoDebugError::postWarning("SoWxMaterialEditor::getEditor",
                              "not available with SGI Open Inventor");
    return NULL;
#else
    SoWxMaterialEditorP * p = PRIVATE(this);
    if (p->node == NULL) {
        p->node = new SoGuiMaterialEditor;
        p->node->ref();
        p->syncNode();
    }
    return p->node;
#endif
}

// Documented in superclass.
const char *
SoWxMaterialEditor::getDefaultWidgetName(void) const {
    return "SoWxMaterialEditor";
}

// Documented in superclass.
const char *
SoWxMaterialEditor::getDefaultTitle(void) const {
    return "Material Editor";
}

// Documented in superclass.
const char *
SoWxMaterialEditor::getDefaultIconTitle(void) const {
    return "MatEd";
}

#undef PRIVATE
#undef PUBLIC
