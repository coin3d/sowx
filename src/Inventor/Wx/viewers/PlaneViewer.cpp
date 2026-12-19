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

#include "Inventor/Wx/viewers/SoWxPlaneViewer.h"
#include "Inventor/Wx/viewers/SoWxPlaneViewerP.h"
#include "Inventor/Wx/common/pixmaps/ortho.xpm"
#include "Inventor/Wx/common/pixmaps/perspective.xpm"
#include "Inventor/Wx/common/pixmaps/x.xpm"
#include "Inventor/Wx/common/pixmaps/y.xpm"
#include "Inventor/Wx/common/pixmaps/z.xpm"
#include "Inventor/nodes/SoOrthographicCamera.h"
#include "Inventor/nodes/SoPerspectiveCamera.h"

#include "sowxdefs.h"
#include "ButtonIndexValues.h"

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

wxWindow*
SoWxPlaneViewer::buildWidget(wxWindow* parent) {
    return inherited::buildWidget(parent);
}

void
SoWxPlaneViewer::createViewerButtons(wxWindow* parent,
                                     SbPList * buttons) {
    inherited::createViewerButtons(parent, buttons);

    // add X, Y, Z viewpoint buttons
    PRIVATE(this)->buttons.x = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    PRIVATE(this)->buttons.x->SetBitmap(wxImage(x_xpm));
    PRIVATE(this)->buttons.x->SetName("X");
    PRIVATE(this)->buttons.x->SetToolTip("View along X");
    buttons->append(PRIVATE(this)->buttons.x);

    PRIVATE(this)->buttons.y = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    PRIVATE(this)->buttons.y->SetBitmap(wxImage(y_xpm));
    PRIVATE(this)->buttons.y->SetName("Y");
    PRIVATE(this)->buttons.y->SetToolTip("View along Y");
    buttons->append(PRIVATE(this)->buttons.y);

    PRIVATE(this)->buttons.z =  new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
    PRIVATE(this)->buttons.z->SetBitmap(wxImage(z_xpm));
    PRIVATE(this)->buttons.z->SetName("Z");
    PRIVATE(this)->buttons.z->SetToolTip("View along Z");
    buttons->append(PRIVATE(this)->buttons.z);

    // add camera toggle button
    PRIVATE(this)->buttons.camera = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);

    const wxImage * pixmap = &PRIVATE(this)->pixmaps.perspective;
    SoType t = this->getCameraType();
    if (t.isDerivedFrom(SoOrthographicCamera::getClassTypeId()))
        pixmap = &PRIVATE(this)->pixmaps.orthogonal;
    else if (!t.isDerivedFrom(SoPerspectiveCamera::getClassTypeId()))
        assert(0 && "unsupported cameratype");

    PRIVATE(this)->buttons.camera->SetBitmap( wxBitmap(*pixmap));
    PRIVATE(this)->buttons.camera->SetName("CAMERA");
    PRIVATE(this)->buttons.camera->SetToolTip("Camera type");
    buttons->append(PRIVATE(this)->buttons.camera);

    // Bind directly on the buttons: wxEVT_BUTTON propagates to the parents,
    // so binding by id on a parent window could catch other buttons.
    PRIVATE(this)->buttons.x->Bind(wxEVT_BUTTON, &SoWxPlaneViewerP::xClicked, PRIVATE(this));
    PRIVATE(this)->buttons.y->Bind(wxEVT_BUTTON, &SoWxPlaneViewerP::yClicked, PRIVATE(this));
    PRIVATE(this)->buttons.z->Bind(wxEVT_BUTTON, &SoWxPlaneViewerP::zClicked, PRIVATE(this));
    PRIVATE(this)->buttons.camera->Bind(wxEVT_BUTTON, &SoWxPlaneViewerP::cameraToggleClicked, PRIVATE(this));
}

void
SoWxPlaneViewer::setCamera( SoCamera* camera) {
    if (camera) {
        SoType type = camera->getTypeId();
        SbBool orthogonal =
                type.isDerivedFrom(SoOrthographicCamera::getClassTypeId());
        const char * oldLabel = this->getRightWheelString();
        if (oldLabel) {
            if (orthogonal) {
                if (strcmp("Dolly",oldLabel) == 0)
                    this->setRightWheelString("Zoom");
            }
            else if (strcmp("Zoom",oldLabel) == 0)
                this->setRightWheelString("Dolly");
        }
        if (PRIVATE(this)->buttons.camera) {
            PRIVATE(this)->buttons.camera->SetBitmap(
                    orthogonal ?
                    PRIVATE(this)->pixmaps.orthogonal :
                    PRIVATE(this)->pixmaps.perspective);
        }
    }
    inherited::setCamera(camera);
}


#ifndef DOXYGEN_SKIP_THIS
// The private implementation (not in the documentation).

SoWxPlaneViewerP::SoWxPlaneViewerP(SoWxPlaneViewer *v)
        : SoGuiPlaneViewerP(v){
    this->buttons.x = this->buttons.y = this->buttons.z = NULL;
    this->buttons.camera = NULL;
}

void SoWxPlaneViewerP::constructor(SbBool buildnow) {
    this->commonConstructor(); // init generic stuff

    this->pixmaps.orthogonal = wxImage((const char **) ortho_xpm);
    this->pixmaps.perspective = wxImage((const char **) perspective_xpm);

    PUBLIC(this)->setClassName("SoWxPlaneViewer");
    PUBLIC(this)->setLeftWheelString("transY");
    PUBLIC(this)->setBottomWheelString("transX");

    if (!buildnow) return;

    PUBLIC(this)->setSize(SbVec2s(550, 490)); // extra buttons -> more height
    wxWindow * viewer = PUBLIC(this)->buildWidget(PUBLIC(this)->getParentWidget());
    PUBLIC(this)->setBaseWidget(viewer);

}

void SoWxPlaneViewerP::xClicked(wxEvent &) {
    this->viewPlaneX();
}

void SoWxPlaneViewerP::yClicked(wxEvent &) {
    this->viewPlaneY();
}

void SoWxPlaneViewerP::zClicked(wxEvent &) {
    this->viewPlaneZ();
}

void SoWxPlaneViewerP::cameraToggleClicked(wxEvent &) {
    PUBLIC(this)->toggleCameraType();
}

#endif // DOXYGEN_SKIP_THIS

#undef PUBLIC
#undef PRIVATE
