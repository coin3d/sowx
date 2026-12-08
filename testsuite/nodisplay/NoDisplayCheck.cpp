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

// SoWx::init() without a display (REVIEW_PLAN C-17): wxEntryStart() fails,
// deletes the application object and resets wxTheApp to NULL. SoWx::init()
// used to call wxTheApp->CallOnInit() anyway and crash. Now it reports an
// error and returns NULL, and can be called again.
//
// Usage: test_sowx_nodisplay argv|toplevel
//   argv:     SoWx::init(argc, argv, appname)
//   toplevel: SoWx::init(wxWindow *)
// The display is removed from the environment by the program itself.
// Only wxGTK needs a display: on the other ports the test is skipped
// (exit code 77).

#include <Inventor/Wx/SoWx.h>

#include <wx/app.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;

static void
check(bool ok, const char * what)
{
    std::printf("%s: %s\n", ok ? "OK  " : "FAIL", what);
    if (!ok) ++failures;
}

int
main(int argc, char ** argv)
{
#ifndef __WXGTK__
    std::printf("SKIP: only wxGTK needs a display\n");
    return 77;
#else
    const bool toplevel = argc > 1 && std::strcmp(argv[1], "toplevel") == 0;

    // No X11 and no Wayland display: GTK cannot be initialized.
    unsetenv("DISPLAY");
    unsetenv("WAYLAND_DISPLAY");
    setenv("GDK_BACKEND", "x11", 1);

    for (int attempt = 1; attempt <= 2; ++attempt) {
        if (toplevel) {
            SoWx::init(static_cast<wxWindow *>(NULL));
        } else {
            int ac = 1;
            char * av[] = { argv[0], NULL };
            check(SoWx::init(ac, av, argv[0]) == NULL,
                  attempt == 1 ? "init() returns NULL without a display"
                               : "init() again returns NULL");
        }
        check(wxTheApp == NULL, attempt == 1 ? "no wxApp left after the failure"
                                             : "no wxApp left after the second failure");
        check(SoWx::getTopLevelWidget() == NULL, "no top level widget");
    }

    SoWx::done();
    check(true, "done() after a failed init()");

    std::printf("%d failure(s)\n", failures);
    return failures;
#endif
}
