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


#if HAVE_CONFIG_H
#include <config.h>
#endif

#include <Inventor/SoOutput.h>
#include <Inventor/SoLists.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/fields/SoField.h>
#include <Inventor/misc/SoChildList.h>
#include <Inventor/nodes/SoNode.h>
#include <Inventor/sensors/SoFieldSensor.h>

#include <sowxdefs.h>

#include <Inventor/Wx/SoWxGraphEditor.h>

#include <wx/button.h>
#include <wx/filedlg.h>
#include <wx/menu.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/treectrl.h>

#include <cstdio>
#include <functional>
#include <string>

// *************************************************************************

/*!
  \class SoWxGraphEditor Inventor/Wx/SoWxGraphEditor.h
  \brief The SoWxGraphEditor class is a component for viewing and editing
  the Inventor scene graph of a model.
  \ingroup editors

  The component has three parts, chosen with the \a parts argument of the
  constructor (BuildFlag):

  - the menu bar: a "File" menu with "Save..." (writes the scene graph to
    an Inventor file) and "Close" (hides the component);
  - the graph editor: the scene graph as a tree, each node with its
    "[fields]", and below the tree the value of the selected field, which
    can be edited: the text is given to SoField::set() when Enter or "Set"
    is pressed;
  - the status bar, with the last message (selection, errors).

  Selecting a node calls nodeSelection(), selecting a field
  fieldSelection(): subclasses can override them. The value of the
  selected field follows the changes made elsewhere (a field sensor);
  the tree is rebuilt by setSceneGraph(), not when nodes are added or
  removed.
*/

/*!
  \enum SoWxGraphEditor::BuildFlag
  The parts of the component, combined in the \a parts argument of the
  constructor.
*/

/*!
  \var SoWxGraphEditor::BuildFlag SoWxGraphEditor::MENUBAR
  The "File" menu (Save..., Close).
*/

/*!
  \var SoWxGraphEditor::BuildFlag SoWxGraphEditor::GRAPHEDITOR
  The scene graph tree and the field editor.
*/

/*!
  \var SoWxGraphEditor::BuildFlag SoWxGraphEditor::STATUSBAR
  The status bar.
*/

/*!
  \var SoWxGraphEditor::BuildFlag SoWxGraphEditor::EVERYTHING
  All the parts.
*/

// *************************************************************************

namespace {

    // The wx events are received by this handler, owned by the component:
    // deleting it unbinds it from the controls, which may outlive the
    // component (embedded in a window of the application).
    class GraphEditorEvents : public wxEvtHandler {
    public:
        std::function<void(const wxTreeItemId &)> select;
        std::function<void(void)> setvalue;
        std::function<void(int)> menu;

        void onTree(wxTreeEvent & event) {
            if (this->select) this->select(event.GetItem());
        }
        void onSetValue(wxCommandEvent &) {
            if (this->setvalue) this->setvalue();
        }
        void onMenu(wxCommandEvent & event) {
            if (this->menu) this->menu(event.GetId());
        }
        void onFileButton(wxCommandEvent & event) {
            wxWindow * button = static_cast<wxWindow *>(event.GetEventObject());
            wxMenu file;
            file.Append(wxID_SAVE, "&Save...", "Write the scene graph to a file");
            file.AppendSeparator();
            file.Append(wxID_CLOSE, "&Close", "Close the graph editor");
            button->PopupMenu(&file, 0, button->GetSize().GetHeight());
        }
    };

    // the data of a tree item: a node, or a field of a node
    struct wxSoData : public wxTreeItemData {
        SoNode * node;
        SoField * field;
        wxSoData(SoNode * aNode, SoField * aField)
            : node(aNode), field(aField) {
            // keep the node alive as long as the tree refers to it
            if (node) node->ref();
        }
        ~wxSoData() {
            if (node) node->unref();
        }
    };

    std::string
    nodeLabel(SoNode * node) {
        std::string label = node->getTypeId().getName().getString();
        const SbName name = node->getName();
        if (name.getLength() > 0) {
            label += " \"";
            label += name.getString();
            label += "\"";
        }
        return label;
    }

    std::string
    fieldName(SoNode * node, SoField * field) {
        SbName name;
        node->getFieldName(field, name);
        return name.getString();
    }

} // namespace

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxGraphEditor);

// *************************************************************************

/*!
  Public constructor. \a parts is a combination of BuildFlag values.
*/
SoWxGraphEditor::SoWxGraphEditor(wxWindow * const parent,
                                 const char * const name,
                                 const SbBool embed,
                                 const int parts)
        : inherited(parent, name, embed) {
    this->constructor(TRUE, parts);
}

/*!
  Protected constructor: with \a build FALSE the widget is not built.
*/
SoWxGraphEditor::SoWxGraphEditor(wxWindow * const parent,
                                 const char * const name,
                                 const SbBool embed,
                                 const int parts,
                                 const SbBool build)
        : inherited(parent, name, embed) {
    this->constructor(build, parts);
}

void
SoWxGraphEditor::constructor(const SbBool build,
                             const int parts) {
    this->scenegraph = NULL;
    this->buildflags = parts & EVERYTHING;
    this->treeCtrl = NULL;
    this->fieldvalue = NULL;
    this->statusmessage = NULL;
    this->editorbase = NULL;
    this->menubar = NULL;
    this->grapheditor = NULL;
    this->statusbar = NULL;
    this->fieldlabel = NULL;
    this->selectednode = NULL;
    this->selectedfield = NULL;
    this->fieldsensor = new SoFieldSensor(SoWxGraphEditor::fieldChangedCB, this);

    GraphEditorEvents * events = new GraphEditorEvents;
    events->select = [this](const wxTreeItemId & item) { this->selectItem(item); };
    events->setvalue = [this]() {
        if (this->fieldvalue)
            this->setSelectedFieldValue(this->fieldvalue->GetValue().utf8_str());
    };
    events->menu = [this](int id) {
        if (id == wxID_SAVE) this->saveSceneGraph();
        else if (id == wxID_CLOSE) this->hide();
    };
    this->events = events;

    this->setClassName("SoWxGraphEditor");

    if (! build) return;
    this->setSize(SbVec2s(350, 450));
    wxWindow * editor = this->buildWidget(this->getParentWidget());
    this->setBaseWidget(editor);
}

/*!
  Destructor.
*/
SoWxGraphEditor::~SoWxGraphEditor(void) {
    // no more events from the controls (they may outlive the component)
    delete this->events;
    this->fieldsensor->detach();
    delete this->fieldsensor;
    if (this->selectednode) this->selectednode->unref();
    // the widgets still exist unless wxWidgets destroyed them (the
    // component then has no widget): drop the references of the tree
    if (this->getWidget() && this->treeCtrl) this->treeCtrl->DeleteAllItems();
    if (this->scenegraph) this->scenegraph->unref();
}

// *************************************************************************

/*!
  Sets the scene graph to show and edit, and rebuilds the tree.
*/
void
SoWxGraphEditor::setSceneGraph(SoNode * root) {
    if (root) root->ref();
    if (this->scenegraph) {
        this->clearSceneGraphTree();
        this->scenegraph->unref();
    }
    this->scenegraph = root;
    if (this->scenegraph) this->buildSceneGraphTree();
}

/*!
  Returns the scene graph shown in the graph editor.
*/
SoNode *
SoWxGraphEditor::getSceneGraph(void) const {
    return this->scenegraph;
}

// *************************************************************************

wxTreeItemId
SoWxGraphEditor::buildSubGraph(wxTreeItemId parent, SoNode * node) {
    assert(node != NULL);
    const std::string label = nodeLabel(node);
    // the root of the tree has to be created with AddRoot()
    wxTreeItemId subtree = parent.IsOk() ?
        this->treeCtrl->AppendItem(parent, wxString::FromUTF8(label.c_str())) :
        this->treeCtrl->AddRoot(wxString::FromUTF8(label.c_str()));
    this->treeCtrl->SetItemData(subtree, new wxSoData(node, NULL));

    SoFieldList fields;
    if (node->getFields(fields) > 0) {
        wxTreeItemId fieldstree = this->treeCtrl->AppendItem(subtree, "[fields]");
        for (int i = 0; i < fields.getLength(); i++) {
            SoField * field = fields[i];
            wxTreeItemId item = this->treeCtrl->AppendItem(
                fieldstree, wxString::FromUTF8(fieldName(node, field).c_str()));
            this->treeCtrl->SetItemData(item, new wxSoData(node, field));
        }
    }

    SoChildList * children = node->getChildren();
    if (children != NULL) {
        for (int i = 0; i < children->getLength(); i++)
            this->buildSubGraph(subtree, (SoNode *) children->get(i));
    }
    return subtree;
}

/*!
  Builds the tree of the scene graph: the nodes, each with its fields in
  a "[fields]" item.
*/
void
SoWxGraphEditor::buildSceneGraphTree(void) {
    if (!this->treeCtrl || !this->getWidget() || !this->scenegraph) return;
    wxTreeItemId root = this->buildSubGraph(wxTreeItemId(), this->scenegraph);
    this->treeCtrl->Expand(root);
}

/*!
  Empties the tree and the field editor.
*/
void
SoWxGraphEditor::clearSceneGraphTree(void) {
    this->selectField(NULL, NULL);
    if (this->treeCtrl && this->getWidget()) this->treeCtrl->DeleteAllItems();
}

/*!
  Asks for a file name and writes the scene graph to it.
*/
void
SoWxGraphEditor::saveSceneGraph(void) {
    if (!this->scenegraph) {
        this->setStatusMessage("No scene to save.");
        return;
    }
    wxFileDialog dialog(this->getWidget(), "Save scene graph", "", "scene.iv",
                        "Open Inventor files (*.iv)|*.iv|All files|*",
                        wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dialog.ShowModal() != wxID_OK) return;
    this->writeSceneGraph(dialog.GetPath().utf8_str());
}

/*!
  Writes the scene graph to \a filename as an Inventor file. Returns FALSE
  (and shows the error in the status bar) if it cannot be written.
*/
SbBool
SoWxGraphEditor::writeSceneGraph(const char * filename) {
    if (!this->scenegraph) {
        this->setStatusMessage("No scene to save.");
        return FALSE;
    }
    SoOutput output;
    if (!output.openFile(filename)) {
        SbString msg;
        msg.sprintf("Cannot open \"%s\" for writing.", filename);
        this->setStatusMessage(msg.getString());
        return FALSE;
    }
    SoWriteAction writer(&output);
    writer.apply(this->scenegraph);
    output.closeFile();
    SbString msg;
    msg.sprintf("Scene saved to \"%s\".", filename);
    this->setStatusMessage(msg.getString());
    return TRUE;
}

// *************************************************************************

/*!
  Builds the component: the parts chosen in the constructor, top to
  bottom.
*/
wxWindow *
SoWxGraphEditor::buildWidget(wxWindow * parent) {
    wxPanel * base = new wxPanel(parent, wxID_ANY);
    base->SetName("SoWxGraphEditor");
    this->editorbase = base;
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    if (this->buildflags & MENUBAR) {
        this->menubar = this->buildMenuBarWidget(base);
        if (this->menubar) sizer->Add(this->menubar, 0, wxEXPAND);
    }
    if (this->buildflags & GRAPHEDITOR) {
        this->grapheditor = this->buildGraphEditorWidget(base);
        if (this->grapheditor) sizer->Add(this->grapheditor, 1, wxEXPAND);
    }
    if (this->buildflags & STATUSBAR) {
        this->statusbar = this->buildStatusBarWidget(base);
        if (this->statusbar) sizer->Add(this->statusbar, 0, wxEXPAND);
    }
    base->SetSizer(sizer);
    // in a parent without sizer (a panel of the application): fill it
    if (parent->GetSizer() == NULL) {
        wxBoxSizer * parentsizer = new wxBoxSizer(wxVERTICAL);
        parentsizer->Add(base, 1, wxEXPAND);
        parent->SetSizer(parentsizer);
    }
    return base;
}

/*!
  Builds the menu bar: a "File" button opening a menu with "Save..." and
  "Close" (a wxMenuBar can only belong to a frame, and the component may
  be embedded in a panel).
*/
wxWindow *
SoWxGraphEditor::buildMenuBarWidget(wxWindow * parent) {
    GraphEditorEvents * events = static_cast<GraphEditorEvents *>(this->events);
    wxPanel * bar = new wxPanel(parent, wxID_ANY);
    bar->SetName("menubar");
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    wxButton * file = new wxButton(bar, wxID_ANY, "File", wxDefaultPosition,
                                   wxDefaultSize, wxBU_EXACTFIT | wxBORDER_NONE);
    file->SetName("file");
    file->SetToolTip("Save the scene graph or close the editor");
    file->Bind(wxEVT_BUTTON, &GraphEditorEvents::onFileButton, events);
    // the menu items are sent to the window showing the popup menu
    file->Bind(wxEVT_MENU, &GraphEditorEvents::onMenu, events);
    sizer->Add(file, 0, wxALL, 2);
    bar->SetSizer(sizer);
    return bar;
}

/*!
  Builds the graph editor: the tree of the scene graph and, below it, the
  editor of the selected field.
*/
wxWindow *
SoWxGraphEditor::buildGraphEditorWidget(wxWindow * parent) {
    GraphEditorEvents * events = static_cast<GraphEditorEvents *>(this->events);
    wxPanel * panel = new wxPanel(parent, wxID_ANY);
    panel->SetName("grapheditor");
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);

    this->treeCtrl = new wxTreeCtrl(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                    wxTR_DEFAULT_STYLE | wxTR_SINGLE);
    this->treeCtrl->SetName("scenegraph");
    this->treeCtrl->SetToolTip("The scene graph: select a node to see it in the status bar, "
                               "a field to edit its value");
    this->treeCtrl->Bind(wxEVT_TREE_SEL_CHANGED, &GraphEditorEvents::onTree, events);
    this->treeCtrl->Bind(wxEVT_TREE_ITEM_ACTIVATED, &GraphEditorEvents::onTree, events);
    sizer->Add(this->treeCtrl, 1, wxEXPAND);

    wxBoxSizer * row = new wxBoxSizer(wxHORIZONTAL);
    this->fieldlabel = new wxStaticText(panel, wxID_ANY, "Field:");
    this->fieldlabel->SetName("fieldlabel");
    row->Add(this->fieldlabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    this->fieldvalue = new wxTextCtrl(panel, wxID_ANY, "", wxDefaultPosition,
                                      wxDefaultSize, wxTE_PROCESS_ENTER);
    this->fieldvalue->SetName("fieldvalue");
    this->fieldvalue->SetToolTip("The value of the selected field, as in an Inventor file: "
                                 "press Enter to set it");
    this->fieldvalue->Bind(wxEVT_TEXT_ENTER, &GraphEditorEvents::onSetValue, events);
    row->Add(this->fieldvalue, 1, wxALIGN_CENTER_VERTICAL);
    wxButton * set = new wxButton(panel, wxID_ANY, "Set", wxDefaultPosition,
                                  wxDefaultSize, wxBU_EXACTFIT);
    set->SetName("set");
    set->SetToolTip("Set the selected field to the value written on the left");
    set->Bind(wxEVT_BUTTON, &GraphEditorEvents::onSetValue, events);
    row->Add(set, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
    sizer->Add(row, 0, wxEXPAND | wxALL, 4);
    this->fieldvalue->Enable(false);
    set->Enable(false);

    panel->SetSizer(sizer);
    return panel;
}

/*!
  Builds the status bar.
*/
wxWindow *
SoWxGraphEditor::buildStatusBarWidget(wxWindow * parent) {
    wxPanel * bar = new wxPanel(parent, wxID_ANY, wxDefaultPosition,
                                wxDefaultSize, wxBORDER_SUNKEN);
    bar->SetName("statusbar");
    wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
    this->statusmessage = new wxStaticText(bar, wxID_ANY, "",
                                           wxDefaultPosition, wxDefaultSize,
                                           wxST_ELLIPSIZE_END);
    this->statusmessage->SetName("status");
    sizer->Add(this->statusmessage, 1, wxALL, 3);
    bar->SetSizer(sizer);
    return bar;
}

// *************************************************************************

void
SoWxGraphEditor::selectItem(const wxTreeItemId & item) {
    if (!item.IsOk() || !this->treeCtrl) return;
    wxSoData * data = dynamic_cast<wxSoData *>(this->treeCtrl->GetItemData(item));
    if (data == NULL) return; // the "[fields]" items
    if (data->field) {
        this->selectField(data->node, data->field);
        this->fieldSelection(data->node, data->field);
    } else {
        this->selectField(data->node, NULL);
        this->nodeSelection(data->node);
    }
}

void
SoWxGraphEditor::selectField(SoNode * node, SoField * field) {
    if (node) node->ref();
    if (this->selectednode) this->selectednode->unref();
    this->selectednode = node;
    this->selectedfield = field;
    this->fieldsensor->detach();
    if (field) this->fieldsensor->attach(field);

    if (!this->fieldvalue || !this->getWidget()) return;
    wxWindow * set = wxWindow::FindWindowByName("set", this->grapheditor);
    this->fieldvalue->Enable(field != NULL);
    if (set) set->Enable(field != NULL);
    if (field) {
        this->fieldlabel->SetLabel(wxString::FromUTF8((fieldName(node, field) + ":").c_str()));
    } else {
        this->fieldlabel->SetLabel("Field:");
    }
    this->updateFieldValue();
    this->fieldlabel->GetParent()->Layout();
}

void
SoWxGraphEditor::updateFieldValue(void) {
    if (!this->fieldvalue || !this->getWidget()) return;
    SbString value;
    if (this->selectedfield) this->selectedfield->get(value);
    this->fieldvalue->ChangeValue(wxString::FromUTF8(value.getString()));
}

void
SoWxGraphEditor::fieldChangedCB(void * closure, SoSensor *) {
    static_cast<SoWxGraphEditor *>(closure)->updateFieldValue();
}

/*!
  Returns the node selected in the tree (also when a field of it is
  selected), or NULL.
*/
SoNode *
SoWxGraphEditor::getSelectedNode(void) const {
    return this->selectednode;
}

/*!
  Returns the field selected in the tree, or NULL.
*/
SoField *
SoWxGraphEditor::getSelectedField(void) const {
    return this->selectedfield;
}

/*!
  Sets the selected field from \a value, in the Inventor file syntax
  (SoField::set()), as when the user presses Enter in the field editor.
  Returns FALSE if no field is selected or the value is not valid.
*/
SbBool
SoWxGraphEditor::setSelectedFieldValue(const char * value) {
    if (!this->selectedfield) return FALSE;
    const std::string name = fieldName(this->selectednode, this->selectedfield);
    SbString msg;
    const SbBool ok = this->selectedfield->set(value);
    if (ok) {
        msg.sprintf("%s set.", name.c_str());
    } else {
        msg.sprintf("Invalid value for %s (%s).", name.c_str(),
                    this->selectedfield->getTypeId().getName().getString());
    }
    this->setStatusMessage(msg.getString());
    this->updateFieldValue();
    return ok;
}

// *************************************************************************

/*!
  Called when a node is selected in the tree: shows its type, name and
  number of children in the status bar.
*/
void
SoWxGraphEditor::nodeSelection(SoNode * node) {
    std::string msg = nodeLabel(node);
    SoChildList * children = node->getChildren();
    if (children) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), ", %d children", children->getLength());
        msg += buf;
    }
    this->setStatusMessage(msg.c_str());
}

/*!
  Called when a field is selected in the tree: shows its name and type in
  the status bar; its value is in the field editor.
*/
void
SoWxGraphEditor::fieldSelection(SoNode * node, SoField * field) {
    std::string msg = fieldName(node, field);
    msg += " (";
    msg += field->getTypeId().getName().getString();
    msg += ")";
    this->setStatusMessage(msg.c_str());
}

// *************************************************************************

// doc in super
void
SoWxGraphEditor::sizeChanged(const SbVec2s & /*size*/) {
}

/*!
  Shows \a message in the status bar.
*/
void
SoWxGraphEditor::setStatusMessage(const char * message) {
    this->statustext = message ? message : "";
    if (this->statusmessage && this->getWidget())
        this->statusmessage->SetLabel(wxString::FromUTF8(this->statustext.getString()));
}

/*!
  Returns the last message of the status bar.
*/
const char *
SoWxGraphEditor::getStatusMessage(void) const {
    return this->statustext.getString();
}

// *************************************************************************

const char *
SoWxGraphEditor::getDefaultWidgetName(void) const {
    static const char defaultWidgetName[] = "SoWxGraphEditor";
    return defaultWidgetName;
}

const char *
SoWxGraphEditor::getDefaultTitle(void) const {
    static const char defaultTitle[] = "Graph Editor";
    return defaultTitle;
}

const char *
SoWxGraphEditor::getDefaultIconTitle(void) const {
    static const char defaultIconTitle[] = "Graph Editor";
    return defaultIconTitle;
}

// *************************************************************************
