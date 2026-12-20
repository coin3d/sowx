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

// SoWxResource reads the resources of a widget from wxConfig.

#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/SoWxResource.h"

#include <wx/fileconf.h>
#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/sstream.h>

#include <cstring>

BOOST_AUTO_TEST_SUITE(TestSoWxResource)

BOOST_AUTO_TEST_CASE(readsTheResourcesOfTheWidget) {
    wxStringInputStream stream(
        "[SoWx]\n"
        "lineWidth=3\n"
        "label=hello\n"
        "[SoWx/frame/panel]\n"
        "background=0 0 1\n"
        "Foreground=#ff0000\n"
        "visible=no\n"
        "scale=0.5\n"
        "bad=not a color\n");
    wxConfigBase * old = wxConfigBase::Set(new wxFileConfig(stream));

    wxFrame * frame = new wxFrame(NULL, wxID_ANY, "resources");
    wxPanel * panel = new wxPanel(frame);
    BOOST_REQUIRE_EQUAL(frame->GetName(), "frame");
    BOOST_REQUIRE_EQUAL(panel->GetName(), "panel");

    {
        SoWxResource resource(panel);

        SbColor color(0, 0, 0);
        BOOST_CHECK(resource.getResource("background", "Background", color));
        BOOST_CHECK(color == SbColor(0, 0, 1));

        // by class
        BOOST_CHECK(resource.getResource("nothing", "Foreground", color));
        BOOST_CHECK(color == SbColor(1, 0, 0));

        // in the group of a parent
        short width = 0;
        BOOST_CHECK(resource.getResource("lineWidth", "LineWidth", width));
        BOOST_CHECK_EQUAL(width, 3);
        unsigned short uwidth = 0;
        BOOST_CHECK(resource.getResource("lineWidth", "LineWidth", uwidth));
        BOOST_CHECK_EQUAL(uwidth, 3u);

        SbBool visible = TRUE;
        BOOST_CHECK(resource.getResource("visible", "Visible", visible));
        BOOST_CHECK(!visible);

        float scale = 0.0f;
        BOOST_CHECK(resource.getResource("scale", "Scale", scale));
        BOOST_CHECK_EQUAL(scale, 0.5f);

        char * label = NULL;
        BOOST_CHECK(resource.getResource("label", "Label", label));
        BOOST_REQUIRE(label != NULL);
        BOOST_CHECK_EQUAL(std::strcmp(label, "hello"), 0);

        // not valid, not found: the value is unchanged
        color = SbColor(0.5f, 0.5f, 0.5f);
        BOOST_CHECK(!resource.getResource("bad", "Bad", color));
        BOOST_CHECK(color == SbColor(0.5f, 0.5f, 0.5f));
        BOOST_CHECK(!resource.getResource("missing", "Missing", width));
        BOOST_CHECK_EQUAL(width, 3);
    }

    frame->Destroy();
    delete wxConfigBase::Set(old);
}

BOOST_AUTO_TEST_SUITE_END()
