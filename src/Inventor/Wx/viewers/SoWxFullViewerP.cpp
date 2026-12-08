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

#include "Inventor/Wx/viewers/SoWxFullViewerP.h"
#include "Inventor/Wx/viewers/SoWxFullViewer.h"
#include "Inventor/Wx/widgets/WheelEvents.h"
#include "Inventor/Wx/widgets/SoWxThumbWheel.h"
#include "Inventor/Wx/SoWxInternal.h"
#include "ViewersWxIds.h"
#include "ButtonIndexValues.h"
#include "sowxdefs.h"

#include <wx/gbsizer.h>

const wxWindowID FULL_VIEWER_P = wxID_ANY;

wxBEGIN_EVENT_TABLE(SoWxFullViewerP, wxEvtHandler)
wxEND_EVENT_TABLE()

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

SoWxFullViewerP::SoWxFullViewerP(SoWxFullViewer *pViewer)
        : SoGuiFullViewerP(pViewer) {
    assert(pViewer);
}

SoWxFullViewerP::~SoWxFullViewerP() {
    objectMap.clear();
}

void
SoWxFullViewerP::setThumbWheelValue(wxWindow* wheel, float val) {
    ((SoWxThumbWheel *)wheel)->setValue(val);
}

void
SoWxFullViewerP::showDecorationWidgets(SbBool onOff) {
#if SOWX_DEBUG && 0
    SoDebugError::postInfo("SoWxFullViewerP::showDecorationWidgets", "[invoked]");
#endif
    // remove old one
    this->viewerwidget->SetSizer(0);

    assert(this->viewerwidget);

    assert(PUBLIC(this)->leftDecoration && PUBLIC(this)->bottomDecoration && PUBLIC(this)->rightDecoration);

    wxGridBagSizer* sizer = new wxGridBagSizer( 0, 0 );
    sizer->SetFlexibleDirection( wxBOTH );
    sizer->SetNonFlexibleGrowMode( wxFLEX_GROWMODE_ALL );
    sizer->SetEmptyCellSize(wxSize(0,0));

    if (onOff) {
        PUBLIC(this)->leftDecoration->Show();
        PUBLIC(this)->bottomDecoration->Show();
        PUBLIC(this)->rightDecoration->Show();

        sizer->Add( PUBLIC(this)->leftDecoration, wxGBPosition( 0, 0 ), wxGBSpan(1,1), wxEXPAND | wxALL, 0 );

        sizer->Add( this->canvas, wxGBPosition( 0, 1 ), wxGBSpan(1,1), wxEXPAND | wxALL, 0 );

        sizer->Add( PUBLIC(this)->rightDecoration, wxGBPosition( 0, 2 ), wxGBSpan(1,1), wxEXPAND | wxALL, 0 );
        sizer->Add( PUBLIC(this)->bottomDecoration, wxGBPosition( 1, 0 ), wxGBSpan( 1, 3 ), wxEXPAND | wxALL, 0 );

        sizer->AddGrowableCol( 1 );
        sizer->AddGrowableRow( 0 );

#if SOWX_DEBUG && 0
        dumpWindowData(PUBLIC(this)->leftDecoration);
        dumpWindowData(this->canvas);
        dumpWindowData(PUBLIC(this)->rightDecoration);
        dumpWindowData(PUBLIC(this)->bottomDecoration);
#endif

    } else {
        sizer->Add(this->canvas, wxGBPosition( 0, 0 ), wxGBSpan( 1, 1 ), wxEXPAND | wxALL, 0 );
        sizer->AddGrowableCol( 0 );
        sizer->AddGrowableRow( 0 );
        PUBLIC(this)->leftDecoration->Hide();
        PUBLIC(this)->bottomDecoration->Hide();
        PUBLIC(this)->rightDecoration->Hide();
    }

    this->mainlayout = sizer;
    this->viewerwidget->SetSizer(this->mainlayout);
    this->viewerwidget->Layout();

#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxFullViewerP::showDecorationWidgets", "dumpWindowData");
    dumpWindowData(this->viewerwidget);
#endif

    wxSize size = this->viewerwidget->GetSize();
    SbVec2s resize = SbVec2s(size.GetX(), size.GetY());
    PUBLIC(this)->sizeChanged(resize);
}

void
SoWxFullViewerP::wheelPressed(wxCommandEvent& event) {
#if SOWX_DEBUG && 0
    SoDebugError::postInfo("SoWxFullViewerP::wheelPressed", "event arrived!");
#endif
    MapEvent::iterator it = objectMap.find( static_cast<wxWindow*>(event.GetEventObject()));
    if( it != objectMap.end() ) {
        VoidFuncNoPar function = it->second.onPress;
        (PUBLIC(this)->*function)();
    }
#if SOWX_DEBUG && 0
    else {
        SoDebugError::postWarning("SoWxFullViewerP::wheelPressed", "not valid event found!");
    }
#endif

    event.Skip();
}

void
SoWxFullViewerP::wheelReleased(wxCommandEvent& event) {
#if SOWX_DEBUG && 0
    SoDebugError::postInfo("SoWxFullViewerP::wheelReleased", "event arrived!");
#endif
    MapEvent::iterator it = objectMap.find( static_cast<wxWindow*>(event.GetEventObject()));
    if( it != objectMap.end() ) {
        VoidFuncNoPar function = it->second.onRelease;
        (PUBLIC(this)->*function)();
    }
#if SOWX_DEBUG && 0
    else {
        SoDebugError::postWarning("SoWxFullViewerP::wheelReleased", "not valid event found!");
    }
#endif

    event.Skip();
}

void
SoWxFullViewerP::wheelMoved(wxCommandEvent & event) {
#if SOWX_DEBUG && 0
    SoDebugError::postInfo("SoWxFullViewerP::wheelMoved", "event arrived!");
#endif
    wxWindow* emitting_thumb_wheel = static_cast<wxWindow*>(event.GetEventObject());
    MapEvent::iterator it = objectMap.find( emitting_thumb_wheel);
    if( it != objectMap.end() ) {
        VoidFuncOnePar function = it->second.onMove;
        float *v = static_cast<float*>(event.GetClientData());
        if(v)
            (PUBLIC(this)->*function)(*v);
    }
#if SOWX_DEBUG && 0
    else {
        SoDebugError::postWarning("SoWxFullViewerP::wheelMoved", "not valid event found!");
    }
#endif

    event.Skip();
}

#define ADD_DATA_IN_MAP(objectName) \
assert(PUBLIC(this)->objectName && "Thumbwheel Can no be null"); \
objectMap[PUBLIC(this)->objectName] = WheelFunctions(&SoWxFullViewer::objectName ## Start,\
                                                     &SoWxFullViewer::objectName ## Finish, \
                                                     &SoWxFullViewer::objectName ## Motion)
void
SoWxFullViewerP::initThumbWheelEventMap() {
    ADD_DATA_IN_MAP(rightWheel);
    ADD_DATA_IN_MAP(leftWheel);
    ADD_DATA_IN_MAP(bottomWheel);
}

void
SoWxFullViewerP::homebuttonClicked(wxCommandEvent & ) {
    PUBLIC(this)->resetToHomePosition();
}

void
SoWxFullViewerP::sethomebuttonClicked(wxCommandEvent &) {
    PUBLIC(this)->saveHomePosition();
}

void
SoWxFullViewerP::viewallbuttonClicked(wxCommandEvent &) {
    PUBLIC(this)->viewAll();
}

void
SoWxFullViewerP::seekbuttonClicked(wxCommandEvent &) {
    PUBLIC(this)->setSeekMode(PUBLIC(this)->isSeekMode() ? FALSE : TRUE);
}

void
SoWxFullViewerP::interactbuttonClicked(wxCommandEvent &) {

    if (this->interactbutton)
        this->interactbutton->SetValue(TRUE);

    if (this->viewbutton)
        this->viewbutton->SetValue(FALSE);

    if (PUBLIC(this)->isViewing())
        PUBLIC(this)->setViewing(FALSE);
}

void
SoWxFullViewerP::seekbuttonClicked() {
    PUBLIC(this)->setSeekMode(PUBLIC(this)->isSeekMode() ? FALSE : TRUE);
}

void
SoWxFullViewerP::increaseInteractiveCount() {
    PUBLIC(this)->interactiveCountInc();
}

void
SoWxFullViewerP::decreaseInteractiveCount() {
    PUBLIC(this)->interactiveCountDec();
}

void
SoWxFullViewerP::viewbuttonClicked(wxCommandEvent &) {
    if (this->interactbutton)
        this->interactbutton->SetValue(FALSE);
    if (this->viewbutton)
        this->viewbutton->SetValue(TRUE);

    if (!PUBLIC(this)->isViewing())
        PUBLIC(this)->setViewing(TRUE);

}

// The handlers are bound directly on the thumbwheels and on the buttons:
// command events propagate to the parents, so binding by id on a parent
// window (that may belong to the application) could catch other controls.
// They are unbound automatically when this wxEvtHandler is destroyed.
void SoWxFullViewerP::bindEvents(wxWindow *w) {
    assert(w && "window can not be null!");
    (void) w;

    for (MapEvent::iterator it = objectMap.begin(); it != objectMap.end(); ++it) {
        it->first->Bind(SO_WX_MOUSE_WHEEL_PRESSED, &SoWxFullViewerP::wheelPressed, this);
        it->first->Bind(SO_WX_MOUSE_WHEEL_RELEASED, &SoWxFullViewerP::wheelReleased, this);
        it->first->Bind(SO_WX_MOUSE_WHEEL_MOVED, &SoWxFullViewerP::wheelMoved, this);
    }

    if (this->viewerbuttons->getLength() <= SEEK_BUTTON)
        return;

    this->getViewerbutton(INTERACT_BUTTON)->Bind(wxEVT_TOGGLEBUTTON, &SoWxFullViewerP::interactbuttonClicked, this);
    this->getViewerbutton(EXAMINE_BUTTON)->Bind(wxEVT_TOGGLEBUTTON, &SoWxFullViewerP::viewbuttonClicked, this);

    this->getViewerbutton(HOME_BUTTON)->Bind(wxEVT_BUTTON, &SoWxFullViewerP::homebuttonClicked, this);
    this->getViewerbutton(SET_HOME_BUTTON)->Bind(wxEVT_BUTTON, &SoWxFullViewerP::sethomebuttonClicked, this);
    this->getViewerbutton(SEEK_BUTTON)->Bind(wxEVT_BUTTON, &SoWxFullViewerP::seekbuttonClicked, this);
    this->getViewerbutton(VIEW_ALL_BUTTON)->Bind(wxEVT_BUTTON, &SoWxFullViewerP::viewallbuttonClicked, this);
}

#undef ADD_DATA_IN_MAP
#undef PUBLIC
#undef PRIVATE
