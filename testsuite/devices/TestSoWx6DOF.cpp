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

// The 6DOF event of the devices and its translation into Coin events.

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>

#include "Inventor/Wx/devices/6DOFEvents.h"
#include <Inventor/events/SoMotion3Event.h>
#include <Inventor/events/SoSpaceballButtonEvent.h>

BOOST_AUTO_TEST_SUITE(TestSoWx6DOF)

BOOST_AUTO_TEST_CASE(motionBecomesSoMotion3Event) {
    SoWx6DOFEvent event(SoWx6DOFEvent::MOTION);
    event.translation = SbVec3f(1, 2, 3);
    event.rotation = SbRotation(SbVec3f(0, 1, 0), 0.5f);

    SoMotion3Event motion;
    SoSpaceballButtonEvent button;
    const SoEvent * ev = event.toSoEvent(motion, button);
    BOOST_REQUIRE(ev == &motion);
    BOOST_CHECK(motion.getTranslation() == SbVec3f(1, 2, 3));
    BOOST_CHECK(motion.getRotation() == SbRotation(SbVec3f(0, 1, 0), 0.5f));
}

BOOST_AUTO_TEST_CASE(buttonBecomesSoSpaceballButtonEvent) {
    SoWx6DOFEvent event(SoWx6DOFEvent::BUTTON_PRESS);
    event.button = 2;

    SoMotion3Event motion;
    SoSpaceballButtonEvent button;
    const SoEvent * ev = event.toSoEvent(motion, button);
    BOOST_REQUIRE(ev == &button);
    BOOST_CHECK(button.getButton() == SoSpaceballButtonEvent::BUTTON3);
    BOOST_CHECK(button.getState() == SoButtonEvent::DOWN);

    event.kind = SoWx6DOFEvent::BUTTON_RELEASE;
    event.toSoEvent(motion, button);
    BOOST_CHECK(button.getState() == SoButtonEvent::UP);
}

BOOST_AUTO_TEST_SUITE_END()
