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
 *  This is an example from The Inventor Mentor,
 *  chapter 10, example 6.
 *
 *  This example demonstrates the use of the pick filter
 *  callback to implement a top level selection policy.
 *  That is, always select the top most group beneath the
 *  selection node,  rather than selecting the actual
 *  shape that was picked.
 *------------------------------------------------------------*/

#include <stdlib.h>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

// #include <X11/StringDefs.h>
// #include <X11/Intrinsic.h>

#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/SoPath.h>
#include <Inventor/SoPickedPoint.h>
#include <Inventor/actions/SoBoxHighlightRenderAction.h>
#include <Inventor/nodes/SoSelection.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoTranslation.h>


// Pick the topmost node beneath the selection node
SoPath *
pickFilterCB(void *, const SoPickedPoint *pick)
{    
   // See which child of selection got picked
   SoPath *p = pick->getPath();
   int i;
   for (i = 0; i < p->getLength() - 1; i++) {
      SoNode *n = p->getNode(i);
      if (n->isOfType(SoSelection::getClassTypeId()))
         break;
   }
   
   // Copy 2 nodes from the path:
   // selection and the picked child
   return p->copy(i, 2);
}


int
main(int, char *argv[])
{
   // Initialization
   wxWindow * mainWindow = SoWx::init(argv[0]);
   if (mainWindow == NULL) return 1;   // no display: SoWx::init() failed
    
   // The data file is searched in the current directory (run the example
   // from test-code/data): without it a few top-level objects made of
   // several shapes are used instead.
   SbString s("parkbench.iv");
   SoInput in;
   SoSeparator *sep = new SoSeparator;
   if (in.openFile(s.getString(), TRUE)) {
      // Read the input file
      SoNode *n;
      while ((SoDB::read(&in, n) != FALSE) && (n != NULL))
         sep->addChild(n);
   }
   else {
      fprintf(stderr, "%s not found: using built-in objects.\n", s.getString());
      for (int i = 0; i < 3; i++) {
         SoSeparator *object = new SoSeparator;
         SoTranslation *t = new SoTranslation;
         t->translation.setValue(3.0f * (i - 1), 0.0f, 0.0f);
         object->addChild(t);
         object->addChild(new SoCube);
         SoTranslation *up = new SoTranslation;
         up->translation.setValue(0.0f, 2.0f, 0.0f);
         object->addChild(up);
         object->addChild(new SoCone);
         sep->addChild(object);
      }
   }
   
   // Create two selection roots - one will use the pick filter.
   SoSelection *topLevelSel = new SoSelection;
   topLevelSel->ref();
   topLevelSel->addChild(sep);
   topLevelSel->setPickFilterCallback(pickFilterCB);

   SoSelection *defaultSel = new SoSelection;
   defaultSel->ref();
   defaultSel->addChild(sep);

   // Create two viewers, one to show the pick filter for top level
   // selection, the other to show default selection.
   SoWxExaminerViewer *viewer1 = new SoWxExaminerViewer(mainWindow);
   viewer1->setSceneGraph(topLevelSel);
   // the viewers do not delete an action set by the application
   SoBoxHighlightRenderAction * highlight1 = new SoBoxHighlightRenderAction();
   viewer1->setGLRenderAction(highlight1);
   viewer1->redrawOnSelectionChange(topLevelSel);
   viewer1->setTitle("Top Level Selection");

   SoWxExaminerViewer *viewer2 = new SoWxExaminerViewer();
   viewer2->setSceneGraph(defaultSel);
   SoBoxHighlightRenderAction * highlight2 = new SoBoxHighlightRenderAction();
   viewer2->setGLRenderAction(highlight2);
   viewer2->redrawOnSelectionChange(defaultSel);
   viewer2->setTitle("Default Selection");

   viewer1->show();
   viewer2->show();
   
   SoWx::show(mainWindow);
   SoWx::mainLoop();

   delete viewer1;
   delete viewer2;
   delete highlight1;
   delete highlight2;
   topLevelSel->unref();
   defaultSel->unref();
   return 0;
}

