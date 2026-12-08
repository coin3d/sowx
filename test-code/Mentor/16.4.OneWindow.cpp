/*
 *
 *  Copyright (C) 2000 Silicon Graphics, Inc.  All Rights Reserved. 
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  Further, this software is distributed without any warranty that it is
 *  free of the rightful claim of any third person regarding infringement
 *  or the like.  Any license provided herein, whether implied or
 *  otherwise, applies only to this software file.  Patent licenses, if
 *  any, provided herein do not apply to combinations of this program with
 *  other software, or any other product whatsoever.
 * 
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact information: Silicon Graphics, Inc., 1600 Amphitheatre Pkwy,
 *  Mountain View, CA  94043, or:
 * 
 *  http://www.sgi.com 
 * 
 *  For further information regarding this notice, see: 
 * 
 *  http://oss.sgi.com/projects/GenInfo/NoticeExplan/
 *
 */

/*-------------------------------------------------------------
 *  This is an example from the Inventor Mentor,
 *  chapter 16, example 4.
 *
 *  This example builds a render area and Material Editor within
 *  a window supplied by the application. It uses a Motif form
 *  widget to lay both components inside the same window.
 *  It attaches the editor to the material of an object.
 *
 *  SoWx port: the Motif form becomes a wxPanel with a horizontal
 *  wxBoxSizer (render area 40%, editor 60%). Each component gets its
 *  own child panel, because the SoWx components replace the sizer of
 *  their parent (REVIEW_PLAN.txt P1-1).
 *  dogDish.iv is searched in the current directory (run the example
 *  from test-code/data); without it a sphere is used instead.
 *-----------------------------------------------------------*/

#include <cmath>
#include <cstdio>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxMaterialEditor.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoSphere.h>

int
main(int , char **argv)
{
   // Initialize Inventor and wxWidgets
   wxWindow * myWindow = SoWx::init(argv[0]);
   if (myWindow == NULL) return 1;   // no display: SoWx::init() failed

   // Build the form to hold both components
   wxPanel *myForm = new wxPanel(myWindow);
   wxPanel *renderPanel = new wxPanel(myForm);
   wxPanel *editorPanel = new wxPanel(myForm);

   // Layout the components within the form
   wxBoxSizer *formSizer = new wxBoxSizer(wxHORIZONTAL);
   formSizer->Add(renderPanel, 40, wxEXPAND);
   formSizer->Add(editorPanel, 60, wxEXPAND);
   myForm->SetSizer(formSizer);

   // Build the render area and Material Editor
   SoWxRenderArea *myRenderArea = new SoWxRenderArea(renderPanel);
   myRenderArea->setSize(SbVec2s(200, 200));
   SoWxMaterialEditor *myEditor =
            new SoWxMaterialEditor(editorPanel);

   // Create a scene graph
   SoSeparator *root = new SoSeparator;
   SoPerspectiveCamera *myCamera = new SoPerspectiveCamera;
   SoMaterial *myMaterial = new SoMaterial;

   root->ref();
   myCamera->position.setValue(0.212482, -0.881014, 2.5);
   myCamera->heightAngle = M_PI/4;
   root->addChild(myCamera);
   root->addChild(new SoDirectionalLight);
   root->addChild(myMaterial);

   // Read the geometry from a file and add to the scene
   SoInput myInput;
   SoSeparator *geomObject = NULL;
   if (myInput.openFile("dogDish.iv", TRUE))
      geomObject = SoDB::readAll(&myInput);
   if (geomObject == NULL) {
      fprintf(stderr, "dogDish.iv not found: using a sphere.\n");
      geomObject = new SoSeparator;
      geomObject->addChild(new SoSphere);
   }
   root->addChild(geomObject);

   // Make the scene graph visible
   myRenderArea->setSceneGraph(root);

   // Attach the material editor to the material in the scene
   myEditor->attach(myMaterial);

   // Show the main window
   myRenderArea->show();
   myEditor->show();
   myForm->Layout();
   SoWx::show(myWindow);

   // Loop forever
   SoWx::mainLoop();

   delete myEditor;
   delete myRenderArea;
   root->unref();
   return 0;
}
