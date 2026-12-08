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

/*--------------------------------------------------------------
 *  This is an example from the Inventor Toolmaker,
 *  chapter 10.
 *
 *  This is a simple test program for the SceneTumble component.
 *
 *  SoWx port: without a file argument the scene is read from
 *  bird.iv in the current directory (run it from test-code/data),
 *  or a cone is used.
 *------------------------------------------------------------*/

#include <cstdio>
#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include "SceneTumble.h"

int
main(int argc, char *argv[])
{
   const char *filename = (argc == 2) ? argv[1] : "bird.iv";

   wxWindow *window = SoWx::init(argv[0]);
   if (window == NULL) return 1;   // no display: SoWx::init() failed

   SoInput in;
   SoSeparator *scene = NULL;
   if (in.openFile(filename, TRUE)) {
      scene = SoDB::readAll(&in);
      in.closeFile();
   }
   if (scene == NULL) {
      fprintf(stderr, "Could not read %s: using a cone.\n", filename);
      scene = new SoSeparator;
      scene->addChild(new SoCone);
   }

   SceneTumble *tumbler = new SceneTumble(window);
   tumbler->setSceneGraph(scene);
   tumbler->show();

   SoWx::show(window); // do this AFTER showing the GL widget
   SoWx::mainLoop();

   delete tumbler;
   return 0;
}
