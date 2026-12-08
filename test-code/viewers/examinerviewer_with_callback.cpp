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

#include <Inventor/nodes/SoCone.h>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

// *************************************************************************

void windowCloseCallback(void * /*user*/,
                         SoWxComponent * /*component*/) {

    SoDebugError::postInfo("windowCloseCallback",
                           "called!");
}

SbBool myRenderAreaEventCB(void * /*closure*/,
                           wxEvent& event) {
    SoDebugError::postInfo("myRenderAreaEventCB",
                           "called!");
    event.Skip();
    return (TRUE);
}

int
main(int ,
     char ** )
{
    wxWindow* window = SoWx::init( "examinerviewer_with_callback" );
    if (window == NULL) return 1;   // no display: SoWx::init() failed

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer( window );
    viewer->setSize(SbVec2s(800,800));
    viewer->setWindowCloseCallback(windowCloseCallback);
    // adding custom callback override internal behaviour, no events will be managed!
    viewer->setEventCallback(myRenderAreaEventCB);
    SoNode * root = new SoCone;
    viewer->setSceneGraph( root );
    viewer->show();

    SoWx::show( window );

    SoWx::mainLoop();

    delete viewer;
    SoWx::done(); // delete all Coin stuff
    return 0;
} // main()

// *************************************************************************
