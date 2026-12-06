// Smoke test for an installed SoWx package: the usage example from the
// SoWx API documentation main page. It only needs to compile and link.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/nodes/SoBaseColor.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoSeparator.h>

int
main(int argc, char ** argv)
{
  wxWindow * mainwin = SoWx::init(argc, argv, argv[0]);

  SoSeparator * root = new SoSeparator;
  root->ref();

  SoBaseColor * col = new SoBaseColor;
  col->rgb = SbColor(1, 1, 0);
  root->addChild(col);

  root->addChild(new SoCone);

  SoWxExaminerViewer * eviewer = new SoWxExaminerViewer(mainwin);
  eviewer->setSceneGraph(root);
  eviewer->show();

  SoWx::show(mainwin);
  SoWx::mainLoop();

  delete eviewer;
  root->unref();
  SoWx::done();

  return 0;
}
