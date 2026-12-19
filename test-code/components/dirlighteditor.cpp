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

//
// SoWxDirectionalLightEditor: two lights of a scene, one editor each.
//
// Check:
//  - dragging the arrow, the intensity slider and "Color..." change the
//    light, and the viewer redraws;
//  - Edit > Copy in "Light 1", then Edit > Paste in "Light 2": the second
//    light takes the color, intensity and direction of the first;
//  - Edit > Copy, then paste in a text editor: an Inventor file with a
//    DirectionalLight; copy back a text with a DirectionalLight (or a
//    scene containing one) and Edit > Paste sets the light from it;
//  - Edit > Paste with no light on the clipboard changes nothing.
//

#include <Inventor/SoPath.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxDirectionalLightEditor.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

static SoWxDirectionalLightEditor *
editLight(SoSeparator *root, SoDirectionalLight *light, const char *title)
{
    SoPath *path = new SoPath(root);
    path->ref();
    path->append(light);
    SoWxDirectionalLightEditor *editor = new SoWxDirectionalLightEditor();
    editor->attach(path);
    path->unref();
    editor->setTitle(title);
    editor->show();
    return editor;
}

int
main(int, char *argv[])
{
    wxWindow *mainWindow = SoWx::init(argv[0]);
    if (mainWindow == NULL) return 1;   // no display: SoWx::init() failed

    SoSeparator *root = new SoSeparator;
    root->ref();
    SoDirectionalLight *warm = new SoDirectionalLight;
    warm->color.setValue(1.0f, 0.6f, 0.3f);
    warm->direction.setValue(1, -1, -1);
    SoDirectionalLight *cold = new SoDirectionalLight;
    cold->color.setValue(0.3f, 0.5f, 1.0f);
    cold->intensity = 0.5f;
    cold->direction.setValue(-1, 0, -1);
    SoMaterial *mtl = new SoMaterial;
    mtl->diffuseColor.setValue(0.8f, 0.8f, 0.8f);
    root->addChild(warm);
    root->addChild(cold);
    root->addChild(mtl);
    root->addChild(new SoSphere);

    SoWxExaminerViewer *viewer = new SoWxExaminerViewer(mainWindow);
    viewer->setHeadlight(FALSE); // only the lights of the scene
    viewer->setSceneGraph(root);
    viewer->setTitle("Directional light editors");
    viewer->show();

    SoWxDirectionalLightEditor *warmEditor = editLight(root, warm, "Light 1");
    SoWxDirectionalLightEditor *coldEditor = editLight(root, cold, "Light 2");

    SoWx::show(mainWindow);
    SoWx::mainLoop();

    delete coldEditor;
    delete warmEditor;
    delete viewer;
    root->unref();
    return 0;
}
