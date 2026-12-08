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
// SoWxPrintDialog: print the scene of a viewer.
//
// Reduced from SoSceneViewer::print(), beforePrintCallback() and
// afterPrintCallback() (apps/demos/SceneViewer/SoSceneViewer.c++ of SGI
// Open Inventor): the before-print callback hides the examiner feedback
// and gives the scene to the dialog, the after-print callback restores it.
//
// Check: the dialog prints the scene (or writes it to a file: .ps, .eps
// or an image) at the size of the render area. The scene graph of a
// viewer has no camera: the dialog adds one that shows all the scene.
//

#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxPrintDialog.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>

struct PrintData {
    SoWxExaminerViewer *viewer;
    SoWxPrintDialog *printDialog;
    SbBool feedbackShown;
};

static void
beforePrintCallback(void *uData, SoWxPrintDialog *)
{
    PrintData *pd = (PrintData *) uData;

    // turn the feedback axis off while we print
    pd->feedbackShown = pd->viewer->isFeedbackVisible();
    pd->viewer->setFeedbackVisibility(FALSE);

    // set the scene to print
    pd->printDialog->setSceneGraph(pd->viewer->getSceneGraph());
}

static void
afterPrintCallback(void *uData, SoWxPrintDialog *)
{
    PrintData *pd = (PrintData *) uData;

    // restore the examiner feedback
    pd->viewer->setFeedbackVisibility(pd->feedbackShown);
}

int
main(int, char *argv[])
{
    wxWindow *mainWindow = SoWx::init(argv[0]);
    if (mainWindow == NULL) return 1;   // no display: SoWx::init() failed

    SoSeparator *root = new SoSeparator;
    root->ref();
    root->addChild(new SoCone);

    SoWxExaminerViewer *viewer = new SoWxExaminerViewer(mainWindow);
    viewer->setSceneGraph(root);
    viewer->setFeedbackVisibility(TRUE);
    viewer->setTitle("Print dialog");
    viewer->show();
    SoWx::show(mainWindow);

    PrintData pd;
    pd.viewer = viewer;
    pd.feedbackShown = TRUE;
    pd.printDialog = new SoWxPrintDialog;
    pd.printDialog->setTitle("SceneViewer Printing");
    pd.printDialog->setBeforePrintCallback(beforePrintCallback, &pd);
    pd.printDialog->setAfterPrintCallback(afterPrintCallback, &pd);

    // Send the render area size to the print dialog
    pd.printDialog->setPrintSize(viewer->getSize());
    pd.printDialog->show();

    SoWx::mainLoop();

    delete pd.printDialog;
    delete viewer;
    root->unref();
    return 0;
}
