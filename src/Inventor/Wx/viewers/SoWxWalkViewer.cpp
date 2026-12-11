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


/*!
  \class SoWxWalkViewer Inventor/Wx/viewers/SoWxWalkViewer.h
  \brief The SoWxWalkViewer class is a viewer that walks through the
  scene, as SoXtWalkViewer of SGI Open Inventor.
  \ingroup components viewers

  The camera moves on the plane perpendicular to the up direction (by
  default +Y, see SoWxConstrainedViewer::setUpDirection()): the eye height
  changes only with the "Height" wheel, the middle mouse button or a seek.

  Mouse and keys, in viewing mode:
  - left button: walk. Keep the button pressed and move the mouse away
    from the point where it was pressed: up and down set the speed forward
    and backward, left and right the speed of the turn. The farther, the
    faster; release the button to stop.
  - middle button, or Ctrl + left button: translate the eye left, right,
    up and down (the scene follows the mouse).
  - Ctrl + middle button: tilt the view up and down, turn left and right.
  - right button: the popup menu.
  - S, then a click: seek to the clicked point (SoWxViewer).
  - U, then a click: the up direction becomes the normal of the clicked
    surface (SoWxConstrainedViewer::findUpDirection()).

  Thumb wheels: "Tilt" (left), "Rotate" (bottom), "Dolly" (right, walks
  forward and backward) and "Height" (above Tilt, moves the eye along the
  up direction). The speeds follow the size of the scene.

  Here is a simple, self-contained example (test-code/docexamples/walkviewer.cpp):

  \code
  // SoWxWalkViewer: walk among the columns of a courtyard. Keep the left
  // button pressed and move the mouse up and down to walk, left and right to
  // turn; the "Height" wheel moves the eye up and down.

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/viewers/SoWxWalkViewer.h>
  #include <Inventor/nodes/SoCube.h>
  #include <Inventor/nodes/SoCylinder.h>
  #include <Inventor/nodes/SoMaterial.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <Inventor/nodes/SoTranslation.h>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      // the floor, at y = 0
      SoSeparator * floor = new SoSeparator;
      SoTranslation * down = new SoTranslation;
      down->translation.setValue(0.0f, -0.05f, 0.0f);
      SoCube * slab = new SoCube;
      slab->width = 20.0f;
      slab->height = 0.1f;
      slab->depth = 20.0f;
      floor->addChild(down);
      floor->addChild(slab);
      root->addChild(floor);
      // two rows of columns, 3 high
      SoMaterial * stone = new SoMaterial;
      stone->diffuseColor.setValue(0.8f, 0.7f, 0.5f);
      root->addChild(stone);
      for (int i = 0; i < 8; i++) {
          SoSeparator * column = new SoSeparator;
          SoTranslation * place = new SoTranslation;
          place->translation.setValue(i % 2 ? 3.0f : -3.0f, 1.5f, -8.0f + 2.0f * (i / 2) * 2.0f);
          SoCylinder * shaft = new SoCylinder;
          shaft->radius = 0.3f;
          shaft->height = 3.0f;
          column->addChild(place);
          column->addChild(shaft);
          root->addChild(column);
      }

      SoWxWalkViewer * viewer = new SoWxWalkViewer(window);
      viewer->setSceneGraph(root);
      viewer->setTitle("Walk Viewer");
      viewer->show();
      SoWx::show(window);

      SoWx::mainLoop();

      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoWxFlyViewer, SoWxConstrainedViewer
*/

#include "Inventor/Wx/viewers/SoWxWalkViewer.h"
#include "Inventor/Wx/SoWxCursor.h"
#include "Inventor/Wx/widgets/SoWxThumbWheel.h"
#include "Inventor/Wx/widgets/WheelEvents.h"

#include "sowxdefs.h"

#include <Inventor/SbLinear.h>
#include <Inventor/SbTime.h>
#include <Inventor/actions/SoGetBoundingBoxAction.h>
#include <Inventor/events/SoKeyboardEvent.h>
#include <Inventor/events/SoLocation2Event.h>
#include <Inventor/events/SoMouseButtonEvent.h>
#include <Inventor/nodes/SoCamera.h>

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <cmath>

// *************************************************************************

namespace {

    // walking: fractions of the size of the scene per second, for the
    // mouse at half a window from the anchor
    const float WALK_SPEED = 0.2f;
    // turning: radians per second, same distance
    const float TURN_SPEED = float(M_PI) / 2.0f;
    // the thumb wheels: fraction of the size of the scene per unit
    const float WHEEL_SPEED = 0.25f;

// The pimpl handlers below call the API through this macro, which is
// redefined after the class, next to PRIVATE (VW-03).
#define PUBLIC(obj) ((obj)->api)

} // namespace

class SoWxWalkViewerP : public wxEvtHandler {
public:
    explicit SoWxWalkViewerP(SoWxWalkViewer * api);

    enum Mode { IDLE, WALKING, PANNING, TILTING, WAITING_FOR_SEEK, WAITING_FOR_UP_PICK };

    SoWxWalkViewer * api;
    Mode mode;
    // positions in normalized window coordinates (0..1, y up)
    SbVec2f anchor;
    SbVec2f mouse;
    SbVec2f last;
    SbTime lastStep;
    float sceneSize;

    SoWxThumbWheel * heightWheel;
    float heightWheelVal;

    void setMode(Mode mode);
    void updateCursor(void);
    void updateSceneSize(void);
    SbVec2f normalized(const SbVec2s & position) const;
    SbVec3f walkDirection(const SoCamera * camera) const;

    void startWalking(void);
    void walk(double dt);
    void pan(const SbVec2f & delta);
    void tilt(const SbVec2f & delta);
    void moveUp(float delta);
    void dolly(float delta);
    void stop(void);

    // The events of the extra "Height" wheel are received by this pimpl
    // (a wxEvtHandler owned by the viewer): wx unbinds them automatically
    // when the viewer is deleted, even if the wheel stays in a parent of
    // the application (embedded viewer, VW-03).
    void heightWheelPressed(wxCommandEvent & event) {
        PUBLIC(this)->heightWheelStart();
        event.Skip();
    }
    void heightWheelReleased(wxCommandEvent & event) {
        PUBLIC(this)->heightWheelFinish();
        event.Skip();
    }
    void heightWheelMoved(wxCommandEvent & event) {
        const float * value = static_cast<float *>(event.GetClientData());
        if (value) PUBLIC(this)->heightWheelMotion(*value);
        event.Skip();
    }
};

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

SoWxWalkViewerP::SoWxWalkViewerP(SoWxWalkViewer * api)
        : api(api), mode(IDLE), anchor(0.5f, 0.5f), mouse(0.5f, 0.5f),
          last(0.5f, 0.5f), sceneSize(1.0f), heightWheel(NULL),
          heightWheelVal(0.0f) {
}

void
SoWxWalkViewerP::setMode(Mode newmode) {
    const Mode old = this->mode;
    if (old == newmode) return;
    const bool wasMoving = (old == WALKING || old == PANNING || old == TILTING);
    const bool moving = (newmode == WALKING || newmode == PANNING || newmode == TILTING);
    this->mode = newmode;
    if (moving && !wasMoving) PUBLIC(this)->interactiveCountInc();
    if (!moving && wasMoving) PUBLIC(this)->interactiveCountDec();
    this->updateCursor();
}

void
SoWxWalkViewerP::updateCursor(void) {
    if (!PUBLIC(this)->getGLWidget()) return;
    if (!PUBLIC(this)->isCursorEnabled()) {
        PUBLIC(this)->setComponentCursor(SoWxCursor::getBlankCursor());
        return;
    }
    switch (this->mode) {
        case WALKING: PUBLIC(this)->setComponentCursor(SoWxCursor(SoWxCursor::CROSSHAIR)); break;
        case PANNING: PUBLIC(this)->setComponentCursor(SoWxCursor::getPanCursor()); break;
        case TILTING: PUBLIC(this)->setComponentCursor(SoWxCursor::getRotateCursor()); break;
        case WAITING_FOR_SEEK: PUBLIC(this)->setComponentCursor(SoWxCursor(SoWxCursor::CROSSHAIR)); break;
        case WAITING_FOR_UP_PICK: PUBLIC(this)->setComponentCursor(SoWxCursor(SoWxCursor::UPARROW)); break;
        case IDLE:
        default: PUBLIC(this)->setComponentCursor(SoWxCursor(SoWxCursor::DEFAULT)); break;
    }
}

// The speeds follow the size of the scene: the diagonal of its bounding box.
void
SoWxWalkViewerP::updateSceneSize(void) {
    this->sceneSize = 1.0f;
    SoNode * root = PUBLIC(this)->getSceneGraph();
    if (root == NULL) return;
    SoGetBoundingBoxAction action(PUBLIC(this)->getViewportRegion());
    action.apply(root);
    const SbBox3f box = action.getBoundingBox();
    if (box.isEmpty()) return;
    const float size = (box.getMax() - box.getMin()).length();
    if (size > 0.0f) this->sceneSize = size;
}

SbVec2f
SoWxWalkViewerP::normalized(const SbVec2s & position) const {
    const SbVec2s size = PUBLIC(this)->getGLSize();
    return SbVec2f(size[0] > 0 ? float(position[0]) / size[0] : 0.5f,
                   size[1] > 0 ? float(position[1]) / size[1] : 0.5f);
}

// The direction of the camera on the walk plane (perpendicular to the up
// direction). Looking straight up or down: the "up" of the camera.
SbVec3f
SoWxWalkViewerP::walkDirection(const SoCamera * camera) const {
    const SbVec3f up = PUBLIC(this)->getUpDirection();
    SbVec3f dir;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, -1), dir);
    SbVec3f flat = dir - up * dir.dot(up);
    if (flat.length() < 1e-4f) {
        camera->orientation.getValue().multVec(SbVec3f(0, dir.dot(up) > 0 ? -1.0f : 1.0f, 0), dir);
        flat = dir - up * dir.dot(up);
    }
    if (flat.length() > 0.0f) flat.normalize();
    return flat;
}

void
SoWxWalkViewerP::startWalking(void) {
    this->updateSceneSize();
    this->lastStep = SbTime::getTimeOfDay();
    this->setMode(WALKING);
    PUBLIC(this)->scheduleRedraw();
}

// One step of the walk, dt seconds after the previous one.
void
SoWxWalkViewerP::walk(double dt) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL || dt <= 0.0) return;
    if (dt > 0.25) dt = 0.25;   // after a pause: no jump
    // half a window from the anchor: full speed
    const float forward = (this->mouse[1] - this->anchor[1]) * 2.0f;
    const float turn = (this->mouse[0] - this->anchor[0]) * 2.0f;
    if (turn != 0.0f) {
        camera->orientation = camera->orientation.getValue() *
            SbRotation(PUBLIC(this)->getUpDirection(), -turn * TURN_SPEED * float(dt));
    }
    if (forward != 0.0f) {
        camera->position = camera->position.getValue() +
            this->walkDirection(camera) * (forward * WALK_SPEED * this->sceneSize * float(dt));
    }
}

// Middle button: the scene follows the mouse, on the plane of the screen
// made of the up direction and of the side direction.
void
SoWxWalkViewerP::pan(const SbVec2f & delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    const float aspect = PUBLIC(this)->getGLAspectRatio();
    const SbViewVolume volume = camera->getViewVolume(aspect);
    SbVec3f dir;
    camera->orientation.getValue().multVec(SbVec3f(0, 0, -1), dir);
    const SbVec3f focal = camera->position.getValue() + dir * camera->focalDistance.getValue();
    // world size of the height of the window at the focal point
    const float height = volume.getWorldToScreenScale(focal, 1.0f);
    const SbVec3f up = PUBLIC(this)->getUpDirection();
    SbVec3f side = this->walkDirection(camera).cross(up);
    if (side.length() > 0.0f) side.normalize();
    camera->position = camera->position.getValue() -
        side * (delta[0] * height * aspect) - up * (delta[1] * height);
}

// Ctrl + middle button: look up and down, turn left and right.
void
SoWxWalkViewerP::tilt(const SbVec2f & delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    PUBLIC(this)->tiltCamera(-delta[1] * float(M_PI));
    camera->orientation = camera->orientation.getValue() *
        SbRotation(PUBLIC(this)->getUpDirection(), -delta[0] * float(M_PI));
}

void
SoWxWalkViewerP::moveUp(float delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    camera->position = camera->position.getValue() +
        PUBLIC(this)->getUpDirection() * (delta * WHEEL_SPEED * this->sceneSize);
}

void
SoWxWalkViewerP::dolly(float delta) {
    SoCamera * camera = PUBLIC(this)->getCamera();
    if (camera == NULL) return;
    camera->position = camera->position.getValue() +
        this->walkDirection(camera) * (delta * WHEEL_SPEED * this->sceneSize);
}

void
SoWxWalkViewerP::stop(void) {
    if (this->mode == WALKING || this->mode == PANNING || this->mode == TILTING)
        this->setMode(IDLE);
}

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxWalkViewer);

/*!
  Public constructor.
*/
SoWxWalkViewer::SoWxWalkViewer(wxWindow * parent, const char * name, SbBool embed,
                               SoWxFullViewer::BuildFlag flag, SoWxViewer::Type type)
        : inherited(parent, name, embed, flag, type, FALSE) {
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the viewers derived from SoWxWalkViewer.
*/
SoWxWalkViewer::SoWxWalkViewer(wxWindow * parent, const char * const name, SbBool embed,
                               SoWxFullViewer::BuildFlag flag, SoWxViewer::Type type,
                               SbBool build)
        : inherited(parent, name, embed, flag, type, FALSE) {
    this->constructor(build);
}

/*!
  Common code of the constructors.
*/
void
SoWxWalkViewer::constructor(SbBool build) {
    PRIVATE(this) = new SoWxWalkViewerP(this);
    this->setClassName("SoWxWalkViewer");
    this->setPopupMenuString("Walk Viewer");
    if (build) {
        wxWindow * viewer = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(viewer);
    }
}

/*!
  Destructor.
*/
SoWxWalkViewer::~SoWxWalkViewer() {
    delete PRIVATE(this);
}

// Documented in superclass.
void
SoWxWalkViewer::setViewing(SbBool enable) {
    if (!enable) PRIVATE(this)->stop();
    inherited::setViewing(enable);
}

// Documented in superclass.
void
SoWxWalkViewer::setCamera(SoCamera * camera) {
    PRIVATE(this)->stop();
    inherited::setCamera(camera);
}

// Documented in superclass.
void
SoWxWalkViewer::setCursorEnabled(SbBool enable) {
    inherited::setCursorEnabled(enable);
    PRIVATE(this)->updateCursor();
}

// Documented in superclass.
void
SoWxWalkViewer::setCameraType(SoType type) {
    PRIVATE(this)->stop();
    inherited::setCameraType(type);
}

// Documented in superclass.
void
SoWxWalkViewer::viewAll(void) {
    PRIVATE(this)->stop();
    inherited::viewAll();
}

// Documented in superclass.
void
SoWxWalkViewer::resetToHomePosition(void) {
    PRIVATE(this)->stop();
    inherited::resetToHomePosition();
}

// Documented in superclass.
const char *
SoWxWalkViewer::getDefaultWidgetName(void) const {
    return "SoWxWalkViewer";
}

// Documented in superclass.
const char *
SoWxWalkViewer::getDefaultTitle(void) const {
    return "Walk Viewer";
}

// Documented in superclass.
const char *
SoWxWalkViewer::getDefaultIconTitle(void) const {
    return "Walk Viewer";
}

/*!
  Walks, pans and tilts with the mouse (see the class description); the
  other events go to SoWxConstrainedViewer.
*/
SbBool
SoWxWalkViewer::processSoEvent(const SoEvent * const event) {
    // interact mode: the events go to the scene graph; seek mode: handled
    // by SoWxViewer
    if (!this->isViewing() || this->isSeekMode()) return inherited::processSoEvent(event);

    SoWxWalkViewerP * p = PRIVATE(this);

    if (event->isOfType(SoKeyboardEvent::getClassTypeId())) {
        const SoKeyboardEvent * ke = static_cast<const SoKeyboardEvent *>(event);
        if (ke->getKey() == SoKeyboardEvent::U && ke->getState() == SoButtonEvent::DOWN) {
            // to the up direction pick, or back (cancel)
            p->setMode(p->mode == SoWxWalkViewerP::WAITING_FOR_UP_PICK ?
                       SoWxWalkViewerP::IDLE : SoWxWalkViewerP::WAITING_FOR_UP_PICK);
            return TRUE;
        }
    }
    else if (event->isOfType(SoMouseButtonEvent::getClassTypeId())) {
        const SoMouseButtonEvent * me = static_cast<const SoMouseButtonEvent *>(event);
        const int button = me->getButton();
        const SbBool down = me->getState() == SoButtonEvent::DOWN;
        const SbVec2f pos = p->normalized(me->getPosition());

        if (p->mode == SoWxWalkViewerP::WAITING_FOR_UP_PICK) {
            if (button == SoMouseButtonEvent::BUTTON1 && down) {
                this->findUpDirection(me->getPosition());
                p->setMode(SoWxWalkViewerP::IDLE);
                return TRUE;
            }
        }
        else if (button == SoMouseButtonEvent::BUTTON1 || button == SoMouseButtonEvent::BUTTON3) {
            if (down) {
                p->anchor = p->mouse = p->last = pos;
                if (button == SoMouseButtonEvent::BUTTON3 && me->wasCtrlDown()) {
                    p->setMode(SoWxWalkViewerP::TILTING);
                } else if (button == SoMouseButtonEvent::BUTTON3 || me->wasCtrlDown()) {
                    p->updateSceneSize();
                    p->setMode(SoWxWalkViewerP::PANNING);
                } else {
                    p->startWalking();
                }
            } else {
                p->stop();
            }
            return TRUE;
        }
    }
    else if (event->isOfType(SoLocation2Event::getClassTypeId())) {
        const SoLocation2Event * le = static_cast<const SoLocation2Event *>(event);
        p->mouse = p->normalized(le->getPosition());
        const SbVec2f delta = p->mouse - p->last;
        switch (p->mode) {
            case SoWxWalkViewerP::WALKING:
                p->last = p->mouse;
                return TRUE;
            case SoWxWalkViewerP::PANNING:
                p->pan(delta);
                p->last = p->mouse;
                return TRUE;
            case SoWxWalkViewerP::TILTING:
                p->tilt(delta);
                p->last = p->mouse;
                return TRUE;
            default:
                break;
        }
    }
    return inherited::processSoEvent(event);
}

// Documented in superclass.
void
SoWxWalkViewer::setSeekMode(SbBool enable) {
    if (enable == this->isSeekMode()) return;
    PRIVATE(this)->stop();
    inherited::setSeekMode(enable);
    PRIVATE(this)->setMode(enable ? SoWxWalkViewerP::WAITING_FOR_SEEK : SoWxWalkViewerP::IDLE);
}

// While walking every frame moves the camera and asks for the next one.
/*!
  Moves the camera while walking (the speed depends on the time since the
  last frame), then renders.
*/
void
SoWxWalkViewer::actualRedraw(void) {
    SoWxWalkViewerP * p = PRIVATE(this);
    if (this->isViewing() && p->mode == SoWxWalkViewerP::WALKING) {
        const SbTime now = SbTime::getTimeOfDay();
        p->walk((now - p->lastStep).getValue());
        p->lastStep = now;
        inherited::actualRedraw();
        this->scheduleRedraw();
        return;
    }
    inherited::actualRedraw();
}

// "Dolly": forward and backward on the walk plane.
/*!
  The "Dolly" wheel is pressed: the scene size (the speeds) is computed
  once per drag, not on every motion event (VW-15).
*/
void
SoWxWalkViewer::rightWheelStart(void) {
    PRIVATE(this)->updateSceneSize();
    inherited::rightWheelStart();
}

/*!
  The "Dolly" wheel walks forward and backward on the walking plane.
*/
void
SoWxWalkViewer::rightWheelMotion(float value) {
    PRIVATE(this)->dolly(value - this->getRightWheelValue());
    inherited::rightWheelMotion(value);
}

/*!
  The left trim of SoWxFullViewer ("Tilt" wheel), with the "Height" wheel
  above it, as in SoXtWalkViewer.
*/
wxWindow *
SoWxWalkViewer::buildLeftTrim(wxWindow * parent) {
    wxWindow * trim = inherited::buildLeftTrim(parent);
    wxSizer * sizer = trim->GetSizer();

    SoWxThumbWheel * wheel = new SoWxThumbWheel(SoWxThumbWheel::Vertical, trim);
    wheel->SetName("height thumb wheel");
    wheel->SetToolTip("Height: move the eye up and down");
    wheel->setRangeBoundaryHandling(SoWxThumbWheel::ACCUMULATE);
    PRIVATE(this)->heightWheel = wheel;
    PRIVATE(this)->heightWheelVal = wheel->value();
    wxStaticText * label = new wxStaticText(trim, wxID_ANY, "H");
    label->SetName("height wheel label");
    label->SetToolTip("Height: move the eye up and down");
    sizer->Insert(0, label, 0, wxTOP | wxALIGN_CENTER_HORIZONTAL, 4);
    sizer->Insert(1, wheel, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 0);

    // The events are routed through the pimpl above (a wxEvtHandler owned
    // by the viewer): wx unbinds them when the viewer is deleted, even if
    // the trim and the wheel stay in a parent of the application
    // (embedded viewer, VW-03). The lambdas capturing `this` did not.
    wheel->Bind(SO_WX_MOUSE_WHEEL_PRESSED, &SoWxWalkViewerP::heightWheelPressed, PRIVATE(this));
    wheel->Bind(SO_WX_MOUSE_WHEEL_RELEASED, &SoWxWalkViewerP::heightWheelReleased, PRIVATE(this));
    wheel->Bind(SO_WX_MOUSE_WHEEL_MOVED, &SoWxWalkViewerP::heightWheelMoved, PRIVATE(this));
    trim->Fit();
    return trim;
}

/*!
  The "Height" wheel is pressed.
*/
void
SoWxWalkViewer::heightWheelStart(void) {
    PRIVATE(this)->updateSceneSize();
    this->interactiveCountInc();
}

/*!
  The "Height" wheel moved to \a value: the eye moves along the up
  direction.
*/
void
SoWxWalkViewer::heightWheelMotion(float value) {
    PRIVATE(this)->moveUp(value - PRIVATE(this)->heightWheelVal);
    PRIVATE(this)->heightWheelVal = value;
}

/*!
  The "Height" wheel is released.
*/
void
SoWxWalkViewer::heightWheelFinish(void) {
    this->interactiveCountDec();
}

/*!
  Returns the value of the "Height" wheel.
*/
float
SoWxWalkViewer::getHeightWheelValue(void) const {
    return PRIVATE(this)->heightWheelVal;
}

// Documented in superclass.
void
SoWxWalkViewer::afterRealizeHook(void) {
    PRIVATE(this)->updateCursor();
    inherited::afterRealizeHook();
}

#undef PRIVATE
#undef PUBLIC
