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
  \class SoWxSlider Inventor/Wx/SoWxSlider.h
  \brief The SoWxSlider class is a slider with a title and a numeric field.
  \ingroup misc

  SoWxSlider is the row of the slider sets (SoWxSliderSet), as SoXtSlider
  of SGI Open Inventor: a label with the title, a wxSlider over the range
  of the slider and a wxSpinCtrlDouble with the value. The numeric field
  also takes values out of the range: the range then widens to include
  them.

  The value is kept by the object, also before buildWidget() and after the
  widgets are destroyed. The callbacks are invoked only for the changes
  made by the user, not for setValue().

  Here is a simple, self-contained example (test-code/docexamples/slider.cpp):

  \code
  // SoWxSlider: a slider with a title and a numeric field. Here it sets the
  // scale of a cube.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxSlider.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoCube.h>
  #include <Inventor/nodes/SoScale.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <wx/frame.h>
  #include <wx/sizer.h>

  static void
  sizeChanged(void * closure, const char *, float value)
  {
      SoScale * scale = (SoScale *) closure;
      scale->scaleFactor.setValue(value, value, value);
  }

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoScale * scale = new SoScale;
      root->addChild(scale);
      root->addChild(new SoCube);

      // the slider: a range, a value and a callback for the changes of the user
      SoWxSlider * slider = new SoWxSlider("Size");
      slider->setRange(0.1f, 2.0f);
      slider->setValue(1.0f);
      slider->addCallback(sizeChanged, scale);

      wxFrame * frame = new wxFrame(NULL, wxID_ANY, "SoWxSlider");
      wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
      frame->SetSizer(sizer);
      sizer->Add(slider->buildWidget(frame), 0, wxEXPAND | wxALL, 4);

      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->viewAll();
      viewer->show();
      SoWx::show(window);
      frame->Fit();
      frame->Show();

      SoWx::mainLoop();

      delete slider;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxSliderSet
*/

#include "Inventor/Wx/SoWxSlider.h"

#include <Inventor/SbPList.h>
#include <Inventor/SbString.h>

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>

#include <algorithm>
#include <cmath>

namespace {
    const int STEPS = 1000;
    const int LABEL_WIDTH = 90;
    // the numeric field takes any value: the range of the slider follows
    const double FIELD_LIMIT = 1e6;
}

class SoWxSliderP {
public:
    SoWxSlider * api;
    SbString title;
    float value;
    float minimum;
    float maximum;
    SbPList callbacks;

    wxPanel * panel;
    wxSlider * slider;
    wxSpinCtrlDouble * field;

    int position(float v) const;
    void updateWidgets(void);
    void userChanged(float v);
    void onSlider(wxCommandEvent & event);
    void onField(wxSpinDoubleEvent & event);
    void onDestroy(wxWindowDestroyEvent & event);
};

int
SoWxSliderP::position(float v) const {
    if (this->maximum <= this->minimum) return 0;
    float t = (v - this->minimum) / (this->maximum - this->minimum);
    // !(t >= 0) clamps out-of-range values and rejects NaN, whose cast to
    // int would be UB (VW-13)
    if (!(t >= 0.0f)) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (int) std::floor(t * STEPS + 0.5f);
}

void
SoWxSliderP::updateWidgets(void) {
    if (!this->panel) return;
    // SetValue() sends no event
    const int pos = this->position(this->value);
    if (this->slider->GetValue() != pos) this->slider->SetValue(pos);
    if (std::fabs(this->field->GetValue() - this->value) > 1e-4)
        this->field->SetValue(this->value);
}

void
SoWxSliderP::userChanged(float v) {
    if (v == this->value) return;
    this->api->setValue(v);
    // a copy: a callback may remove itself
    SbPList list(this->callbacks);
    for (int i = 0; i + 1 < list.getLength(); i += 2) {
        SoWxSliderCB * cb = (SoWxSliderCB *) list[i];
        cb(list[i + 1], this->title.getString(), this->value);
    }
}

void
SoWxSliderP::onSlider(wxCommandEvent & event) {
    const float t = float(event.GetInt()) / STEPS;
    this->userChanged(this->minimum + t * (this->maximum - this->minimum));
}

void
SoWxSliderP::onField(wxSpinDoubleEvent & event) {
    this->userChanged((float) event.GetValue());
}

void
SoWxSliderP::onDestroy(wxWindowDestroyEvent & event) {
    event.Skip();
    if (event.GetEventObject() != this->panel) return;
    this->panel = NULL;
    this->slider = NULL;
    this->field = NULL;
}

// *************************************************************************

/*!
  Constructor. \a title is shown on the left of the slider and names its
  widgets; it is passed to the callbacks. The range is [0, 1] and the value
  0. The widgets are made by buildWidget().
*/
SoWxSlider::SoWxSlider(const char * const title) {
    this->pimpl = new SoWxSliderP;
    this->pimpl->api = this;
    this->pimpl->title = title ? title : "";
    this->pimpl->value = 0.0f;
    this->pimpl->minimum = 0.0f;
    this->pimpl->maximum = 1.0f;
    this->pimpl->panel = NULL;
    this->pimpl->slider = NULL;
    this->pimpl->field = NULL;
}

/*!
  Destructor. The widgets stay with their parent window, which destroys
  them; they do not call back any more.
*/
SoWxSlider::~SoWxSlider() {
    if (this->pimpl->panel) {
        // the widgets stay with their parent: they must not call back
        this->pimpl->panel->Unbind(wxEVT_DESTROY, &SoWxSliderP::onDestroy, this->pimpl);
        this->pimpl->slider->Unbind(wxEVT_SLIDER, &SoWxSliderP::onSlider, this->pimpl);
        this->pimpl->field->Unbind(wxEVT_SPINCTRLDOUBLE, &SoWxSliderP::onField, this->pimpl);
    }
    delete this->pimpl;
}

/*!
  Sets the value. A value out of the range widens the range. The callbacks
  are not invoked.
*/
void
SoWxSlider::setValue(float value) {
    this->pimpl->value = value;
    if (value < this->pimpl->minimum) this->pimpl->minimum = value;
    if (value > this->pimpl->maximum) this->pimpl->maximum = value;
    this->pimpl->updateWidgets();
}

/*!
  Returns the value.
*/
float
SoWxSlider::getValue(void) const {
    return this->pimpl->value;
}

/*!
  Sets the range of the slider (the numeric field takes any value). The
  limits are swapped if \a maximum is less than \a minimum.
*/
void
SoWxSlider::setRange(float minimum, float maximum) {
    if (maximum < minimum) { float t = minimum; minimum = maximum; maximum = t; }
    this->pimpl->minimum = minimum;
    this->pimpl->maximum = maximum;
    this->pimpl->updateWidgets();
}

/*!
  Returns the range of the slider.
*/
void
SoWxSlider::getRange(float & minimum, float & maximum) const {
    minimum = this->pimpl->minimum;
    maximum = this->pimpl->maximum;
}

/*!
  Returns the title given to the constructor.
*/
const char *
SoWxSlider::getTitle(void) const {
    return this->pimpl->title.getString();
}

/*!
  Makes the widgets in \a parent and returns their panel, to be added to
  the sizer of the parent. The panel is named after the title + " panel",
  the label the title + " label", the wxSlider the title and the numeric
  field the title + " value".
*/
wxWindow *
SoWxSlider::buildWidget(wxWindow * parent) {
    SoWxSliderP * p = this->pimpl;
    const wxString title = wxString::FromUTF8(p->title.getString());
    p->panel = new wxPanel(parent, wxID_ANY);
    p->panel->SetName(title + " panel");
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    wxStaticText * label = new wxStaticText(p->panel, wxID_ANY, title);
    label->SetName(title + " label");
    // the min size wins over the best size: never smaller than the text
    label->SetMinSize(wxSize(std::max(LABEL_WIDTH, label->GetBestSize().GetWidth()), -1));
    sizer->Add(label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    p->slider = new wxSlider(p->panel, wxID_ANY, 0, 0, STEPS, wxDefaultPosition, wxSize(150, -1));
    p->slider->SetName(title);
    p->slider->SetToolTip(title);
    p->slider->Bind(wxEVT_SLIDER, &SoWxSliderP::onSlider, p);
    sizer->Add(p->slider, 1, wxALIGN_CENTER_VERTICAL);
    p->field = new wxSpinCtrlDouble(p->panel, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                    wxDefaultSize, wxSP_ARROW_KEYS,
                                    -FIELD_LIMIT, FIELD_LIMIT, 0.0, 0.01);
    p->field->SetDigits(3);
    p->field->SetName(title + " value");
    p->field->SetToolTip(title + ": type a value (also out of the range of the slider)");
    p->field->Bind(wxEVT_SPINCTRLDOUBLE, &SoWxSliderP::onField, p);
    sizer->Add(p->field, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
    p->panel->SetSizer(sizer);
    p->panel->Bind(wxEVT_DESTROY, &SoWxSliderP::onDestroy, p);
    p->updateWidgets();
    return p->panel;
}

/*!
  Returns the panel made by buildWidget(), or NULL (not built yet, or
  destroyed with its parent).
*/
wxWindow *
SoWxSlider::getWidget(void) const {
    return this->pimpl->panel;
}

/*!
  Adds a callback, invoked with \a closure, the title and the new value
  when the user moves the slider or types a value.
*/
void
SoWxSlider::addCallback(SoWxSliderCB * callback, void * closure) {
    this->pimpl->callbacks.append((void *) callback);
    this->pimpl->callbacks.append(closure);
}

/*!
  Removes a callback added with addCallback() with the same \a closure.
*/
void
SoWxSlider::removeCallback(SoWxSliderCB * callback, void * closure) {
    SbPList & list = this->pimpl->callbacks;
    for (int i = list.getLength() - 2; i >= 0; i -= 2) {
        if (list[i] == (void *) callback && list[i + 1] == closure) {
            list.remove(i + 1);
            list.remove(i);
        }
    }
}
