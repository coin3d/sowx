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

#include <Inventor/Wx/viewers/SoWxViewerClipboard.h>
#include <Inventor/Wx/viewers/SoWxViewer.h>
#include "Inventor/Wx/SoWxClipboard.h"

#include <Inventor/SoLists.h>
#include <Inventor/SoPath.h>
#include <Inventor/nodes/SoCamera.h>

namespace {

void
pasteDone(void * userdata, SoPathList * paths) {
    SoWxViewer * viewer = static_cast<SoWxViewer *>(userdata);
    SoCamera * pasted = NULL;
    for (int i = 0; i < paths->getLength() && pasted == NULL; i++) {
        SoNode * tail = (*paths)[i]->getTail();
        if (tail && tail->isOfType(SoCamera::getClassTypeId())) {
            pasted = static_cast<SoCamera *>(tail);
        }
    }
    if (pasted) {
        pasted->ref();
        SoCamera * camera = viewer->getCamera();
        if (camera && camera->getTypeId() != pasted->getTypeId()) {
            viewer->toggleCameraType();
            camera = viewer->getCamera();
        }
        // a camera type the viewer does not switch to is not applied
        if (camera && camera->getTypeId() == pasted->getTypeId()) {
            camera->copyFieldValues(pasted);
        }
        pasted->unref();
    }
    delete paths;
}

} // namespace

void
SoWxViewerClipboard::copyView(SoWxViewer * viewer) {
    if (viewer == NULL || viewer->getCamera() == NULL) return;
    SoWxClipboard clipboard(viewer->getWidget());
    clipboard.copy(viewer->getCamera());
}

void
SoWxViewerClipboard::pasteView(SoWxViewer * viewer) {
    if (viewer == NULL) return;
    SoWxClipboard clipboard(viewer->getWidget());
    clipboard.paste(pasteDone, viewer);
}
