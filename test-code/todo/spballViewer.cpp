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
// This demonstrates using the spaceball device
// to change a camera position and orientation.
// The spaceball motion events are delivered via
// a callback on the viewer.
//
// SoWx port of apps/samples/spaceball/spballViewer.c++.
// TODO EXAMPLE: it does not compile until SoWxWalkViewer exists
// (REVIEW_PLAN.txt C-7); the spaceball is SoWxSpacenavDevice, still a
// no-op (C-13).
//

#include <cstdio>
#include <Inventor/SbLinear.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoInput.h>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/devices/SoWxSpacenavDevice.h>
#include <Inventor/Wx/viewers/SoWxWalkViewer.h>

// global devices
SoWxSpacenavDevice *spaceball = NULL;

static SbBool
processSpballEvents(void *userData, wxEvent &anyevent)
{
    const SoEvent *event = spaceball->translateEvent(anyevent);
    SoWxWalkViewer *viewer = (SoWxWalkViewer *) userData;
    SoCamera *camera = viewer->getCamera();

    if (event != NULL && camera != NULL) {
        if (event->isOfType(SoMotion3Event::getClassTypeId())) {
            const SoMotion3Event *motion = (const SoMotion3Event *) event;

            // move the camera position by the translation amount
            // in the forward direction.
            // we will ignore 'y' motion since this is the walk viewer.
            // first, orient the spaceball data to our camera orientation.
            float x, y, z;
            motion->getTranslation().getValue(x, y, z);
            SbVec3f t(x, 0, z), xlate;
            SbMatrix m;
            m.setRotate(camera->orientation.getValue());
            m.multVecMatrix(t, xlate);

            // now update the position
            camera->position.setValue(camera->position.getValue() + xlate);

            // change the orientation of the camera about the up direction.
            // ignore 'x' and 'z' rotation since this is the walk viewer.
            // first, get the spaceball rotation as an axis/angle.
            SbVec3f axis, newAxis;
            float angle;
            motion->getRotation().getValue(axis, angle);

            // ignore x and z
            axis *= angle;
            axis.getValue(x, y, z);
            axis.setValue(0, y, 0);

            // reset axis and angle to only be about 'y'
            angle = axis.length();
            axis.normalize();

            // orient the spaceball rotation to our camera orientation.
            m.multVecMatrix(axis, newAxis);
            SbRotation rot(newAxis, angle);

            // now update the orientation
            camera->orientation.setValue(camera->orientation.getValue() * rot);
        }
        else if (SO_SPACEBALL_PRESS_EVENT(event, PICK)) {
            // reset!
            viewer->resetToHomePosition();
        }
    }

    return (event != NULL); // return whether we handled the event or not
}

static SoSeparator *
setupTest(const char *filename)
{
    SoInput     in;
    SoSeparator *root = NULL;

    if (in.openFile(filename, TRUE)) {
        root = SoDB::readAll(&in);
        in.closeFile();
    }
    if (root == NULL)
        fprintf(stderr, "Error reading file %s\n", filename);
    return root;
}

static void
msg()
{
    printf("The spaceball can be used to translate and rotate the camera.\n");
    printf("Hit the spaceball pick button (located on the ball itself)\n");
    printf("to reset the camera to its home position.\n");
}

int
main(int argc, char *argv[])
{
    // without an argument walk around the park bench of test-code/data
    const char *filename = (argc == 2) ? argv[1] : "parkbench.iv";

    wxWindow *mainWindow = SoWx::init(argv[0]);
    SoSeparator *root = setupTest(filename);
    if (mainWindow == NULL || root == NULL)
        return 1;
    root->ref();

    msg();

    // build and initialize the inventor render area widget
    SoWxWalkViewer *viewer = new SoWxWalkViewer(mainWindow);
    viewer->setSceneGraph(root);

    // handle spaceball
    spaceball = new SoWxSpacenavDevice;
    viewer->registerDevice(spaceball);
    viewer->setEventCallback(processSpballEvents, viewer); // viewer is userData

    // display the main window
    viewer->show();
    SoWx::show(mainWindow);

    // loop forever
    SoWx::mainLoop();

    viewer->unregisterDevice(spaceball);
    delete viewer;
    delete spaceball;
    root->unref();
    return 0;
}
