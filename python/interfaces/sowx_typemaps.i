/*
 * Typemaps bridging wxWidgets pointers to wxPython Phoenix objects.
 *
 * Phoenix publishes a C API for extensions (wx/include/wxPython/wxpy_api.h,
 * capsule "wx._wxPyAPI"). When it is importable, wxWindow* / wxEvent*
 * travel as real Phoenix objects in both directions; otherwise the typemaps
 * fall back to bare SWIG pointers, mirroring the shiboken fallback of pivy's
 * soqt.i. Without wxpy_api.h at build time (SOWX_HAVE_WXPY_API undefined)
 * only the bare SWIG pointer path is compiled.
 */

%{
#include <wx/wx.h>
#include <wx/object.h>

#ifdef SOWX_HAVE_WXPY_API
/* wxpy_api.h only needs sipSimpleWrapper as an opaque type; declaring it
   here avoids depending on the sip.h shipped with Phoenix. */
typedef struct _sipSimpleWrapper sipSimpleWrapper;
#include <wxPython/wxpy_api.h>

/* Returns the Phoenix API table, or NULL (error cleared) when wxPython is
   not importable. The table pointer is cached by wxPyGetAPIPtr(); a failed
   import is retried on the next call so that importing wx later works. */
static wxPyAPI * sowx_phoenix_api(void)
{
  wxPyAPI * api = wxPyGetAPIPtr();
  if (!api) PyErr_Clear();
  return api;
}

/* Wraps a wxObject in the most derived Phoenix class known to Phoenix.
   Phoenix reuses the existing Python object when the C++ pointer is already
   wrapped, so objects created from Python round-trip by identity. */
static PyObject * sowx_wrap_wxobject(wxObject * obj)
{
  if (!obj) Py_RETURN_NONE;
  if (!sowx_phoenix_api()) return NULL;
  for (const wxClassInfo * ci = obj->GetClassInfo(); ci; ci = ci->GetBaseClass1()) {
    PyObject * res = wxPyConstructObject(obj, ci->GetClassName(), false);
    if (res) return res;
    PyErr_Clear();
  }
  return NULL;
}

/* Extracts a C++ pointer of class `cls` from a Phoenix object. Returns false
   (no Python error set) when `input` is not a Phoenix instance of `cls`. */
static bool sowx_unwrap_wxobject(PyObject * input, const char * cls, void ** out)
{
  if (!sowx_phoenix_api()) return false;
  if (!wxPyWrappedPtr_TypeCheck(input, cls)) { PyErr_Clear(); return false; }
  if (!wxPyConvertWrappedPtr(input, out, cls)) { PyErr_Clear(); return false; }
  return true;
}
#else
static PyObject * sowx_wrap_wxobject(wxObject * obj)
{
  if (!obj) Py_RETURN_NONE;
  return NULL;
}
static bool sowx_unwrap_wxobject(PyObject *, const char *, void **) { return false; }
#endif
%}

/* TYPE * and const TYPE * accept a Phoenix instance, a bare SWIG pointer or
   None, and are returned as Phoenix instances. TYPE & (events passed to
   SoWx) accepts the same, except None. */
%define SOWX_PHOENIX_TYPEMAPS(TYPE)
%typemap(in) TYPE *, const TYPE * {
  if ($input == Py_None) {
    $1 = NULL;
  } else if (!sowx_unwrap_wxobject($input, #TYPE, (void **)&$1)) {
    if (SWIG_ConvertPtr($input, (void **)&$1, $descriptor(TYPE *), 0) == -1) {
      SWIG_exception_fail(SWIG_TypeError, "expected a wx." #TYPE " instance (wxPython Phoenix)");
    }
  }
}

%typemap(in) TYPE & {
  if (!sowx_unwrap_wxobject($input, #TYPE, (void **)&$1) &&
      (SWIG_ConvertPtr($input, (void **)&$1, $descriptor(TYPE *), 0) == -1 || !$1)) {
    SWIG_exception_fail(SWIG_TypeError, "expected a wx." #TYPE " instance (wxPython Phoenix)");
  }
}

%typemap(typecheck, precedence=SWIG_TYPECHECK_POINTER) TYPE *, const TYPE * {
  void * ptr = NULL;
  $1 = ($input == Py_None) ||
       sowx_unwrap_wxobject($input, #TYPE, &ptr) ||
       SWIG_IsOK(SWIG_ConvertPtr($input, &ptr, $descriptor(TYPE *), 0));
}

%typemap(typecheck, precedence=SWIG_TYPECHECK_POINTER) TYPE & {
  void * ptr = NULL;
  $1 = sowx_unwrap_wxobject($input, #TYPE, &ptr) ||
       SWIG_IsOK(SWIG_ConvertPtr($input, &ptr, $descriptor(TYPE *), 0));
}

%typemap(out) TYPE *, const TYPE * {
  $result = sowx_wrap_wxobject((wxObject *)$1);
  if (!$result) $result = SWIG_NewPointerObj((void *)$1, $descriptor(TYPE *), 0);
}
%enddef
