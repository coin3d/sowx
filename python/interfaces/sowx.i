/*
 * pivy.gui.sowx: Python binding of SoWx, shaped like pivy's pivy.gui.soqt.
 *
 * - Coin types are shared with the installed pivy.coin (%import coin.i):
 *   nodes created with pivy.coin pass to SoWx without conversion.
 * - wxWindow* / wxEvent& travel as wxPython Phoenix objects
 *   (sowx_typemaps.i).
 * - Callbacks take Python callables; they run with the GIL acquired, so
 *   they work both under SoWx.mainLoop() (which releases the GIL) and
 *   under the wx.App.MainLoop() of the host application.
 */

%define SOWX_MODULE_DOCSTRING
"The sowx module is a wrapper for the SoWx library. wxWidgets objects are
exchanged as wxPython (Phoenix) objects; without wxPython it falls back to
regular SWIG pointers."
%enddef

%module(package="pivy.gui", docstring=SOWX_MODULE_DOCSTRING) sowx

%begin %{
#define PY_SSIZE_T_CLEAN
%}

%{
#if defined(_WIN32) || defined(__WIN32__)
#include <windows.h>
#undef max
#undef ERROR
#undef DELETE
#undef ANY
#endif

#include "coin_header_includes.h"

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxObject.h>
#include <Inventor/Wx/SoWxComponent.h>
#include <Inventor/Wx/SoWxCursor.h>
#include <Inventor/Wx/SoWxGLWidget.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/Wx/viewers/SoWxViewer.h>
#include <Inventor/Wx/viewers/SoWxFullViewer.h>
#include <Inventor/Wx/viewers/SoWxConstrainedViewer.h>
#include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
#include <Inventor/Wx/viewers/SoWxPlaneViewer.h>
#include <Inventor/Wx/viewers/SoWxFlyViewer.h>
#include <Inventor/Wx/viewers/SoWxWalkViewer.h>
#include <Inventor/Wx/editors/SoWxColorEditor.h>
#include <Inventor/Wx/editors/SoWxMaterialEditor.h>
#include <Inventor/Wx/SoWxDirectionalLightEditor.h>
#include <Inventor/Wx/SoWxMaterialList.h>
#include <Inventor/Wx/SoWxGraphEditor.h>
#include <Inventor/Wx/SoWxPrintDialog.h>
#include <Inventor/Wx/SoWxClipboard.h>
#include <Inventor/Wx/SoWxSlider.h>
#include <Inventor/Wx/SoWxSliderSetBase.h>
#include <Inventor/Wx/SoWxSliderSet.h>
#include <Inventor/Wx/SoWxLightSliderSet.h>
#include <Inventor/Wx/SoWxMaterialSliderSet.h>
#include <Inventor/Wx/SoWxTransformSliderSet.h>
#include <Inventor/Wx/devices/SoWxDevice.h>
#include <Inventor/Wx/devices/SoWxMouse.h>
#include <Inventor/Wx/devices/SoWxKeyboard.h>
#include <Inventor/Wx/devices/SoWxInputFocus.h>

#include <vector>

/* pivy's FILE* typemaps (pulled in by %import coin.i) reference this
   object; same workaround as pivy's soqt.i. */
static PyObject * PyIOBase_TypeObj = NULL;

static int init_file_emulator(void)
{
  PyObject * io = PyImport_ImportModule("_io");
  if (!io) return -1;
  PyIOBase_TypeObj = PyObject_GetAttrString(io, "_IOBase");
  Py_DECREF(io);
  return PyIOBase_TypeObj ? 0 : -1;
}
%}

%init %{
if (init_file_emulator() < 0) return NULL;
%}

/* the typemaps common to all pivy modules, then the Coin types */
%include pivy_common_typemaps.i
%import coin.i

%include sowx_typemaps.i
SOWX_PHOENIX_TYPEMAPS(wxWindow)
SOWX_PHOENIX_TYPEMAPS(wxEvent)

/* ------------------------------------------------------------------------
 * Python callbacks
 *
 * A registered callback is a (callable, user) tuple, passed to SoWx as the
 * closure of a C trampoline. The registry owns one reference per tuple and
 * finds it again for the remove*() calls. Single slot callbacks
 * (set*Callback) replace the tuple of the previous call.
 * --------------------------------------------------------------------- */

%{
namespace {
struct SoWxPyCallback {
  const void * owner;
  const char * kind;
  PyObject * closure;
};
std::vector<SoWxPyCallback> sowx_callbacks;
}

static PyObject *
sowx_cb_add(const void * owner, const char * kind, PyObject * func, PyObject * user)
{
  PyObject * closure = Py_BuildValue("(OO)", func, user ? user : Py_None);
  if (closure) {
    SoWxPyCallback entry = { owner, kind, closure };
    sowx_callbacks.push_back(entry);
  }
  return closure;
}

/* Removes the matching entry from the registry and returns its tuple (new
   reference; the caller unregisters it from SoWx, then releases it), or
   NULL when nothing matches. */
static PyObject *
sowx_cb_take(const void * owner, const char * kind, PyObject * func, PyObject * user)
{
  if (!user) user = Py_None;
  for (std::vector<SoWxPyCallback>::iterator it = sowx_callbacks.begin();
       it != sowx_callbacks.end(); ++it) {
    if (it->owner != owner || strcmp(it->kind, kind) != 0) continue;
    PyObject * f = PyTuple_GET_ITEM(it->closure, 0);
    PyObject * u = PyTuple_GET_ITEM(it->closure, 1);
    if (PyObject_RichCompareBool(f, func, Py_EQ) == 1 &&
        PyObject_RichCompareBool(u, user, Py_EQ) == 1) {
      PyObject * closure = it->closure;
      sowx_callbacks.erase(it);
      return closure;
    }
  }
  PyErr_Clear();
  return NULL;
}

/* Single slot callbacks: drops the previous tuple of (owner, kind) and
   registers the new one; func == None only clears. */
static PyObject *
sowx_cb_set(const void * owner, const char * kind, PyObject * func, PyObject * user)
{
  for (std::vector<SoWxPyCallback>::iterator it = sowx_callbacks.begin();
       it != sowx_callbacks.end(); ++it) {
    if (it->owner == owner && strcmp(it->kind, kind) == 0) {
      Py_DECREF(it->closure);
      sowx_callbacks.erase(it);
      break;
    }
  }
  if (func == Py_None) return NULL;
  return sowx_cb_add(owner, kind, func, user);
}

/* Calls closure[0](closure[1], *args) with the GIL; steals `args` (a tuple
   or NULL on a failed build). Returns the new reference of the result, or
   NULL after printing the Python error. */
static PyObject *
sowx_cb_call(void * closure, PyObject * args)
{
  if (!args) { PyErr_Print(); return NULL; }
  PyObject * func = PyTuple_GET_ITEM((PyObject *)closure, 0);
  PyObject * user = PyTuple_GET_ITEM((PyObject *)closure, 1);
  Py_ssize_t n = PyTuple_GET_SIZE(args);
  PyObject * full = PyTuple_New(n + 1);
  Py_INCREF(user);
  PyTuple_SET_ITEM(full, 0, user);
  for (Py_ssize_t i = 0; i < n; ++i) {
    PyObject * item = PyTuple_GET_ITEM(args, i);
    Py_INCREF(item);
    PyTuple_SET_ITEM(full, i + 1, item);
  }
  Py_DECREF(args);
  PyObject * result = PyObject_Call(func, full, NULL);
  Py_DECREF(full);
  if (!result) PyErr_Print();
  return result;
}

/* Wraps a pointer into its SWIG proxy, looked up by type name: the Coin
   types live in the type table shared with pivy.coin. */
static PyObject *
sowx_ptr(const void * ptr, const char * type, int own = 0)
{
  if (!ptr) Py_RETURN_NONE;
  swig_type_info * ti = SWIG_TypeQuery(type);
  if (!ti) { PyErr_Format(PyExc_TypeError, "unknown SWIG type %s", type); return NULL; }
  return SWIG_NewPointerObj(const_cast<void *>(ptr), ti, own);
}

static PyObject *
sowx_event(wxEvent & event)
{
  PyObject * obj = sowx_wrap_wxobject(&event);
  return obj ? obj : sowx_ptr(&event, "wxEvent *");
}

#define SOWX_GIL_BEGIN PyGILState_STATE sowx_gil = PyGILState_Ensure()
#define SOWX_GIL_END PyGILState_Release(sowx_gil)

/* trampolines, one per C callback signature */

static SbBool
sowx_renderarea_event_cb(void * closure, wxEvent & event)
{
  SOWX_GIL_BEGIN;
  SbBool handled = FALSE;
  PyObject * ev = sowx_event(event);
  PyObject * result = ev ? sowx_cb_call(closure, Py_BuildValue("(N)", ev)) : NULL;
  if (!ev) PyErr_Print();
  if (result) {
    handled = PyObject_IsTrue(result) == 1;
    Py_DECREF(result);
  }
  SOWX_GIL_END;
  return handled;
}

static void
sowx_component_cb(void * closure, SoWxComponent * component)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(component, "SoWxComponent *"))));
  SOWX_GIL_END;
}

static void
sowx_viewer_cb(void * closure, SoWxViewer * viewer)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(viewer, "SoWxViewer *"))));
  SOWX_GIL_END;
}

static void
sowx_color_cb(void * closure, const SbColor * color)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(new SbColor(*color), "SbColor *", SWIG_POINTER_OWN))));
  SOWX_GIL_END;
}

static void
sowx_material_cb(void * closure, const SoMaterial * material)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(material, "SoMaterial *"))));
  SOWX_GIL_END;
}

static void
sowx_light_cb(void * closure, const SoDirectionalLight * light)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(light, "SoDirectionalLight *"))));
  SOWX_GIL_END;
}

static void
sowx_slider_cb(void * closure, const char * title, float value)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(sf)", title ? title : "", value)));
  SOWX_GIL_END;
}

static void
sowx_printdialog_cb(void * closure, SoWxPrintDialog * dialog)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(dialog, "SoWxPrintDialog *"))));
  SOWX_GIL_END;
}

/* The paste callback runs once: its tuple is released here. */
static void
sowx_paste_cb(void * closure, SoPathList * paths)
{
  SOWX_GIL_BEGIN;
  Py_XDECREF(sowx_cb_call(closure, Py_BuildValue("(N)", sowx_ptr(paths, "SoPathList *"))));
  Py_DECREF((PyObject *)closure);
  SOWX_GIL_END;
}
%}

%typemap(in) PyObject * pyfunc {
  if (!PyCallable_Check($input)) {
    SWIG_exception_fail(SWIG_TypeError, "need a callable object");
  }
  $1 = $input;
}
%typemap(typecheck) PyObject * pyfunc {
  $1 = PyCallable_Check($input) ? 1 : 0;
}
/* single slot setters also accept None, to clear the callback */
%typemap(in) PyObject * pyfunc_or_none {
  if ($input != Py_None && !PyCallable_Check($input)) {
    SWIG_exception_fail(SWIG_TypeError, "need a callable object or None");
  }
  $1 = $input;
}

/* ------------------------------------------------------------------------
 * SoWx: initialization and main loop
 * --------------------------------------------------------------------- */

%{
static bool sowx_initialized = false;

/* Components created before SoWx.init() initialize SoWx on the running
   wx.App, as SoWx.init(top window) would. */
static void
sowx_autoinit(void)
{
  if (sowx_initialized) return;
  sowx_initialized = true;
  SoWx::init(wxTheApp ? wxTheApp->GetTopWindow() : (wxWindow *)NULL);
}

/* argv for SoWx::init(argc, argv, ...): wxWidgets keeps the pointers, so
   the strings live until the process ends. */
static char **
sowx_argv_from_list(PyObject * list, int * argc)
{
  Py_ssize_t n = PySequence_Size(list);
  if (n < 0) return NULL;
  char ** argv = new char *[n + 1];
  for (Py_ssize_t i = 0; i < n; ++i) {
    PyObject * item = PySequence_GetItem(list, i);
    const char * s = item ? PyUnicode_AsUTF8(item) : NULL;
    if (!s) {
      Py_XDECREF(item);
      for (Py_ssize_t j = 0; j < i; ++j) delete[] argv[j];
      delete[] argv;
      PyErr_SetString(PyExc_TypeError, "argv must be a sequence of str");
      return NULL;
    }
    argv[i] = new char[strlen(s) + 1];
    strcpy(argv[i], s);
    Py_DECREF(item);
  }
  argv[n] = NULL;
  *argc = (int)n;
  return argv;
}
%}

%typemap(in) (int & argc, char ** argv) (int tmpargc) {
  $2 = sowx_argv_from_list($input, &tmpargc);
  if (!$2) SWIG_fail;
  $1 = &tmpargc;
}
%typemap(typecheck, precedence=SWIG_TYPECHECK_STRING_ARRAY) (int & argc, char ** argv) {
  $1 = PySequence_Check($input) && !PyUnicode_Check($input);
}

%exception SoWx::init {
  $action
  sowx_initialized = true;
}

/* the event loop runs without the GIL: the callbacks take it back */
%exception SoWx::mainLoop {
  Py_BEGIN_ALLOW_THREADS
  $action
  Py_END_ALLOW_THREADS
}

%define SOWX_AUTOINIT(CLASS)
%exception CLASS::CLASS {
  sowx_autoinit();
  $action
}
%enddef

SOWX_AUTOINIT(SoWxRenderArea)
SOWX_AUTOINIT(SoWxExaminerViewer)
SOWX_AUTOINIT(SoWxPlaneViewer)
SOWX_AUTOINIT(SoWxFlyViewer)
SOWX_AUTOINIT(SoWxWalkViewer)
SOWX_AUTOINIT(SoWxColorEditor)
SOWX_AUTOINIT(SoWxMaterialEditor)
SOWX_AUTOINIT(SoWxDirectionalLightEditor)
SOWX_AUTOINIT(SoWxMaterialList)
SOWX_AUTOINIT(SoWxGraphEditor)
SOWX_AUTOINIT(SoWxPrintDialog)
SOWX_AUTOINIT(SoWxClipboard)
SOWX_AUTOINIT(SoWxSlider)
SOWX_AUTOINIT(SoWxLightSliderSet)
SOWX_AUTOINIT(SoWxMaterialSliderSet)
SOWX_AUTOINIT(SoWxTransformSliderSet)
SOWX_AUTOINIT(SoWxMouse)
SOWX_AUTOINIT(SoWxKeyboard)
SOWX_AUTOINIT(SoWxInputFocus)

/* C function pointer arguments: replaced by the Python versions below */
%ignore SoWx::setFatalErrorHandler;
%ignore SoWx::getVersionInfo;
%ignore SoWx::lockGL;
%ignore SoWx::unlockGL;
%ignore SoWxComponent::setWindowCloseCallback;
%ignore SoWxRenderArea::setEventCallback;
%ignore SoWxViewer::addStartCallback;
%ignore SoWxViewer::addFinishCallback;
%ignore SoWxViewer::removeStartCallback;
%ignore SoWxViewer::removeFinishCallback;
%ignore SoWxColorEditor::addColorChangedCallback;
%ignore SoWxColorEditor::removeColorChangedCallback;
%ignore SoWxMaterialEditor::addMaterialChangedCallback;
%ignore SoWxMaterialEditor::removeMaterialChangedCallback;
%ignore SoWxDirectionalLightEditor::addLightChangedCallback;
%ignore SoWxDirectionalLightEditor::removeLightChangedCallback;
%ignore SoWxMaterialList::addCallback;
%ignore SoWxMaterialList::removeCallback;
%ignore SoWxSlider::addCallback;
%ignore SoWxSlider::removeCallback;
%ignore SoWxPrintDialog::setBeforePrintCallback;
%ignore SoWxPrintDialog::setAfterPrintCallback;
%ignore SoWxClipboard::paste;
%ignore SoWxClipboard::addPasteInterest;
%ignore SoWxClipboard::copy(const char *, void *, size_t);
%ignore SoWxClipboard::convertData;
/* the devices get their events from the GL area of the render area:
   enable()/disable() of the event handlers are empty in SoWx */
%ignore SoWxDevice::enable;
%ignore SoWxMouse::enable;
%ignore SoWxKeyboard::enable;
%ignore SoWxInputFocus::enable;
%ignore SoWxDevice::disable;
%ignore SoWxMouse::disable;
%ignore SoWxKeyboard::disable;
%ignore SoWxInputFocus::disable;
/* returns a reference to a struct holding raw bitmaps */
%ignore SoWxCursor::getCustomCursor;
%ignore SoWxCursor::SoWxCursor(const CustomCursor *);
%ignore SoWxCursor::operator=;
/* out parameters: Python versions below */
%ignore SoWxGLWidget::getPointSizeLimits;
%ignore SoWxGLWidget::getLineWidthLimits;
%ignore SoWxRenderArea::getAntialiasing;
%ignore SoWxRenderArea::setColorMap;
%ignore SoWxRenderArea::setOverlayColorMap;
%ignore SoWxSlider::getRange;
%ignore SoWxSliderSetBase::getLayoutSize;
/* the Python versions are named py_* in C++ (the %ignore above matches
   the C++ names) and exposed under the original names */
%rename(getVersionInfo) SoWx::py_getVersionInfo;
%rename(setWindowCloseCallback) SoWxComponent::py_setWindowCloseCallback;
%rename(getPointSizeLimits) SoWxGLWidget::py_getPointSizeLimits;
%rename(getLineWidthLimits) SoWxGLWidget::py_getLineWidthLimits;
%rename(setEventCallback) SoWxRenderArea::py_setEventCallback;
%rename(getAntialiasing) SoWxRenderArea::py_getAntialiasing;
%rename(addStartCallback) SoWxViewer::py_addStartCallback;
%rename(addFinishCallback) SoWxViewer::py_addFinishCallback;
%rename(removeStartCallback) SoWxViewer::py_removeStartCallback;
%rename(removeFinishCallback) SoWxViewer::py_removeFinishCallback;
%rename(addColorChangedCallback) SoWxColorEditor::py_addColorChangedCallback;
%rename(removeColorChangedCallback) SoWxColorEditor::py_removeColorChangedCallback;
%rename(addMaterialChangedCallback) SoWxMaterialEditor::py_addMaterialChangedCallback;
%rename(removeMaterialChangedCallback) SoWxMaterialEditor::py_removeMaterialChangedCallback;
%rename(addLightChangedCallback) SoWxDirectionalLightEditor::py_addLightChangedCallback;
%rename(removeLightChangedCallback) SoWxDirectionalLightEditor::py_removeLightChangedCallback;
%rename(addCallback) SoWxMaterialList::py_addCallback;
%rename(removeCallback) SoWxMaterialList::py_removeCallback;
%rename(addCallback) SoWxSlider::py_addCallback;
%rename(removeCallback) SoWxSlider::py_removeCallback;
%rename(getRange) SoWxSlider::py_getRange;
%rename(getLayoutSize) SoWxSliderSetBase::py_getLayoutSize;
%rename(setBeforePrintCallback) SoWxPrintDialog::py_setBeforePrintCallback;
%rename(setAfterPrintCallback) SoWxPrintDialog::py_setAfterPrintCallback;
%rename(paste) SoWxClipboard::py_paste;

/* the clipboard MIME type constant is exposed read-only by SWIG anyway */
%immutable SoWxClipboard::INVENTOR_DATA_TYPE;

%include Inventor/Wx/SoWxBasic.h
%include Inventor/Wx/SoWxObject.h
%include Inventor/Wx/SoWx.h
%include Inventor/Wx/SoWxCursor.h
%include Inventor/Wx/SoWxComponent.h
%include Inventor/Wx/SoWxGLWidget.h
%include Inventor/Wx/SoWxRenderArea.h
%include Inventor/Wx/viewers/SoWxViewer.h
%include Inventor/Wx/viewers/SoWxFullViewer.h
%include Inventor/Wx/viewers/SoWxConstrainedViewer.h
%include Inventor/Wx/viewers/SoWxExaminerViewer.h
%include Inventor/Wx/viewers/SoWxPlaneViewer.h
%include Inventor/Wx/viewers/SoWxFlyViewer.h
%include Inventor/Wx/viewers/SoWxWalkViewer.h
%include Inventor/Wx/editors/SoWxColorEditor.h
%include Inventor/Wx/editors/SoWxMaterialEditor.h
%include Inventor/Wx/SoWxDirectionalLightEditor.h
%include Inventor/Wx/SoWxMaterialList.h
%include Inventor/Wx/SoWxGraphEditor.h
%include Inventor/Wx/SoWxPrintDialog.h
%include Inventor/Wx/SoWxClipboard.h
%include Inventor/Wx/SoWxSlider.h
%include Inventor/Wx/SoWxSliderSetBase.h
%include Inventor/Wx/SoWxSliderSet.h
%include Inventor/Wx/SoWxLightSliderSet.h
%include Inventor/Wx/SoWxMaterialSliderSet.h
%include Inventor/Wx/SoWxTransformSliderSet.h
%include Inventor/Wx/devices/SoWxDevice.h
%include Inventor/Wx/devices/SoWxMouse.h
%include Inventor/Wx/devices/SoWxKeyboard.h
%include Inventor/Wx/devices/SoWxInputFocus.h

/* ------------------------------------------------------------------------
 * Python versions of the callback and out-parameter methods
 * --------------------------------------------------------------------- */

%extend SoWx {
  /* (major, minor, micro) */
  static PyObject * py_getVersionInfo(void) {
    int major = 0, minor = 0, micro = 0;
    SoWx::getVersionInfo(&major, &minor, &micro);
    return Py_BuildValue("(iii)", major, minor, micro);
  }
}

%extend SoWxComponent {
  /* func(user, component) when the window of the component is closed */
  void py_setWindowCloseCallback(PyObject * pyfunc_or_none, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_set($self, "close", pyfunc_or_none, user);
    $self->setWindowCloseCallback(closure ? sowx_component_cb : NULL, closure);
  }
}

%extend SoWxGLWidget {
  /* ((min, max), granularity) */
  PyObject * py_getPointSizeLimits(void) {
    SbVec2f range; float granularity = 0.0f;
    $self->getPointSizeLimits(range, granularity);
    return Py_BuildValue("((ff)f)", range[0], range[1], granularity);
  }
  PyObject * py_getLineWidthLimits(void) {
    SbVec2f range; float granularity = 0.0f;
    $self->getLineWidthLimits(range, granularity);
    return Py_BuildValue("((ff)f)", range[0], range[1], granularity);
  }
}

%extend SoWxRenderArea {
  /* func(user, event) -> bool for every wx event of the GL widget, before
     SoWx handles it; a true result means the event was handled. */
  void py_setEventCallback(PyObject * pyfunc_or_none, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_set($self, "event", pyfunc_or_none, user);
    $self->setEventCallback(closure ? sowx_renderarea_event_cb : NULL, closure);
  }
  /* (smoothing, numPasses) */
  PyObject * py_getAntialiasing(void) {
    SbBool smoothing = FALSE; int passes = 0;
    $self->getAntialiasing(smoothing, passes);
    return Py_BuildValue("(Oi)", smoothing ? Py_True : Py_False, passes);
  }
}

%extend SoWxViewer {
  /* func(user, viewer) at the start / end of an interaction */
  void py_addStartCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "start", pyfunc, user);
    if (closure) $self->addStartCallback(sowx_viewer_cb, closure);
  }
  void py_addFinishCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "finish", pyfunc, user);
    if (closure) $self->addFinishCallback(sowx_viewer_cb, closure);
  }
  void py_removeStartCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "start", pyfunc, user);
    if (closure) { $self->removeStartCallback(sowx_viewer_cb, closure); Py_DECREF(closure); }
  }
  void py_removeFinishCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "finish", pyfunc, user);
    if (closure) { $self->removeFinishCallback(sowx_viewer_cb, closure); Py_DECREF(closure); }
  }
}

%extend SoWxColorEditor {
  /* func(user, SbColor) */
  void py_addColorChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "color", pyfunc, user);
    if (closure) $self->addColorChangedCallback(sowx_color_cb, closure);
  }
  void py_removeColorChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "color", pyfunc, user);
    if (closure) { $self->removeColorChangedCallback(sowx_color_cb, closure); Py_DECREF(closure); }
  }
}

%extend SoWxMaterialEditor {
  /* func(user, SoMaterial) */
  void py_addMaterialChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "material", pyfunc, user);
    if (closure) $self->addMaterialChangedCallback(sowx_material_cb, closure);
  }
  void py_removeMaterialChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "material", pyfunc, user);
    if (closure) { $self->removeMaterialChangedCallback(sowx_material_cb, closure); Py_DECREF(closure); }
  }
}

%extend SoWxDirectionalLightEditor {
  /* func(user, SoDirectionalLight) */
  void py_addLightChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "light", pyfunc, user);
    if (closure) $self->addLightChangedCallback(sowx_light_cb, closure);
  }
  void py_removeLightChangedCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "light", pyfunc, user);
    if (closure) { $self->removeLightChangedCallback(sowx_light_cb, closure); Py_DECREF(closure); }
  }
}

%extend SoWxMaterialList {
  /* func(user, SoMaterial) when a material of the list is selected */
  void py_addCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "select", pyfunc, user);
    if (closure) $self->addCallback(sowx_material_cb, closure);
  }
  void py_removeCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "select", pyfunc, user);
    if (closure) { $self->removeCallback(sowx_material_cb, closure); Py_DECREF(closure); }
  }
}

%extend SoWxSlider {
  /* func(user, title, value) */
  void py_addCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_add($self, "slider", pyfunc, user);
    if (closure) $self->addCallback(sowx_slider_cb, closure);
  }
  void py_removeCallback(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_take($self, "slider", pyfunc, user);
    if (closure) { $self->removeCallback(sowx_slider_cb, closure); Py_DECREF(closure); }
  }
  /* (minimum, maximum) */
  PyObject * py_getRange(void) const {
    float minimum = 0.0f, maximum = 0.0f;
    $self->getRange(minimum, maximum);
    return Py_BuildValue("(ff)", minimum, maximum);
  }
}

%extend SoWxSliderSetBase {
  /* (width, height) */
  PyObject * py_getLayoutSize(void) {
    int width = 0, height = 0;
    $self->getLayoutSize(width, height);
    return Py_BuildValue("(ii)", width, height);
  }
}

%extend SoWxPrintDialog {
  /* SWIG names print() _print() (a Python 2 keyword): also as print() */
  %pythoncode %{
    print = _print
  %}
  /* func(user, dialog) */
  void py_setBeforePrintCallback(PyObject * pyfunc_or_none, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_set($self, "before", pyfunc_or_none, user);
    $self->setBeforePrintCallback(closure ? sowx_printdialog_cb : NULL, closure);
  }
  void py_setAfterPrintCallback(PyObject * pyfunc_or_none, PyObject * user = NULL) {
    PyObject * closure = sowx_cb_set($self, "after", pyfunc_or_none, user);
    $self->setAfterPrintCallback(closure ? sowx_printdialog_cb : NULL, closure);
  }
}

%extend SoWxClipboard {
  /* func(user, SoPathList), called once with the pasted data */
  void py_paste(PyObject * pyfunc, PyObject * user = NULL) {
    PyObject * closure = Py_BuildValue("(OO)", pyfunc, user ? user : Py_None);
    if (closure) $self->paste(sowx_paste_cb, closure);
  }
}
