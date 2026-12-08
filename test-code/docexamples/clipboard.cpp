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

// SoWxClipboard: copies a node to the clipboard of the system and pastes
// it back. Runs without user interaction: the exit status is 0 when the
// pasted node is a copy of the copied one.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxClipboard.h>
#include <Inventor/SoPath.h>
#include <Inventor/lists/SoPathList.h>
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
