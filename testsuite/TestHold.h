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

#ifndef SOWX_TESTHOLD_H
#define SOWX_TESTHOLD_H

#include <Inventor/SoDB.h>
#include <Inventor/sensors/SoSensorManager.h>

#include <wx/app.h>
#include <wx/utils.h>

#include <cstdio>
#include <cstdlib>

// SOWX_TEST_HOLD_MS=<ms>: keeps the windows of a test on screen for that
// time, to look at them. Run one test at a time:
//   SOWX_TEST_HOLD_MS=20000 test_sowx --run_test=Suite/test
inline void
holdForInspection() {
    const char * env = std::getenv("SOWX_TEST_HOLD_MS");
    const int ms = env ? std::atoi(env) : 0;
    if (ms <= 0) return;
    std::fprintf(stderr, "SOWX_TEST_HOLD_MS: windows on screen for %d s, "
                         "then the test goes on and closes them\n", ms / 1000);
    for (int t = 0; t < ms; t += 50) {
        if (wxTheApp) wxTheApp->Yield(true);
        SoDB::getSensorManager()->processTimerQueue();
        SoDB::getSensorManager()->processDelayQueue(TRUE);
        wxMilliSleep(50);
    }
    std::fprintf(stderr, "SOWX_TEST_HOLD_MS: time is up, closing the windows\n");
}

#endif // SOWX_TESTHOLD_H
