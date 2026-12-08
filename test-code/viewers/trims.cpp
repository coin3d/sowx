/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Fabrizio Morciano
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

// Builds the thumbwheel trims of a full viewer on their own and lays
// them out with a wxFlexGridSizer: left and right wheels beside a center
// area, bottom wheel spanning the full width.
// Usage: trims [left|right|bottom|all]   (default: all)

#include <cstdio>
#include <cstring>

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxFullViewer.h>

#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

// Gives access to the protected constructor and trim builders.
class TrimViewer : public SoWxFullViewer {
public:
    explicit TrimViewer(wxWindow * parent)
        : SoWxFullViewer(parent, "Trims", FALSE,
                         SoWxFullViewer::BUILD_ALL, SoWxViewer::BROWSER,
                         FALSE) {}
    using SoWxFullViewer::buildLeftTrim;
    using SoWxFullViewer::buildRightTrim;
    using SoWxFullViewer::buildBottomTrim;
};

int
main(int argc, char ** argv)
{
    const char * mode = argc > 1 ? argv[1] : "all";
    const bool all = std::strcmp(mode, "all") == 0;
    const bool left = all || std::strcmp(mode, "left") == 0;
    const bool right = all || std::strcmp(mode, "right") == 0;
    const bool bottom = all || std::strcmp(mode, "bottom") == 0;
    if (!left && !right && !bottom) {
        std::fprintf(stderr, "Usage: %s [left|right|bottom|all]\n", argv[0]);
        return 1;
    }

    wxWindow * window = SoWx::init(argv[0]);
    if (!window) return 1;
    window->SetSize(400, 400);

    TrimViewer * viewer = new TrimViewer(NULL);

    // The trims are built in a panel of the main window, not in the viewer.
    wxPanel * panel = new wxPanel(window);
    wxFlexGridSizer * grid = new wxFlexGridSizer(1, 3, 0, 0);
    grid->AddGrowableCol(1);
    grid->AddGrowableRow(0);

    if (left) grid->Add(viewer->buildLeftTrim(panel), 0, wxEXPAND);
    else grid->AddSpacer(0);

    wxStaticText * center = new wxStaticText(panel, wxID_ANY, mode);
    center->SetBackgroundColour(wxColour(0, 160, 0));
    grid->Add(center, 1, wxEXPAND);

    if (right) grid->Add(viewer->buildRightTrim(panel), 0, wxEXPAND);
    else grid->AddSpacer(0);

    // The bottom trim spans the whole width, below the grid.
    wxBoxSizer * column = new wxBoxSizer(wxVERTICAL);
    column->Add(grid, 1, wxEXPAND);
    if (bottom) column->Add(viewer->buildBottomTrim(panel), 0, wxEXPAND);
    panel->SetSizer(column);

    SoWx::show(window);
    panel->Layout();

    SoWx::mainLoop();

    delete viewer;
    return 0;
}
