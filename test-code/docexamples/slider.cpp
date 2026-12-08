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

// SoWxSlider: a slider with a title and a numeric field. Here it sets the
// scale of a cube.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxSlider.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoScale.h>
#include <Inventor/nodes/SoSeparator.h>
#include <wx/frame.h>
#include <wx/sizer.h>

static void
sizeChanged(void * closure, const char *, float value)
{
    SoScale * scale = (SoScale *) closure;
    scale->scaleFactor.setValue(value, value, value);
}

int
main(int, char ** argv)
{
    wxWindow * window = SoWx::init(argv[0]);
    if (window == NULL) return 1;

    SoSeparator * root = new SoSeparator;
    root->ref();
    SoScale * scale = new SoScale;
    root->addChild(scale);
    root->addChild(new SoCube);

    // the slider: a range, a value and a callback for the changes of the user
    SoWxSlider * slider = new SoWxSlider("Size");
    slider->setRange(0.1f, 2.0f);
    slider->setValue(1.0f);
    slider->addCallback(sizeChanged, scale);

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "SoWxSlider");
    wxBoxSizer * sizer = new wxBoxSizer(wxVERTICAL);
    frame->SetSizer(sizer);
    sizer->Add(slider->buildWidget(frame), 0, wxEXPAND | wxALL, 4);

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
    viewer->setSceneGraph(root);
    viewer->viewAll();
    viewer->show();
    SoWx::show(window);
    frame->Fit();
    frame->Show();

    SoWx::mainLoop();

    delete slider;
    delete viewer;
    root->unref();
    return 0;
}
