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
  SoWxClipboard between two instances of a program.

  The clipboard example (clipboard.cpp) copies and pastes inside one
  program. This one exchanges a scene with the clipboard of the system,
  so two or more instances of this program (or any other program that
  reads text) can pass scenes to each other:

  - Run one instance without arguments: it copies its sphere to the
    clipboard of the system at start-up, then stays open.
  - Run a second instance with "paste": it reads what is on the
    clipboard and adds it to its scene.

  Usage:
    clipboardsync [auto]          copy a sphere to the clipboard of the system
    clipboardsync paste [auto]    paste what is on the clipboard into the scene

  "auto" closes the window after 2 seconds (no user interaction needed,
  handy to check copy and paste from scripts).

  The clipboard holds an Inventor file as text: any text editor shows it,
  and any other SoWx (or SoXt/SoQt/SoFl) program can paste it.
*/

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxClipboard.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

#include <Inventor/SoPath.h>
#include <Inventor/lists/SoPathList.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoTranslation.h>

#include <wx/timer.h>
#include <wx/window.h>

#include <cstdio>
#include <cstring>

namespace {

    // The pasted objects are added below a translation on x, one slot per
    // paste, so they do not land on top of each other.
    void
    pasteDoneCB(void * userData, SoPathList * paths) {
        SoSeparator * root = static_cast<SoSeparator *>(userData);
        if (paths == NULL || paths->getLength() == 0) {
            std::printf("paste: nothing usable on the clipboard\n");
            return;
        }
        for (int i = 0; i < paths->getLength(); i++) {
            SoSeparator * slot = new SoSeparator;
            SoTranslation * shift = new SoTranslation;
            shift->translation.setValue(3.0f * root->getNumChildren(), 0, 0);
            slot->addChild(shift);
            slot->addChild((*paths)[i]->getTail());
            root->addChild(slot);
        }
        std::printf("pasted %d object(s) into the scene\n", paths->getLength());
    }

} // namespace

int
main(int argc, char ** argv)
{
    // The program keywords are stripped before SoWx::init, so that
    // wxWidgets does not see them as unknown command line options.
    bool pasteMode = false, autoClose = false;
    int ac = 1;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "paste") == 0) pasteMode = true;
        else if (std::strcmp(argv[i], "auto") == 0) autoClose = true;
        else argv[ac++] = argv[i];
    }
    argv[ac] = NULL;

    wxWindow * window = SoWx::init(argv[0]);
    if (window == NULL) return 1;   // no display: SoWx::init() failed

    SoSeparator * root = new SoSeparator;
    root->ref();

    if (!pasteMode) {
        // The scene to offer on the clipboard: a golden sphere.
        SoMaterial * material = new SoMaterial;
        material->diffuseColor.setValue(1.0f, 0.8f, 0.2f);
        root->addChild(material);
        root->addChild(new SoSphere);
    }

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
    viewer->setSceneGraph(root);
    viewer->setViewing(!pasteMode);   // paste mode starts in pick mode
    viewer->setTitle(pasteMode ? "clipboardsync: paste target"
                               : "clipboardsync: source (already copied)");

    // The clipboard of the system needs a window on the display: show the
    // top level before copying or pasting.
    SoWx::show(window);
    viewer->show();

    SoWxClipboard clipboard(viewer->getWidget());

    if (!pasteMode) {
        // The whole scene of this instance onto the clipboard of the
        // system: another instance of this program (or a text editor)
        // can read it back.
        clipboard.copy(root);
        std::printf("copied to the clipboard of the system%s\n",
                    SoWxClipboard::hasSystemClipboard()
                        ? "" : " (program-local: no clipboard on the display)");
        std::printf("run \"clipboardsync paste\" in another terminal to read it\n");
    }
    else {
        std::printf("pasting from the clipboard of the system...\n");
        clipboard.paste(pasteDoneCB, root);
    }

    // With "auto": close after 2 seconds, no user interaction needed
    // (handy to check copy and paste from scripts).
    wxTimer timer;
    if (autoClose) {
        timer.Bind(wxEVT_TIMER, [window](wxTimerEvent &) {
            window->Close(true);   // ends mainLoop()
        });
        timer.StartOnce(2000);
    }

    SoWx::mainLoop();

    delete viewer;
    root->unref();
    return 0;
}
