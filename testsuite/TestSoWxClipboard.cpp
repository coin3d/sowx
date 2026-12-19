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
#include "Inventor/Wx/SoWxClipboard.h"

#include <Inventor/SoDB.h>
#include <Inventor/SoPath.h>
#include <Inventor/SoLists.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>

#include <wx/app.h>
#include <wx/clipbrd.h>
#include <wx/dataobj.h>

#include <cstring>
#include <string>

// SoWx is initialized once, in TestSuiteMain.cpp.

namespace {

    struct Pasted {
        int calls;
        SoPathList * paths;
        Pasted() : calls(0), paths(NULL) {}
        ~Pasted() { delete paths; }
    };

    void
    pasteCB(void * user, SoPathList * paths) {
        Pasted * pasted = static_cast<Pasted *>(user);
        ++pasted->calls;
        delete pasted->paths;
        pasted->paths = paths;
    }

    std::string
    clipboardText() {
        std::string text;
        if (wxTheClipboard->Open()) {
            wxTextDataObject data;
            if (wxTheClipboard->GetData(data)) text = data.GetText().ToStdString();
            wxTheClipboard->Close();
        }
        return text;
    }

    void
    setClipboardText(const char * text) {
        if (wxTheClipboard->Open()) {
            wxTheClipboard->SetData(new wxTextDataObject(text));
            wxTheClipboard->Close();
        }
    }

    // a separator with a material and a cube
    SoSeparator *
    redCube() {
        SoSeparator * sep = new SoSeparator;
        sep->setName("redCube");
        SoMaterial * material = new SoMaterial;
        material->diffuseColor.setValue(1, 0, 0);
        sep->addChild(material);
        sep->addChild(new SoCube);
        return sep;
    }

    // Some test machines have no clipboard: the tests need one. Without
    // the clipboard of the system (Wayland without seat: wxTheClipboard
    // would crash in GDK) SoWxClipboard uses one of the program.
    bool
    haveClipboard() {
        if (!SoWxClipboard::hasSystemClipboard()) return true;
        setClipboardText("probe");
        return clipboardText() == "probe";
    }

    // The tests of the text on the clipboard of the system.
    bool
    haveSystemClipboard() {
        if (!SoWxClipboard::hasSystemClipboard()) {
            BOOST_TEST_MESSAGE("no clipboard of the system (no seat): skipped");
            return false;
        }
        return haveClipboard();
    }

} // namespace

BOOST_AUTO_TEST_SUITE(TestSoWxClipboard)

// copy(node), then paste in the same program: a copy of the node.
BOOST_AUTO_TEST_CASE(shouldCopyAndPasteANode) {
    BOOST_REQUIRE(haveClipboard());
    SoSeparator * cube = redCube();
    cube->ref();
    SoWxClipboard clipboard;
    clipboard.copy(cube);

    Pasted pasted;
    clipboard.paste(pasteCB, &pasted);
    BOOST_CHECK_EQUAL(pasted.calls, 1);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 1);
    SoNode * tail = (*pasted.paths)[0]->getTail();
    BOOST_REQUIRE(tail->isOfType(SoSeparator::getClassTypeId()));
    BOOST_CHECK(tail != cube);   // a copy, read from the clipboard
    BOOST_CHECK_EQUAL(std::string(tail->getName().getString()), "redCube");
    SoSeparator * sep = static_cast<SoSeparator *>(tail);
    BOOST_REQUIRE_EQUAL(sep->getNumChildren(), 2);
    BOOST_REQUIRE(sep->getChild(0)->isOfType(SoMaterial::getClassTypeId()));
    BOOST_CHECK(static_cast<SoMaterial *>(sep->getChild(0))->diffuseColor[0] == SbColor(1, 0, 0));
    BOOST_CHECK(sep->getChild(1)->isOfType(SoCube::getClassTypeId()));
    cube->unref();
}

// The clipboard has the scene also as text: an Inventor file.
BOOST_AUTO_TEST_CASE(shouldPutInventorTextOnTheClipboard) {
    if (!haveSystemClipboard()) return;
    SoCone * cone = new SoCone;
    cone->ref();
    SoWxClipboard clipboard;
    clipboard.copy(cone);
    const std::string text = clipboardText();
    BOOST_CHECK_EQUAL(text.compare(0, 9, "#Inventor"), 0);
    BOOST_CHECK(text.find("Cone") != std::string::npos);
    if (wxTheClipboard->Open()) {
        BOOST_CHECK(wxTheClipboard->IsSupported(wxDataFormat(SoWxClipboard::INVENTOR_DATA_TYPE)));
        wxTheClipboard->Close();
    }
    cone->unref();
}

// copy(pathList): the tails of the paths, in order, one path each when
// pasted.
BOOST_AUTO_TEST_CASE(shouldCopyTheTailsOfThePaths) {
    BOOST_REQUIRE(haveClipboard());
    SoSeparator * root = new SoSeparator;
    root->ref();
    SoCone * cone = new SoCone;
    SoSeparator * cube = redCube();
    root->addChild(cone);
    root->addChild(cube);
    SoPathList selection;
    SoPath * p1 = new SoPath(root);
    p1->append(1);
    SoPath * p2 = new SoPath(root);
    p2->append(0);
    selection.append(p1);
    selection.append(p2);

    SoWxClipboard clipboard;
    clipboard.copy(&selection);
    Pasted pasted;
    clipboard.paste(pasteCB, &pasted);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 2);
    BOOST_CHECK((*pasted.paths)[0]->getTail()->isOfType(SoSeparator::getClassTypeId()));
    BOOST_CHECK((*pasted.paths)[1]->getTail()->isOfType(SoCone::getClassTypeId()));

    // copy(path): only its tail
    clipboard.copy(p2);
    clipboard.paste(pasteCB, &pasted);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 1);
    BOOST_CHECK((*pasted.paths)[0]->getTail()->isOfType(SoCone::getClassTypeId()));
    root->unref();
}

// Text with an Inventor file, copied by another program: pasted as scene.
// Other text: an empty list.
BOOST_AUTO_TEST_CASE(shouldPasteInventorText) {
    if (!haveSystemClipboard()) return;
    setClipboardText("#Inventor V2.1 ascii\n\nCube { width 3 }\nCone { }\n");
    SoWxClipboard clipboard;
    Pasted pasted;
    clipboard.paste(pasteCB, &pasted);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 2);
    SoNode * first = (*pasted.paths)[0]->getTail();
    BOOST_REQUIRE(first->isOfType(SoCube::getClassTypeId()));
    BOOST_CHECK_EQUAL(static_cast<SoCube *>(first)->width.getValue(), 3.0f);

    setClipboardText("just some text");
    clipboard.paste(pasteCB, &pasted);
    BOOST_CHECK_EQUAL(pasted.calls, 2);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_CHECK_EQUAL(pasted.paths->getLength(), 0);
}

namespace {
    const char * const COLOR_TYPE = "application/x-sowx-test-color";

    // the data of the test type: three floats, a color
    SoPathList *
    importColor(void * user, const char * type, void * data, size_t size) {
        int * calls = static_cast<int *>(user);
        ++*calls;
        if (std::strcmp(type, COLOR_TYPE) != 0 || size != 3 * sizeof(float)) return NULL;
        const float * rgb = static_cast<const float *>(data);
        SoMaterial * material = new SoMaterial;
        material->diffuseColor.setValue(rgb[0], rgb[1], rgb[2]);
        SoPathList * paths = new SoPathList;
        paths->append(new SoPath(material));
        return paths;
    }
}

// Data of a type of the application: copy(type, data, size) and a paste
// interest that converts it.
BOOST_AUTO_TEST_CASE(shouldPasteDataOfARegisteredType) {
    BOOST_REQUIRE(haveClipboard());
    SoWxClipboard clipboard;
    int imports = 0;
    clipboard.addPasteInterest(COLOR_TYPE, importColor, &imports);
    float rgb[3] = {0.25f, 0.5f, 0.75f};
    clipboard.copy(COLOR_TYPE, rgb, sizeof(rgb));
    Pasted pasted;
    clipboard.paste(pasteCB, &pasted);
    BOOST_CHECK_EQUAL(imports, 1);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 1);
    SoNode * tail = (*pasted.paths)[0]->getTail();
    BOOST_REQUIRE(tail->isOfType(SoMaterial::getClassTypeId()));
    BOOST_CHECK(static_cast<SoMaterial *>(tail)->diffuseColor[0] == SbColor(0.25f, 0.5f, 0.75f));
}

BOOST_AUTO_TEST_CASE(shouldConvertInventorData) {
    const char scene[] = "#Inventor V2.1 ascii\n\nSeparator { Cube { } }\n";
    SoPathList * paths = SoWxClipboard::convertData(scene, sizeof(scene) - 1);
    BOOST_REQUIRE(paths != NULL);
    BOOST_CHECK_EQUAL(paths->getLength(), 1);
    delete paths;
    const char bad[] = "#Inventor V2.1 ascii\n\nSeparator { NotANode { } }\n";
    paths = SoWxClipboard::convertData(bad, sizeof(bad) - 1);
    BOOST_CHECK(paths == NULL);
    delete paths;
    BOOST_CHECK(SoWxClipboard::convertData(NULL, 0) == NULL);
}

// A destroyed clipboard must leave the wxWidgets clipboard healthy: a
// new clipboard of the same program can still paste what was on the
// clipboard of the system.
BOOST_AUTO_TEST_CASE(shouldSurviveDestroyAndKeepTheSystemText) {
    if (!haveSystemClipboard()) return;
    const char scene[] =
        "#Inventor V2.1 ascii\n\nSphere { radius 2 }\n";
    setClipboardText(scene);
    {
        SoWxClipboard destroyed;   // never used
    }
    SoWxClipboard clipboard;
    Pasted pasted;
    clipboard.paste(pasteCB, &pasted);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_REQUIRE_EQUAL(pasted.paths->getLength(), 1);
    SoNode * tail = (*pasted.paths)[0]->getTail();
    BOOST_REQUIRE(tail->isOfType(SoSphere::getClassTypeId()));
    BOOST_CHECK_EQUAL(static_cast<SoSphere *>(tail)->radius.getValue(), 2.0f);
}

// A second copy overwrites the first: paste returns only the last data.
BOOST_AUTO_TEST_CASE(shouldReplaceTheClipboardOnEachCopy) {
    BOOST_REQUIRE(haveClipboard());
    SoWxClipboard clipboard;
    Pasted pasted;

    SoCone * cone = new SoCone;
    cone->ref();
    clipboard.copy(cone);
    SoSeparator * cube = redCube();
    cube->ref();
    clipboard.copy(cube);

    clipboard.paste(pasteCB, &pasted);
    BOOST_REQUIRE(pasted.paths != NULL);
    BOOST_CHECK_EQUAL(pasted.paths->getLength(), 1);   // the last copy only
    BOOST_CHECK((*pasted.paths)[0]->getTail()->isOfType(SoSeparator::getClassTypeId()));
    cone->unref();
    cube->unref();
}

BOOST_AUTO_TEST_SUITE_END()
