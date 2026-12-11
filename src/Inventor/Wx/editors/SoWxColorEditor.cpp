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
  \class SoWxColorEditor Inventor/Wx/editors/SoWxColorEditor.h
  \brief Component to edit a color, made of native wxWidgets controls.

  The window holds a swatch with the current color, one row (slider and
  numeric field) for each component of the current slider set (R, G, B,
  H, S, V), a choice of the slider set, the WYSIWYG and Continuous
  switches, the Accept button and a "Pick..." button that opens the color
  dialog of the platform.

  The editor of sogui drew the same controls with Coin in an OpenGL render
  area; this one keeps its API and replaces the user interface. The
  SoGuiColorEditor node returned by getEditor() (used by the material
  editor of sogui) is created only on request and follows the editor.

  With a parent and embed TRUE the editor is a panel inside the parent: if
  the parent has no sizer, the editor sets one that fills it, otherwise add
  getWidget() to the sizer of the application. Without parent, or with
  embed FALSE, it opens in its own window.

  UpdateFrequency: with CONTINUOUS the attached field and the callbacks
  follow every change made in the editor; with AFTER_ACCEPT they are
  updated when the user presses Accept. setColor() updates the attached
  field and does not invoke the callbacks, as in SGI Open Inventor.
*/

#include "Inventor/Wx/editors/SoWxColorEditor.h"

#include "sowxdefs.h"

#include <Inventor/SbColor.h>
#include <Inventor/SbPList.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/fields/SoMFColor.h>
#include <Inventor/fields/SoMFUInt32.h>
#include <Inventor/fields/SoSFColor.h>
#include <Inventor/sensors/SoFieldSensor.h>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/colordlg.h>
#include <wx/dcclient.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>

#include <cassert>
#include <cmath>

// *************************************************************************

namespace {

    enum Component { RED, GREEN, BLUE, HUE, SATURATION, VALUE, COMPONENTS };

    const char * const componentLabels[COMPONENTS] = {"R", "G", "B", "H", "S", "V"};
    const char * const sliderSetLabels[] = {
        "None", "Intensity", "RGB", "HSV", "RGB + V", "RGB + HSV"
    };
    const char * const componentTips[COMPONENTS] = {
        "Red component of the color", "Green component of the color",
        "Blue component of the color", "Hue of the color",
        "Saturation of the color: from gray (0) to pure color (1)",
        "Value (brightness) of the color: from black (0) to full (1)"
    };
    const int SLIDER_STEPS = 1000;

    enum Attachment { DETACHED, SFCOLOR, MFCOLOR, MFUINT32 };

    // which components are shown by each slider set (SoGuiColorEditor::Sliders)
    bool
    componentShown(int sliders, int component) {
        switch (sliders) {
            case SoGuiColorEditor::INTENSITY: return component == VALUE;
            case SoGuiColorEditor::RGB: return component <= BLUE;
            case SoGuiColorEditor::HSV: return component >= HUE;
            case SoGuiColorEditor::RGB_V: return component <= BLUE || component == VALUE;
            case SoGuiColorEditor::RGB_HSV: return true;
            case SoGuiColorEditor::NONE:
            default: return false;
        }
    }

    wxColour
    toWx(const SbColor & color) {
        // a field can hold any float (e.g. "diffuseColor 2 0 0"): the cast
        // to unsigned char would be UB / wrapped colors (ED-09)
        const float c[3] = { color[0], color[1], color[2] };
        unsigned char out[3];
        for (int i = 0; i < 3; i++) {
            float v = c[i];
            if (!(v > 0.0f)) v = 0.0f;      // clamps 0 and rejects NaN
            if (v > 1.0f) v = 1.0f;
            out[i] = (unsigned char) (v * 255.0f + 0.5f);
        }
        return wxColour(out[0], out[1], out[2]);
    }

    SbColor
    fromWx(const wxColour & colour) {
        return SbColor(colour.Red() / 255.0f, colour.Green() / 255.0f,
                       colour.Blue() / 255.0f);
    }

    float
    clamp01(float v) {
        return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    }

} // namespace

// *************************************************************************

class SoWxColorEditorP {
public:
    explicit SoWxColorEditorP(SoWxColorEditor * api);
    ~SoWxColorEditorP();

    SoWxColorEditor * api;
    // the state of the editor
    SbColor color;
    int sliderMode;         // SoGuiColorEditor::Sliders
    int update;             // SoGuiColorEditor::UpdateFrequency
    SbBool wysiwygOn;

    // getEditor(): a SoGuiColorEditor node kept in step with the editor,
    // created on request (the node of sogui holds a whole scene and does
    // not free it)
    SoGuiColorEditor * node;
    SoFieldSensor * nodeSensor;
    void syncNode(void);
    static void nodeCB(void * closure, SoSensor * sensor);
    SbPList callbacks;
    bool embedded;

    Attachment attachment;
    SoSFColor * sfcolor;
    SoMFColor * mfcolor;
    SoMFUInt32 * mfuint32;
    int mfindex;
    SoFieldSensor * attachmentSensor;

    // hue, saturation and value of the color, kept here so that the H and S
    // sliders do not jump when the color is gray or black
    float hsv[3];
    // the change comes from a H, S or V control: keep hsv[]
    bool hsvLocked;
    // AFTER_ACCEPT: the editor holds a change not yet accepted
    bool pending;

    // widgets
    wxPanel * form;
    wxPanel * swatch;
    wxSizer * rowsSizer;
    wxStaticText * labels[COMPONENTS];
    wxSlider * sliders[COMPONENTS];
    wxPanel * bars[COMPONENTS];
    wxSpinCtrlDouble * spins[COMPONENTS];
    wxChoice * sliderSet;
    wxCheckBox * wysiwyg;
    wxCheckBox * continuous;
    wxButton * accept;

    wxWindow * build(wxWindow * parent);
    void updateWidgets(void);
    void updateLayout(void);
    void updateHSV(const SbColor & color);
    float componentValue(int component) const;
    SbColor barColor(int component, float t) const;

    // a new color: by the user (attached field and callbacks follow) or by
    // the program (setColor(), the attached field)
    void apply(const SbColor & color, bool user);
    void componentChanged(int component, float value);
    void writeAttachment(const SbColor & color);
    SbBool readAttachment(SbColor & color) const;
    void invokeCallbacks(void);

    static void attachmentCB(void * closure, SoSensor * sensor);

    void onSlider(wxCommandEvent & event);
    void onSpin(wxSpinDoubleEvent & event);
    void onPaintBar(wxPaintEvent & event);
    void onSliderSet(wxCommandEvent & event);
    void onWysiwyg(wxCommandEvent & event);
    void onContinuous(wxCommandEvent & event);
    void onAccept(wxCommandEvent & event);
    void onPick(wxCommandEvent & event);
    void onDestroy(wxWindowDestroyEvent & event);
};

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

SoWxColorEditorP::SoWxColorEditorP(SoWxColorEditor * api)
        : api(api), color(0.0f, 0.0f, 0.0f),
          sliderMode(SoGuiColorEditor::RGB_V),
          update(SoGuiColorEditor::CONTINUOUS), wysiwygOn(FALSE), node(NULL),
          nodeSensor(NULL), embedded(false), attachment(DETACHED), sfcolor(NULL),
          mfcolor(NULL), mfuint32(NULL), mfindex(0), hsvLocked(false), pending(false), form(NULL), swatch(NULL),
          rowsSizer(NULL), sliderSet(NULL), wysiwyg(NULL), continuous(NULL),
          accept(NULL) {
    for (int i = 0; i < COMPONENTS; i++) {
        this->labels[i] = NULL;
        this->sliders[i] = NULL;
        this->bars[i] = NULL;
        this->spins[i] = NULL;
    }
    this->hsv[0] = this->hsv[1] = this->hsv[2] = 0.0f;
    this->updateHSV(this->color);
    // priority 0: the editor follows a change of the field at once, not at
    // the next idle time
    this->attachmentSensor = new SoFieldSensor(SoWxColorEditorP::attachmentCB, this);
    this->attachmentSensor->setPriority(0);
}

SoWxColorEditorP::~SoWxColorEditorP() {
    delete this->attachmentSensor;
    delete this->nodeSensor;
    if (this->node) this->node->unref();
}

void
SoWxColorEditorP::syncNode(void) {
    if (!this->node) return;
    if (this->node->sliders.getValue() != this->sliderMode)
        this->node->sliders.setValue(this->sliderMode);
    if (this->node->update.getValue() != this->update)
        this->node->update.setValue(this->update);
    if (this->node->wysiwyg.getValue() != this->wysiwygOn)
        this->node->wysiwyg.setValue(this->wysiwygOn);
    if (this->node->color.getValue() != this->color)
        this->node->color.setValue(this->color);
}

// The color of the node of getEditor() changed: a change of the user.
void
SoWxColorEditorP::nodeCB(void * closure, SoSensor *) {
    SoWxColorEditorP * me = static_cast<SoWxColorEditorP *>(closure);
    const SbColor color = me->node->color.getValue();
    if (color != me->color) me->apply(color, true);
}

wxWindow *
SoWxColorEditorP::build(wxWindow * parent) {
    this->form = new wxPanel(parent, wxID_ANY);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);

    this->swatch = new wxPanel(this->form, wxID_ANY, wxDefaultPosition,
                               wxSize(-1, 48), wxBORDER_SUNKEN);
    this->swatch->SetToolTip("The current color");
    sizer->Add(this->swatch, 0, wxEXPAND | wxALL, 4);

    wxFlexGridSizer * rows = new wxFlexGridSizer(3, 4, 6);
    rows->AddGrowableCol(1, 1);
    this->rowsSizer = rows;
    for (int i = 0; i < COMPONENTS; i++) {
        this->labels[i] = new wxStaticText(this->form, wxID_ANY, componentLabels[i]);
        this->labels[i]->SetToolTip(componentTips[i]);
        rows->Add(this->labels[i], 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);

        // the slider and, under it, a bar with the colors of its range
        wxBoxSizer * column = new wxBoxSizer(wxVERTICAL);
        this->sliders[i] = new wxSlider(this->form, wxID_ANY, 0, 0, SLIDER_STEPS,
                                        wxDefaultPosition, wxSize(160, -1));
        this->sliders[i]->SetToolTip(componentTips[i]);
        this->sliders[i]->Bind(wxEVT_SLIDER, &SoWxColorEditorP::onSlider, this);
        column->Add(this->sliders[i], 0, wxEXPAND);
        this->bars[i] = new wxPanel(this->form, wxID_ANY, wxDefaultPosition,
                                    wxSize(-1, 6));
        this->bars[i]->Bind(wxEVT_PAINT, &SoWxColorEditorP::onPaintBar, this);
        column->Add(this->bars[i], 0, wxEXPAND | wxLEFT | wxRIGHT, 6);
        rows->Add(column, 1, wxEXPAND);

        this->spins[i] = new wxSpinCtrlDouble(this->form, wxID_ANY, wxEmptyString,
                                              wxDefaultPosition, wxDefaultSize,
                                              wxSP_ARROW_KEYS, 0.0, 1.0, 0.0, 0.01);
        this->spins[i]->SetDigits(3);
        this->spins[i]->SetToolTip(componentTips[i]);
        this->spins[i]->Bind(wxEVT_SPINCTRLDOUBLE, &SoWxColorEditorP::onSpin, this);
        rows->Add(this->spins[i], 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    }
    sizer->Add(rows, 0, wxEXPAND | wxALL, 2);

    wxBoxSizer * settings = new wxBoxSizer(wxHORIZONTAL);
    this->sliderSet = new wxChoice(this->form, wxID_ANY);
    for (size_t i = 0; i < sizeof(sliderSetLabels) / sizeof(sliderSetLabels[0]); i++)
        this->sliderSet->Append(sliderSetLabels[i]);
    this->sliderSet->SetToolTip("The sliders shown: RGB, HSV or both");
    this->sliderSet->Bind(wxEVT_CHOICE, &SoWxColorEditorP::onSliderSet, this);
    settings->Add(this->sliderSet, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    this->wysiwyg = new wxCheckBox(this->form, wxID_ANY, "WYSIWYG");
    this->wysiwyg->SetToolTip("On: the bar under each slider shows the colors it gives. "
                              "Off: the component alone");
    this->wysiwyg->Bind(wxEVT_CHECKBOX, &SoWxColorEditorP::onWysiwyg, this);
    settings->Add(this->wysiwyg, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
    this->continuous = new wxCheckBox(this->form, wxID_ANY, "Continuous");
    this->continuous->SetToolTip("On: the color follows every change. "
                                 "Off: it changes when you press Accept");
    this->continuous->Bind(wxEVT_CHECKBOX, &SoWxColorEditorP::onContinuous, this);
    settings->Add(this->continuous, 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(settings, 0, wxALL, 4);

    wxBoxSizer * buttons = new wxBoxSizer(wxHORIZONTAL);
    wxButton * pick = new wxButton(this->form, wxID_ANY, "Pick...");
    pick->SetToolTip("Choose the color with the color dialog of the system");
    pick->Bind(wxEVT_BUTTON, &SoWxColorEditorP::onPick, this);
    buttons->Add(pick, 0, wxRIGHT, 6);
    this->accept = new wxButton(this->form, wxID_ANY, "Accept");
    this->accept->SetToolTip("Apply the changes to the color");
    this->accept->Bind(wxEVT_BUTTON, &SoWxColorEditorP::onAccept, this);
    buttons->Add(this->accept, 0);
    sizer->Add(buttons, 0, wxALIGN_RIGHT | wxALL, 4);

    this->form->SetSizer(sizer);
    // wxWidgets may destroy the panel (the user closes the window): the
    // editor stays usable without widgets
    this->form->Bind(wxEVT_DESTROY, &SoWxColorEditorP::onDestroy, this);

    // embedded in a parent without sizer: fill it
    if (this->embedded && parent->GetSizer() == NULL) {
        wxBoxSizer * parentSizer = new wxBoxSizer(wxVERTICAL);
        parentSizer->Add(this->form, 1, wxEXPAND);
        parent->SetSizer(parentSizer);
    }

    this->updateLayout();
    this->updateWidgets();
    return this->form;
}

// The form keeps the rows of every component: the slider set shows only
// some of them.
void
SoWxColorEditorP::updateLayout(void) {
    if (!this->form) return;
    const int set = this->sliderMode;
    for (int i = 0; i < COMPONENTS; i++) {
        const bool shown = componentShown(set, i);
        this->rowsSizer->Show(this->labels[i], shown);
        this->rowsSizer->Show(this->sliders[i]->GetContainingSizer(), shown);
        this->rowsSizer->Show(this->spins[i], shown);
    }
    this->sliderSet->SetSelection(set);
    this->wysiwyg->SetValue(this->wysiwygOn ? true : false);
    const bool cont = this->update == SoGuiColorEditor::CONTINUOUS;
    this->continuous->SetValue(cont);
    this->accept->Enable(!cont);
    this->form->Layout();
    if (!this->embedded) {
        wxWindow * top = wxGetTopLevelParent(this->form);
        if (top) top->SetClientSize(this->form->GetSizer()->GetMinSize());
    } else if (this->form->GetParent()) {
        this->form->GetParent()->Layout();
    }
}

void
SoWxColorEditorP::updateHSV(const SbColor & color) {
    float h, s, v;
    color.getHSVValue(h, s, v);
    // gray: no hue; black: no hue and no saturation. Keep the old ones.
    if (v > 0.0f && s > 0.0f) this->hsv[0] = h;
    if (v > 0.0f) this->hsv[1] = s;
    this->hsv[2] = v;
}

float
SoWxColorEditorP::componentValue(int component) const {
    const SbColor & color = this->color;
    return component <= BLUE ? color[component] : this->hsv[component - HUE];
}

// Color at position t (0..1) of the bar of a component. WYSIWYG: the
// current color with that component changed; otherwise the component alone.
SbColor
SoWxColorEditorP::barColor(int component, float t) const {
    SbColor color;
    if (this->wysiwygOn) {
        if (component <= BLUE) {
            color = this->color;
            color[component] = t;
        } else {
            float hsv[3] = {this->hsv[0], this->hsv[1], this->hsv[2]};
            hsv[component - HUE] = t;
            color.setHSVValue(hsv);
        }
        return color;
    }
    switch (component) {
        case RED: return SbColor(t, 0, 0);
        case GREEN: return SbColor(0, t, 0);
        case BLUE: return SbColor(0, 0, t);
        case HUE: color.setHSVValue(t, 1.0f, 1.0f); return color;
        case SATURATION: color.setHSVValue(this->hsv[0], t, 1.0f); return color;
        default: return SbColor(t, t, t);
    }
}

void
SoWxColorEditorP::updateWidgets(void) {
    if (!this->form) return;
    this->swatch->SetBackgroundColour(toWx(this->color));
    this->swatch->Refresh();
    for (int i = 0; i < COMPONENTS; i++) {
        const float value = this->componentValue(i);
        // SetValue() of wxSlider and wxSpinCtrlDouble sends no event
        const int position = (int) std::floor(value * SLIDER_STEPS + 0.5f);
        if (this->sliders[i]->GetValue() != position) this->sliders[i]->SetValue(position);
        if (std::fabs(this->spins[i]->GetValue() - value) > 0.0005)
            this->spins[i]->SetValue(value);
        this->bars[i]->Refresh();
    }
}

void
SoWxColorEditorP::apply(const SbColor & color, bool user) {
    this->color = color;
    if (!this->hsvLocked) this->updateHSV(color);
    this->updateWidgets();
    this->syncNode();
    if (!user) return;
    if (this->update == SoGuiColorEditor::CONTINUOUS) {
        this->writeAttachment(color);
        this->invokeCallbacks();
    } else {
        this->pending = true;
    }
}

void
SoWxColorEditorP::componentChanged(int component, float value) {
    value = clamp01(value);
    if (component <= BLUE) {
        SbColor color = this->color;
        color[component] = value;
        this->apply(color, true);
    } else {
        this->hsv[component - HUE] = value;
        SbColor color;
        color.setHSVValue(this->hsv);
        this->hsvLocked = true;
        this->apply(color, true);
        this->hsvLocked = false;
    }
}

SbBool
SoWxColorEditorP::readAttachment(SbColor & color) const {
    float transparency = 0.0f;
    switch (this->attachment) {
        case SFCOLOR: color = this->sfcolor->getValue(); return TRUE;
        case MFCOLOR:
            if (this->mfindex >= this->mfcolor->getNum()) return FALSE;
            color = (*this->mfcolor)[this->mfindex];
            return TRUE;
        case MFUINT32:
            if (this->mfindex >= this->mfuint32->getNum()) return FALSE;
            color.setPackedValue((*this->mfuint32)[this->mfindex], transparency);
            return TRUE;
        case DETACHED:
        default:
            return FALSE;
    }
}

void
SoWxColorEditorP::writeAttachment(const SbColor & color) {
    SbColor current;
    if (this->readAttachment(current) && current == color) return;
    switch (this->attachment) {
        case SFCOLOR: this->sfcolor->setValue(color); break;
        case MFCOLOR: this->mfcolor->set1Value(this->mfindex, color); break;
        case MFUINT32: {
            // keep the alpha of the packed color
            uint32_t alpha = 0xff;
            if (this->mfindex < this->mfuint32->getNum())
                alpha = (*this->mfuint32)[this->mfindex] & 0xff;
            this->mfuint32->set1Value(this->mfindex,
                                      (color.getPackedValue() & 0xffffff00) | alpha);
            break;
        }
        case DETACHED:
        default:
            break;
    }
}

void
SoWxColorEditorP::invokeCallbacks(void) {
    const SbColor color = this->color;
    // a copy: a callback may remove itself
    SbPList list(this->callbacks);
    for (int i = 0; i + 1 < list.getLength(); i += 2) {
        SoWxColorEditorCB * cb = (SoWxColorEditorCB *) list[i];
        cb(list[i + 1], &color);
    }
}

// The attached field changed: show its value.
void
SoWxColorEditorP::attachmentCB(void * closure, SoSensor *) {
    SoWxColorEditorP * me = static_cast<SoWxColorEditorP *>(closure);
    SbColor color;
    if (!me->readAttachment(color) || color == me->color) return;
    me->apply(color, false);
}

void
SoWxColorEditorP::onSlider(wxCommandEvent & event) {
    for (int i = 0; i < COMPONENTS; i++) {
        if (event.GetEventObject() == this->sliders[i]) {
            this->componentChanged(i, float(event.GetInt()) / SLIDER_STEPS);
            return;
        }
    }
}

void
SoWxColorEditorP::onSpin(wxSpinDoubleEvent & event) {
    for (int i = 0; i < COMPONENTS; i++) {
        if (event.GetEventObject() == this->spins[i]) {
            this->componentChanged(i, (float) event.GetValue());
            return;
        }
    }
}

void
SoWxColorEditorP::onPaintBar(wxPaintEvent & event) {
    wxPanel * bar = static_cast<wxPanel *>(event.GetEventObject());
    int component = 0;
    while (component < COMPONENTS && this->bars[component] != bar) component++;
    wxPaintDC dc(bar);
    if (component == COMPONENTS) return;
    const wxSize size = bar->GetClientSize();
    const int last = size.GetWidth() > 1 ? size.GetWidth() - 1 : 1;
    for (int x = 0; x < size.GetWidth(); x++) {
        dc.SetPen(wxPen(toWx(this->barColor(component, float(x) / last))));
        dc.DrawLine(x, 0, x, size.GetHeight());
    }
}

void
SoWxColorEditorP::onSliderSet(wxCommandEvent & event) {
    PUBLIC(this)->setCurrentSliders((SoWxColorEditor::Sliders) event.GetInt());
}

void
SoWxColorEditorP::onWysiwyg(wxCommandEvent & event) {
    PUBLIC(this)->setWYSIWYG(event.IsChecked() ? TRUE : FALSE);
}

void
SoWxColorEditorP::onContinuous(wxCommandEvent & event) {
    PUBLIC(this)->setUpdateFrequency(event.IsChecked() ?
                                     SoWxColorEditor::CONTINUOUS :
                                     SoWxColorEditor::AFTER_ACCEPT);
}

void
SoWxColorEditorP::onAccept(wxCommandEvent &) {
    this->writeAttachment(this->color);
    this->pending = false;
    this->invokeCallbacks();
}

void
SoWxColorEditorP::onDestroy(wxWindowDestroyEvent & event) {
    // the destruction of the children reaches the panel too
    event.Skip();
    if (event.GetEventObject() != this->form) return;
    this->form = NULL;
    this->swatch = NULL;
    this->rowsSizer = NULL;
    for (int i = 0; i < COMPONENTS; i++) {
        this->labels[i] = NULL;
        this->sliders[i] = NULL;
        this->bars[i] = NULL;
        this->spins[i] = NULL;
    }
    this->sliderSet = NULL;
    this->wysiwyg = NULL;
    this->continuous = NULL;
    this->accept = NULL;
}

// The color dialog of the platform.
void
SoWxColorEditorP::onPick(wxCommandEvent &) {
    wxColourData data;
    data.SetChooseFull(true);
    data.SetColour(toWx(this->color));
    wxColourDialog dialog(this->form, &data);
    if (dialog.ShowModal() == wxID_OK) {
        this->apply(fromWx(dialog.GetColourData().GetColour()), true);
    }
}

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxColorEditor);

SoWxColorEditor::SoWxColorEditor(wxWindow * parent, const char * name, SbBool embed)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxColorEditorP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(TRUE);
}

SoWxColorEditor::SoWxColorEditor(wxWindow * parent, const char * name,
                                 SbBool embed, SbBool build)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxColorEditorP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(build);
}

void
SoWxColorEditor::constructor(SbBool build) {
    this->setClassName("SoWxColorEditor");
    if (build) {
        wxWindow * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        if (!PRIVATE(this)->embedded) {
            const wxSize size = w->GetSizer()->GetMinSize();
            this->setSize(SbVec2s((short) size.GetWidth(), (short) size.GetHeight()));
        }
    }
}

SoWxColorEditor::~SoWxColorEditor(void) {
    this->detach();
    // Embedded: the panel lives in a window of the application, remove it
    // (its handlers point to this editor). In its own window the frame is
    // deleted by SoWxComponent.
    wxWindow * form = PRIVATE(this)->form;
    if (form != NULL) {
        // the frame of SoWxComponent is deleted after this destructor
        form->Unbind(wxEVT_DESTROY, &SoWxColorEditorP::onDestroy, PRIVATE(this));
        PRIVATE(this)->form = NULL;   // no updates while it goes
        if (PRIVATE(this)->embedded) {
            wxWindow * parent = form->GetParent();
            form->Destroy();
            if (parent) parent->Layout();
        }
    }
    delete PRIVATE(this);
}

wxWindow *
SoWxColorEditor::buildWidget(wxWindow * parent) {
    wxWindow * w = PRIVATE(this)->build(parent);
    w->SetName(this->getWidgetName());
    return w;
}

/*!
  Attaches the editor to a color field: the editor shows its value and
  changes it. The node argument is ignored (SGI compatibility).
*/
void
SoWxColorEditor::attach(SoSFColor * color, SoBase * /* node */) {
    this->detach();
    if (color == NULL) return;
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = SFCOLOR;
    PRIVATE(this)->sfcolor = color;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoWxColorEditorP::attachmentCB(PRIVATE(this), NULL);
}

/*!
  Attaches the editor to the element \a idx of a color field.
*/
void
SoWxColorEditor::attach(SoMFColor * color, int idx, SoBase * /* node */) {
    this->detach();
    if (color == NULL) return;
    // a negative index would read values[-1] and write set1Value(-1, ...):
    // clamp it like the material editor does (ED-09 / C-16)
    if (idx < 0) idx = 0;
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = MFCOLOR;
    PRIVATE(this)->mfcolor = color;
    PRIVATE(this)->mfindex = idx;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoWxColorEditorP::attachmentCB(PRIVATE(this), NULL);
}

/*!
  Attaches the editor to the element \a idx of a field of packed RGBA
  colors. The alpha of the element is kept.
*/
void
SoWxColorEditor::attach(SoMFUInt32 * color, int idx, SoBase * /* node */) {
    this->detach();
    if (color == NULL) return;
    if (idx < 0) idx = 0; // as the SoMFColor overload (C-16)
    SoFieldContainer * container = color->getContainer();
    if (container) container->ref();
    PRIVATE(this)->attachment = MFUINT32;
    PRIVATE(this)->mfuint32 = color;
    PRIVATE(this)->mfindex = idx;
    PRIVATE(this)->attachmentSensor->attach(color);
    SoWxColorEditorP::attachmentCB(PRIVATE(this), NULL);
}

void
SoWxColorEditor::detach(void) {
    SoField * field = NULL;
    switch (PRIVATE(this)->attachment) {
        case SFCOLOR: field = PRIVATE(this)->sfcolor; break;
        case MFCOLOR: field = PRIVATE(this)->mfcolor; break;
        case MFUINT32: field = PRIVATE(this)->mfuint32; break;
        case DETACHED:
        default: return;
    }
    PRIVATE(this)->attachmentSensor->detach();
    PRIVATE(this)->attachment = DETACHED;
    PRIVATE(this)->sfcolor = NULL;
    PRIVATE(this)->mfcolor = NULL;
    PRIVATE(this)->mfuint32 = NULL;
    PRIVATE(this)->mfindex = 0;
    PRIVATE(this)->pending = false;
    SoFieldContainer * container = field->getContainer();
    if (container) container->unref();
}

SbBool
SoWxColorEditor::isAttached(void) const {
    return PRIVATE(this)->attachment != DETACHED;
}

void
SoWxColorEditor::addColorChangedCallback(SoWxColorEditorCB * cb, void * closure) {
    PRIVATE(this)->callbacks.append((void *) cb);
    PRIVATE(this)->callbacks.append(closure);
}

void
SoWxColorEditor::removeColorChangedCallback(SoWxColorEditorCB * cb, void * closure) {
    SbPList & list = PRIVATE(this)->callbacks;
    for (int i = list.getLength() - 2; i >= 0; i -= 2) {
        if (list[i] == (void *) cb && list[i + 1] == closure) {
            list.remove(i + 1);
            list.remove(i);
        }
    }
}

/*!
  Sets the color shown by the editor and of the attached field. The
  color changed callbacks are not invoked.
*/
void
SoWxColorEditor::setColor(const SbColor & color) {
    PRIVATE(this)->writeAttachment(color);
    PRIVATE(this)->apply(color, false);
    PRIVATE(this)->pending = false;
}

const SbColor &
SoWxColorEditor::getColor(void) const {
    return PRIVATE(this)->color;
}

/*!
  With WYSIWYG on, the bar under each slider shows the colors that the
  slider gives with the other components unchanged; off, the component
  alone.
*/
void
SoWxColorEditor::setWYSIWYG(SbBool enable) {
    PRIVATE(this)->wysiwygOn = enable ? TRUE : FALSE;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    PRIVATE(this)->updateWidgets();
}

SbBool
SoWxColorEditor::isWYSIWYG(void) const {
    return PRIVATE(this)->wysiwygOn;
}

void
SoWxColorEditor::setCurrentSliders(Sliders which) {
    PRIVATE(this)->sliderMode = (int) which;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
}

SoWxColorEditor::Sliders
SoWxColorEditor::getCurrentSliders(void) const {
    return (Sliders) PRIVATE(this)->sliderMode;
}

/*!
  CONTINUOUS: the attached field and the callbacks follow every change.
  AFTER_ACCEPT: they are updated by the Accept button. Going back to
  CONTINUOUS applies a change not yet accepted.
*/
void
SoWxColorEditor::setUpdateFrequency(UpdateFrequency freq) {
    PRIVATE(this)->update = (int) freq;
    PRIVATE(this)->syncNode();
    PRIVATE(this)->updateLayout();
    if (freq == CONTINUOUS && PRIVATE(this)->pending) {
        PRIVATE(this)->pending = false;
        PRIVATE(this)->writeAttachment(PRIVATE(this)->color);
        PRIVATE(this)->invokeCallbacks();
    }
}

SoWxColorEditor::UpdateFrequency
SoWxColorEditor::getUpdateFrequency(void) const {
    return (UpdateFrequency) PRIVATE(this)->update;
}

/*!
  Returns a SoGuiColorEditor node that follows the editor: its color and
  settings are the ones of the editor, and a change of its color field is
  a change of the user. Created at the first call.

  With SGI Open Inventor it returns NULL: the node of sogui does not work
  with it (its built-in scene and parts are Coin-only).
*/
SoGuiColorEditor *
SoWxColorEditor::getEditor(void) const {
#ifdef HAVE_OIV
    SoDebugError::postWarning("SoWxColorEditor::getEditor",
                              "not available with SGI Open Inventor");
    return NULL;
#else
    SoWxColorEditorP * p = PRIVATE(this);
    if (p->node == NULL) {
        p->node = new SoGuiColorEditor;
        p->node->ref();
        p->syncNode();
        p->nodeSensor = new SoFieldSensor(SoWxColorEditorP::nodeCB, p);
        p->nodeSensor->setPriority(0);
        p->nodeSensor->attach(&p->node->color);
    }
    return p->node;
#endif
}

const char *
SoWxColorEditor::getDefaultWidgetName(void) const {
    return "SoWxColorEditor";
}

const char *
SoWxColorEditor::getDefaultTitle(void) const {
    return "Color Editor";
}

const char *
SoWxColorEditor::getDefaultIconTitle(void) const {
    return "ColEd";
}

#undef PRIVATE
#undef PUBLIC
