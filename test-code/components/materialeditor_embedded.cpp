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

// One window with a viewer and, on its right, a SoWxMaterialEditor embedded
// in a panel of the application: every change of the editor shows at once
// on the cube. Uncheck "Continuous" to apply the changes with Accept.
// The cube is turned and its specular color is low: a face in front of the
// headlight with a strong specular color looks white, whatever its diffuse
// color.

#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoRotation.h>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxMaterialEditor.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

#include <wx/panel.h>
#include <wx/sizer.h>

int
main(int argc, char ** argv)
{
  wxWindow * window = SoWx::init(argc, argv, "Embedded SoWxMaterialEditor");
  if (window == NULL) return 1;   // no display: SoWx::init() failed

  SoSeparator * root = new SoSeparator;
  root->ref();
  SoMaterial * material = new SoMaterial;
  material->diffuseColor.setValue(0.2f, 0.4f, 0.8f);
  material->specularColor.setValue(0.3f, 0.3f, 0.3f);
  material->shininess = 0.3f;
  SoRotation * turn = new SoRotation;
  turn->rotation.setValue(SbRotation(SbVec3f(1, 1, 0), 0.6f));
  root->addChild(turn);
  root->addChild(material);
  root->addChild(new SoCube);

  // the viewer and the editor each in a panel of the same window
  wxBoxSizer * sizer = new wxBoxSizer(wxHORIZONTAL);
  wxPanel * viewerPanel = new wxPanel(window);
  wxPanel * editorPanel = new wxPanel(window);
  sizer->Add(viewerPanel, 1, wxEXPAND);
  sizer->Add(editorPanel, 0, wxEXPAND | wxALL, 4);
  window->SetSizer(sizer);

  SoWxExaminerViewer * viewer = new SoWxExaminerViewer(viewerPanel);
  viewer->setSceneGraph(root);
  viewer->show();

  // parent given, embed TRUE (default): a panel inside editorPanel
  SoWxMaterialEditor * editor = new SoWxMaterialEditor(editorPanel);
  editor->attach(material);
  editor->show();

  window->SetClientSize(1100, 450);
  SoWx::show(window);
  SoWx::mainLoop();

  delete editor;
  delete viewer;
  root->unref();
  return 0;
}
