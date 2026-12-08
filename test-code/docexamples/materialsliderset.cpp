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

// SoWxMaterialSliderSet: sliders for the material of a sphere: colors, shininess and transparency.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxMaterialSliderSet.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>

int
main(int, char ** argv)
{
    wxWindow * window = SoWx::init(argv[0]);
    if (window == NULL) return 1;

    SoSeparator * root = new SoSeparator;
    root->ref();
    SoMaterial * edited = new SoMaterial;
    edited->diffuseColor.setValue(0.8f, 0.3f, 0.1f);
    root->addChild(edited);
    root->addChild(new SoSphere);

    SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
    viewer->setSceneGraph(root);
    viewer->viewAll();
    viewer->show();
    SoWx::show(window);

    // the slider set, in its own window
    SoWxMaterialSliderSet * sliders = new SoWxMaterialSliderSet;
    sliders->setNode(edited);
    sliders->show();

    SoWx::mainLoop();

    delete sliders;
    delete viewer;
    root->unref();
    return 0;
}
