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


#include "Inventor/Wx/SoWxSliderSetBase.h"
#include "Inventor/Wx/SoWxSliderSet.h"
#include "Inventor/Wx/SoWxLightSliderSet.h"
#include "Inventor/Wx/SoWxMaterialSliderSet.h"
#include "Inventor/Wx/SoWxTransformSliderSet.h"
#include "Inventor/Wx/SoWxSlider.h"

#include <Inventor/SbLinear.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPointLight.h>
#include <Inventor/nodes/SoSpotLight.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/sensors/SoNodeSensor.h>

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

// *************************************************************************
// SoWxSliderSetBase

class SoWxSliderSetBaseP {
public:
    SoWxSliderSetBase * api;
    SoNodeSensor * sensor;
    SbBool changing;

    static void sensorCB(void * closure, SoSensor *) {
        SoWxSliderSetBaseP * p = (SoWxSliderSetBaseP *) closure;
        if (!p->changing) p->api->nodeChanged();
    }
};

/*!
  \class SoWxSliderSetBase Inventor/Wx/SoWxSliderSetBase.h
  \brief The SoWxSliderSetBase class is the base of the components that
  edit the fields of a node.
  \ingroup components

  As SoXtSliderSetBase of SGI Open Inventor: the slider set edits one node
  (setNode()), which it keeps ref'ed, and follows the changes made to the
  node elsewhere through a node sensor. Each derived class says which
  nodes it edits (isNodeAccepted()).

  \sa SoWxSliderSet, SoWxLightSliderSet, SoWxMaterialSliderSet,
  SoWxTransformSliderSet
*/

/*!
  \var SoNode * SoWxSliderSetBase::editNode
  The edited node, or NULL.
*/

SOWX_OBJECT_ABSTRACT_SOURCE(SoWxSliderSetBase);

/*!
  Protected constructor, for the derived classes. The node is not set here
  (isNodeAccepted() of the derived class does not work yet): the derived
  classes call setNode() when they are built.
*/
SoWxSliderSetBase::SoWxSliderSetBase(wxWindow * parent, const char * name,
                                     SbBool embed, SoNode * /* editNode */)
        : SoWxComponent(parent, name, embed) {
    // the node is set by the concrete classes, when isNodeAccepted() works
    this->editNode = NULL;
    this->pimpl = new SoWxSliderSetBaseP;
    this->pimpl->api = this;
    this->pimpl->changing = FALSE;
    this->pimpl->sensor = new SoNodeSensor(SoWxSliderSetBaseP::sensorCB, this->pimpl);
    // immediate: the sliders follow the node while it is dragged elsewhere
    this->pimpl->sensor->setPriority(0);
}

/*!
  Destructor. Unref's the edited node.
*/
SoWxSliderSetBase::~SoWxSliderSetBase() {
    delete this->pimpl->sensor;
    if (this->editNode) this->editNode->unref();
    delete this->pimpl;
}

/*!
  Sets the node to edit, ref'ed while it is edited; NULL: no node. A node
  that isNodeAccepted() refuses is not set (a warning is posted).
*/
void
SoWxSliderSetBase::setNode(SoNode * newNode) {
    if (newNode == this->editNode) return;
    if (newNode && !this->isNodeAccepted(newNode)) {
        SoDebugError::postWarning("SoWxSliderSetBase::setNode",
                                  "%s cannot edit a node of type %s",
                                  this->getClassName(),
                                  newNode->getTypeId().getName().getString());
        return;
    }
    if (newNode) newNode->ref();
    this->pimpl->sensor->detach();
    if (this->editNode) this->editNode->unref();
    this->editNode = newNode;
    if (newNode) this->pimpl->sensor->attach(newNode);
    this->nodeSet();
}

/*!
  Returns the edited node, or NULL.
*/
SoNode *
SoWxSliderSetBase::getNode(void) const {
    return this->editNode;
}

/*!
  Returns the size the widgets of the slider set need (0 x 0 before they
  are built).
*/
void
SoWxSliderSetBase::getLayoutSize(int & width, int & height) {
    width = height = 0;
    wxWindow * w = this->getBaseWidget();
    if (w == NULL) return;
    const wxSize size = w->GetSizer() ? w->GetSizer()->GetMinSize() : w->GetBestSize();
    width = size.GetWidth();
    height = size.GetHeight();
}

/*!
  Shows the slider set (and its window).
*/
void
SoWxSliderSetBase::show(void) {
    SoWxComponent::show();
}

/*!
  \fn SbBool SoWxSliderSetBase::isNodeAccepted(SoNode * node) const
  Returns TRUE if the slider set can edit \a node.
*/

/*!
  Called by setNode() after the node changed. Does nothing.
*/
void
SoWxSliderSetBase::nodeSet(void) {
}

/*!
  Called when a field of the edited node changed, except for the changes
  made by the slider set itself (setChangingNode()). Does nothing.
*/
void
SoWxSliderSetBase::nodeChanged(void) {
}

/*!
  TRUE while the slider set changes the node: those changes are not
  reported by nodeChanged().
*/
void
SoWxSliderSetBase::setChangingNode(SbBool changing) {
    this->pimpl->changing = changing;
}

// *************************************************************************
// SoWxSliderSet

namespace {
    struct SliderEntry {
        SoWxSliderSet * set;
        SoWxSlider * slider;
        SoWxSliderSetGetFunc * get;
        SoWxSliderSetSetFunc * put;
        int which;
    };
}

class SoWxSliderSetP {
public:
    SoWxSliderSet * api;
    SbBool embedded;
    wxPanel * form;
    wxBoxSizer * sizer;
    wxStaticBoxSizer * group;
    std::vector<SliderEntry *> entries;

    void clear(void);
    void updateValues(const SliderEntry * except);
    void onDestroy(wxWindowDestroyEvent & event);
    static void sliderCB(void * closure, const char * title, float value);
};

void
SoWxSliderSetP::clear(void) {
    for (size_t i = 0; i < this->entries.size(); i++) {
        delete this->entries[i]->slider;   // unbinds its widgets
        delete this->entries[i];
    }
    this->entries.clear();
    this->group = NULL;
    if (this->sizer) this->sizer->Clear(true);
}

void
SoWxSliderSetP::updateValues(const SliderEntry * except) {
    SoNode * node = this->api->getNode();
    if (node == NULL) return;
    for (size_t i = 0; i < this->entries.size(); i++) {
        SliderEntry * e = this->entries[i];
        if (e != except) e->slider->setValue(e->get(node, e->which));
    }
}

void
SoWxSliderSetP::onDestroy(wxWindowDestroyEvent & event) {
    event.Skip();
    if (event.GetEventObject() != this->form) return;
    this->form = NULL;
    this->sizer = NULL;
    this->group = NULL;
}

void
SoWxSliderSetP::sliderCB(void * closure, const char *, float value) {
    SliderEntry * e = (SliderEntry *) closure;
    SoNode * node = e->set->getNode();
    if (node == NULL) return;
    e->set->setChangingNode(TRUE);
    e->put(node, e->which, value);
    e->set->setChangingNode(FALSE);
    // the other values may depend on this one (the rotation angles)
    e->set->pimpl->updateValues(e);
}

/*!
  \class SoWxSliderSet Inventor/Wx/SoWxSliderSet.h
  \brief The SoWxSliderSet class is a slider set: one SoWxSlider for each
  value of the edited node, in groups.
  \ingroup components

  As SoXtSliderSet of SGI Open Inventor. For each node the derived class
  adds the groups (addGroup(), a wxStaticBox) and the sliders (addSlider()),
  each one with a function that reads its value from the node and one that
  writes it. Moving a slider, or typing a value, changes the node at once;
  a change of the node made elsewhere moves the sliders.

  With a parent and embed TRUE the slider set is a panel inside the parent
  (if the parent has no sizer, the slider set sets one that fills it);
  otherwise it opens in its own window, which fits the sliders.

  getNumSliders(), getSlider() and findSlider() are SoWx extensions.

  \sa SoWxLightSliderSet, SoWxMaterialSliderSet, SoWxTransformSliderSet
*/

/*!
  \typedef float SoWxSliderSetGetFunc(SoNode * node, int which)
  Returns the value number \a which of \a node, for a slider.
*/

/*!
  \typedef void SoWxSliderSetSetFunc(SoNode * node, int which, float value)
  Sets the value number \a which of \a node, from a slider.
*/

SOWX_OBJECT_ABSTRACT_SOURCE(SoWxSliderSet);

/*!
  Protected constructor, for the derived classes, which build the widgets
  and set the node.
*/
SoWxSliderSet::SoWxSliderSet(wxWindow * parent, const char * name, SbBool embed,
                             SoNode * editNode)
        : SoWxSliderSetBase(parent, name, embed, editNode) {
    this->pimpl = new SoWxSliderSetP;
    this->pimpl->api = this;
    this->pimpl->embedded = (parent != NULL && embed);
    this->pimpl->form = NULL;
    this->pimpl->sizer = NULL;
    this->pimpl->group = NULL;
}

/*!
  Destructor. Embedded, the panel of the slider set is removed from its
  parent.
*/
SoWxSliderSet::~SoWxSliderSet() {
    SoWxSliderSetP * p = this->pimpl;
    for (size_t i = 0; i < p->entries.size(); i++) {
        delete p->entries[i]->slider;
        delete p->entries[i];
    }
    p->entries.clear();
    if (p->form) {
        p->form->Unbind(wxEVT_DESTROY, &SoWxSliderSetP::onDestroy, p);
        // embedded: the panel lives in a window of the application; in its
        // own window SoWxComponent deletes the frame
        if (p->embedded) {
            wxWindow * parent = p->form->GetParent();
            p->form->Destroy();
            if (parent) parent->Layout();
        }
        p->form = NULL;
    }
    delete p;
}

/*!
  Builds the panel of the slider set in \a parent, with the sliders of the
  current node.
*/
wxWindow *
SoWxSliderSet::buildWidget(wxWindow * parent) {
    SoWxSliderSetP * p = this->pimpl;
    p->form = new wxPanel(parent, wxID_ANY);
    p->form->SetName(this->getWidgetName());
    p->sizer = new wxBoxSizer(wxVERTICAL);
    p->form->SetSizer(p->sizer);
    p->form->Bind(wxEVT_DESTROY, &SoWxSliderSetP::onDestroy, p);
    if (parent && p->embedded && parent->GetSizer() == NULL) {
        // a parent without layout: the slider set fills it
        wxBoxSizer * fill = new wxBoxSizer(wxVERTICAL);
        fill->Add(p->form, 1, wxEXPAND);
        parent->SetSizer(fill);
    }
    this->updateLayout();
    return p->form;
}

/*!
  Sets the node to edit and builds its sliders (see
  SoWxSliderSetBase::setNode()).
*/
void
SoWxSliderSet::setNode(SoNode * newNode) {
    SoNode * old = this->getNode();
    SoWxSliderSetBase::setNode(newNode);
    if (this->getNode() != old) this->updateLayout();
}

/*!
  Rebuilds the sliders for the current node (buildSliders()), with the
  values of the node, and fits the window. Without node a text says so.
*/
void
SoWxSliderSet::updateLayout(void) {
    SoWxSliderSetP * p = this->pimpl;
    if (p->form == NULL) return;
    p->clear();
    SoNode * node = this->getNode();
    if (node == NULL) {
        wxStaticText * none = new wxStaticText(p->form, wxID_ANY, "No node to edit");
        none->SetName("noNode");
        p->sizer->Add(none, 0, wxALL, 8);
    } else {
        this->buildSliders(node);
        p->updateValues(NULL);
        // the sliders aligned: all the labels as wide as the widest
        int width = 0;
        std::vector<wxWindow *> labels;
        for (size_t i = 0; i < p->entries.size(); i++) {
            const wxString name = wxString::FromUTF8(p->entries[i]->slider->getTitle()) + " label";
            wxWindow * label = wxWindow::FindWindowByName(name, p->entries[i]->slider->getWidget());
            if (label == NULL) continue;
            labels.push_back(label);
            width = std::max(width, label->GetMinSize().GetWidth());
        }
        for (size_t i = 0; i < labels.size(); i++) labels[i]->SetMinSize(wxSize(width, -1));
    }
    p->form->Layout();
    if (!p->embedded) {
        const wxSize size = p->sizer->GetMinSize();
        this->setSize(SbVec2s((short) size.GetWidth(), (short) size.GetHeight()));
    } else if (p->form->GetParent()) {
        p->form->GetParent()->Layout();
    }
}

/*!
  \fn void SoWxSliderSet::buildSliders(SoNode * node)
  Adds the groups and the sliders for \a node, an accepted node: called by
  updateLayout().
*/

/*!
  Starts a group of sliders, a box titled \a title. For buildSliders().
*/
void
SoWxSliderSet::addGroup(const char * title) {
    SoWxSliderSetP * p = this->pimpl;
    if (p->form == NULL) return;
    p->group = new wxStaticBoxSizer(wxVERTICAL, p->form, wxString::FromUTF8(title));
    p->group->GetStaticBox()->SetName(wxString::FromUTF8(title));
    p->sizer->Add(p->group, 0, wxEXPAND | wxALL, 4);
}

/*!
  Adds a slider to the current group (a group with the title of the
  component if none was started): \a get reads its value from the node,
  \a set writes it, both with \a which. For buildSliders(). \a title must
  be unique in the slider set (see findSlider()).
*/
SoWxSlider *
SoWxSliderSet::addSlider(const char * title, float minimum, float maximum,
                         SoWxSliderSetGetFunc * get, SoWxSliderSetSetFunc * set,
                         int which) {
    SoWxSliderSetP * p = this->pimpl;
    if (p->form == NULL) return NULL;
    if (p->group == NULL) this->addGroup(this->getTitle());
    SliderEntry * e = new SliderEntry;
    e->set = this;
    e->slider = new SoWxSlider(title);
    e->get = get;
    e->put = set;
    e->which = which;
    e->slider->setRange(minimum, maximum);
    e->slider->buildWidget(p->group->GetStaticBox());
    e->slider->addCallback(SoWxSliderSetP::sliderCB, e);
    p->group->Add(e->slider->getWidget(), 0, wxEXPAND | wxALL, 2);
    p->entries.push_back(e);
    return e->slider;
}

/*!
  The node changed elsewhere: the sliders show its values.
*/
void
SoWxSliderSet::nodeChanged(void) {
    this->pimpl->updateValues(NULL);
}

/*!
  Returns the number of sliders for the current node.
*/
int
SoWxSliderSet::getNumSliders(void) const {
    return (int) this->pimpl->entries.size();
}

/*!
  Returns the slider number \a index, in the order of the window, or NULL.
*/
SoWxSlider *
SoWxSliderSet::getSlider(int index) const {
    if (index < 0 || index >= this->getNumSliders()) return NULL;
    return this->pimpl->entries[index]->slider;
}

/*!
  Returns the slider titled \a title, or NULL.
*/
SoWxSlider *
SoWxSliderSet::findSlider(const char * title) const {
    if (title == NULL) return NULL;
    for (size_t i = 0; i < this->pimpl->entries.size(); i++) {
        SoWxSlider * s = this->pimpl->entries[i]->slider;
        if (strcmp(s->getTitle(), title) == 0) return s;
    }
    return NULL;
}

// *************************************************************************
// the get and set functions of the concrete slider sets

namespace {
    const float RANGE = 10.0f;
    const float DEG = float(180.0 / M_PI);

    // SoLight
    float getIntensity(SoNode * n, int) { return ((SoLight *) n)->intensity.getValue(); }
    void setIntensity(SoNode * n, int, float v) { ((SoLight *) n)->intensity.setValue(v); }
    float getLightColor(SoNode * n, int i) { return ((SoLight *) n)->color.getValue()[i]; }
    void setLightColor(SoNode * n, int i, float v) {
        SbColor c = ((SoLight *) n)->color.getValue();
        c[i] = v;
        ((SoLight *) n)->color.setValue(c);
    }
    SoSFVec3f * lightDirection(SoNode * n) {
        if (n->isOfType(SoDirectionalLight::getClassTypeId()))
            return &((SoDirectionalLight *) n)->direction;
        return &((SoSpotLight *) n)->direction;
    }
    SoSFVec3f * lightLocation(SoNode * n) {
        if (n->isOfType(SoPointLight::getClassTypeId()))
            return &((SoPointLight *) n)->location;
        return &((SoSpotLight *) n)->location;
    }
    float getDirection(SoNode * n, int i) { return lightDirection(n)->getValue()[i]; }
    void setDirection(SoNode * n, int i, float v) {
        SbVec3f d = lightDirection(n)->getValue();
        d[i] = v;
        lightDirection(n)->setValue(d);
    }
    float getLocation(SoNode * n, int i) { return lightLocation(n)->getValue()[i]; }
    void setLocation(SoNode * n, int i, float v) {
        SbVec3f d = lightLocation(n)->getValue();
        d[i] = v;
        lightLocation(n)->setValue(d);
    }
    float getDropOff(SoNode * n, int) { return ((SoSpotLight *) n)->dropOffRate.getValue(); }
    void setDropOff(SoNode * n, int, float v) { ((SoSpotLight *) n)->dropOffRate.setValue(v); }
    // the angle in degrees
    float getCutOff(SoNode * n, int) { return ((SoSpotLight *) n)->cutOffAngle.getValue() * DEG; }
    void setCutOff(SoNode * n, int, float v) { ((SoSpotLight *) n)->cutOffAngle.setValue(v / DEG); }

    // SoMaterial: which = 4 * color + component (0: ambient, 1: diffuse,
    // 2: specular, 3: emissive)
    SoMFColor * materialColor(SoNode * n, int color) {
        SoMaterial * m = (SoMaterial *) n;
        switch (color) {
        case 0: return &m->ambientColor;
        case 1: return &m->diffuseColor;
        case 2: return &m->specularColor;
        default: return &m->emissiveColor;
        }
    }
    float getMaterialColor(SoNode * n, int which) {
        SoMFColor * f = materialColor(n, which / 4);
        return f->getNum() > 0 ? (*f)[0][which % 4] : 0.0f;
    }
    void setMaterialColor(SoNode * n, int which, float v) {
        SoMFColor * f = materialColor(n, which / 4);
        SbColor c = f->getNum() > 0 ? (*f)[0] : SbColor(0, 0, 0);
        c[which % 4] = v;
        f->set1Value(0, c);
    }
    float getShininess(SoNode * n, int) {
        SoMaterial * m = (SoMaterial *) n;
        return m->shininess.getNum() > 0 ? m->shininess[0] : 0.2f;
    }
    void setShininess(SoNode * n, int, float v) { ((SoMaterial *) n)->shininess.set1Value(0, v); }
    float getTransparency(SoNode * n, int) {
        SoMaterial * m = (SoMaterial *) n;
        return m->transparency.getNum() > 0 ? m->transparency[0] : 0.0f;
    }
    void setTransparency(SoNode * n, int, float v) { ((SoMaterial *) n)->transparency.set1Value(0, v); }

    // SoTransform
    float getTranslation(SoNode * n, int i) { return ((SoTransform *) n)->translation.getValue()[i]; }
    void setTranslation(SoNode * n, int i, float v) {
        SbVec3f t = ((SoTransform *) n)->translation.getValue();
        t[i] = v;
        ((SoTransform *) n)->translation.setValue(t);
    }
    float getScale(SoNode * n, int i) { return ((SoTransform *) n)->scaleFactor.getValue()[i]; }
    void setScale(SoNode * n, int i, float v) {
        SbVec3f t = ((SoTransform *) n)->scaleFactor.getValue();
        t[i] = v;
        ((SoTransform *) n)->scaleFactor.setValue(t);
    }
    float getCenter(SoNode * n, int i) { return ((SoTransform *) n)->center.getValue()[i]; }
    void setCenter(SoNode * n, int i, float v) {
        SbVec3f t = ((SoTransform *) n)->center.getValue();
        t[i] = v;
        ((SoTransform *) n)->center.setValue(t);
    }

    // The rotation as angles around X, then Y, then Z (the rotation is
    // Rx * Ry * Rz: in Coin a * b applies a first). The angles of the last
    // change are kept: the decomposition is not unique and the sliders must
    // not jump while one of them moves.
    struct EulerCache {
        SoNode * node;
        SbRotation rotation;
        float angles[3];
    };
    EulerCache eulerCache = { NULL, SbRotation::identity(), { 0, 0, 0 } };

    SbRotation fromEuler(const float a[3]) {
        return SbRotation(SbVec3f(1, 0, 0), a[0] / DEG) *
               SbRotation(SbVec3f(0, 1, 0), a[1] / DEG) *
               SbRotation(SbVec3f(0, 0, 1), a[2] / DEG);
    }

    void toEuler(const SbRotation & r, float a[3]) {
        SbMatrix m;
        r.getValue(m);
        float s = -m[0][2];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        a[1] = float(std::asin(s)) * DEG;
        if (std::fabs(s) > 0.9999f) {
            // gimbal lock: all of the rotation around X
            a[0] = float(std::atan2(-m[2][1], m[1][1])) * DEG;
            a[2] = 0.0f;
        } else {
            a[0] = float(std::atan2(m[1][2], m[2][2])) * DEG;
            a[2] = float(std::atan2(m[0][1], m[0][0])) * DEG;
        }
    }

    const float * eulerAngles(SoNode * n) {
        const SbRotation r = ((SoTransform *) n)->rotation.getValue();
        if (eulerCache.node != n || !eulerCache.rotation.equals(r, 1e-6f)) {
            eulerCache.node = n;
            eulerCache.rotation = r;
            toEuler(r, eulerCache.angles);
        }
        return eulerCache.angles;
    }

    float getRotation(SoNode * n, int i) { return eulerAngles(n)[i]; }
    void setRotation(SoNode * n, int i, float v) {
        float a[3];
        const float * cur = eulerAngles(n);
        a[0] = cur[0]; a[1] = cur[1]; a[2] = cur[2];
        a[i] = v;
        const SbRotation r = fromEuler(a);
        ((SoTransform *) n)->rotation.setValue(r);
        eulerCache.node = n;
        eulerCache.rotation = ((SoTransform *) n)->rotation.getValue();
        eulerCache.angles[0] = a[0];
        eulerCache.angles[1] = a[1];
        eulerCache.angles[2] = a[2];
    }

    const char * const XYZ[] = { "X", "Y", "Z" };
    const char * const RGB[] = { "Red", "Green", "Blue" };
}

// Builds the constructors and the names of a concrete slider set.
#define SOWX_SLIDERSET_SOURCE(kind, title, icon)                              \
SOWX_OBJECT_SOURCE(SoWx##kind##SliderSet);                                    \
SoWx##kind##SliderSet::SoWx##kind##SliderSet(wxWindow * parent,               \
        const char * name, SbBool embed, SoNode * newEditNode)                \
        : SoWxSliderSet(parent, name, embed, newEditNode) {                   \
    this->constructor(TRUE);                                                  \
    this->setNode(newEditNode);                                               \
}                                                                             \
SoWx##kind##SliderSet::SoWx##kind##SliderSet(wxWindow * parent,               \
        const char * name, SbBool embed, SoNode * newEditNode, SbBool build)  \
        : SoWxSliderSet(parent, name, embed, newEditNode) {                   \
    this->constructor(build);                                                 \
    this->setNode(newEditNode);                                               \
}                                                                             \
SoWx##kind##SliderSet::~SoWx##kind##SliderSet() {                             \
}                                                                             \
void                                                                          \
SoWx##kind##SliderSet::constructor(SbBool build) {                            \
    this->setClassName("SoWx" #kind "SliderSet");                             \
    if (build) {                                                              \
        wxWindow * w = this->buildWidget(this->getParentWidget());            \
        this->setBaseWidget(w);                                               \
    }                                                                         \
}                                                                             \
const char *                                                                  \
SoWx##kind##SliderSet::getDefaultWidgetName(void) const {                     \
    return "SoWx" #kind "SliderSet";                                          \
}                                                                             \
const char *                                                                  \
SoWx##kind##SliderSet::getDefaultTitle(void) const {                          \
    return title;                                                             \
}                                                                             \
const char *                                                                  \
SoWx##kind##SliderSet::getDefaultIconTitle(void) const {                      \
    return icon;                                                              \
}

// *************************************************************************
// SoWxLightSliderSet

/*!
  \class SoWxLightSliderSet Inventor/Wx/SoWxLightSliderSet.h
  \brief The SoWxLightSliderSet class is a slider set for a light.
  \ingroup components

  As SoXtLightSliderSet of SGI Open Inventor. It edits any SoLight: the
  intensity and the color (red, green, blue), then by type of light the
  location (SoPointLight, SoSpotLight), the direction (SoDirectionalLight,
  SoSpotLight), the drop off rate and the cut off angle, in degrees
  (SoSpotLight). The sliders change when a light of another type is set.
  Its title is "Light Slider Set".

  Here is a simple, self-contained example (test-code/docexamples/lightsliderset.cpp):

  \code
  // SoWxLightSliderSet: sliders for the light of the scene: intensity, color and location.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxLightSliderSet.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoSphere.h>
  #include <Inventor/nodes/SoPointLight.h>
  #include <Inventor/nodes/SoSeparator.h>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoPointLight * edited = new SoPointLight;
      edited->location.setValue(2.0f, 2.0f, 2.0f);
      root->addChild(edited);
      root->addChild(new SoSphere);

      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setHeadlight(FALSE);   // the edited light only
      viewer->setSceneGraph(root);
      viewer->viewAll();
      viewer->show();
      SoWx::show(window);

      // the slider set, in its own window
      SoWxLightSliderSet * sliders = new SoWxLightSliderSet;
      sliders->setNode(edited);
      sliders->show();

      SoWx::mainLoop();

      delete sliders;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxMaterialSliderSet, SoWxTransformSliderSet,
  SoWxDirectionalLightEditor
*/

/*!
  \fn SoWxLightSliderSet::SoWxLightSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode)
  Constructor: the slider set, in \a parent or in its own window, editing
  \a newEditNode (NULL: none, see setNode()).
*/

/*!
  \fn SoWxLightSliderSet::SoWxLightSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode, SbBool build)
  Protected constructor, for the derived classes: with \a build FALSE
  they build the widgets themselves.
*/

SOWX_SLIDERSET_SOURCE(Light, "Light Slider Set", "Light")

/*!
  Accepts the lights (SoLight and the derived nodes).
*/
SbBool
SoWxLightSliderSet::isNodeAccepted(SoNode * node) const {
    return node->isOfType(SoLight::getClassTypeId());
}

void
SoWxLightSliderSet::buildSliders(SoNode * node) {
    this->addGroup("Light");
    this->addSlider("Intensity", 0.0f, 1.0f, getIntensity, setIntensity, 0);
    this->addGroup("Color");
    for (int i = 0; i < 3; i++)
        this->addSlider(RGB[i], 0.0f, 1.0f, getLightColor, setLightColor, i);
    const SbBool spot = node->isOfType(SoSpotLight::getClassTypeId());
    if (node->isOfType(SoPointLight::getClassTypeId()) || spot) {
        this->addGroup("Location");
        for (int i = 0; i < 3; i++) {
            SbString title("Location ");
            title += XYZ[i];
            this->addSlider(title.getString(), -RANGE, RANGE, getLocation, setLocation, i);
        }
    }
    if (node->isOfType(SoDirectionalLight::getClassTypeId()) || spot) {
        this->addGroup("Direction");
        for (int i = 0; i < 3; i++) {
            SbString title("Direction ");
            title += XYZ[i];
            this->addSlider(title.getString(), -1.0f, 1.0f, getDirection, setDirection, i);
        }
    }
    if (spot) {
        this->addGroup("Spot");
        this->addSlider("Drop Off Rate", 0.0f, 1.0f, getDropOff, setDropOff, 0);
        this->addSlider("Cut Off Angle", 0.0f, 90.0f, getCutOff, setCutOff, 0);
    }
}

// *************************************************************************
// SoWxMaterialSliderSet

/*!
  \class SoWxMaterialSliderSet Inventor/Wx/SoWxMaterialSliderSet.h
  \brief The SoWxMaterialSliderSet class is a slider set for a material.
  \ingroup components

  As SoXtMaterialSliderSet of SGI Open Inventor. It edits the first values
  of a SoMaterial: ambient, diffuse, specular and emissive color (red,
  green, blue), shininess and transparency. Its title is "Material Slider
  Set".

  Here is a simple, self-contained example (test-code/docexamples/materialsliderset.cpp):

  \code
  // SoWxMaterialSliderSet: sliders for the material of a sphere: colors, shininess and transparency.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxMaterialSliderSet.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoSphere.h>
  #include <Inventor/nodes/SoMaterial.h>
  #include <Inventor/nodes/SoSeparator.h>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoMaterial * edited = new SoMaterial;
      edited->diffuseColor.setValue(0.8f, 0.3f, 0.1f);
      root->addChild(edited);
      root->addChild(new SoSphere);

      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->viewAll();
      viewer->show();
      SoWx::show(window);

      // the slider set, in its own window
      SoWxMaterialSliderSet * sliders = new SoWxMaterialSliderSet;
      sliders->setNode(edited);
      sliders->show();

      SoWx::mainLoop();

      delete sliders;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxMaterialEditor, SoWxLightSliderSet, SoWxTransformSliderSet
*/

/*!
  \fn SoWxMaterialSliderSet::SoWxMaterialSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode)
  Constructor: the slider set, in \a parent or in its own window, editing
  \a newEditNode (NULL: none, see setNode()).
*/

/*!
  \fn SoWxMaterialSliderSet::SoWxMaterialSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode, SbBool build)
  Protected constructor, for the derived classes: with \a build FALSE
  they build the widgets themselves.
*/

SOWX_SLIDERSET_SOURCE(Material, "Material Slider Set", "Material")

/*!
  Accepts the materials (SoMaterial and the derived nodes).
*/
SbBool
SoWxMaterialSliderSet::isNodeAccepted(SoNode * node) const {
    return node->isOfType(SoMaterial::getClassTypeId());
}

void
SoWxMaterialSliderSet::buildSliders(SoNode *) {
    static const char * const COLORS[] = { "Ambient", "Diffuse", "Specular", "Emissive" };
    for (int c = 0; c < 4; c++) {
        this->addGroup(COLORS[c]);
        for (int i = 0; i < 3; i++) {
            SbString title(COLORS[c]);
            title += " ";
            title += RGB[i];
            this->addSlider(title.getString(), 0.0f, 1.0f,
                            getMaterialColor, setMaterialColor, 4 * c + i);
        }
    }
    this->addGroup("Surface");
    this->addSlider("Shininess", 0.0f, 1.0f, getShininess, setShininess, 0);
    this->addSlider("Transparency", 0.0f, 1.0f, getTransparency, setTransparency, 0);
}

// *************************************************************************
// SoWxTransformSliderSet

/*!
  \class SoWxTransformSliderSet Inventor/Wx/SoWxTransformSliderSet.h
  \brief The SoWxTransformSliderSet class is a slider set for a transform.
  \ingroup components

  As SoXtTransformSliderSet of SGI Open Inventor. It edits a SoTransform:
  translation, rotation, scale factor and center (X, Y, Z). The rotation
  is shown as three angles in degrees, around X, then Y, then Z: the
  rotation is Rx * Ry * Rz. The angles typed or moved by the user are
  kept as they are (an angle over 90 degrees does not jump to an
  equivalent triple); a rotation set elsewhere is shown with angles that
  give it back. Its title is "Transform Slider Set".

  Here is a simple, self-contained example (test-code/docexamples/transformsliderset.cpp):

  \code
  // SoWxTransformSliderSet: sliders for the transform of a cube: translation, rotation, scale and center.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxTransformSliderSet.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoCube.h>
  #include <Inventor/nodes/SoTransform.h>
  #include <Inventor/nodes/SoSeparator.h>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      SoTransform * edited = new SoTransform;
      root->addChild(edited);
      root->addChild(new SoCube);

      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->viewAll();
      viewer->show();
      SoWx::show(window);

      // the slider set, in its own window
      SoWxTransformSliderSet * sliders = new SoWxTransformSliderSet;
      sliders->setNode(edited);
      sliders->show();

      SoWx::mainLoop();

      delete sliders;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxLightSliderSet, SoWxMaterialSliderSet
*/

/*!
  \fn SoWxTransformSliderSet::SoWxTransformSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode)
  Constructor: the slider set, in \a parent or in its own window, editing
  \a newEditNode (NULL: none, see setNode()).
*/

/*!
  \fn SoWxTransformSliderSet::SoWxTransformSliderSet(wxWindow * parent, const char * name, SbBool embed, SoNode * newEditNode, SbBool build)
  Protected constructor, for the derived classes: with \a build FALSE
  they build the widgets themselves.
*/

SOWX_SLIDERSET_SOURCE(Transform, "Transform Slider Set", "Transform")

/*!
  Accepts the transforms (SoTransform and the derived nodes).
*/
SbBool
SoWxTransformSliderSet::isNodeAccepted(SoNode * node) const {
    return node->isOfType(SoTransform::getClassTypeId());
}

void
SoWxTransformSliderSet::buildSliders(SoNode *) {
    static const char * const GROUPS[] = { "Translation", "Rotation", "Scale", "Center" };
    static const float MIN[] = { -RANGE, -180.0f, 0.01f, -RANGE };
    static const float MAX[] = { RANGE, 180.0f, RANGE, RANGE };
    static SoWxSliderSetGetFunc * const GET[] = { getTranslation, getRotation, getScale, getCenter };
    static SoWxSliderSetSetFunc * const SET[] = { setTranslation, setRotation, setScale, setCenter };
    for (int g = 0; g < 4; g++) {
        this->addGroup(GROUPS[g]);
        for (int i = 0; i < 3; i++) {
            SbString title(GROUPS[g]);
            title += " ";
            title += XYZ[i];
            this->addSlider(title.getString(), MIN[g], MAX[g], GET[g], SET[g], i);
        }
    }
}
