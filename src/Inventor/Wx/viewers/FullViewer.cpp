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

#include <Inventor/Wx/viewers/SoWxFullViewer.h>
#include "Inventor/Wx/viewers/SoWxFullViewerP.h"
#include "Inventor/Wx/widgets/SoWxThumbWheel.h"
#include <Inventor/Wx/widgets/SoWxPopupMenu.h>
#include "Inventor/Wx/SoWxInternal.h"
#include "sowxdefs.h"
#include "Inventor/Wx/SoWxP.h"
#include "ButtonIndexValues.h"

// Button icons.
#include <Inventor/Wx/common/pixmaps/pick.xpm>
#include <Inventor/Wx/common/pixmaps/view.xpm>
#include <Inventor/Wx/common/pixmaps/home.xpm>
#include <Inventor/Wx/common/pixmaps/set_home.xpm>
#include <Inventor/Wx/common/pixmaps/view_all.xpm>
#include <Inventor/Wx/common/pixmaps/seek.xpm>

#include <wx/stattext.h>
#include <wx/sizer.h>

#define PUBLIC(o) (o->pub)
#define PRIVATE(o) (o->pimpl)

SOWX_OBJECT_ABSTRACT_SOURCE(SoWxFullViewer);

const int XPM_BUTTON_SIZE = 24;

SoWxFullViewer::SoWxFullViewer(wxWindow* parent,
                               const char * name,
                               SbBool embed,
                               BuildFlag buildFlag,
                               Type type,
                               SbBool build)
        : inherited(parent,
                    name,
                    embed,
                    type,
                    FALSE)
{
    PRIVATE(this) = new SoWxFullViewerP(this);

    PRIVATE(this)->viewerwidget = NULL;

    PRIVATE(this)->viewbutton = NULL;
    PRIVATE(this)->interactbutton = NULL;

    this->leftDecoration = NULL;
    this->bottomDecoration = NULL;
    this->rightDecoration = NULL;

    this->leftWheel = NULL;
    this->leftWheelLabel = NULL;
    this->leftWheelStr = NULL;
    this->leftWheelVal = 0.0f;

    this->bottomWheel = NULL;
    this->bottomWheelLabel = NULL;
    this->bottomWheelStr = NULL;
    this->bottomWheelVal = 0.0f;

    this->rightWheel = NULL;
    this->rightWheelLabel = NULL;
    this->rightWheelStr = NULL;
    this->rightWheelVal = 0.0f;

    this->setLeftWheelString("Motion X");
    this->setBottomWheelString("Motion Y");
    this->setRightWheelString("Dolly");

    PRIVATE(this)->mainlayout = NULL;
    PRIVATE(this)->appbuttonlayout = NULL;

    PRIVATE(this)->menuenabled = buildFlag & SoWxFullViewer::BUILD_POPUP;
    PRIVATE(this)->decorations = (buildFlag & SoWxFullViewer::BUILD_DECORATION) ? TRUE : FALSE;

    this->prefmenu = NULL;
    PRIVATE(this)->menutitle = "Viewer Menu";

    PRIVATE(this)->viewerbuttons = new SbPList;
    PRIVATE(this)->appbuttonlist = new SbPList;
    PRIVATE(this)->appbuttonform = NULL;

    if (! build) return;

    this->setClassName("SoWxFullViewer");
    wxWindow * viewer = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(viewer);
}

SoWxFullViewer::~SoWxFullViewer() {
    // the popup menu is created by buildPopupMenu/setupStandardPopupMenu
    // and owned here: the sogui contract leaves freeing it to the native
    // viewer component (C-15)
    delete this->prefmenu;
    delete PRIVATE(this)->viewerbuttons;
    delete PRIVATE(this)->appbuttonlist;
    delete [] this->rightWheelStr;
    delete [] this->leftWheelStr;
    delete [] this->bottomWheelStr;

    // Embedded: the panel of the viewer lives in a window of the
    // application, remove it (its handlers point to this viewer). In its
    // own window the frame is deleted by SoWxComponent.
    wxWindow * panel = PRIVATE(this)->viewerwidget.get();
    if (panel && !this->isTopLevelShell()) {
        wxWindow * parent = panel->GetParent();
        panel->Destroy();
        if (parent) parent->Layout();
    }
    delete PRIVATE(this);
}

wxWindow*
SoWxFullViewer::buildWidget(wxWindow* parent) {
    // This will build the main view widgets, along with the decorations
    // widgets and popup menu if they are enabled.

    // The viewer builds its widgets in a panel of its own: the window of
    // the application is not renamed and its sizer is not replaced.
    wxPanel * panel = new wxPanel(parent, wxID_ANY);
    panel->SetName("viewer_widget");
    PRIVATE(this)->viewerwidget = panel;

    // a parent without sizer is filled by the viewer; otherwise the
    // application adds getWidget() to its own sizer
    if (parent->GetSizer() == NULL) {
        wxBoxSizer * parentSizer = new wxBoxSizer(wxVERTICAL);
        parentSizer->Add(panel, 1, wxEXPAND);
        parent->SetSizer(parentSizer);
    }

    this->registerWidget(panel);

    wxWindow * glarea = inherited::buildWidget(panel);
    glarea->SetMinSize(wxSize(100,100));

    this->buildDecoration( PRIVATE(this)->viewerwidget );
    PRIVATE(this)->showDecorationWidgets( PRIVATE(this)->decorations );

    if (PRIVATE(this)->menuenabled)
        this->buildPopupMenu();

    PRIVATE(this)->bindEvents(PRIVATE(this)->viewerwidget);

    return PRIVATE(this)->viewerwidget;
}


void
SoWxFullViewer::setDecoration(const SbBool enable){

    PRIVATE(this)->decorations = enable;
    if (PRIVATE(this)->viewerwidget)
        PRIVATE(this)->showDecorationWidgets(enable);
}

SbBool
SoWxFullViewer::isDecoration(void) const{
    return (PRIVATE(this)->decorations);
}

void SoWxFullViewer::setPopupMenuEnabled(const SbBool enable){
#if SOWX_DEBUG
    if ((enable && this->isPopupMenuEnabled()) ||
        (!enable && !this->isPopupMenuEnabled())) {
        SoDebugError::postWarning("SoWxFullViewer::setPopupMenuEnabled",
                                  "popup menu already turned %s",
                                  enable ? "on" : "off");
        return;
    }
#endif
    PRIVATE(this)->menuenabled = enable;
}

SbBool
SoWxFullViewer::isPopupMenuEnabled(void) const{
    return (PRIVATE(this)->menuenabled);
}

// The buttons of the application are in a column at the top of the left
// decoration (buildAppButtons()). They are made by the application with
// getAppPushButtonParent() as parent (another parent is replaced by it).
wxWindow*
SoWxFullViewer::getAppPushButtonParent(void) const {
    return (PRIVATE(this)->appbuttonform);
}

void
SoWxFullViewer::addAppPushButton(wxWindow* newButton)  {
    if (!newButton) return;
    PRIVATE(this)->appbuttonlist->append(newButton);
    PRIVATE(this)->layoutAppButtons();
}

void
SoWxFullViewer::insertAppPushButton(wxWindow* newButton, int index) {
    if (!newButton) return;
    const int length = PRIVATE(this)->appbuttonlist->getLength();
    if (index < 0) index = 0;
    if (index > length) index = length;
    PRIVATE(this)->appbuttonlist->insert(newButton, index);
    PRIVATE(this)->layoutAppButtons();
}

// The button is hidden, not destroyed: it belongs to the application.
void
SoWxFullViewer::removeAppPushButton(wxWindow* oldButton) {
    const int index = PRIVATE(this)->appbuttonlist->find(oldButton);
    if (index == -1) return;
    PRIVATE(this)->appbuttonlist->remove(index);
    oldButton->Hide();
    PRIVATE(this)->layoutAppButtons();
}

int
SoWxFullViewer::findAppPushButton(wxWindow* oldButton) const {
    return (PRIVATE(this)->appbuttonlist->find(oldButton));
}

int
SoWxFullViewer::lengthAppPushButton(void) const {
    return (PRIVATE(this)->appbuttonlist->getLength());
}

wxWindow*
SoWxFullViewer::getRenderAreaWidget(void) const {
    return (this->getGLWidget());
}

void
SoWxFullViewer::setViewing(SbBool enable) {
    if ((enable && this->isViewing()) ||
        (!enable && !this->isViewing())) {
        return;
    }

    inherited::setViewing(enable);

    // Must check that buttons have been built, in case this viewer
    // component was made without decorations.
    if (PRIVATE(this)->viewerbuttons->getLength() > 0) {
        ((wxToggleButton*)(PRIVATE(this))->getViewerbutton(EXAMINE_BUTTON))->SetValue(enable);
        ((wxToggleButton*)(PRIVATE(this))->getViewerbutton(INTERACT_BUTTON))->SetValue(enable ? FALSE : TRUE);
        ((wxButton*)PRIVATE(this)->getViewerbutton(SEEK_BUTTON))->Enable(enable);
    }
}


void
SoWxFullViewer::buildDecoration(wxWindow* parent) {
    this->leftDecoration = this->buildLeftTrim(parent);
    this->bottomDecoration = this->buildBottomTrim(parent);
    this->rightDecoration = this->buildRightTrim(parent);

    PRIVATE(this)->initThumbWheelEventMap();
}

wxWindow*
SoWxFullViewer::buildLeftTrim(wxWindow* parent){
    wxPanel* p = new wxPanel(parent);
    p->SetName("leftTrim");
    p->SetMinSize(wxSize(24,100));


    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    // the buttons of the application at the top
    sizer->Add(this->buildAppButtons(p), 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 0);
    SoWxThumbWheel * t = new SoWxThumbWheel(SoWxThumbWheel::Vertical, p);
    t->SetName("left thumb wheel");
    t->setRangeBoundaryHandling(SoWxThumbWheel::ACCUMULATE);
    this->leftWheelVal = t->value();
    this->leftWheel = t;
    sizer->Add(0,0,1,0);
    sizer->Add(t, 0, wxALL |wxALIGN_CENTER_HORIZONTAL, 0);
    p->SetSizer(sizer);
    p->Fit();
    return p;
}

wxWindow*
SoWxFullViewer::buildBottomTrim(wxWindow* parent) {
    wxWindow * w = new wxPanel(parent);
    w->SetName("bottomTrim");
    w->SetMinSize(wxSize(100,24));
    wxStaticText* label = new wxStaticText( w, wxID_ANY, this->leftWheelStr);
    label->SetName("left wheel label");
    this->leftWheelLabel = label;

    label = new wxStaticText( w, wxID_ANY, this->bottomWheelStr ,wxDefaultPosition, wxDefaultSize, wxALIGN_CENTER_HORIZONTAL);
    label->SetName("bottom wheel label");
    this->bottomWheelLabel = label;

    label = new wxStaticText( w, wxID_ANY, this->rightWheelStr, wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT );
    label->SetName("right wheel label");
    this->rightWheelLabel = label;

    SoWxThumbWheel * t = new SoWxThumbWheel(SoWxThumbWheel::Horizontal, w);
    t->SetName("bottom thumb wheel");

    this->bottomWheel = t;
    t->setRangeBoundaryHandling(SoWxThumbWheel::ACCUMULATE);

    this->bottomWheelVal = t->value();

    wxFlexGridSizer* layout = new wxFlexGridSizer( 0, 6, 0, 5 );

    layout->AddGrowableCol( 1 );
    layout->AddGrowableCol( 4 );
    layout->Add( this->leftWheelLabel, 0, wxALIGN_CENTER_VERTICAL|wxALL, 0);
    layout->AddStretchSpacer();
    layout->Add( this->bottomWheelLabel, 0, wxALIGN_CENTER_VERTICAL|wxALL, 0);
    layout->Add( this->bottomWheel, 0, wxALIGN_CENTER_VERTICAL|wxALL, 0);
    layout->AddStretchSpacer();
    layout->Add( this->rightWheelLabel, 0, wxALIGN_CENTER_VERTICAL|wxALL, 0);

    w->SetSizer( layout );
    w->Fit();
    return w;
}

wxWindow*
SoWxFullViewer::buildRightTrim(wxWindow* parent) {
    wxPanel* p = new wxPanel(parent);
    p->SetName("rightTrim");
    p->SetMinSize(wxSize(XPM_BUTTON_SIZE+12, 100));
    p->SetMaxSize(wxSize(XPM_BUTTON_SIZE+12, -1));
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    SoWxThumbWheel * t = new SoWxThumbWheel(SoWxThumbWheel::Vertical, p);
    t->SetName("right thumb wheel");
    t->setRangeBoundaryHandling(SoWxThumbWheel::ACCUMULATE);
    this->rightWheelVal = t->value();
    this->rightWheel = t;
    const int border_size = 0;
    sizer->Add(this->buildViewerButtons(p),  1, wxALL | wxCENTER, border_size);
    sizer->Add( 0, 0, 1, wxEXPAND, border_size);
    sizer->Add(t, 1, wxALL| wxCENTER, border_size);
    p->SetSizer(sizer);
    p->Layout();
    return p;
}

wxWindow*
SoWxFullViewer::buildAppButtons(wxWindow* parent) {
    wxPanel * form = new wxPanel(parent);
    form->SetName("appButtons");
    PRIVATE(this)->appbuttonform = form;
    PRIVATE(this)->appbuttonlayout = new wxBoxSizer(wxVERTICAL);
    form->SetSizer(PRIVATE(this)->appbuttonlayout);
    PRIVATE(this)->layoutAppButtons();
    return (form);
}

wxWindow*
SoWxFullViewer::buildViewerButtons(wxWindow* parent) {
    wxPanel * w = new wxPanel(parent);
    w->SetName("viewerButtons");
    this->createViewerButtons(w, PRIVATE(this)->viewerbuttons);

    const int numViewerButtons = PRIVATE(this)->viewerbuttons->getLength();
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    for (int i = 0; i < numViewerButtons; i++) {
        wxAnyButton * b = PRIVATE(this)->getViewerbutton(i);
        sizer->Add( b, 0, wxALL | wxCENTER, 0);
    }
    w->SetSizer(sizer);
    return (w);
}

void
SoWxFullViewer::createViewerButtons(wxWindow* parent,
                                    SbPList * button_list) {
    // The buttons get wxID_ANY: they are bound directly (see
    // SoWxFullViewerP::bindEvents()) and are identified by their index in
    // button_list. No wxBU_NOTEXT (the label is empty anyway): on wxOSX
    // wxButton and wxToggleButton created with it have no native control,
    // it is left to wxBitmapButton, and SetBitmap() crashed.
    const long style = wxBU_EXACTFIT;
    for (int i=0; i <= SEEK_BUTTON; i++) {
        wxAnyButton *p = NULL;

        switch (i) {
            case INTERACT_BUTTON:
                PRIVATE(this)->interactbutton = new wxToggleButton(parent, wxID_ANY, wxEmptyString,
                                                                   wxDefaultPosition, wxDefaultSize, style);
                p = PRIVATE(this)->interactbutton;
                p->SetBitmap(wxImage(pick_xpm));
                p->SetName("INTERACT");
                p->SetToolTip("Interact");
                PRIVATE(this)->interactbutton->SetValue(this->isViewing() ? FALSE : TRUE);
                break;
            case EXAMINE_BUTTON:
                PRIVATE(this)->viewbutton = new wxToggleButton(parent, wxID_ANY, wxEmptyString,
                                                               wxDefaultPosition, wxDefaultSize, style);
                p = PRIVATE(this)->viewbutton;
                PRIVATE(this)->viewbutton->SetValue(this->isViewing());
                p->SetName("EXAMINE");
                p->SetToolTip("View");
                p->SetBitmap(wxImage(view_xpm));
                break;
            case HOME_BUTTON:
                p = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, style);
                p->SetBitmap(wxImage(home_xpm));
                p->SetName("HOME");
                p->SetToolTip("Home");
                break;
            case SET_HOME_BUTTON:
                p = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, style);
                p->SetBitmap(wxImage(set_home_xpm));
                p->SetName("SET_HOME");
                p->SetToolTip("Set home");
                break;
            case VIEW_ALL_BUTTON:
                p = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, style);
                p->SetBitmap(wxImage (view_all_xpm));
                p->SetName("VIEW_ALL");
                p->SetToolTip("View all");
                break;
            case SEEK_BUTTON:
                p = new wxButton(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, style);
                p->SetBitmap(wxImage(seek_xpm));
                p->SetName("SEEK");
                p->SetToolTip("Seek");
                break;
            default:
                assert(0);
                break;
        }

        p->SetSize(XPM_BUTTON_SIZE, XPM_BUTTON_SIZE);
        button_list->append(p);
    }
}

void
SoWxFullViewer::buildPopupMenu(void) {
    this->prefmenu = PRIVATE(this)->setupStandardPopupMenu();
}

void
SoWxFullViewer::openPopupMenu(const SbVec2s position) {
    if (! this->isPopupMenuEnabled()) return;
    if (this->prefmenu == NULL)
        this->buildPopupMenu();
    int x = 2 + position[0];
    int y = 2 + this->getGLSize()[1] - position[1] - 1;

    PRIVATE(this)->prepareMenu(this->prefmenu);
    this->prefmenu->popUp(this->getGLWidget(), x, y);
}

#ifndef DOXYGEN_SKIP_THIS
namespace {

void
initString(char* &destination,
           const char* data) {
    delete [] destination;
    destination = 0;
    if (data) {
        const size_t length = strlen(data) + 1;
        destination = new char[length];
        memcpy(destination, data, length);
    }
}

} // namespace
#endif // DOXYGEN_SKIP_THIS

void
SoWxFullViewer::setLeftWheelString(const char * const name) {
    initString(this->leftWheelStr, name);

    if (this->leftWheelLabel)
        this->leftWheelLabel->SetLabel(name ? name : "");
}

void
SoWxFullViewer::setBottomWheelString(const char * const name) {
    initString(this->bottomWheelStr, name);

    if (this->bottomWheelLabel)
        this->bottomWheelLabel->SetLabel(name ? name : "");

}

void
SoWxFullViewer::setRightWheelString(const char * const name) {
    initString(this->rightWheelStr, name);

    if (this->rightWheelLabel) {
        this->rightWheelLabel->SetLabel(name ? name : "");
    }
}

void
SoWxFullViewer::sizeChanged(const SbVec2s & size) {

    SbVec2s new_size(size);
    // The size passed in is not always the size of the GL area: the
    // component (SoWxComponent::show(), setSize() and the first expose)
    // passes the size of the whole viewer, decorations included. The
    // viewport must match the GL canvas, so use its size when it exists
    // (in pixels: physical = logical * content scale factor).
    wxWindow * glarea = this->getGLWidget();
    if (glarea) {
        const wxSize client = glarea->GetClientSize();
        if (client.GetWidth() > 0 && client.GetHeight() > 0) {
            const double scale = glarea->GetContentScaleFactor();
            new_size = SbVec2s((short) (client.GetWidth() * scale),
                               (short) (client.GetHeight() * scale));
        }
    }

    inherited::sizeChanged(new_size);
}

const char *
SoWxFullViewer::getRightWheelString() const {
    return (this->rightWheelStr);
}

#undef PUBLIC
#undef PRIVATE
