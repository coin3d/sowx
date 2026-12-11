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


#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxGraphEditor.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/fields/SoField.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/filename.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/treectrl.h>
#include <wx/weakref.h>

#include "TestHold.h"

#include <string>

// SoWx is initialized once, in TestSuiteMain.cpp.

BOOST_AUTO_TEST_SUITE(TestSoWxGraphEditor)

namespace {

    // gives the tests access to the protected parts
    class GraphEditor : public SoWxGraphEditor {
    public:
        GraphEditor(wxWindow * parent = NULL, int parts = EVERYTHING)
            : SoWxGraphEditor(parent, NULL, TRUE, parts) {}
        using SoWxGraphEditor::treeCtrl;
        using SoWxGraphEditor::fieldvalue;
        using SoWxGraphEditor::getStatusMessage;
        using SoWxGraphEditor::getSelectedNode;
        using SoWxGraphEditor::getSelectedField;
        using SoWxGraphEditor::setSelectedFieldValue;
        using SoWxGraphEditor::writeSceneGraph;
    };

    wxWindow *
    part(SoWxGraphEditor * editor, const char * name) {
        return wxWindow::FindWindowByName(name, editor->getWidget());
    }

    void
    processEvents() {
        for (int i = 0; i < 5; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    // depth-first search of an item by label
    wxTreeItemId
    findItem(wxTreeCtrl * tree, const wxTreeItemId & from, const std::string & label) {
        if (!from.IsOk()) return wxTreeItemId();
        if (tree->GetItemText(from).ToStdString() == label) return from;
        wxTreeItemIdValue cookie;
        for (wxTreeItemId c = tree->GetFirstChild(from, cookie); c.IsOk();
             c = tree->GetNextChild(from, cookie)) {
            wxTreeItemId found = findItem(tree, c, label);
            if (found.IsOk()) return found;
        }
        return wxTreeItemId();
    }

    wxTreeItemId
    findItem(wxTreeCtrl * tree, const std::string & label) {
        return findItem(tree, tree->GetRootItem(), label);
    }

    // what the user does: click on an item of the tree
    void
    click(wxTreeCtrl * tree, const wxTreeItemId & item) {
        BOOST_REQUIRE(item.IsOk());
        wxTreeEvent event(wxEVT_TREE_SEL_CHANGED, tree, item);
        tree->HandleWindowEvent(event);
    }

    // what the user does: type a value and press Enter
    void
    enter(wxTextCtrl * text, const char * value) {
        text->ChangeValue(value);
        wxCommandEvent event(wxEVT_TEXT_ENTER, text->GetId());
        event.SetEventObject(text);
        event.SetString(value);
        text->HandleWindowEvent(event);
    }

    // a scene: Separator "root" { Material, Cube "box" }
    struct Scene {
        SoSeparator * root;
        SoMaterial * material;
        SoCube * cube;
        Scene() {
            root = new SoSeparator;
            root->ref();
            root->setName("root");
            material = new SoMaterial;
            cube = new SoCube;
            cube->setName("box");
            root->addChild(material);
            root->addChild(cube);
        }
        ~Scene() { root->unref(); }
    };

} // namespace

// All the parts, in a window of its own with the default title.
BOOST_AUTO_TEST_CASE(shouldBuildAllParts) {
    GraphEditor * editor = new GraphEditor;
    BOOST_REQUIRE(editor->getWidget() != NULL);
    BOOST_CHECK(editor->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(std::string(editor->getTitle()), "Graph Editor");
    BOOST_CHECK(part(editor, "menubar") != NULL);
    BOOST_CHECK(part(editor, "file") != NULL);
    BOOST_CHECK(part(editor, "scenegraph") != NULL);
    BOOST_CHECK(part(editor, "fieldvalue") != NULL);
    BOOST_CHECK(part(editor, "statusbar") != NULL);
    BOOST_CHECK(editor->getSceneGraph() == NULL);
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    holdForInspection();
    delete editor;
}

// Only the parts asked for in the constructor.
BOOST_AUTO_TEST_CASE(shouldBuildOnlyRequestedParts) {
    Scene scene;
    GraphEditor * tree = new GraphEditor(NULL, SoWxGraphEditor::GRAPHEDITOR);
    BOOST_CHECK(part(tree, "scenegraph") != NULL);
    BOOST_CHECK(part(tree, "menubar") == NULL);
    BOOST_CHECK(part(tree, "statusbar") == NULL);
    tree->setSceneGraph(scene.root);
    click(tree->treeCtrl, findItem(tree->treeCtrl, "Cube \"box\""));
    BOOST_CHECK(tree->getSelectedNode() == scene.cube);
    delete tree;

    GraphEditor * status = new GraphEditor(NULL, SoWxGraphEditor::STATUSBAR);
    BOOST_CHECK(part(status, "scenegraph") == NULL);
    BOOST_CHECK(part(status, "statusbar") != NULL);
    status->setSceneGraph(scene.root);  // no tree: nothing to build
    BOOST_CHECK(status->getSceneGraph() == scene.root);
    delete status;
}

// The tree: nodes with type and name, fields under "[fields]".
BOOST_AUTO_TEST_CASE(shouldShowSceneGraphAsTree) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    wxTreeCtrl * tree = editor->treeCtrl;
    BOOST_CHECK_EQUAL(tree->GetItemText(tree->GetRootItem()).ToStdString(),
                      "Separator \"root\"");
    BOOST_CHECK(findItem(tree, "Material").IsOk());
    BOOST_CHECK(findItem(tree, "Cube \"box\"").IsOk());
    wxTreeItemId cube = findItem(tree, "Cube \"box\"");
    wxTreeItemId fields = findItem(tree, cube, "[fields]");
    BOOST_REQUIRE(fields.IsOk());
    BOOST_CHECK(findItem(tree, fields, "width").IsOk());
    BOOST_CHECK(findItem(tree, fields, "height").IsOk());
    BOOST_CHECK(findItem(tree, fields, "depth").IsOk());
    delete editor;
}

// Selecting a node: status bar with its type, name and children.
BOOST_AUTO_TEST_CASE(shouldShowSelectedNodeInStatusBar) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    click(editor->treeCtrl, editor->treeCtrl->GetRootItem());
    BOOST_CHECK(editor->getSelectedNode() == scene.root);
    BOOST_CHECK(editor->getSelectedField() == NULL);
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()),
                      "Separator \"root\", 2 children");
    wxStaticText * status = dynamic_cast<wxStaticText *>(part(editor, "status"));
    BOOST_REQUIRE(status != NULL);
    BOOST_CHECK_EQUAL(status->GetLabel().ToStdString(), editor->getStatusMessage());
    BOOST_CHECK(!editor->fieldvalue->IsEnabled());
    delete editor;
}

// Selecting a field shows its value; Enter sets it (SoField::set()).
BOOST_AUTO_TEST_CASE(shouldEditSelectedField) {
    Scene scene;
    scene.cube->width = 3.0f;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    wxTreeCtrl * tree = editor->treeCtrl;
    wxTreeItemId cube = findItem(tree, "Cube \"box\"");
    click(tree, findItem(tree, cube, "width"));
    BOOST_CHECK(editor->getSelectedField() == &scene.cube->width);
    BOOST_CHECK(editor->fieldvalue->IsEnabled());
    BOOST_CHECK_EQUAL(editor->fieldvalue->GetValue().ToStdString(), "3");
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "width (SFFloat)");

    enter(editor->fieldvalue, "5.5");
    BOOST_CHECK_CLOSE(scene.cube->width.getValue(), 5.5f, 1e-4);
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "width set.");

    // an invalid value: refused, the field and the editor unchanged
    BOOST_CHECK(!editor->setSelectedFieldValue("not a number"));
    BOOST_CHECK_CLOSE(scene.cube->width.getValue(), 5.5f, 1e-4);
    BOOST_CHECK_EQUAL(editor->fieldvalue->GetValue().ToStdString(), "5.5");
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()),
                      "Invalid value for width (SFFloat).");

    // a multiple field
    click(tree, findItem(tree, findItem(tree, "Material"), "diffuseColor"));
    BOOST_CHECK(editor->setSelectedFieldValue("[1 0 0, 0 1 0]"));
    BOOST_CHECK_EQUAL(scene.material->diffuseColor.getNum(), 2);
    BOOST_CHECK(scene.material->diffuseColor[1] == SbColor(0, 1, 0));
    delete editor;
}

// The editor follows the changes made to the field by the application.
BOOST_AUTO_TEST_CASE(shouldFollowFieldChanges) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(scene.root);
    wxTreeCtrl * tree = editor->treeCtrl;
    click(tree, findItem(tree, findItem(tree, "Cube \"box\""), "height"));
    scene.cube->height = 7.0f;
    processEvents();
    BOOST_CHECK_EQUAL(editor->fieldvalue->GetValue().ToStdString(), "7");
    delete editor;
}

// Save: the scene graph written as an Inventor file.
BOOST_AUTO_TEST_CASE(shouldWriteSceneGraph) {
    Scene scene;
    GraphEditor * editor = new GraphEditor;
    BOOST_CHECK(!editor->writeSceneGraph("unused.iv"));
    BOOST_CHECK_EQUAL(std::string(editor->getStatusMessage()), "No scene to save.");
    editor->setSceneGraph(scene.root);

    const wxString file = wxFileName::CreateTempFileName("sowxgraph");
    BOOST_REQUIRE(editor->writeSceneGraph(file.utf8_str()));
    SoInput in;
    BOOST_REQUIRE(in.openFile(file.utf8_str()));
    SoSeparator * read = SoDB::readAll(&in);
    BOOST_REQUIRE(read != NULL);
    read->ref();
    BOOST_CHECK(SoNode::getByName("box") != NULL);
    // the file has one Separator "root", which readAll() returns
    BOOST_CHECK(read->getName() == SbName("root"));
    BOOST_CHECK_EQUAL(read->getNumChildren(), 2);
    read->unref();
    in.closeFile();  // Windows cannot remove an open file
    wxRemoveFile(file);

    BOOST_CHECK(!editor->writeSceneGraph("/nonexistent-dir/scene.iv"));
    BOOST_CHECK(std::string(editor->getStatusMessage()).find("Cannot open") == 0);
    delete editor;
}

// A new scene replaces the tree; the old one is released.
BOOST_AUTO_TEST_CASE(shouldReplaceSceneGraph) {
    Scene first, second;
    second.root->setName("second");
    GraphEditor * editor = new GraphEditor;
    editor->setSceneGraph(first.root);
    click(editor->treeCtrl, findItem(editor->treeCtrl, "Cube \"box\""));
    BOOST_CHECK_GT(first.root->getRefCount(), 1);

    editor->setSceneGraph(second.root);
    BOOST_CHECK_EQUAL(first.root->getRefCount(), 1);
    BOOST_CHECK_EQUAL(first.cube->getRefCount(), 1);  // only its parent
    BOOST_CHECK(editor->getSelectedNode() == NULL);
    BOOST_CHECK_EQUAL(editor->treeCtrl->GetItemText(editor->treeCtrl->GetRootItem()).ToStdString(),
                      "Separator \"second\"");

    editor->setSceneGraph(NULL);
    BOOST_CHECK_EQUAL(second.root->getRefCount(), 1);
    BOOST_CHECK(!editor->treeCtrl->GetRootItem().IsOk());
    delete editor;
}

// File > Close hides the editor.
BOOST_AUTO_TEST_CASE(shouldCloseFromMenu) {
    GraphEditor * editor = new GraphEditor;
    editor->show();
    processEvents();
    BOOST_CHECK(editor->isVisible());
    wxWindow * file = part(editor, "file");
    BOOST_REQUIRE(file != NULL);
    wxCommandEvent event(wxEVT_MENU, wxID_CLOSE);
    event.SetEventObject(file);
    file->HandleWindowEvent(event);
    processEvents();
    BOOST_CHECK(!editor->isVisible());
    delete editor;
}

// Embedded in a window of the application, closed by the user before the
// editor is deleted: the scene is released.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    Scene scene;
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Graph editor");
    wxWeakRef<wxFrame> alive(frame);
    wxPanel * panel = new wxPanel(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(panel, 1, wxEXPAND);
    frame->SetSizer(sizer);
    GraphEditor * editor = new GraphEditor(panel);
    BOOST_CHECK(!editor->isTopLevelShell());
    editor->setSceneGraph(scene.root);
    frame->SetSize(350, 450);
    frame->Show();
    editor->show();
    processEvents();
    click(editor->treeCtrl, findItem(editor->treeCtrl, "Material"));

    frame->Close(true);
    processEvents();
    BOOST_CHECK(!alive);
    editor->setSceneGraph(NULL);     // no widgets to touch anymore
    delete editor;
    BOOST_CHECK_EQUAL(scene.root->getRefCount(), 1);
}

BOOST_AUTO_TEST_SUITE_END()
