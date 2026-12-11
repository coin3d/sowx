// Test module: wxWindow* <-> wxPython Phoenix round trip through the
// typemaps of pivy.gui.sowx (python_spike_wx).
%module wx_bridge

%begin %{
#define PY_SSIZE_T_CLEAN
%}

%include sowx_typemaps.i

class wxWindow;
SOWX_PHOENIX_TYPEMAPS(wxWindow)

%{
static wxWindow * kept_window = NULL;

static void set_title(wxWindow * w, const char * title) { w->SetLabel(wxString::FromUTF8(title)); }
static void keep(wxWindow * w) { kept_window = w; }
static wxWindow * kept(void) { return kept_window; }
/* A child created on the C++ side, never seen by Python before. */
static wxWindow * make_child(wxWindow * parent) { return new wxPanel(parent); }
%}

void set_title(wxWindow * w, const char * title);
void keep(wxWindow * w);
wxWindow * kept(void);
wxWindow * make_child(wxWindow * parent);
