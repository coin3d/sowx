/**************************************************************************\
 * Copyright (c) Kongsberg Oil & Gas Technologies AS
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 * 
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * 
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 * 
 * Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/


/*!
  \class SoWxMaterialList Inventor/Wx/SoWxMaterialList.h
  \brief The SoWxMaterialList class is a component for selecting a material
  from a list of predefined materials.

  Same API and behaviour as SoXtMaterialList of SGI Open Inventor: the
  materials are grouped in palettes, chosen with the "Palettes" control;
  selecting a material in the list (a single click, or the arrow keys)
  reads it and invokes the callbacks. The material passed to the
  callbacks is valid only during the call: use copyFieldValues() or ref()
  it to keep it.

  The palettes are read from disk (SoAnyMaterialList, as in the other
  Coin SoGui libraries): each subdirectory of <dir>/materials is a palette
  and each file in it an Inventor file with a material. Note that \a dir
  is the directory containing "materials", while in SGI Open Inventor it
  is the materials directory itself. Without \a dir, the first of the
  environment variables SO_MATERIAL_DIR, WALLET and COIN_HOME is used in
  its place, then $OIVHOME/data/materials; if no palette is found there,
  the built-in materials are used. As in SGI Open Inventor, the first
  SoMaterial of a file is used, also when it is not the root node.

  The component is read only: it cannot be attached to a node.
*/

#include "Inventor/Wx/SoWxMaterialList.h"
#include "Inventor/Wx/SoAnyMaterialList.h"

#include "sowxdefs.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>

namespace {

    // The wx events are received by a wxEvtHandler owned by the component:
    // when it is deleted wxWidgets unbinds it from the controls, so a
    // component deleted before its widgets is never called back.
    class MaterialListHandler : public wxEvtHandler {
    public:
        std::function<void(int)> select;
        std::function<void(wxWindow *)> palette;

        void onList(wxCommandEvent & event) {
            if (this->select && event.GetSelection() != wxNOT_FOUND)
                this->select(event.GetSelection());
        }
        void onChoice(wxCommandEvent & event) {
            if (this->palette)
                this->palette(static_cast<wxWindow *>(event.GetEventObject()));
        }
    };

    // the generated header has no room for it: one handler per component
    std::map<const SoWxMaterialList *, MaterialListHandler *> handlers;

    MaterialListHandler *
    handlerOf(const SoWxMaterialList * list) {
        MaterialListHandler *& h = handlers[list];
        if (h == NULL) h = new MaterialListHandler;
        return (h);
    }

    void
    fillList(wxListBox * list, const SoWxMaterialGroup * group) {
        list->Clear();
        if (group == NULL) return;
        for (int i = 0; i < group->numMaterials; i++)
            list->Append(wxString::FromUTF8(group->materials[i]->name));
    }

} // namespace

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxMaterialList);

// *************************************************************************

/*!
  Constructor. \a dir is the directory containing the "materials"
  directory of the palettes; NULL for the default (see the class
  documentation).
*/
SoWxMaterialList::SoWxMaterialList(wxWindow * parent,
                                   const char * const name,
                                   SbBool embed,
                                   const char * const dir)
        : inherited(parent, name, embed) {
    this->constructor(dir, TRUE);
}

/*!
  Constructor for subclasses: with \a build FALSE the widget is not built.
*/
SoWxMaterialList::SoWxMaterialList(wxWindow * parent,
                                   const char * const name,
                                   SbBool embed,
                                   const char * const dir,
                                   SbBool build)
        : inherited(parent, name, embed) {
    this->constructor(dir, build);
}

void
SoWxMaterialList::constructor(const char * const dir,
                              const SbBool build) {
    this->common = new SoAnyMaterialList(dir);
    this->listwidget = NULL;
    this->setClassName("SoWxMaterialList");
    this->setSize(SbVec2s(200, 300));
    if (!build) return;
    wxWindow * w = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(w);
}

/*!
  Destructor.
*/
SoWxMaterialList::~SoWxMaterialList(void) {
    std::map<const SoWxMaterialList *, MaterialListHandler *>::iterator it =
        handlers.find(this);
    if (it != handlers.end()) {
        delete it->second; // unbinds it from the controls still alive
        handlers.erase(it);
    }
    delete this->common;
}

// *************************************************************************

/*!
  Adds a callback, invoked with the selected material.
*/
void
SoWxMaterialList::addCallback(SoWxMaterialListCB * const callback,
                              void * const closure) {
    this->common->addCallback(callback, closure);
}

/*!
  Removes a callback added with addCallback().
*/
void
SoWxMaterialList::removeCallback(SoWxMaterialListCB * const callback,
                                 void * const closure) {
    this->common->removeCallback(callback, closure);
}

// *************************************************************************

/*!
  Builds the component: the palette control on top and the list of the
  materials of the current palette below.
*/
wxWindow *
SoWxMaterialList::buildWidget(wxWindow * parent) {
    wxPanel * root = new wxPanel(parent, wxID_ANY);
    root->SetName("SoWxMaterialList");
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);

    wxBoxSizer * top = new wxBoxSizer(wxHORIZONTAL);
    top->Add(new wxStaticText(root, wxID_ANY, "Palettes:"), 0,
             wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    top->Add(this->buildPulldownMenu(root), 1, wxEXPAND);
    sizer->Add(top, 0, wxEXPAND | wxALL, 4);

    wxListBox * list = new wxListBox(root, wxID_ANY, wxDefaultPosition,
                                     wxDefaultSize, 0, NULL, wxLB_SINGLE);
    list->SetName("materials");
    list->SetToolTip("The materials of the palette: click one to apply it");
    this->listwidget = list;
    SoWxMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (dir && dir->numGroups > 0)
        fillList(list, dir->groups[dir->current]);
    sizer->Add(list, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);

    MaterialListHandler * handler = handlerOf(this);
    handler->select = [this](int i) {
        SoWxMaterialList::selection_cb(this->listwidget, this,
                                       reinterpret_cast<void *>(static_cast<intptr_t>(i)));
    };
    list->Bind(wxEVT_LISTBOX, &MaterialListHandler::onList, handler);

    root->SetSizer(sizer);
    // in a parent without sizer (a panel of the application): fill it
    if (parent->GetSizer() == NULL) {
        wxBoxSizer * parentsizer = new wxBoxSizer(wxVERTICAL);
        parentsizer->Add(root, 1, wxEXPAND);
        parent->SetSizer(parentsizer);
    }
    return (root);
}

/*!
  Builds the control used to choose the palette (a wxChoice with the
  palette names; the "Palettes" menu of SoXt).
*/
wxWindow *
SoWxMaterialList::buildPulldownMenu(wxWindow * parent) {
    wxChoice * choice = new wxChoice(parent, wxID_ANY);
    choice->SetName("palettes");
    choice->SetToolTip("The palette of materials shown in the list");
    SoWxMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (dir) {
        for (int i = 0; i < dir->numGroups; i++) {
            choice->Append(wxString::FromUTF8(dir->groups[i]->name));
            dir->groups[i]->menuitem = choice;
        }
        if (dir->numGroups > 0) choice->SetSelection(dir->current);
    }
    choice->Enable(choice->GetCount() > 1);

    MaterialListHandler * handler = handlerOf(this);
    handler->palette = [this](wxWindow * w) {
        SoWxMaterialList::palette_menu_cb(w, this, NULL);
    };
    choice->Bind(wxEVT_CHOICE, &MaterialListHandler::onChoice, handler);
    return (choice);
}

// *************************************************************************

void
SoWxMaterialList::paletteMenuCallback(wxWindow * w) {
    wxChoice * choice = wxDynamicCast(w, wxChoice);
    SoWxMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (choice == NULL || dir == NULL) return;
    const int i = choice->GetSelection();
    if (i < 0 || i >= dir->numGroups) {
        SoDebugError::postWarning("SoWxMaterialList::paletteMenuCallback",
                                  "invalid palette %d", i);
        return;
    }
    dir->current = (short) i;
    wxListBox * list = static_cast<wxListBox *>(this->listwidget);
    if (list) fillList(list, dir->groups[i]);
}

void
SoWxMaterialList::palette_menu_cb(wxWindow * w, void * closure, void *) {
    static_cast<SoWxMaterialList *>(closure)->paletteMenuCallback(w);
}

void
SoWxMaterialList::selectionCallback(int materialid) {
    SoWxMaterialDirectory * dir = this->common->getMaterialDirectory();
    if (dir == NULL || dir->numGroups == 0) return;
    const SoWxMaterialGroup * group = dir->groups[dir->current];
    if (materialid < 0 || materialid >= group->numMaterials) {
        SoDebugError::postWarning("SoWxMaterialList::selectionCallback",
                                  "invalid material %d", materialid);
        return;
    }
    const char * data = group->materials[materialid]->data;

    SoInput reader;
    if (dir->flags & SOWX_BUILTIN_MATERIALS) {
        reader.setBuffer((void *) data, strlen(data));
    } else if (!reader.openFile(data, FALSE)) {
        SoDebugError::postWarning("SoWxMaterialList::selectionCallback",
                                  "could not open file \"%s\"", data);
        return;
    }

    SoSeparator * root = SoDB::readAll(&reader);
    if (root == NULL) {
        SoDebugError::postWarning("SoWxMaterialList::selectionCallback",
                                  "could not read material \"%s\"",
                                  group->materials[materialid]->name);
        return;
    }
    root->ref();
    // as SGI Open Inventor: the first material of the file
    SoSearchAction search;
    search.setType(SoMaterial::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    search.apply(root);
    SoMaterial * material = search.getPath() ?
        static_cast<SoMaterial *>(search.getPath()->getTail()) : NULL;
    if (material) {
        this->common->invokeCallbacks(material);
    } else {
        SoDebugError::postWarning("SoWxMaterialList::selectionCallback",
                                  "no material in \"%s\"",
                                  group->materials[materialid]->name);
    }
    root->unref();
}

void
SoWxMaterialList::selection_cb(wxWindow *, void * closure, void * data) {
    static_cast<SoWxMaterialList *>(closure)->selectionCallback(
        static_cast<int>(reinterpret_cast<intptr_t>(data)));
}

// *************************************************************************

const char *
SoWxMaterialList::getDefaultWidgetName(void) const {
    static const char defaultWidgetName[] = "SoWxMaterialList";
    return defaultWidgetName;
}

const char *
SoWxMaterialList::getDefaultTitle(void) const {
    static const char defaultTitle[] = "Material List";
    return defaultTitle;
}

const char *
SoWxMaterialList::getDefaultIconTitle(void) const {
    static const char defaultIconTitle[] = "Material List";
    return defaultIconTitle;
}
