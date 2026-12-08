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
#include "Inventor/Wx/SoWxMaterialList.h"

#include <Inventor/SoDB.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/choice.h>
#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/frame.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/weakref.h>

#include "TestHold.h"

#include <cstdio>
#include <string>
#include <vector>

// SoWx is initialized once, in TestSuiteMain.cpp.
// Behaviour checked against SoXtMaterialList (SGI Open Inventor 2.1 and
// Coin SoXt): palettes chosen from the "Palettes" control, the material
// list refilled with the palette, the callbacks invoked on selection with
// a material that is valid during the call.

BOOST_AUTO_TEST_SUITE(TestSoWxMaterialList)

namespace {

    wxChoice *
    palettes(SoWxMaterialList * list) {
        return dynamic_cast<wxChoice *>(
            wxWindow::FindWindowByName("palettes", list->getWidget()));
    }

    wxListBox *
    materials(SoWxMaterialList * list) {
        return dynamic_cast<wxListBox *>(
            wxWindow::FindWindowByName("materials", list->getWidget()));
    }

    void
    processEvents() {
        for (int i = 0; i < 5; i++) {
            if (wxTheApp) wxTheApp->Yield(true);
            SoDB::getSensorManager()->processDelayQueue(TRUE);
        }
    }

    // what the user does: click on a material
    void
    select(wxListBox * list, int i) {
        list->SetSelection(i);
        wxCommandEvent event(wxEVT_LISTBOX, list->GetId());
        event.SetEventObject(list);
        event.SetInt(i);
        list->HandleWindowEvent(event);
    }

    // what the user does: choose a palette
    void
    choose(wxChoice * choice, int i) {
        choice->SetSelection(i);
        wxCommandEvent event(wxEVT_CHOICE, choice->GetId());
        event.SetEventObject(choice);
        event.SetInt(i);
        choice->HandleWindowEvent(event);
    }

    std::vector<std::string>
    items(wxListBox * list) {
        std::vector<std::string> out;
        for (unsigned int i = 0; i < list->GetCount(); i++)
            out.push_back(list->GetString(i).ToStdString());
        return out;
    }

    struct Received {
        int calls;
        SbColor diffuse;
        int refs;          // reference count during the callback
        Received() : calls(0), diffuse(0, 0, 0), refs(0) {}
    };

    void
    materialCB(void * user, const SoMaterial * material) {
        Received * r = static_cast<Received *>(user);
        ++r->calls;
        BOOST_REQUIRE(material != NULL);
        r->diffuse = material->diffuseColor[0];
        r->refs = material->getRefCount();
    }

    // A material directory as SoAnyMaterialList (Coin) reads it:
    // <root>/materials/<palette>/<material file>. Unlike SGI Open
    // Inventor, the directory given to the constructor is <root>.
    struct MaterialDir {
        wxString root;

        MaterialDir() {
            root = wxFileName::CreateTempFileName("sowxmat");
            wxRemoveFile(root);
            wxMkdir(root);
            wxMkdir(root + wxFILE_SEP_PATH + "materials");
        }
        ~MaterialDir() {
            wxFileName::Rmdir(root, wxPATH_RMDIR_RECURSIVE);
        }
        void add(const char * palette, const char * name, const char * text) {
            const wxString dir = root + wxFILE_SEP_PATH + "materials" +
                                 wxFILE_SEP_PATH + palette;
            if (!wxDirExists(dir)) wxMkdir(dir);
            const wxString file = dir + wxFILE_SEP_PATH + name;
            FILE * f = std::fopen(file.utf8_str(), "w");
            BOOST_REQUIRE(f != NULL);
            std::fputs(text, f);
            std::fclose(f);
        }
    };

} // namespace

// Without a directory: the built-in palettes, the first one shown.
BOOST_AUTO_TEST_CASE(shouldListTheBuiltinPalettes) {
    SoWxMaterialList * list = new SoWxMaterialList;
    BOOST_REQUIRE(list->getWidget() != NULL);
    BOOST_CHECK(list->isOfType(SoWxComponent::getClassTypeId()));
    BOOST_CHECK_EQUAL(std::string(list->getTitle()), "Material List");
    wxChoice * choice = palettes(list);
    wxListBox * names = materials(list);
    BOOST_REQUIRE(choice != NULL);
    BOOST_REQUIRE(names != NULL);
    BOOST_CHECK_GT(choice->GetCount(), 1u);
    BOOST_CHECK_EQUAL(choice->GetSelection(), 0);
    BOOST_CHECK_GT(names->GetCount(), 0u);
    list->show();
    processEvents();
    BOOST_CHECK(list->isVisible());
    holdForInspection();
    delete list;
}

// Selecting a material reads it and passes it to the callbacks; the
// material lives only during the call (as in SoXt).
BOOST_AUTO_TEST_CASE(shouldInvokeCallbacksWithSelectedMaterial) {
    SoWxMaterialList * list = new SoWxMaterialList;
    Received first, second;
    list->addCallback(materialCB, &first);
    list->addCallback(materialCB, &second);
    wxListBox * names = materials(list);
    BOOST_REQUIRE(names != NULL && names->GetCount() > 1);

    select(names, 0);
    BOOST_CHECK_EQUAL(first.calls, 1);
    BOOST_CHECK_EQUAL(second.calls, 1);
    BOOST_CHECK_GE(first.refs, 1);
    const SbColor diffuse0 = first.diffuse;

    // another material, another color
    select(names, 1);
    BOOST_CHECK_EQUAL(first.calls, 2);
    BOOST_CHECK(first.diffuse != diffuse0);

    list->removeCallback(materialCB, &second);
    select(names, 0);
    BOOST_CHECK_EQUAL(first.calls, 3);
    BOOST_CHECK_EQUAL(second.calls, 2);
    BOOST_CHECK(first.diffuse == diffuse0);
    delete list;
}

// Choosing a palette refills the list; the selection reads from it.
BOOST_AUTO_TEST_CASE(shouldRefillListWhenPaletteChanges) {
    SoWxMaterialList * list = new SoWxMaterialList;
    Received received;
    list->addCallback(materialCB, &received);
    wxChoice * choice = palettes(list);
    wxListBox * names = materials(list);
    BOOST_REQUIRE(choice != NULL && choice->GetCount() > 1);
    const std::vector<std::string> palette0 = items(names);
    select(names, 0);
    const SbColor diffuse0 = received.diffuse;

    choose(choice, 1);
    const std::vector<std::string> palette1 = items(names);
    BOOST_CHECK(!palette1.empty());
    BOOST_CHECK(palette1 != palette0);
    select(names, 0);
    BOOST_CHECK_EQUAL(received.calls, 2);
    BOOST_CHECK(received.diffuse != diffuse0);

    choose(choice, 0);
    BOOST_CHECK(items(names) == palette0);
    delete list;
}

// With a directory: palettes are the subdirectories of <dir>/materials;
// as in SGI Open Inventor the first SoMaterial of a file is used, also
// below the root.
BOOST_AUTO_TEST_CASE(shouldReadMaterialsFromDirectory) {
    MaterialDir dir;
    dir.add("reds", "red", "#Inventor V2.1 ascii\n"
            "Material { diffuseColor 1 0 0 }\n");
    dir.add("reds", "darkred", "#Inventor V2.1 ascii\n"
            "Separator { Material { diffuseColor 0.5 0 0 } Cube {} }\n");
    dir.add("blues", "blue", "#Inventor V2.1 ascii\n"
            "Material { diffuseColor 0 0 1 }\n");

    SoWxMaterialList * list = new SoWxMaterialList(NULL, NULL, TRUE,
                                                   dir.root.utf8_str());
    Received received;
    list->addCallback(materialCB, &received);
    wxChoice * choice = palettes(list);
    wxListBox * names = materials(list);
    BOOST_REQUIRE(choice != NULL && names != NULL);
    BOOST_REQUIRE_EQUAL(choice->GetCount(), 2u);

    int reds = choice->FindString("reds");
    int blues = choice->FindString("blues");
    BOOST_REQUIRE(reds != wxNOT_FOUND && blues != wxNOT_FOUND);

    choose(choice, reds);
    BOOST_REQUIRE_EQUAL(names->GetCount(), 2u);
    select(names, names->FindString("red"));
    BOOST_CHECK_EQUAL(received.calls, 1);
    BOOST_CHECK(received.diffuse == SbColor(1, 0, 0));
    select(names, names->FindString("darkred"));
    BOOST_CHECK_EQUAL(received.calls, 2);
    BOOST_CHECK(received.diffuse == SbColor(0.5f, 0, 0));

    choose(choice, blues);
    BOOST_REQUIRE_EQUAL(names->GetCount(), 1u);
    select(names, 0);
    BOOST_CHECK_EQUAL(received.calls, 3);
    BOOST_CHECK(received.diffuse == SbColor(0, 0, 1));
    delete list;
}

// A file without a material: a warning, no callback.
BOOST_AUTO_TEST_CASE(shouldIgnoreFilesWithoutMaterial) {
    MaterialDir dir;
    dir.add("shapes", "cube", "#Inventor V2.1 ascii\nCube {}\n");
    SoWxMaterialList * list = new SoWxMaterialList(NULL, NULL, TRUE,
                                                   dir.root.utf8_str());
    Received received;
    list->addCallback(materialCB, &received);
    wxListBox * names = materials(list);
    BOOST_REQUIRE(names != NULL);
    for (unsigned int i = 0; i < names->GetCount(); i++)
        select(names, i);
    BOOST_CHECK_EQUAL(received.calls, 0);
    delete list;
}

// Embedded in a window of the application, closed by the user before
// the component is deleted.
BOOST_AUTO_TEST_CASE(shouldSurviveWindowClosedByUser) {
    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "Material list");
    wxWeakRef<wxFrame> alive(frame);
    wxPanel * panel = new wxPanel(frame);
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(panel, 1, wxEXPAND);
    frame->SetSizer(sizer);
    SoWxMaterialList * list = new SoWxMaterialList(panel);
    BOOST_CHECK(!list->isTopLevelShell());
    Received received;
    list->addCallback(materialCB, &received);
    frame->SetSize(250, 350);
    frame->Show();
    list->show();
    processEvents();
    select(materials(list), 0);
    BOOST_CHECK_EQUAL(received.calls, 1);

    frame->Close(true);
    processEvents();
    BOOST_CHECK(!alive);
    delete list;
}

BOOST_AUTO_TEST_SUITE_END()
