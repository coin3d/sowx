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
// to change a transformation node. Spaceball events
// are passed via a callback on an SoEventCallback node.
//
// SoWx port (apps/samples/spaceball/spaceball.c++): SoXtSpaceball does
// not exist in SoWx (nor in the other Coin SoGui toolkits); its role is
// taken by SoWxSpacenavDevice. Today SoWxSpacenavDevice is a no-op
// (enable/translateEvent do nothing, REVIEW_PLAN.txt C-13): the program
// shows the cube but the device moves nothing yet. SoXtSpaceball::exists()
// has no equivalent and the check is skipped.
//

#include <cstdio>
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoEventCallback.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTransform.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/devices/SoWxSpacenavDevice.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

static void
eventCB(void *userData, SoEventCallback *cb)
{
    const SoEvent *event = cb->getEvent();
    SoTransform *xform = (SoTransform *) userData;

    if (event->isOfType(SoMotion3Event::getClassTypeId())) {
        const SoMotion3Event *motion = (const SoMotion3Event *) event;
        xform->translation.setValue(
            xform->translation.getValue() + motion->getTranslation());
        xform->rotation.setValue(
            xform->rotation.getValue() * motion->getRotation());
    }
    else if (SO_SPACEBALL_PRESS_EVENT(event, PICK)) {
        // reset!
        xform->rotation.setValue(0, 0, 0, 1);
        xform->translation.setValue(0, 0, 0);
    }
}

static SoSeparator *
setupTest()
{
    SoSeparator *root = new SoSeparator;
    SoTransform *xform = new SoTransform;
    SoEventCallback *cbNode = new SoEventCallback;

    // camera and lights will be created by viewer
    root->ref();
    root->addChild(xform);
    root->addChild(new SoCube);
    root->addChild(cbNode);

    cbNode->addEventCallback(SoMotion3Event::getClassTypeId(), eventCB, xform);
    cbNode->addEventCallback(SoSpaceballButtonEvent::getClassTypeId(),
                             eventCB, xform);

    return root;
}

static void
usage()
{
    printf("The spaceball can be used to translate and rotate the cube.\n");
    printf("Hit the spaceball pick button (located on the ball itself)\n");
    printf("to reset the transform affecting the cube.\n");
}

int
main(int, char *argv[])
{
    wxWindow *mainWindow = SoWx::init(argv[0]);
    if (mainWindow == NULL) return 1;   // no display: SoWx::init() failed

    usage();

    // build and initialize the viewer
    SoWxExaminerViewer *viewer = new SoWxExaminerViewer(mainWindow);
    SoSeparator *root = setupTest();
    viewer->setSceneGraph(root);
    viewer->setViewing(FALSE); // so events will pass through to us!

    // add spaceball device
    SoWxSpacenavDevice *spaceball = new SoWxSpacenavDevice;
    viewer->registerDevice(spaceball);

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
