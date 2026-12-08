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

// Material list test, ported from coin3d/sogtk
// test-code/components/materiallist.cpp (which only shows the list).
// Here the chosen material is also applied to a sphere in an examiner
// viewer, as an application would do with the callback.
//
// Usage: materiallist [dir]
//   dir: directory containing "materials/<palette>/<material file>";
//        without it SO_MATERIAL_DIR, COIN_HOME, OIVHOME or the built-in
//        materials are used.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxMaterialList.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>

// The material passed to the callback lives only during the call: copy
// its values into the material of the scene.
static void
material_cb(void * closure, const SoMaterial * material)
{
  SoMaterial * scene_material = static_cast<SoMaterial *>(closure);
  scene_material->copyFieldValues(material);
}

int
main(int argc, char ** argv)
{
  wxWindow * window = SoWx::init(argv[0]);
  if (window == NULL) return 1;

  SoSeparator * root = new SoSeparator;
  root->ref();
  SoMaterial * material = new SoMaterial;
  root->addChild(material);
  root->addChild(new SoSphere);

  SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
  viewer->setSceneGraph(root);
  viewer->show();
  SoWx::show(window);

  SoWxMaterialList * materiallist =
    new SoWxMaterialList(NULL, NULL, TRUE, argc > 1 ? argv[1] : NULL);
  materiallist->addCallback(material_cb, material);
  materiallist->show();

  SoWx::mainLoop();

  delete materiallist;
  delete viewer;
  root->unref();
  return 0;
}
