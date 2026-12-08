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

//
// Slider sets: SoWxTransformSliderSet, SoWxLightSliderSet and
// SoWxMaterialSliderSet attached to the nodes of a simple scene.
//
// Reduced from SoSceneViewer::createTransformSliderSet()
// (apps/demos/SceneViewer/SoSceneViewer.c++ of SGI Open Inventor), which
// is the only use of the slider sets in the SGI sources; the light and
// material sets follow the same SoXtSliderSetBase API (setNode, show).
//
// Check: moving a slider changes the field of the node and the viewer
// redraws; rotating the cube in the viewer does not change the sliders
// (the camera moves, not the transform).
//

#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxLightSliderSet.h>
#include <Inventor/Wx/SoWxMaterialSliderSet.h>
#include <Inventor/Wx/SoWxTransformSliderSet.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

int
main(int, char *argv[])
{
    wxWindow *mainWindow = SoWx::init(argv[0]);
    if (mainWindow == NULL) return 1;   // no display: SoWx::init() failed

    SoSeparator *root = new SoSeparator;
    root->ref();
    SoDirectionalLight *light = new SoDirectionalLight;
    SoTransform *xf = new SoTransform;
    SoMaterial *mtl = new SoMaterial;
    mtl->diffuseColor.setValue(0.8f, 0.3f, 0.1f);
    root->addChild(light);
    root->addChild(xf);
    root->addChild(mtl);
    root->addChild(new SoCube);

    SoWxExaminerViewer *viewer = new SoWxExaminerViewer(mainWindow);
    viewer->setHeadlight(FALSE); // the light of the scene is edited
    viewer->setSceneGraph(root);
    viewer->setTitle("Slider sets");
    viewer->show();

    // Each slider set is a component in its own window
    SoWxTransformSliderSet *transformSliderSet = new SoWxTransformSliderSet();
    transformSliderSet->setNode(xf);
    transformSliderSet->show();

    SoWxLightSliderSet *lightSliderSet = new SoWxLightSliderSet();
    lightSliderSet->setNode(light);
    lightSliderSet->show();

    SoWxMaterialSliderSet *materialSliderSet = new SoWxMaterialSliderSet();
    materialSliderSet->setNode(mtl);
    materialSliderSet->show();

    SoWx::show(mainWindow);
    SoWx::mainLoop();

    delete materialSliderSet;
    delete lightSliderSet;
    delete transformSliderSet;
    delete viewer;
    root->unref();
    return 0;
}
