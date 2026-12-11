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
  \class SoWxPrintDialog Inventor/Wx/SoWxPrintDialog.h
  \brief The SoWxPrintDialog class is a dialog to print a scene, on a
  printer or to a file.
  \ingroup components

  The API of SoXtPrintDialog of SGI Open Inventor. The dialog renders the
  scene off screen (SoOffscreenRenderer) at the print size times the
  resolution, then:
  - to a printer: shows the print dialog of the system and prints the image
    at its size on the page (smaller if it does not fit), in the chosen
    orientation;
  - to a file: .ps and .eps give PostScript (the image at its size in
    inches; .ps half an inch from the corner of the page), any other
    extension an image of that format (.png, .jpg, .bmp, .tif...).

  The scene is a node or a path (setSceneGraph()). The scene graph of a
  viewer holds no camera, the viewer adds it: when the scene has none, the
  dialog adds a camera that shows all of it and a directional light.
  The before-print callback is the place to set the scene, as SceneViewer
  of SGI does; the after-print callback is invoked also when printing
  failed. SoOffscreenRenderer renders with the GL of a SoWx window on
  screen (see SoWxOffscreen): show a viewer or a render area first.

  The controls: printer or file, the file name and Browse, the
  orientation, width and height in inches, the resolution in dots per
  inch, Print and Close. getPrintSize(), setResolution(),
  setPrintToFile(), setFileName(), setLandscape(), print() and their get
  functions are SoWx extensions, to set the dialog and print from the
  program. Its title is "Print Dialog".

  Here is a simple, self-contained example (test-code/docexamples/printdialog.cpp):

  \code
  // SoWxPrintDialog: writes the scene to a file with print(), then shows the
  // dialog to print it again (on a printer, or to another file).

  #include <Inventor/Wx/SoWx.h>
  #include <Inventor/Wx/SoWxPrintDialog.h>
  #include <Inventor/Wx/viewers/SoWxExaminerViewer.h>
  #include <Inventor/nodes/SoCone.h>
  #include <Inventor/nodes/SoSeparator.h>
  #include <cstdio>

  int
  main(int, char ** argv)
  {
      wxWindow * window = SoWx::init(argv[0]);
      if (window == NULL) return 1;

      SoSeparator * root = new SoSeparator;
      root->ref();
      root->addChild(new SoCone);

      // SoOffscreenRenderer renders with the GL of a window on screen
      SoWxExaminerViewer * viewer = new SoWxExaminerViewer(window);
      viewer->setSceneGraph(root);
      viewer->show();
      SoWx::show(window);

      SoWxPrintDialog * dialog = new SoWxPrintDialog;
      dialog->setSceneGraph(root);           // no camera: the dialog adds one
      dialog->setPrintSize(SbVec2f(4.0f, 3.0f));   // inches
      dialog->setResolution(100);            // dots per inch: 400 x 300 pixels
      dialog->setPrintToFile(TRUE);
      dialog->setFileName("cone.png");       // .ps and .eps: PostScript
      if (dialog->print()) printf("cone.png written\n");
      else printf("cone.png not written\n");
      dialog->show();

      SoWx::mainLoop();

      delete dialog;
      delete viewer;
      root->unref();
      return 0;
  }
  \endcode

  \sa SoOffscreenRenderer
*/

/*!
  \typedef void SoWxPrintDialogCB(void * userData, SoWxPrintDialog * dialog)
  The before-print and after-print callbacks.
*/

#include "Inventor/Wx/SoWxPrintDialog.h"

#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/SoPath.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/actions/SoSearchAction.h>
#include <Inventor/nodes/SoCamera.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

#include <wx/bitmap.h>
#include <wx/button.h>
#include <wx/dcclient.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/image.h>
#include <wx/panel.h>
#include <wx/print.h>
#include <wx/radiobox.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->api)

namespace {
    const float DEFAULT_WIDTH = 6.0f;   // inches
    const float DEFAULT_HEIGHT = 4.5f;
    const int DEFAULT_DPI = 150;

    // The scene to the printer: the image drawn at its size on the page,
    // smaller if it does not fit.
    class ScenePrintout : public wxPrintout {
    public:
        ScenePrintout(const wxImage & image, const SbVec2f & inches)
                : wxPrintout("Inventor scene"), image(image), inches(inches) {}

        bool OnPrintPage(int page) override {
            wxDC * dc = this->GetDC();
            if (dc == NULL || page != 1 || !this->image.IsOk()) return false;
            int ppiX = 0, ppiY = 0;
            this->GetPPIPrinter(&ppiX, &ppiY);
            int pageW = 0, pageH = 0;
            this->GetPageSizePixels(&pageW, &pageH);
            wxSize dcSize = dc->GetSize();
            // the printer pixels of the DC (preview DCs are smaller)
            const double toDC = pageW > 0 ? double(dcSize.GetWidth()) / pageW : 1.0;
            double w = double(this->inches[0]) * ppiX * toDC;
            double h = double(this->inches[1]) * ppiY * toDC;
            const double fit = std::min(1.0, std::min(dcSize.GetWidth() * 0.9 / w,
                                                      dcSize.GetHeight() * 0.9 / h));
            w *= fit;
            h *= fit;
            const double scale = w / this->image.GetWidth();
            dc->SetUserScale(scale, h / this->image.GetHeight());
            const double x = (dcSize.GetWidth() - w) / 2.0 / scale;
            const double y = (dcSize.GetHeight() - h) / 2.0 / (h / this->image.GetHeight());
            dc->DrawBitmap(wxBitmap(this->image), wxCoord(x), wxCoord(y));
            return true;
        }
        bool HasPage(int page) override { return page == 1; }
        void GetPageInfo(int * minPage, int * maxPage, int * from, int * to) override {
            *minPage = *maxPage = *from = *to = 1;
        }

    private:
        wxImage image;
        SbVec2f inches;
    };
}

namespace {
    // The image in PostScript, at its size in inches (and so at the
    // resolution of the dialog: SoOffscreenRenderer::writeToPostScript()
    // places it at the resolution of the screen). EPS: at the origin; PS:
    // half an inch from the corner of the page, and showpage.
    bool
    writePostScript(const char * filename, const wxImage & image,
                    const SbVec2f & inches, bool eps) {
        FILE * fp = fopen(filename, "w");
        if (fp == NULL) return false;
        const int w = image.GetWidth(), h = image.GetHeight();
        const double pw = inches[0] * 72.0, ph = inches[1] * 72.0;
        const int margin = eps ? 0 : 36;
        fprintf(fp, eps ? "%%!PS-Adobe-3.0 EPSF-3.0\n" : "%%!PS-Adobe-3.0\n");
        fprintf(fp, "%%%%BoundingBox: %d %d %d %d\n", margin, margin,
                margin + (int) ceil(pw), margin + (int) ceil(ph));
        fprintf(fp, "%%%%Creator: SoWxPrintDialog\n");
        fprintf(fp, "%%%%Pages: 1\n%%%%EndComments\n");
        fprintf(fp, "save\n/line %d string def\n", w * 3);
        fprintf(fp, "%d %d translate\n%.4f %.4f scale\n", margin, margin, pw, ph);
        fprintf(fp, "%d %d 8 [%d 0 0 %d 0 %d]\n", w, h, w, -h, h);
        fprintf(fp, "{currentfile line readhexstring pop} false 3 colorimage\n");
        const unsigned char * data = image.GetData();
        static const char HEX[] = "0123456789abcdef";
        const size_t n = size_t(w) * h * 3;
        for (size_t i = 0; i < n; i++) {
            fputc(HEX[data[i] >> 4], fp);
            fputc(HEX[data[i] & 15], fp);
            if (i % 36 == 35) fputc('\n', fp);
        }
        fprintf(fp, "\nrestore\n");
        if (!eps) fprintf(fp, "showpage\n");
        fprintf(fp, "%%%%EOF\n");
        const bool ok = !ferror(fp);
        return fclose(fp) == 0 && ok;
    }
}

class SoWxPrintDialogP {
public:
    SoWxPrintDialog * api;
    SbBool embedded;

    SoNode * root;
    SoPath * path;
    SoGLRenderAction * action;
    SbVec2f inches;
    int dpi;
    SbBool toFile;
    SbBool landscape;
    SbString fileName;

    SoWxPrintDialogCB * beforeCB;
    void * beforeData;
    SoWxPrintDialogCB * afterCB;
    void * afterData;

    wxPanel * form;
    wxRadioBox * destination;
    wxTextCtrl * fileField;
    wxButton * browse;
    wxRadioBox * orientation;
    wxSpinCtrlDouble * widthField;
    wxSpinCtrlDouble * heightField;
    wxSpinCtrl * dpiField;
    wxStaticText * pixels;
    wxStaticText * status;

    SoWxPrintDialogP(SoWxPrintDialog * api);
    wxWindow * build(wxWindow * parent);
    void updateWidgets(void);
    void setStatus(const char * text);
    SbVec2s pixelSize(void) const;
    SbBool render(SoOffscreenRenderer & renderer, const SbViewportRegion & vp);
    SbBool writeFile(const wxImage & image);
    SbBool toPrinter(const wxImage & image);
    static wxImage toImage(SoOffscreenRenderer & renderer, const SbVec2s & size);

    void onDestination(wxCommandEvent & event);
    void onFileName(wxCommandEvent & event);
    void onBrowse(wxCommandEvent & event);
    void onOrientation(wxCommandEvent & event);
    void onSize(wxSpinDoubleEvent & event);
    void onDpi(wxSpinEvent & event);
    void onPrint(wxCommandEvent & event);
    void onClose(wxCommandEvent & event);
    void onDestroy(wxWindowDestroyEvent & event);
};

SoWxPrintDialogP::SoWxPrintDialogP(SoWxPrintDialog * api) {
    this->api = api;
    this->embedded = FALSE;
    this->root = NULL;
    this->path = NULL;
    this->action = NULL;
    this->inches = SbVec2f(DEFAULT_WIDTH, DEFAULT_HEIGHT);
    this->dpi = DEFAULT_DPI;
    this->toFile = TRUE;
    this->landscape = FALSE;
    this->fileName = "scene.ps";
    this->beforeCB = this->afterCB = NULL;
    this->beforeData = this->afterData = NULL;
    this->form = NULL;
    this->destination = NULL;
    this->fileField = NULL;
    this->browse = NULL;
    this->orientation = NULL;
    this->widthField = this->heightField = NULL;
    this->dpiField = NULL;
    this->pixels = NULL;
    this->status = NULL;
}

wxWindow *
SoWxPrintDialogP::build(wxWindow * parent) {
    this->form = new wxPanel(parent, wxID_ANY);
    wxBoxSizer * top = new wxBoxSizer(wxVERTICAL);

    const wxString destinations[] = { "Printer", "File" };
    this->destination = new wxRadioBox(this->form, wxID_ANY, "Print to", wxDefaultPosition,
                                       wxDefaultSize, 2, destinations, 1, wxRA_SPECIFY_ROWS);
    this->destination->SetName("destination");
    this->destination->SetToolTip("Print on a printer of the system, or write a file");
    this->destination->Bind(wxEVT_RADIOBOX, &SoWxPrintDialogP::onDestination, this);
    top->Add(this->destination, 0, wxEXPAND | wxALL, 4);

    wxBoxSizer * fileRow = new wxBoxSizer(wxHORIZONTAL);
    wxStaticText * fileLabel = new wxStaticText(this->form, wxID_ANY, "File:");
    fileRow->Add(fileLabel, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    this->fileField = new wxTextCtrl(this->form, wxID_ANY, wxEmptyString);
    this->fileField->SetName("fileName");
    this->fileField->SetToolTip("The file to write: .ps or .eps for PostScript, "
                                "otherwise an image (.png, .jpg, .bmp, .tif...)");
    this->fileField->Bind(wxEVT_TEXT, &SoWxPrintDialogP::onFileName, this);
    fileRow->Add(this->fileField, 1, wxALIGN_CENTER_VERTICAL);
    this->browse = new wxButton(this->form, wxID_ANY, "Browse...");
    this->browse->SetName("browse");
    this->browse->SetToolTip("Choose the file to write");
    this->browse->Bind(wxEVT_BUTTON, &SoWxPrintDialogP::onBrowse, this);
    fileRow->Add(this->browse, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 4);
    top->Add(fileRow, 0, wxEXPAND | wxALL, 4);

    const wxString orientations[] = { "Portrait", "Landscape" };
    this->orientation = new wxRadioBox(this->form, wxID_ANY, "Orientation", wxDefaultPosition,
                                       wxDefaultSize, 2, orientations, 1, wxRA_SPECIFY_ROWS);
    this->orientation->SetName("orientation");
    this->orientation->SetToolTip("Orientation of the page on the printer");
    this->orientation->Bind(wxEVT_RADIOBOX, &SoWxPrintDialogP::onOrientation, this);
    top->Add(this->orientation, 0, wxEXPAND | wxALL, 4);

    wxFlexGridSizer * grid = new wxFlexGridSizer(2, 4, 4);
    grid->AddGrowableCol(1);
    grid->Add(new wxStaticText(this->form, wxID_ANY, "Width (inches):"), 0, wxALIGN_CENTER_VERTICAL);
    this->widthField = new wxSpinCtrlDouble(this->form, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                            wxDefaultSize, wxSP_ARROW_KEYS, 0.1, 100.0, 1.0, 0.1);
    this->widthField->SetDigits(2);
    this->widthField->SetName("printWidth");
    this->widthField->SetToolTip("Width of the printed scene, in inches");
    this->widthField->Bind(wxEVT_SPINCTRLDOUBLE, &SoWxPrintDialogP::onSize, this);
    grid->Add(this->widthField, 1, wxEXPAND);
    grid->Add(new wxStaticText(this->form, wxID_ANY, "Height (inches):"), 0, wxALIGN_CENTER_VERTICAL);
    this->heightField = new wxSpinCtrlDouble(this->form, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                             wxDefaultSize, wxSP_ARROW_KEYS, 0.1, 100.0, 1.0, 0.1);
    this->heightField->SetDigits(2);
    this->heightField->SetName("printHeight");
    this->heightField->SetToolTip("Height of the printed scene, in inches");
    this->heightField->Bind(wxEVT_SPINCTRLDOUBLE, &SoWxPrintDialogP::onSize, this);
    grid->Add(this->heightField, 1, wxEXPAND);
    grid->Add(new wxStaticText(this->form, wxID_ANY, "Resolution (DPI):"), 0, wxALIGN_CENTER_VERTICAL);
    this->dpiField = new wxSpinCtrl(this->form, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                    wxDefaultSize, wxSP_ARROW_KEYS, 10, 1200, DEFAULT_DPI);
    this->dpiField->SetName("resolution");
    this->dpiField->SetToolTip("Dots per inch of the rendered image");
    this->dpiField->Bind(wxEVT_SPINCTRL, &SoWxPrintDialogP::onDpi, this);
    grid->Add(this->dpiField, 1, wxEXPAND);
    top->Add(grid, 0, wxEXPAND | wxALL, 4);

    this->pixels = new wxStaticText(this->form, wxID_ANY, wxEmptyString);
    this->pixels->SetName("pixels");
    top->Add(this->pixels, 0, wxALL, 4);

    wxBoxSizer * buttons = new wxBoxSizer(wxHORIZONTAL);
    wxButton * printButton = new wxButton(this->form, wxID_ANY, "Print");
    printButton->SetName("print");
    printButton->SetToolTip("Render the scene and print it (or write the file)");
    printButton->Bind(wxEVT_BUTTON, &SoWxPrintDialogP::onPrint, this);
    buttons->Add(printButton, 0, wxRIGHT, 4);
    wxButton * closeButton = new wxButton(this->form, wxID_ANY, "Close");
    closeButton->SetName("close");
    closeButton->SetToolTip("Hide the print dialog");
    closeButton->Bind(wxEVT_BUTTON, &SoWxPrintDialogP::onClose, this);
    buttons->Add(closeButton, 0);
    top->Add(buttons, 0, wxALIGN_RIGHT | wxALL, 4);

    this->status = new wxStaticText(this->form, wxID_ANY, wxEmptyString);
    this->status->SetName("status");
    top->Add(this->status, 0, wxEXPAND | wxALL, 4);

    this->form->SetSizer(top);
    this->form->Bind(wxEVT_DESTROY, &SoWxPrintDialogP::onDestroy, this);
    if (parent && this->embedded && parent->GetSizer() == NULL) {
        wxBoxSizer * fill = new wxBoxSizer(wxVERTICAL);
        fill->Add(this->form, 1, wxEXPAND);
        parent->SetSizer(fill);
    }
    this->updateWidgets();
    return this->form;
}

SbVec2s
SoWxPrintDialogP::pixelSize(void) const {
    float w = this->inches[0] * this->dpi;
    float h = this->inches[1] * this->dpi;
    const SbVec2s max = SoOffscreenRenderer::getMaximumResolution();
    // too big for the GL driver: smaller, same aspect
    if (max[0] > 0 && max[1] > 0) {
        const float fit = std::min(1.0f, std::min(max[0] / w, max[1] / h));
        w *= fit;
        h *= fit;
    }
    // the sizes the UI allows would overflow the int arithmetic of toImage
    // and the allocations of wxImage: cap the total pixel count too (C-03).
    // 16384 x 16384 x 3 bytes = 805 MB, still huge but representable.
    const float maxside = 16384.0f;
    const float fit = std::min(1.0f, std::min(maxside / w, maxside / h));
    w *= fit;
    h *= fit;
    return SbVec2s((short) std::max(1.0f, std::floor(w + 0.5f)),
                   (short) std::max(1.0f, std::floor(h + 0.5f)));
}

void
SoWxPrintDialogP::updateWidgets(void) {
    if (this->form == NULL) return;
    // the Set...() of the controls send no events
    this->destination->SetSelection(this->toFile ? 1 : 0);
    const wxString name = wxString::FromUTF8(this->fileName.getString());
    if (this->fileField->GetValue() != name) this->fileField->ChangeValue(name);
    this->fileField->Enable(this->toFile != FALSE);
    this->browse->Enable(this->toFile != FALSE);
    this->orientation->SetSelection(this->landscape ? 1 : 0);
    this->widthField->SetValue(this->inches[0]);
    this->heightField->SetValue(this->inches[1]);
    this->dpiField->SetValue(this->dpi);
    const SbVec2s px = this->pixelSize();
    this->pixels->SetLabel(wxString::Format("Image: %d x %d pixels", px[0], px[1]));
}

void
SoWxPrintDialogP::setStatus(const char * text) {
    if (this->status) {
        this->status->SetLabel(wxString::FromUTF8(text));
        this->form->Layout();
    }
}

// Renders the scene. A scene without a camera (the scene graph of a viewer
// holds none: the viewer adds it) gets a camera that shows all of it and a
// light.
SbBool
SoWxPrintDialogP::render(SoOffscreenRenderer & renderer, const SbViewportRegion & vp) {
    SoNode * scene = this->path ? this->path->getHead() : this->root;
    if (scene == NULL) return FALSE;
    SoSearchAction search;
    search.setType(SoCamera::getClassTypeId());
    search.setInterest(SoSearchAction::FIRST);
    search.apply(scene);
    if (search.getPath() != NULL) {
        return this->path ? renderer.render(this->path) : renderer.render(this->root);
    }
    SoSeparator * wrapper = new SoSeparator;
    wrapper->ref();
    SoPerspectiveCamera * camera = new SoPerspectiveCamera;
    wrapper->addChild(camera);
    wrapper->addChild(new SoDirectionalLight);
    wrapper->addChild(scene);
    camera->viewAll(scene, vp);
    const SbBool ok = renderer.render(wrapper);
    wrapper->unref();
    return ok;
}

wxImage
SoWxPrintDialogP::toImage(SoOffscreenRenderer & renderer, const SbVec2s & size) {
    const int w = size[0], h = size[1];
    wxImage image(w, h, false);
    const unsigned char * src = renderer.getBuffer();
    if (src == NULL || !image.IsOk() || image.GetData() == NULL) return wxImage();
    unsigned char * dst = image.GetData();
    // GL rows go up from the bottom; offsets in size_t: w * h * 3 does not
    // fit in an int for the large sizes the UI allows
    const size_t stride = size_t(w) * 3;
    for (int y = 0; y < h; y++)
        memcpy(dst + y * stride, src + (h - 1 - y) * stride, stride);
    return image;
}

SbBool
SoWxPrintDialogP::writeFile(const wxImage & image) {
    const wxString name = wxString::FromUTF8(this->fileName.getString());
    if (name.IsEmpty()) {
        this->setStatus("No file name");
        return FALSE;
    }
    const wxString ext = wxFileName(name).GetExt().Lower();
    if (ext == "ps" || ext == "eps") {
        if (!image.IsOk()) {
            this->setStatus("Cannot read back the rendered image");
            return FALSE;
        }
        if (!writePostScript(this->fileName.getString(), image, this->inches, ext == "eps")) {
            this->setStatus("Cannot write the PostScript file");
            return FALSE;
        }
        return TRUE;
    }
    if (wxImage::FindHandler(ext, wxBITMAP_TYPE_ANY) == NULL) wxInitAllImageHandlers();
    wxImageHandler * handler = wxImage::FindHandler(ext, wxBITMAP_TYPE_ANY);
    if (handler == NULL) {
        this->setStatus("Unknown file format: use .ps, .eps, .png, .jpg, .bmp or .tif");
        return FALSE;
    }
    wxImage copy(image);
    copy.SetOption(wxIMAGE_OPTION_RESOLUTIONX, this->dpi);
    copy.SetOption(wxIMAGE_OPTION_RESOLUTIONY, this->dpi);
    copy.SetOption(wxIMAGE_OPTION_RESOLUTIONUNIT, wxIMAGE_RESOLUTION_INCHES);
    if (!copy.SaveFile(name, handler->GetType())) {
        this->setStatus("Cannot write the image file");
        return FALSE;
    }
    return TRUE;
}

SbBool
SoWxPrintDialogP::toPrinter(const wxImage & image) {
    wxPrintData printData;
    printData.SetOrientation(this->landscape ? wxLANDSCAPE : wxPORTRAIT);
    wxPrintDialogData dialogData(printData);
    dialogData.SetMinPage(1);
    dialogData.SetMaxPage(1);
    wxPrinter printer(&dialogData);
    ScenePrintout printout(image, this->inches);
    if (!printer.Print(this->form, &printout, true)) {
        this->setStatus(wxPrinter::GetLastError() == wxPRINTER_CANCELLED
                        ? "Printing cancelled" : "Printing failed");
        return FALSE;
    }
    return TRUE;
}

void
SoWxPrintDialogP::onDestination(wxCommandEvent & event) {
    this->toFile = event.GetInt() == 1;
    this->updateWidgets();
}

void
SoWxPrintDialogP::onFileName(wxCommandEvent &) {
    const wxString value = this->fileField->GetValue();
    this->fileName = (const char *) value.utf8_str();
}

void
SoWxPrintDialogP::onBrowse(wxCommandEvent &) {
    wxFileName current(wxString::FromUTF8(this->fileName.getString()));
    wxFileDialog dialog(this->form, "Print to file", current.GetPath(), current.GetFullName(),
                        "PostScript (*.ps;*.eps)|*.ps;*.eps|PNG image (*.png)|*.png|"
                        "JPEG image (*.jpg)|*.jpg|All files|*",
                        wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dialog.ShowModal() != wxID_OK) return;
    const wxString path = dialog.GetPath();
    this->fileName = (const char *) path.utf8_str();
    this->updateWidgets();
}

void
SoWxPrintDialogP::onOrientation(wxCommandEvent & event) {
    this->landscape = event.GetInt() == 1;
}

void
SoWxPrintDialogP::onSize(wxSpinDoubleEvent &) {
    this->inches = SbVec2f((float) this->widthField->GetValue(),
                           (float) this->heightField->GetValue());
    this->updateWidgets();
}

void
SoWxPrintDialogP::onDpi(wxSpinEvent & event) {
    this->dpi = event.GetPosition();
    this->updateWidgets();
}

void
SoWxPrintDialogP::onPrint(wxCommandEvent &) {
    PUBLIC(this)->print();
}

void
SoWxPrintDialogP::onClose(wxCommandEvent &) {
    PUBLIC(this)->hide();
}

void
SoWxPrintDialogP::onDestroy(wxWindowDestroyEvent & event) {
    event.Skip();
    if (event.GetEventObject() != this->form) return;
    this->form = NULL;
    this->destination = NULL;
    this->fileField = NULL;
    this->browse = NULL;
    this->orientation = NULL;
    this->widthField = this->heightField = NULL;
    this->dpiField = NULL;
    this->pixels = NULL;
    this->status = NULL;
}

// *************************************************************************

SOWX_OBJECT_SOURCE(SoWxPrintDialog);

/*!
  Constructor: the dialog in \a parent (embedded) or in its own window. It
  prints to the file "scene.ps", 6 x 4.5 inches at 150 dots per inch.
*/
SoWxPrintDialog::SoWxPrintDialog(wxWindow * parent, const char * name, SbBool embed)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxPrintDialogP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(TRUE);
}

/*!
  Constructor with the render action to use (see setGLRenderAction()).
*/
SoWxPrintDialog::SoWxPrintDialog(SoGLRenderAction * action, wxWindow * parent,
                                 const char * name, SbBool embed)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxPrintDialogP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    PRIVATE(this)->action = action;
    this->constructor(TRUE);
}

/*!
  Protected constructor, for the derived classes: with \a build FALSE they
  build the widgets themselves.
*/
SoWxPrintDialog::SoWxPrintDialog(wxWindow * parent, const char * name,
                                 SbBool embed, SbBool build)
        : SoWxComponent(parent, name, embed) {
    PRIVATE(this) = new SoWxPrintDialogP(this);
    PRIVATE(this)->embedded = (parent != NULL && embed);
    this->constructor(build);
}

void
SoWxPrintDialog::constructor(SbBool build) {
    this->setClassName("SoWxPrintDialog");
    if (build) {
        wxWindow * w = this->buildWidget(this->getParentWidget());
        this->setBaseWidget(w);
        if (!PRIVATE(this)->embedded) {
            const wxSize size = w->GetSizer()->GetMinSize();
            this->setSize(SbVec2s((short) size.GetWidth(), (short) size.GetHeight()));
        }
    }
}

/*!
  Destructor. Unref's the scene; the render action is not deleted.
*/
SoWxPrintDialog::~SoWxPrintDialog() {
    SoWxPrintDialogP * p = PRIVATE(this);
    if (p->root) p->root->unref();
    if (p->path) p->path->unref();
    if (p->form) {
        p->form->Unbind(wxEVT_DESTROY, &SoWxPrintDialogP::onDestroy, p);
        if (p->embedded) {
            wxWindow * parent = p->form->GetParent();
            p->form->Destroy();
            if (parent) parent->Layout();
        }
        p->form = NULL;
    }
    delete p;
}

/*!
  Builds the controls of the dialog in \a parent.
*/
wxWindow *
SoWxPrintDialog::buildWidget(wxWindow * parent) {
    wxWindow * w = PRIVATE(this)->build(parent);
    w->SetName(this->getWidgetName());
    return w;
}

/*!
  Sets the scene to print: \a path (ref'ed). Replaces a node set before.
*/
void
SoWxPrintDialog::setSceneGraph(SoPath * path) {
    SoWxPrintDialogP * p = PRIVATE(this);
    if (path) path->ref();
    if (p->path) p->path->unref();
    if (p->root) p->root->unref();
    p->root = NULL;
    p->path = path;
}

/*!
  Sets the scene to print: \a root (ref'ed). Replaces a path set before.
*/
void
SoWxPrintDialog::setSceneGraph(SoNode * root) {
    SoWxPrintDialogP * p = PRIVATE(this);
    if (root) root->ref();
    if (p->root) p->root->unref();
    if (p->path) p->path->unref();
    p->path = NULL;
    p->root = root;
}

/*!
  Returns the node set with setSceneGraph(), or NULL.
*/
SoNode *
SoWxPrintDialog::getSceneGraph(void) {
    return PRIVATE(this)->root;
}

/*!
  Returns the path set with setSceneGraph(), or NULL.
*/
SoPath *
SoWxPrintDialog::getSceneGraphPath(void) {
    return PRIVATE(this)->path;
}

/*!
  Sets the render action of the off screen rendering (for example the one
  of a viewer, with its transparency type); NULL: one of its own. Its
  viewport is changed while printing and then given back. The dialog does
  not delete it.
*/
void
SoWxPrintDialog::setGLRenderAction(const SoGLRenderAction * action) {
    PRIVATE(this)->action = const_cast<SoGLRenderAction *>(action);
}

/*!
  Returns the render action set, or NULL.
*/
SoGLRenderAction *
SoWxPrintDialog::getGLRenderAction(void) {
    return PRIVATE(this)->action;
}

/*!
  Sets the size of the printed scene, in inches (at least 0.1).
*/
void
SoWxPrintDialog::setPrintSize(const SbVec2f & inches) {
    PRIVATE(this)->inches = SbVec2f(std::max(0.1f, inches[0]), std::max(0.1f, inches[1]));
    PRIVATE(this)->updateWidgets();
}

/*!
  Sets the size of the printed scene from a size in pixels, as the size of
  a render area: the size it has on the screen
  (SoOffscreenRenderer::getScreenPixelsPerInch()).
*/
void
SoWxPrintDialog::setPrintSize(const SbVec2s & pixels) {
    const float ppi = SoOffscreenRenderer::getScreenPixelsPerInch();
    this->setPrintSize(SbVec2f(pixels[0] / ppi, pixels[1] / ppi));
}

/*!
  Sets the callback invoked when printing starts, before the scene is
  read: it can set the scene and hide what must not be printed.
*/
void
SoWxPrintDialog::setBeforePrintCallback(SoWxPrintDialogCB * callback, void * userData) {
    PRIVATE(this)->beforeCB = callback;
    PRIVATE(this)->beforeData = userData;
}

/*!
  Sets the callback invoked when printing ends, also when it failed.
*/
void
SoWxPrintDialog::setAfterPrintCallback(SoWxPrintDialogCB * callback, void * userData) {
    PRIVATE(this)->afterCB = callback;
    PRIVATE(this)->afterData = userData;
}

/*!
  Returns the size of the printed scene, in inches. SoWx extension.
*/
SbVec2f
SoWxPrintDialog::getPrintSize(void) const {
    return PRIVATE(this)->inches;
}

/*!
  Sets the resolution of the rendered image, in dots per inch (10 to
  1200). SoWx extension.
*/
void
SoWxPrintDialog::setResolution(int dpi) {
    PRIVATE(this)->dpi = std::max(10, std::min(1200, dpi));
    PRIVATE(this)->updateWidgets();
}

/*!
  Returns the resolution, in dots per inch. SoWx extension.
*/
int
SoWxPrintDialog::getResolution(void) const {
    return PRIVATE(this)->dpi;
}

/*!
  TRUE: print() writes the file of setFileName(); FALSE: it prints on a
  printer. SoWx extension.
*/
void
SoWxPrintDialog::setPrintToFile(SbBool toFile) {
    PRIVATE(this)->toFile = toFile;
    PRIVATE(this)->updateWidgets();
}

/*!
  Returns TRUE when printing to a file. SoWx extension.
*/
SbBool
SoWxPrintDialog::isPrintToFile(void) const {
    return PRIVATE(this)->toFile;
}

/*!
  Sets the file to write; its extension gives the format. SoWx extension.
*/
void
SoWxPrintDialog::setFileName(const char * filename) {
    PRIVATE(this)->fileName = filename ? filename : "";
    PRIVATE(this)->updateWidgets();
}

/*!
  Returns the file to write. SoWx extension.
*/
const char *
SoWxPrintDialog::getFileName(void) const {
    return PRIVATE(this)->fileName.getString();
}

/*!
  Sets the orientation of the page on the printer. SoWx extension.
*/
void
SoWxPrintDialog::setLandscape(SbBool landscape) {
    PRIVATE(this)->landscape = landscape;
    PRIVATE(this)->updateWidgets();
}

/*!
  Returns TRUE for a landscape page. SoWx extension.
*/
SbBool
SoWxPrintDialog::isLandscape(void) const {
    return PRIVATE(this)->landscape;
}

/*!
  Prints, as the Print button: invokes the before-print callback, renders
  the scene and prints it or writes the file, invokes the after-print
  callback. Returns TRUE if it worked; otherwise the dialog shows why.
  On a printer, the print dialog of the system is shown first. SoWx
  extension.
*/
SbBool
SoWxPrintDialog::print(void) {
    SoWxPrintDialogP * p = PRIVATE(this);
    // the before callback usually sets the scene
    if (p->beforeCB) p->beforeCB(p->beforeData, this);
    SbBool ok = FALSE;
    if (p->root == NULL && p->path == NULL) {
        p->setStatus("No scene to print");
    } else {
        const SbVec2s size = p->pixelSize();
        SbViewportRegion vp(size);
        vp.setPixelsPerInch((float) p->dpi);
        SoOffscreenRenderer renderer(vp);
        SbViewportRegion savedRegion;
        if (p->action) {
            savedRegion = p->action->getViewportRegion();
            p->action->setViewportRegion(vp);
            renderer.setGLRenderAction(p->action);
        }
        renderer.setComponents(SoOffscreenRenderer::RGB);
        if (!p->render(renderer, vp)) {
            p->setStatus("Cannot render the scene off screen");
        } else {
            const wxImage image = SoWxPrintDialogP::toImage(renderer, size);
            ok = p->toFile ? p->writeFile(image) : p->toPrinter(image);
            if (ok) p->setStatus(p->toFile ? "File written" : "Printed");
        }
        if (p->action) p->action->setViewportRegion(savedRegion);
    }
    if (p->afterCB) p->afterCB(p->afterData, this);
    return ok;
}

const char *
SoWxPrintDialog::getDefaultWidgetName(void) const {
    return "SoWxPrintDialog";
}

const char *
SoWxPrintDialog::getDefaultTitle(void) const {
    return "Print Dialog";
}

const char *
SoWxPrintDialog::getDefaultIconTitle(void) const {
    return "Print";
}
