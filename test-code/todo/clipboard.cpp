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
// SoWxClipboard: copy and paste of 3D data.
//
// Reduced from the Edit menu of SoSceneViewer (SV_EDIT_COPY,
// SV_EDIT_CUT, SV_EDIT_PASTE and pasteDoneCB in
// apps/demos/SceneViewer/SoSceneViewer.c++ of SGI Open Inventor).
// Click an object to select it, then:
//   c  copy the selection to the clipboard
//   x  cut the selection
//   v  paste: the pasted objects are added to the scene, moved by 3 on x
//
// The SGI API takes the X event time (copy(..., Time), paste(Time, ...));
// with wxWidgets it is not needed, so this example uses the API proposed in
// REVIEW_PLAN.txt C-12: copy(SoPathList *) and paste(callback, userData).
//
// TODO EXAMPLE: it does not compile until SoWxClipboard is implemented
// (REVIEW_PLAN.txt C-12). Acceptance check: copy and paste in the same
// program, and paste in a second instance of the program.
//

#include <cstdio>
#include <Inventor/SoPath.h>
#include <Inventor/lists/SoPathList.h>
#include <Inventor/actions/SoBoxHighlightRenderAction.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoEventCallback.h>
#include <Inventor/nodes/SoSelection.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxClipboard.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

struct AppData {
    SoSelection *selection;
    SoWxClipboard *clipboard;
};

// Called when the paste has completed: add the pasted data to the scene
static void
pasteDoneCB(void *userData, SoPathList *pathList)
{
    AppData *app = (AppData *) userData;
    for (int i = 0; i < pathList->getLength(); i++) {
        SoSeparator *sep = new SoSeparator;
        SoTranslation *t = new SoTranslation;
        t->translation.setValue(3, 0, 0);
        sep->addChild(t);
        sep->addChild((*pathList)[i]->getTail());
        app->selection->addChild(sep);
    }
    delete pathList;
}

static void
destroySelectedObjects(SoSelection *selection)
{
    // copy the list: removing children changes the selection
    SoPathList paths(*selection->getList());
    selection->deselectAll();
    for (int i = 0; i < paths.getLength(); i++) {
        SoPath *p = paths[i];
        if (p->getLength() < 2) continue;
        SoGroup *parent = (SoGroup *) p->getNodeFromTail(1);
        parent->removeChild(p->getTail());
    }
}

static void
keyCB(void *userData, SoEventCallback *cb)
{
    AppData *app = (AppData *) userData;
    const SoEvent *event = cb->getEvent();

    if (SO_KEY_PRESS_EVENT(event, C)) {
        app->clipboard->copy((SoPathList *) app->selection->getList());
        cb->setHandled();
    }
    else if (SO_KEY_PRESS_EVENT(event, X)) {
        app->clipboard->copy((SoPathList *) app->selection->getList());
        destroySelectedObjects(app->selection);
        cb->setHandled();
    }
    else if (SO_KEY_PRESS_EVENT(event, V)) {
        app->clipboard->paste(pasteDoneCB, app);
        cb->setHandled();
    }
}

int
main(int, char *argv[])
{
    wxWindow *mainWindow = SoWx::init(argv[0]);

    SoSeparator *root = new SoSeparator;
    root->ref();
    SoEventCallback *keys = new SoEventCallback;
    root->addChild(keys);

    SoSelection *selection = new SoSelection;
    root->addChild(selection);
    SoSeparator *left = new SoSeparator;
    SoTranslation *t = new SoTranslation;
    t->translation.setValue(-2, 0, 0);
    left->addChild(t);
    left->addChild(new SoCube);
    selection->addChild(left);
    selection->addChild(new SoCone);

    SoWxExaminerViewer *viewer = new SoWxExaminerViewer(mainWindow);
    SoBoxHighlightRenderAction *highlight = new SoBoxHighlightRenderAction;
    viewer->setGLRenderAction(highlight);
    viewer->redrawOnSelectionChange(selection);
    viewer->setSceneGraph(root);
    viewer->setViewing(FALSE); // pick mode: clicks select objects
    viewer->setTitle("Clipboard: c copy, x cut, v paste");
    viewer->show();

    // clipboard is for copy/paste of 3d data.
    AppData app;
    app.selection = selection;
    app.clipboard = new SoWxClipboard(viewer->getWidget());
    keys->addEventCallback(SoKeyboardEvent::getClassTypeId(), keyCB, &app);

    printf("Click an object, then c (copy), x (cut), v (paste).\n");

    SoWx::show(mainWindow);
    SoWx::mainLoop();

    delete app.clipboard;
    delete viewer;
    delete highlight;
    root->unref();
    return 0;
}
