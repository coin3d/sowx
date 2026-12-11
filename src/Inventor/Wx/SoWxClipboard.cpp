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

/*!
  \class SoWxClipboard Inventor/Wx/SoWxClipboard.h
  \brief The SoWxClipboard class copies and pastes 3D data through the
  clipboard of the system.
  \ingroup misc

  The API of SoXtClipboard of SGI Open Inventor, without the X event time.
  copy() puts on the clipboard an Inventor 2.1 ASCII file with the copied
  objects, in two formats: INVENTOR_DATA_TYPE ("INVENTOR_2_1", the target
  of SGI Open Inventor on X11) and text, so that it can be pasted in a text
  editor and a text with an Inventor file can be pasted in the scene.
  paste() reads them back: one path for each object at the top level.

  Other data types: copy(dataType, data, numBytes) puts raw data with a
  format of the application, addPasteInterest() tells paste() how to
  convert such data into paths.

  Here is a simple, self-contained example (test-code/docexamples/clipboard.cpp):

  \code
  // SoWxClipboard: copies a node to the clipboard of the system and pastes
  // it back. Runs without user interaction: the exit status is 0 when the
  // pasted node is a copy of the copied one.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxClipboard.h>
  #include <Inventor/SoPath.h>
  #include <Inventor/SoLists.h>
  #include <Inventor/nodes/SoCube.h>
  #include <cstdio>

  static void
  pasteDone(void * userData, SoPathList * pathList)
  {
      SoNode ** pasted = (SoNode **) userData;
      if (pathList->getLength() > 0) {
          *pasted = (*pathList)[0]->getTail();
          (*pasted)->ref();
      }
      delete pathList;   // the list belongs to the callback
  }

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoCube * cube = new SoCube;
      cube->ref();
      cube->width = 3.0f;

      SoWxClipboard clipboard(window);
      clipboard.copy(cube);   // also as text: paste it in a text editor

      SoNode * pasted = NULL;
      clipboard.paste(pasteDone, &pasted);   // the callback runs before paste() returns

      int status = 1;
      if (pasted && pasted->isOfType(SoCube::getClassTypeId())) {
          printf("pasted a cube %g wide\n", ((SoCube *) pasted)->width.getValue());
          status = ((SoCube *) pasted)->width.getValue() == 3.0f ? 0 : 1;
      } else {
          printf("nothing pasted (no clipboard?)\n");
      }
      if (pasted) pasted->unref();
      cube->unref();
      SoWx::done();
      return status;
  }
  \endcode
*/

#include "Inventor/Wx/SoWxClipboard.h"

#include <config.h>

#include <Inventor/SoDB.h>
#include <Inventor/errors/SoDebugError.h>
#include <Inventor/SoInput.h>
#include <Inventor/SoOutput.h>
#include <Inventor/SoPath.h>
#include <Inventor/actions/SoWriteAction.h>
#include <Inventor/SoLists.h>
#include <Inventor/nodes/SoNode.h>

#include <wx/clipbrd.h>
#include <wx/dataobj.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#if defined(__WXGTK__) && defined(HAVE_DLFCN_H)
#include <dlfcn.h>
#endif

const char * const SoWxClipboard::INVENTOR_DATA_TYPE = "INVENTOR_2_1";

namespace {

    struct PasteInterest {
        std::string type;
        SoWxClipboardImportCB * func;
        void * userData;
    };

    void *
    growBuffer(void * buffer, size_t size) {
        return std::realloc(buffer, size);
    }

    // The nodes as an Inventor 2.1 ASCII file.
    std::string
    writeNodes(const std::vector<SoNode *> & nodes) {
        for (SoNode * node : nodes) node->ref();
        SoOutput out;
        size_t size = 1024;
        void * buffer = std::malloc(size);
        out.setBuffer(buffer, size, growBuffer);
        SoWriteAction write(&out);
        for (SoNode * node : nodes) write.apply(node);
        void * written = NULL;
        size_t length = 0;
        out.getBuffer(written, length);
        std::string text(static_cast<const char *>(written), length);
        // setBuffer() may have reallocated it
        out.resetBuffer();
        std::free(written);
        for (SoNode * node : nodes) node->unrefNoDelete();
        return text;
    }

    // wxGTK on a Wayland compositor without seat (a headless Weston, as in
    // the Docker image): setting the clipboard crashes in GDK
    // (gdk_wayland_selection_add_targets). GDK is looked up at run time,
    // so SoWx needs no GTK headers.
    bool
    systemClipboardUsable(void) {
#if defined(__WXGTK__) && defined(HAVE_DLFCN_H)
        typedef void * (*GetDefaultDisplay)(void);
        typedef void * (*GetDefaultSeat)(void *);
        static GetDefaultDisplay getDisplay =
            (GetDefaultDisplay) dlsym(RTLD_DEFAULT, "gdk_display_get_default");
        static GetDefaultSeat getSeat =
            (GetDefaultSeat) dlsym(RTLD_DEFAULT, "gdk_display_get_default_seat");
        if (getDisplay && getSeat) {
            void * display = getDisplay();
            if (display && getSeat(display) == NULL) {
                static bool warned = false;
                if (!warned) {
                    warned = true;
                    SoDebugError::postWarning("SoWxClipboard",
                                              "the display has no seat: the clipboard of "
                                              "the system cannot be used, copy and paste "
                                              "work inside this program only");
                }
                return false;
            }
        }
#endif
        return true;
    }

    // The clipboard of this program, when the one of the system cannot be
    // used: the last data copied and its format.
    struct LocalClipboard {
        bool valid;
        std::string type;
        std::string data;
    };
    LocalClipboard localClipboard = { false, std::string(), std::string() };

    void
    copyLocal(const char * type, const void * data, size_t size) {
        localClipboard.valid = true;
        localClipboard.type = type;
        localClipboard.data.assign(static_cast<const char *>(data), size);
    }

    bool
    isSceneText(const std::string & text) {
        size_t start = text.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return false;
        return text.compare(start, 9, "#Inventor") == 0 ||
               text.compare(start, 5, "#VRML") == 0;
    }

} // namespace

class SoWxClipboardP {
public:
    std::vector<PasteInterest> interests;

    void copyNodes(const std::vector<SoNode *> & nodes);
    SoPathList * read(void);
};

void
SoWxClipboardP::copyNodes(const std::vector<SoNode *> & nodes) {
    const std::string text = writeNodes(nodes);
    if (!systemClipboardUsable()) {
        copyLocal(SoWxClipboard::INVENTOR_DATA_TYPE, text.data(), text.size());
        return;
    }
    if (!wxTheClipboard->Open()) return;
    wxDataObjectComposite * data = new wxDataObjectComposite;
    wxCustomDataObject * scene =
        new wxCustomDataObject(wxDataFormat(SoWxClipboard::INVENTOR_DATA_TYPE));
    scene->SetData(text.size(), text.data());
    data->Add(scene, true);
    data->Add(new wxTextDataObject(wxString::FromUTF8(text.c_str())));
    wxTheClipboard->SetData(data);
    wxTheClipboard->Close();
}

// The best data on the clipboard as paths; NULL if there is none.
SoPathList *
SoWxClipboardP::read(void) {
    SoPathList * paths = NULL;
    if (!systemClipboardUsable()) {
        if (!localClipboard.valid) return NULL;
        const LocalClipboard & local = localClipboard;
        for (const PasteInterest & interest : this->interests) {
            if (interest.type != local.type) continue;
            paths = interest.func(interest.userData, interest.type.c_str(),
                                  (void *) local.data.data(), local.data.size());
            if (paths) return paths;
        }
        if (local.type == SoWxClipboard::INVENTOR_DATA_TYPE)
            return SoWxClipboard::convertData(local.data.data(), local.data.size());
        return NULL;
    }
    for (const PasteInterest & interest : this->interests) {
        const wxDataFormat format(interest.type);
        if (!wxTheClipboard->IsSupported(format)) continue;
        wxCustomDataObject data(format);
        if (!wxTheClipboard->GetData(data)) continue;
        paths = interest.func(interest.userData, interest.type.c_str(),
                              data.GetData(), data.GetSize());
        if (paths) return paths;
    }
    const wxDataFormat inventor(SoWxClipboard::INVENTOR_DATA_TYPE);
    if (wxTheClipboard->IsSupported(inventor)) {
        wxCustomDataObject data(inventor);
        if (wxTheClipboard->GetData(data)) {
            paths = SoWxClipboard::convertData(data.GetData(), data.GetSize());
            if (paths) return paths;
        }
    }
    if (wxTheClipboard->IsSupported(wxDF_UNICODETEXT) ||
        wxTheClipboard->IsSupported(wxDF_TEXT)) {
        wxTextDataObject data;
        if (wxTheClipboard->GetData(data)) {
            // keep the string: utf8_str() may point into it
            const wxString string = data.GetText();
            const wxScopedCharBuffer utf8 = string.utf8_str();
            const std::string text(utf8.data(), utf8.length());
            if (isSceneText(text))
                paths = SoWxClipboard::convertData(text.data(), text.size());
        }
    }
    return paths;
}

// *************************************************************************

/*!
  Constructor. \a w, the widget of SoXtClipboard, is not needed with
  wxWidgets (one clipboard for the application) and is ignored.
*/
SoWxClipboard::SoWxClipboard(wxWindow * /* w */) {
    this->pimpl = new SoWxClipboardP;
}

/*!
  Destructor. The data copied stays on the clipboard.
*/
SoWxClipboard::~SoWxClipboard() {
    delete this->pimpl;
}

/*!
  Copies \a node (and its children) to the clipboard, as an Inventor 2.1
  ASCII file, in the formats INVENTOR_DATA_TYPE and text.
*/
void
SoWxClipboard::copy(SoNode * node) {
    if (node == NULL) return;
    std::vector<SoNode *> nodes(1, node);
    this->pimpl->copyNodes(nodes);
}

/*!
  Copies the tail of \a path: the object that the path selects.
*/
void
SoWxClipboard::copy(SoPath * path) {
    if (path == NULL || path->getLength() == 0) return;
    path->ref();
    this->copy(path->getTail());
    path->unrefNoDelete();
}

/*!
  Copies the tails of the paths of \a pathList, in order.
*/
void
SoWxClipboard::copy(SoPathList * pathList) {
    if (pathList == NULL) return;
    std::vector<SoNode *> nodes;
    for (int i = 0; i < pathList->getLength(); i++) {
        SoPath * path = (*pathList)[i];
        if (path && path->getLength() > 0) nodes.push_back(path->getTail());
    }
    if (nodes.empty()) return;
    this->pimpl->copyNodes(nodes);
}

/*!
  Copies \a numBytes bytes of \a data to the clipboard with the format
  \a dataType of the application. Read it back with addPasteInterest().
*/
void
SoWxClipboard::copy(const char * dataType, void * data, size_t numBytes) {
    if (dataType == NULL || data == NULL) return;
    if (!systemClipboardUsable()) {
        copyLocal(dataType, data, numBytes);
        return;
    }
    if (!wxTheClipboard->Open()) return;
    wxCustomDataObject * object = new wxCustomDataObject(wxDataFormat(dataType));
    object->SetData(numBytes, data);
    wxTheClipboard->SetData(object);
    wxTheClipboard->Close();
}

/*!
  Reads the clipboard and invokes \a pasteDoneFunc with \a userData and a
  new SoPathList, which the callback deletes: one path for each object at
  the top level of the pasted data; empty if the clipboard holds nothing
  that can be read. The formats of addPasteInterest() come first, then
  INVENTOR_DATA_TYPE, then a text that starts with "#Inventor" or
  "#VRML". The callback is invoked before paste() returns.
*/
void
SoWxClipboard::paste(SoWxClipboardPasteCB * pasteDoneFunc, void * userData) {
    SoPathList * paths = NULL;
    if (wxTheClipboard->Open()) {
        paths = this->pimpl->read();
        wxTheClipboard->Close();
    }
    if (paths == NULL) paths = new SoPathList;
    if (pasteDoneFunc) pasteDoneFunc(userData, paths);
    else delete paths;
}

/*!
  Tells paste() to read the data of format \a dataType too: \a f converts
  the data into paths (it returns a new SoPathList, or NULL).
*/
void
SoWxClipboard::addPasteInterest(const char * dataType,
                                SoWxClipboardImportCB * pasteImportFunc,
                                void * userData) {
    if (dataType == NULL || pasteImportFunc == NULL) return;
    PasteInterest interest = {dataType, pasteImportFunc, userData};
    this->pimpl->interests.push_back(interest);
}

/*!
  Returns FALSE when the clipboard of the system cannot be used: with
  wxGTK on a Wayland compositor without seat (a headless compositor), where
  GDK would crash. Copy and paste then go through a clipboard of the
  program: they work inside the program only. SoWx extension.
*/
SbBool
SoWxClipboard::hasSystemClipboard(void) {
    return systemClipboardUsable() ? TRUE : FALSE;
}

/*!
  Reads an Inventor or VRML file from memory: one path for each object at
  the top level. Returns a new SoPathList (deleted by the caller), or NULL
  if the data cannot be read.
*/
SoPathList *
SoWxClipboard::convertData(const void * data, size_t numBytes) {
    if (data == NULL || numBytes == 0) return NULL;
    SoInput in;
    in.setBuffer(const_cast<void *>(data), numBytes);
#ifndef HAVE_OIV
    // Coin extension; with SGI Open Inventor SoDB::read() checks the header.
    // isValidBuffer() is a Coin extension: check the header as SGI Open
    // Inventor does in isValidFile().
    if (!SoDB::isValidHeader(in.getHeader().getString())) return NULL;
#endif
    SoPathList * paths = new SoPathList;
    for (;;) {
        SoNode * node = NULL;
        if (!SoDB::read(&in, node)) {
            delete paths;
            return NULL;
        }
        if (node == NULL) break;   // end of the data
        paths->append(new SoPath(node));
    }
    return paths;
}
