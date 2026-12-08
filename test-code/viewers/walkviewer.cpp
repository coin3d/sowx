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


// SoWxWalkViewer: walk among the columns of a courtyard, or through the
// scene of a file.
//
// Usage: walkviewer [file.iv]

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoCylinder.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxWalkViewer.h>

#include <cstdio>

#include <wx/window.h>

static SoSeparator *
makeCourtyard(void)
{
  SoSeparator * root = new SoSeparator;

  // the floor: y = 0
  SoSeparator * floor = new SoSeparator;
  SoMaterial * grass = new SoMaterial;
  grass->diffuseColor.setValue(0.3f, 0.55f, 0.25f);
  SoTranslation * down = new SoTranslation;
  down->translation.setValue(0.0f, -0.05f, 0.0f);
  SoCube * ground = new SoCube;
  ground->width = 40.0f;
  ground->height = 0.1f;
  ground->depth = 40.0f;
  floor->addChild(grass);
  floor->addChild(down);
  floor->addChild(ground);
  root->addChild(floor);

  // two rows of columns
  SoMaterial * stone = new SoMaterial;
  stone->diffuseColor.setValue(0.8f, 0.78f, 0.7f);
  root->addChild(stone);
  for (int side = -1; side <= 1; side += 2) {
    for (int i = 0; i < 6; i++) {
      SoSeparator * column = new SoSeparator;
      SoTranslation * t = new SoTranslation;
      t->translation.setValue(side * 4.0f, 2.0f, -i * 5.0f);
      SoCylinder * cylinder = new SoCylinder;
      cylinder->radius = 0.4f;
      cylinder->height = 4.0f;
      column->addChild(t);
      column->addChild(cylinder);
      root->addChild(column);
    }
  }

  // a red cone at the end of the courtyard
  SoSeparator * goal = new SoSeparator;
  SoMaterial * red = new SoMaterial;
  red->diffuseColor.setValue(0.8f, 0.1f, 0.1f);
  SoTranslation * t = new SoTranslation;
  t->translation.setValue(0.0f, 1.0f, -27.0f);
  goal->addChild(red);
  goal->addChild(t);
  goal->addChild(new SoCone);
  root->addChild(goal);
  return root;
}

int
main(int argc, char ** argv)
{
  wxWindow * window = SoWx::init(argc, argv, "SoWxWalkViewer");
  if (window == NULL) return 1;

  SoSeparator * root = NULL;
  if (argc > 1) {
    SoInput in;
    if (!in.openFile(argv[1])) return 1;
    root = SoDB::readAll(&in);
    if (root == NULL) {
      fprintf(stderr, "cannot read %s\n", argv[1]);
      return 1;
    }
  } else {
    root = makeCourtyard();
  }
  root->ref();

  printf("Left button: walk (mouse up/down: forward/backward, left/right: turn)\n"
         "Middle button or Ctrl + left: move sideways and up/down\n"
         "Ctrl + middle button: look up/down and around\n"
         "Wheels: Height, Tilt, Rotate, Dolly. S: seek, U: pick the up direction\n");

  SoWxWalkViewer * viewer = new SoWxWalkViewer(window);
  viewer->setSceneGraph(root);
  if (argc == 1) {
    // at eye height, at the entrance of the courtyard
    SoCamera * camera = viewer->getCamera();
    camera->position.setValue(0.0f, 1.7f, 8.0f);
    camera->orientation.setValue(SbRotation::identity());
    camera->focalDistance = 10.0f;
    viewer->saveHomePosition();
  }
  viewer->show();

  window->SetClientSize(800, 600);
  SoWx::show(window);
  SoWx::mainLoop();

  delete viewer;
  root->unref();
  return 0;
}
