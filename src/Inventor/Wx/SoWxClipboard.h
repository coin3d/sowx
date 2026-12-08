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

#ifndef SOWX_SOWXCLIPBOARD_H
#define SOWX_SOWXCLIPBOARD_H

// Copy and paste of 3D data, with the API of SoXtClipboard of SGI Open
// Inventor. The X event time of the SGI API (copy(..., Time),
// paste(Time, ...)) is not needed with wxWidgets, and the data types are
// clipboard format names (strings) instead of X atoms.

#include <Inventor/Wx/SoWxBasic.h>
#include <Inventor/SbBasic.h>

#include <cstddef>

class SoNode;
class SoPath;
class SoPathList;
class wxWindow;

// Called by paste() with the pasted data: a new list, owned by the callback
// (delete it).
typedef void SoWxClipboardPasteCB(void * userData, SoPathList * pathList);

// Converts data of a type registered with addPasteInterest() into paths:
// returns a new list, or NULL if the data cannot be used.
typedef SoPathList * SoWxClipboardImportCB(void * userData, const char * dataType,
                                           void * data, size_t numBytes);

class SOWX_DLL_API SoWxClipboard {
public:
  // The format of the Inventor data on the clipboard (as SGI Open Inventor
  // on X11): an Inventor 2.1 ASCII file.
  static const char * const INVENTOR_DATA_TYPE;

  // w: the window of the application that copies and pastes (not used by
  // wxWidgets, kept for the SGI API).
  SoWxClipboard(wxWindow * w = NULL);
  ~SoWxClipboard();

  // The scene graph under node, the tail of each path (the objects that
  // the paths select): written as an Inventor file, also as text.
  void copy(SoNode * node);
  void copy(SoPath * path);
  void copy(SoPathList * pathList);
  // Data of another type, with its format name.
  void copy(const char * dataType, void * data, size_t numBytes);

  // Reads the clipboard and calls pasteDoneFunc with the pasted objects:
  // first the types of addPasteInterest() (in the order of
  // registration), then Inventor data, then text that is an Inventor or
  // VRML file. Nothing usable: pasteDoneFunc gets an empty list. With
  // wxWidgets the paste is done at once, before paste() returns.
  void paste(SoWxClipboardPasteCB * pasteDoneFunc, void * userData = NULL);

  void addPasteInterest(const char * dataType,
                        SoWxClipboardImportCB * pasteImportFunc,
                        void * userData = NULL);

  // Reads Inventor (or VRML) data: one path for each object at the top
  // level of the file. NULL if the data cannot be read.
  static SoPathList * convertData(const void * data, size_t numBytes);

  // SoWx extension: FALSE when the clipboard of the system cannot be used
  // (wxGTK on a Wayland compositor without seat); copy and paste then work
  // inside the program only.
  static SbBool hasSystemClipboard(void);

private:
  class SoWxClipboardP * pimpl;
  SoWxClipboard(const SoWxClipboard &);
  SoWxClipboard & operator=(const SoWxClipboard &);
};

#endif // SOWX_SOWXCLIPBOARD_H
