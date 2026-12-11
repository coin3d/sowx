// Test module: a SWIG extension sharing the Coin types with the installed
// pivy.coin through %import coin.i, as pivy.gui.sowx does (python_spike_coin).
%module coin_share

%begin %{
#define PY_SSIZE_T_CLEAN
%}

%{
#include "coin_header_includes.h"

/* pivy's FILE* typemaps (pulled in by %import coin.i) reference this object;
   same workaround as pivy's soqt.i. */
static PyObject * PyIOBase_TypeObj = NULL;
static int init_file_emulator(void)
{
  PyObject * io = PyImport_ImportModule("_io");
  if (!io) return -1;
  PyIOBase_TypeObj = PyObject_GetAttrString(io, "_IOBase");
  Py_DECREF(io);
  return PyIOBase_TypeObj ? 0 : -1;
}

static SoNode * touch(SoNode * node) { return node; }
static int refcount(SoNode * node) { return node ? node->getRefCount() : -1; }
static const char * type_name(SoNode * node) { return node->getTypeId().getName().getString(); }
%}

%init %{
if (init_file_emulator() < 0) return NULL;
%}

%include pivy_common_typemaps.i
%import coin.i

SoNode * touch(SoNode * node);
int refcount(SoNode * node);
const char * type_name(SoNode * node);
