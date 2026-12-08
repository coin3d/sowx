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

// A viewer in the main window and a SoWxMaterialEditor in a window of its
// own ("Material Editor"): the editor changes the material of the cube.
// The changes are printed by a material changed callback.

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoRotation.h>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxMaterialEditor.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

#include <cstdio>

static void
materialChanged(void *, const SoMaterial * material)
{
  const SbColor & d = material->diffuseColor[0];
  printf("diffuse %.3f %.3f %.3f, shininess %.3f, transparency %.3f\n",
         d[0], d[1], d[2], material->shininess[0], material->transparency[0]);
}

int
main(int argc, char ** argv)
{
  wxWindow * w = SoWx::init(argc, argv, "SoWxMaterialEditor");
  if (w == NULL) return 1;   // no display: SoWx::init() failed

  SoSeparator * root = new SoSeparator;
  root->ref();
  SoMaterial * material = new SoMaterial;
  material->diffuseColor.setValue(0.8f, 0.3f, 0.1f);
  material->specularColor.setValue(0.3f, 0.3f, 0.3f);
  material->shininess = 0.3f;
  // turned: a face in front of the headlight with a strong specular color
  // looks white, whatever its diffuse color
  SoRotation * turn = new SoRotation;
  turn->rotation.setValue(SbRotation(SbVec3f(1, 1, 0), 0.6f));
  root->addChild(turn);
  root->addChild(material);
  root->addChild(new SoCube);

  SoWxExaminerViewer * viewer = new SoWxExaminerViewer(w);
  viewer->setSceneGraph(root);
  viewer->show();

  // no parent: the editor opens in its own window
  SoWxMaterialEditor * editor = new SoWxMaterialEditor;
  editor->attach(material);
  editor->addMaterialChangedCallback(materialChanged);
  editor->show();

  SoWx::show(w);
  SoWx::mainLoop();

  delete editor;
  delete viewer;
  root->unref();
  return 0;
}
