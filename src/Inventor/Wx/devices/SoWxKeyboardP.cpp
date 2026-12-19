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

#include "SoWxKeyboardP.h"

SbDict * SoWxKeyboardP::translatetable = NULL;

// "printable" is the character for the key without modifiers (0 for the
// keys that do not produce a character); letters are adjusted to the shift
// state when the event is translated.
struct SoWxKeyboardP::key1map SoWxKeyboardP::wxToSoMapping[] = {
        {WXK_ESCAPE, SoKeyboardEvent::ESCAPE, 0},
        {WXK_TAB, SoKeyboardEvent::TAB, 0},
        {WXK_BACK, SoKeyboardEvent::BACKSPACE, 0},
        {WXK_RETURN, SoKeyboardEvent::RETURN, 0},
        {WXK_INSERT, SoKeyboardEvent::INSERT, 0},
#ifdef HAVE_SOKEYBOARDEVENT_DELETE
        {WXK_DELETE, SoKeyboardEvent::DELETE, 0},
#else
#ifndef HAVE_OIV
        {WXK_DELETE, SoKeyboardEvent::KEY_DELETE, 0},
#endif
#endif
        {WXK_PAUSE, SoKeyboardEvent::PAUSE, 0},
        {WXK_PRINT, SoKeyboardEvent::PRINT, 0},
        {WXK_HOME, SoKeyboardEvent::HOME, 0},
        {WXK_END, SoKeyboardEvent::END, 0},
        {WXK_LEFT, SoKeyboardEvent::LEFT_ARROW, 0},
        {WXK_UP, SoKeyboardEvent::UP_ARROW, 0},
        {WXK_RIGHT, SoKeyboardEvent::RIGHT_ARROW, 0},
        {WXK_DOWN, SoKeyboardEvent::DOWN_ARROW, 0},
        {WXK_PAGEUP, SoKeyboardEvent::PAGE_UP, 0},
        {WXK_PAGEDOWN, SoKeyboardEvent::PAGE_DOWN, 0},
        {WXK_SHIFT, SoKeyboardEvent::LEFT_SHIFT, 0},
        {WXK_CONTROL, SoKeyboardEvent::LEFT_CONTROL, 0},
        {WXK_ALT, SoKeyboardEvent::LEFT_ALT, 0},
        {WXK_CAPITAL, SoKeyboardEvent::CAPS_LOCK, 0},
        {WXK_NUMLOCK, SoKeyboardEvent::NUM_LOCK, 0},
        {WXK_SCROLL, SoKeyboardEvent::SCROLL_LOCK, 0},
        {WXK_F1, SoKeyboardEvent::F1, 0},
        {WXK_F2, SoKeyboardEvent::F2, 0},
        {WXK_F3, SoKeyboardEvent::F3, 0},
        {WXK_F4, SoKeyboardEvent::F4, 0},
        {WXK_F5, SoKeyboardEvent::F5, 0},
        {WXK_F6, SoKeyboardEvent::F6, 0},
        {WXK_F7, SoKeyboardEvent::F7, 0},
        {WXK_F8, SoKeyboardEvent::F8, 0},
        {WXK_F9, SoKeyboardEvent::F9, 0},
        {WXK_F10, SoKeyboardEvent::F10, 0},
        {WXK_F11, SoKeyboardEvent::F11, 0},
        {WXK_F12, SoKeyboardEvent::F12, 0},

        // numeric keypad
        {WXK_NUMPAD0, SoKeyboardEvent::PAD_0, '0'},
        {WXK_NUMPAD1, SoKeyboardEvent::PAD_1, '1'},
        {WXK_NUMPAD2, SoKeyboardEvent::PAD_2, '2'},
        {WXK_NUMPAD3, SoKeyboardEvent::PAD_3, '3'},
        {WXK_NUMPAD4, SoKeyboardEvent::PAD_4, '4'},
        {WXK_NUMPAD5, SoKeyboardEvent::PAD_5, '5'},
        {WXK_NUMPAD6, SoKeyboardEvent::PAD_6, '6'},
        {WXK_NUMPAD7, SoKeyboardEvent::PAD_7, '7'},
        {WXK_NUMPAD8, SoKeyboardEvent::PAD_8, '8'},
        {WXK_NUMPAD9, SoKeyboardEvent::PAD_9, '9'},
        {WXK_NUMPAD_ENTER, SoKeyboardEvent::PAD_ENTER, 0},
        {WXK_NUMPAD_SPACE, SoKeyboardEvent::PAD_SPACE, ' '},
        {WXK_NUMPAD_TAB, SoKeyboardEvent::PAD_TAB, 0},
        {WXK_NUMPAD_F1, SoKeyboardEvent::PAD_F1, 0},
        {WXK_NUMPAD_F2, SoKeyboardEvent::PAD_F2, 0},
        {WXK_NUMPAD_F3, SoKeyboardEvent::PAD_F3, 0},
        {WXK_NUMPAD_F4, SoKeyboardEvent::PAD_F4, 0},
        {WXK_NUMPAD_HOME, SoKeyboardEvent::HOME, 0},
        {WXK_NUMPAD_LEFT, SoKeyboardEvent::LEFT_ARROW, 0},
        {WXK_NUMPAD_UP, SoKeyboardEvent::UP_ARROW, 0},
        {WXK_NUMPAD_RIGHT, SoKeyboardEvent::RIGHT_ARROW, 0},
        {WXK_NUMPAD_DOWN, SoKeyboardEvent::DOWN_ARROW, 0},
        {WXK_NUMPAD_PAGEUP, SoKeyboardEvent::PAGE_UP, 0},
        {WXK_NUMPAD_PAGEDOWN, SoKeyboardEvent::PAGE_DOWN, 0},
        {WXK_NUMPAD_END, SoKeyboardEvent::END, 0},
        {WXK_NUMPAD_INSERT, SoKeyboardEvent::PAD_INSERT, 0},
        {WXK_NUMPAD_DELETE, SoKeyboardEvent::PAD_DELETE, 0},
        {WXK_NUMPAD_MULTIPLY, SoKeyboardEvent::PAD_MULTIPLY, '*'},
        {WXK_NUMPAD_ADD, SoKeyboardEvent::PAD_ADD, '+'},
        {WXK_NUMPAD_SUBTRACT, SoKeyboardEvent::PAD_SUBTRACT, '-'},
        {WXK_NUMPAD_DECIMAL, SoKeyboardEvent::PAD_PERIOD, '.'},
        {WXK_NUMPAD_DIVIDE, SoKeyboardEvent::PAD_DIVIDE, '/'},

        // printable keys: wxWidgets reports the upper case letter
        {(wxKeyCode) ' ', SoKeyboardEvent::SPACE, ' '},
        {(wxKeyCode) 'A', SoKeyboardEvent::A, 'a'},
        {(wxKeyCode) 'B', SoKeyboardEvent::B, 'b'},
        {(wxKeyCode) 'C', SoKeyboardEvent::C, 'c'},
        {(wxKeyCode) 'D', SoKeyboardEvent::D, 'd'},
        {(wxKeyCode) 'E', SoKeyboardEvent::E, 'e'},
        {(wxKeyCode) 'F', SoKeyboardEvent::F, 'f'},
        {(wxKeyCode) 'G', SoKeyboardEvent::G, 'g'},
        {(wxKeyCode) 'H', SoKeyboardEvent::H, 'h'},
        {(wxKeyCode) 'I', SoKeyboardEvent::I, 'i'},
        {(wxKeyCode) 'J', SoKeyboardEvent::J, 'j'},
        {(wxKeyCode) 'K', SoKeyboardEvent::K, 'k'},
        {(wxKeyCode) 'L', SoKeyboardEvent::L, 'l'},
        {(wxKeyCode) 'M', SoKeyboardEvent::M, 'm'},
        {(wxKeyCode) 'N', SoKeyboardEvent::N, 'n'},
        {(wxKeyCode) 'O', SoKeyboardEvent::O, 'o'},
        {(wxKeyCode) 'P', SoKeyboardEvent::P, 'p'},
        {(wxKeyCode) 'Q', SoKeyboardEvent::Q, 'q'},
        {(wxKeyCode) 'R', SoKeyboardEvent::R, 'r'},
        {(wxKeyCode) 'S', SoKeyboardEvent::S, 's'},
        {(wxKeyCode) 'T', SoKeyboardEvent::T, 't'},
        {(wxKeyCode) 'U', SoKeyboardEvent::U, 'u'},
        {(wxKeyCode) 'V', SoKeyboardEvent::V, 'v'},
        {(wxKeyCode) 'W', SoKeyboardEvent::W, 'w'},
        {(wxKeyCode) 'X', SoKeyboardEvent::X, 'x'},
        {(wxKeyCode) 'Y', SoKeyboardEvent::Y, 'y'},
        {(wxKeyCode) 'Z', SoKeyboardEvent::Z, 'z'},
        {(wxKeyCode) '0', SoKeyboardEvent::NUMBER_0, '0'},
        {(wxKeyCode) '1', SoKeyboardEvent::NUMBER_1, '1'},
        {(wxKeyCode) '2', SoKeyboardEvent::NUMBER_2, '2'},
        {(wxKeyCode) '3', SoKeyboardEvent::NUMBER_3, '3'},
        {(wxKeyCode) '4', SoKeyboardEvent::NUMBER_4, '4'},
        {(wxKeyCode) '5', SoKeyboardEvent::NUMBER_5, '5'},
        {(wxKeyCode) '6', SoKeyboardEvent::NUMBER_6, '6'},
        {(wxKeyCode) '7', SoKeyboardEvent::NUMBER_7, '7'},
        {(wxKeyCode) '8', SoKeyboardEvent::NUMBER_8, '8'},
        {(wxKeyCode) '9', SoKeyboardEvent::NUMBER_9, '9'},
        {(wxKeyCode) '\'', SoKeyboardEvent::APOSTROPHE, '\''},
        {(wxKeyCode) ',', SoKeyboardEvent::COMMA, ','},
        {(wxKeyCode) '-', SoKeyboardEvent::MINUS, '-'},
        {(wxKeyCode) '.', SoKeyboardEvent::PERIOD, '.'},
        {(wxKeyCode) '/', SoKeyboardEvent::SLASH, '/'},
        {(wxKeyCode) ';', SoKeyboardEvent::SEMICOLON, ';'},
        {(wxKeyCode) '=', SoKeyboardEvent::EQUAL, '='},
        {(wxKeyCode) '[', SoKeyboardEvent::BRACKETLEFT, '['},
        {(wxKeyCode) '\\', SoKeyboardEvent::BACKSLASH, '\\'},
        {(wxKeyCode) ']', SoKeyboardEvent::BRACKETRIGHT, ']'},
        {(wxKeyCode) '`', SoKeyboardEvent::GRAVE, '`'},
        {(wxKeyCode) '!', SoKeyboardEvent::NUMBER_1, '!'},
        {(wxKeyCode) '"', SoKeyboardEvent::APOSTROPHE, '"'},
        {(wxKeyCode) '#', SoKeyboardEvent::NUMBER_3, '#'},
        {(wxKeyCode) '$', SoKeyboardEvent::NUMBER_4, '$'},
        {(wxKeyCode) '%', SoKeyboardEvent::NUMBER_5, '%'},
        {(wxKeyCode) '&', SoKeyboardEvent::NUMBER_7, '&'},
        {(wxKeyCode) '(', SoKeyboardEvent::NUMBER_9, '('},
        {(wxKeyCode) ')', SoKeyboardEvent::NUMBER_0, ')'},
        {(wxKeyCode) '*', SoKeyboardEvent::NUMBER_8, '*'},
        {(wxKeyCode) '+', SoKeyboardEvent::EQUAL, '+'},
        {(wxKeyCode) ':', SoKeyboardEvent::SEMICOLON, ':'},
        {(wxKeyCode) '<', SoKeyboardEvent::COMMA, '<'},
        {(wxKeyCode) '>', SoKeyboardEvent::PERIOD, '>'},
        {(wxKeyCode) '?', SoKeyboardEvent::SLASH, '?'},
        {(wxKeyCode) '@', SoKeyboardEvent::NUMBER_2, '@'},
        {(wxKeyCode) '^', SoKeyboardEvent::NUMBER_6, '^'},
        {(wxKeyCode) '_', SoKeyboardEvent::MINUS, '_'},
        {(wxKeyCode) '{', SoKeyboardEvent::BRACKETLEFT, '{'},
        {(wxKeyCode) '|', SoKeyboardEvent::BACKSLASH, '|'},
        {(wxKeyCode) '}', SoKeyboardEvent::BRACKETRIGHT, '}'},
        {(wxKeyCode) '~', SoKeyboardEvent::GRAVE, '~'},
        {WXK_NONE, SoKeyboardEvent::ANY, 0}
};

void
SoWxKeyboardP::make_translation_table(void)
{
    // Built once: the keyboards and the tests ask for it when needed.
    if (SoWxKeyboardP::translatetable) return;
    SoWxKeyboardP::translatetable = new SbDict;

    int i = 0;
    while ( SoWxKeyboardP::wxToSoMapping[i].from != WXK_NONE) {
        SoWxKeyboardP::translatetable->enter((unsigned long)SoWxKeyboardP::wxToSoMapping[i].from,
                                             (void *)&SoWxKeyboardP::wxToSoMapping[i]);
        i++;
    }
}
