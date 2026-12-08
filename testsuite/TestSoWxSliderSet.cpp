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

// SoWxSlider and the slider sets (SoWxLightSliderSet, SoWxMaterialSliderSet,
// SoWxTransformSliderSet).

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxSlider.h"
#include "Inventor/Wx/SoWxLightSliderSet.h"
#include "Inventor/Wx/SoWxMaterialSliderSet.h"
#include "Inventor/Wx/SoWxTransformSliderSet.h"

#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPointLight.h>
#include <Inventor/nodes/SoSpotLight.h>
#include <Inventor/nodes/SoTransform.h>

#include <wx/app.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/toplevel.h>
#include <wx/weakref.h>

#include <cmath>
#include <string>

#include "TestHold.h"

// SoWx is initialized once, in TestSuiteMain.cpp.

namespace {

    void
    processEvents() {
        for (int i = 0; i < 5; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    template <class T>
    T *
    find(SoWxComponent * set, const std::string & name) {
        return dynamic_cast<T *>(wxWindow::FindWindowByName(name, set->getWidget()));
    }

    // what the user does: move the slider, type a value
    void
    moveSlider(wxSlider * slider, int value) {
        slider->SetValue(value);
        wxCommandEvent event(wxEVT_SLIDER, slider->GetId());
        event.SetEventObject(slider);
        event.SetInt(value);
        slider->HandleWindowEvent(event);
    }

    void
    typeValue(wxSpinCtrlDouble * spin, double value) {
        spin->SetValue(value);
        wxSpinDoubleEvent event(wxEVT_SPINCTRLDOUBLE, spin->GetId(), value);
        event.SetEventObject(spin);
        spin->HandleWindowEvent(event);
    }

    struct SliderCalls {
        int calls;
        std::string title;
        float value;
        SliderCalls() : calls(0), value(0) {}
    };

    void
    sliderCB(void * closure, const char * title, float value) {
        SliderCalls * c = static_cast<SliderCalls *>(closure);
        ++c->calls;
        c->title = title;
        c->value = value;
    }

    SbRotation
    euler(float x, float y, float z) {
        const float r = float(M_PI / 180.0);
        return SbRotation(SbVec3f(1, 0, 0), x * r) *
               SbRotation(SbVec3f(0, 1, 0), y * r) *
               SbRotation(SbVec3f(0, 0, 1), z * r);
    }

    bool
    sameRotation(const SbRotation & a, const SbRotation & b) {
        // q and -q are the same rotation
        return a.equals(b, 1e-4f) || a.equals(SbRotation(-b.getValue()[0], -b.getValue()[1],
                                                         -b.getValue()[2], -b.getValue()[3]), 1e-4f);
    }
}

BOOST_AUTO_TEST_SUITE(TestSoWxSlider)

BOOST_AUTO_TEST_CASE(shouldKeepValueAndRangeAndCallOnUserChanges) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "slider");
    SoWxSlider slider("Size");
    BOOST_CHECK_EQUAL(std::string(slider.getTitle()), "Size");
    slider.setRange(0.0f, 2.0f);
    slider.setValue(0.5f);
    BOOST_CHECK_CLOSE(slider.getValue(), 0.5f, 1e-4);

    // a value out of the range widens the range
    slider.setValue(3.0f);
    float lo, hi;
    slider.getRange(lo, hi);
    BOOST_CHECK_CLOSE(hi, 3.0f, 1e-4);
    BOOST_CHECK_CLOSE(lo, 0.0f, 1e-4);
    slider.setRange(0.0f, 2.0f);
    slider.setValue(1.0f);

    SliderCalls calls;
    slider.addCallback(sliderCB, &calls);
    slider.buildWidget(frame);
    BOOST_REQUIRE(slider.getWidget() != NULL);
    wxSlider * w = dynamic_cast<wxSlider *>(wxWindow::FindWindowByName("Size", slider.getWidget()));
    wxSpinCtrlDouble * field = dynamic_cast<wxSpinCtrlDouble *>(
        wxWindow::FindWindowByName("Size value", slider.getWidget()));
    BOOST_REQUIRE(w != NULL);
    BOOST_REQUIRE(field != NULL);
    BOOST_CHECK_EQUAL(w->GetValue(), 500);
    BOOST_CHECK_CLOSE(field->GetValue(), 1.0, 1e-4);
    BOOST_CHECK(!w->GetToolTipText().IsEmpty());

    // setValue() does not call back; the user does
    BOOST_CHECK_EQUAL(calls.calls, 0);
    moveSlider(w, 250);
    BOOST_CHECK_EQUAL(calls.calls, 1);
    BOOST_CHECK_EQUAL(calls.title, "Size");
    BOOST_CHECK_CLOSE(calls.value, 0.5f, 1e-3);
    BOOST_CHECK_CLOSE(field->GetValue(), 0.5, 1e-3);
    typeValue(field, 1.5);
    BOOST_CHECK_EQUAL(calls.calls, 2);
    BOOST_CHECK_CLOSE(slider.getValue(), 1.5f, 1e-4);
    BOOST_CHECK_EQUAL(w->GetValue(), 750);

    slider.removeCallback(sliderCB, &calls);
    moveSlider(w, 100);
    BOOST_CHECK_EQUAL(calls.calls, 2);
    frame->Destroy();
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(TestSoWxSliderSet)

BOOST_AUTO_TEST_CASE(shouldHaveDefaultTitlesAndOwnWindows) {
    struct Expected {
        SoWxSliderSet * set;
        const char * title;
    };
    SoMaterial * material = new SoMaterial;
    const Expected sets[] = {
        {new SoWxLightSliderSet(NULL, NULL, TRUE, new SoDirectionalLight), "Light Slider Set"},
        {new SoWxMaterialSliderSet(NULL, NULL, TRUE, material), "Material Slider Set"},
        {new SoWxTransformSliderSet(NULL, NULL, TRUE, new SoTransform), "Transform Slider Set"},
    };
    for (const Expected & e : sets) {
        BOOST_TEST_CONTEXT(e.title) {
            BOOST_CHECK(e.set->isOfType(SoWxSliderSetBase::getClassTypeId()));
            BOOST_CHECK_EQUAL(std::string(e.set->getTitle()), e.title);
            BOOST_CHECK(e.set->getNode() != NULL);
            e.set->show();
            processEvents();
            wxTopLevelWindow * shell = dynamic_cast<wxTopLevelWindow *>(e.set->getShellWidget());
            BOOST_REQUIRE(shell != NULL);
            BOOST_CHECK_EQUAL(shell->GetTitle().ToStdString(), e.title);
            int width = 0, height = 0;
            e.set->getLayoutSize(width, height);
            BOOST_CHECK_GT(width, 100);
            BOOST_CHECK_GT(height, 100);
        }
    }
    BOOST_CHECK_EQUAL(sets[1].set->getNumSliders(), 14);
    BOOST_CHECK_EQUAL(sets[2].set->getNumSliders(), 12);
    holdForInspection();
    // the nodes are ref'ed by the slider sets: still alive
    material->ref();
    for (const Expected & e : sets) delete static_cast<SoWxComponent *>(e.set);
    BOOST_CHECK_EQUAL(material->getRefCount(), 1);
    material->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(lightSlidersShouldFollowTheTypeOfLight) {
    SoWxLightSliderSet * set = new SoWxLightSliderSet;
    set->setNode(new SoDirectionalLight);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 7);
    BOOST_CHECK(set->findSlider("Intensity") != NULL);
    BOOST_CHECK(set->findSlider("Blue") != NULL);
    BOOST_CHECK(set->findSlider("Direction Z") != NULL);
    BOOST_CHECK(set->findSlider("Location X") == NULL);

    set->setNode(new SoPointLight);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 7);
    BOOST_CHECK(set->findSlider("Location X") != NULL);
    BOOST_CHECK(set->findSlider("Direction Z") == NULL);
    // the old widgets are gone
    BOOST_CHECK(find<wxSlider>(set, "Direction Z") == NULL);
    BOOST_CHECK(find<wxSlider>(set, "Location X") != NULL);

    SoSpotLight * spot = new SoSpotLight;
    spot->cutOffAngle = float(M_PI / 6.0);
    set->setNode(spot);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 12);
    BOOST_REQUIRE(set->findSlider("Cut Off Angle") != NULL);
    BOOST_CHECK_CLOSE(set->findSlider("Cut Off Angle")->getValue(), 30.0f, 1e-3);
    moveSlider(find<wxSlider>(set, "Cut Off Angle"), 500);   // 45 degrees
    BOOST_CHECK_CLOSE(spot->cutOffAngle.getValue(), float(M_PI / 4.0), 1e-3);
    delete set;
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldRefuseNodesOfOtherTypes) {
    SoWxMaterialSliderSet * set = new SoWxMaterialSliderSet;
    BOOST_CHECK(set->getNode() == NULL);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 0);
    BOOST_CHECK(find<wxStaticText>(set, "noNode") != NULL);
    SoCube * cube = new SoCube;
    cube->ref();
    set->setNode(cube);   // a warning
    BOOST_CHECK(set->getNode() == NULL);
    BOOST_CHECK_EQUAL(cube->getRefCount(), 1);
    cube->unref();

    SoMaterial * material = new SoMaterial;
    set->setNode(material);
    BOOST_CHECK(set->getNode() == material);
    BOOST_CHECK(find<wxStaticText>(set, "noNode") == NULL);
    set->setNode(NULL);
    BOOST_CHECK_EQUAL(set->getNumSliders(), 0);
    BOOST_CHECK(find<wxStaticText>(set, "noNode") != NULL);
    delete set;
    processEvents();
}

BOOST_AUTO_TEST_CASE(slidersShouldChangeTheMaterial) {
    SoMaterial * material = new SoMaterial;
    material->ref();
    material->diffuseColor.setValue(0.8f, 0.2f, 0.1f);
    SoWxMaterialSliderSet * set = new SoWxMaterialSliderSet(NULL, NULL, TRUE, material);
    BOOST_CHECK_CLOSE(set->findSlider("Diffuse Red")->getValue(), 0.8f, 1e-4);

    moveSlider(find<wxSlider>(set, "Diffuse Green"), 500);
    BOOST_CHECK_CLOSE(material->diffuseColor[0][1], 0.5f, 1e-3);
    BOOST_CHECK_CLOSE(material->diffuseColor[0][0], 0.8f, 1e-4);
    typeValue(find<wxSpinCtrlDouble>(set, "Transparency value"), 0.25);
    BOOST_CHECK_CLOSE(material->transparency[0], 0.25f, 1e-4);
    moveSlider(find<wxSlider>(set, "Emissive Blue"), 1000);
    BOOST_CHECK_CLOSE(material->emissiveColor[0][2], 1.0f, 1e-4);
    delete set;
    material->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(slidersShouldFollowTheNode) {
    SoDirectionalLight * light = new SoDirectionalLight;
    light->ref();
    SoWxLightSliderSet * set = new SoWxLightSliderSet(NULL, NULL, TRUE, light);
    light->intensity = 0.3f;
    light->direction.setValue(0.0f, -1.0f, 0.0f);
    processEvents();
    BOOST_CHECK_CLOSE(set->findSlider("Intensity")->getValue(), 0.3f, 1e-4);
    BOOST_CHECK_CLOSE(find<wxSpinCtrlDouble>(set, "Intensity value")->GetValue(), 0.3, 1e-3);
    BOOST_CHECK_EQUAL(find<wxSlider>(set, "Intensity")->GetValue(), 300);
    BOOST_CHECK_CLOSE(set->findSlider("Direction Y")->getValue(), -1.0f, 1e-4);
    delete set;
    // no sensor left on the node
    light->intensity = 0.5f;
    processEvents();
    light->unref();
}

BOOST_AUTO_TEST_CASE(transformShouldUseAnglesInDegrees) {
    SoTransform * xf = new SoTransform;
    xf->ref();
    SoWxTransformSliderSet * set = new SoWxTransformSliderSet(NULL, NULL, TRUE, xf);
    BOOST_REQUIRE(set->findSlider("Rotation X") != NULL);

    // the sliders build Rx * Ry * Rz
    typeValue(find<wxSpinCtrlDouble>(set, "Rotation X value"), 30.0);
    typeValue(find<wxSpinCtrlDouble>(set, "Rotation Y value"), 45.0);
    typeValue(find<wxSpinCtrlDouble>(set, "Rotation Z value"), 60.0);
    BOOST_CHECK(sameRotation(xf->rotation.getValue(), euler(30, 45, 60)));
    // the angles stay as typed
    BOOST_CHECK_CLOSE(set->findSlider("Rotation X")->getValue(), 30.0f, 1e-3);
    BOOST_CHECK_CLOSE(set->findSlider("Rotation Y")->getValue(), 45.0f, 1e-3);
    BOOST_CHECK_CLOSE(set->findSlider("Rotation Z")->getValue(), 60.0f, 1e-3);

    // a rotation set elsewhere: angles that give it back
    const SbRotation r = euler(-20, 70, 110);
    xf->rotation = r;
    processEvents();
    const float x = set->findSlider("Rotation X")->getValue();
    const float y = set->findSlider("Rotation Y")->getValue();
    const float z = set->findSlider("Rotation Z")->getValue();
    BOOST_CHECK(sameRotation(euler(x, y, z), r));
    BOOST_CHECK_CLOSE(y, 70.0f, 1e-2);

    // translation out of the range of the slider: the range widens
    typeValue(find<wxSpinCtrlDouble>(set, "Translation Y value"), 25.0);
    BOOST_CHECK_CLOSE(xf->translation.getValue()[1], 25.0f, 1e-4);
    float lo, hi;
    set->findSlider("Translation Y")->getRange(lo, hi);
    BOOST_CHECK_CLOSE(hi, 25.0f, 1e-4);
    moveSlider(find<wxSlider>(set, "Scale X"), 1000);
    BOOST_CHECK_CLOSE(xf->scaleFactor.getValue()[0], 10.0f, 1e-3);
    delete set;
    xf->unref();
    processEvents();
}

BOOST_AUTO_TEST_CASE(shouldWorkEmbedded) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Slider set embedded");
    wxPanel * panel = new wxPanel(frame, wxID_ANY);
    SoMaterial * material = new SoMaterial;
    material->ref();
    SoWxMaterialSliderSet * set = new SoWxMaterialSliderSet(panel, NULL, TRUE, material);
    BOOST_CHECK(set->getParentWidget() == panel);
    BOOST_CHECK(set->getWidget()->GetParent() == panel);
    BOOST_REQUIRE(panel->GetSizer() != NULL);   // the slider set fills it
    frame->SetClientSize(500, 700);
    frame->Show();
    set->show();
    processEvents();
    BOOST_CHECK(set->isVisible());
    BOOST_CHECK(SoWx::getShellWidget(set->getWidget()) == frame);
    moveSlider(find<wxSlider>(set, "Shininess"), 750);
    BOOST_CHECK_CLOSE(material->shininess[0], 0.75f, 1e-3);
    holdForInspection();

    wxWeakRef<wxWindow> form(set->getWidget());
    delete set;
    processEvents();
    BOOST_CHECK(!form);
    BOOST_CHECK(panel->GetChildren().empty());
    frame->Destroy();
    processEvents();
    BOOST_CHECK_EQUAL(material->getRefCount(), 1);
    material->unref();
}

BOOST_AUTO_TEST_CASE(slidersShouldHaveTooltips) {
    SoWxTransformSliderSet * set = new SoWxTransformSliderSet(NULL, NULL, TRUE, new SoTransform);
    for (int i = 0; i < set->getNumSliders(); i++) {
        const std::string title = set->getSlider(i)->getTitle();
        BOOST_TEST_CONTEXT(title) {
            wxSlider * s = find<wxSlider>(set, title);
            wxSpinCtrlDouble * f = find<wxSpinCtrlDouble>(set, title + " value");
            BOOST_REQUIRE(s != NULL);
            BOOST_REQUIRE(f != NULL);
            BOOST_CHECK(!s->GetToolTipText().IsEmpty());
            BOOST_CHECK(!f->GetToolTipText().IsEmpty());
        }
    }
    BOOST_CHECK(set->getSlider(-1) == NULL);
    BOOST_CHECK(set->getSlider(set->getNumSliders()) == NULL);
    BOOST_CHECK(set->findSlider("none") == NULL);
    delete set;
    processEvents();
}

BOOST_AUTO_TEST_SUITE_END()
