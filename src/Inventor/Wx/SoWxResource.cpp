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

#include "Inventor/Wx/SoWxResource.h"

#include <wx/config.h>
#include <wx/window.h>

#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <list>
#include <string>
#include <vector>

class SoWxResourceP {
public:
    // The groups to search, the most specific first: /SoWx/a/b/c,
    // /SoWx/a/b, /SoWx/a, /SoWx.
    std::vector<wxString> groups;
    // the strings returned by getResource(char *&)
    mutable std::list<std::string> strings;

    // The values of resName in the groups, then of resClass: the first one
    // that parse() accepts wins.
    template <class T, class Parse>
    SbBool find(const char * resName, const char * resClass, T & value, Parse parse) const {
        wxConfigBase * config = wxConfigBase::Get();
        if (!config) return FALSE;
        const char * keys[2] = { resName, resClass };
        for (int k = 0; k < 2; k++) {
            if (!keys[k] || !*keys[k]) continue;
            for (size_t g = 0; g < this->groups.size(); g++) {
                wxString text;
                if (!config->Read(this->groups[g] + "/" + wxString::FromUTF8(keys[k]), &text)) continue;
                T parsed;
                if (parse(std::string(text.utf8_str()), parsed)) {
                    value = parsed;
                    return TRUE;
                }
            }
        }
        return FALSE;
    }
};

namespace {

std::string
trim(const std::string & s) {
    const size_t b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return std::string();
    const size_t e = s.find_last_not_of(" \t");
    return s.substr(b, e - b + 1);
}

bool
parseLong(const std::string & text, long min, long max, long & value) {
    const std::string t = trim(text);
    if (t.empty()) return false;
    char * end = NULL;
    errno = 0;
    const long v = std::strtol(t.c_str(), &end, 0);
    if (errno != 0 || *end != '\0' || v < min || v > max) return false;
    value = v;
    return true;
}

bool
parseFloat(const std::string & text, float & value) {
    const std::string t = trim(text);
    if (t.empty()) return false;
    char * end = NULL;
    errno = 0;
    const double v = std::strtod(t.c_str(), &end);
    if (errno != 0 || *end != '\0') return false;
    value = (float) v;
    return true;
}

bool
parseColor(const std::string & text, SbColor & color) {
    const std::string t = trim(text);
    if (t.size() == 7 && t[0] == '#') {
        char * end = NULL;
        const unsigned long rgb = std::strtoul(t.c_str() + 1, &end, 16);
        if (*end != '\0') return false;
        color.setValue(((rgb >> 16) & 0xff) / 255.0f,
                       ((rgb >> 8) & 0xff) / 255.0f,
                       (rgb & 0xff) / 255.0f);
        return true;
    }
    float c[3];
    const char * p = t.c_str();
    for (int i = 0; i < 3; i++) {
        char * end = NULL;
        errno = 0;
        const double v = std::strtod(p, &end);
        if (end == p || errno != 0 || v < 0.0 || v > 1.0) return false;
        c[i] = (float) v;
        p = end;
    }
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0') return false;
    color.setValue(c[0], c[1], c[2]);
    return true;
}

bool
parseBool(const std::string & text, SbBool & value) {
    std::string t = trim(text);
    for (size_t i = 0; i < t.size(); i++) t[i] = (char) std::tolower((unsigned char) t[i]);
    if (t == "true" || t == "yes" || t == "on" || t == "1") { value = TRUE; return true; }
    if (t == "false" || t == "no" || t == "off" || t == "0") { value = FALSE; return true; }
    return false;
}

} // namespace

SoWxResource::SoWxResource(wxWindow * widget) {
    this->pimpl = new SoWxResourceP;
    // the names from the top-level window down to the widget
    std::vector<wxString> names;
    for (wxWindow * w = widget; w != NULL; w = w->GetParent()) {
        wxString name = w->GetName();
        name.Replace("/", "_");
        names.insert(names.begin(), name);
        if (w->IsTopLevel()) break;
    }
    wxString group = "/SoWx";
    std::vector<wxString> groups(1, group);
    for (size_t i = 0; i < names.size(); i++) {
        group += "/" + names[i];
        groups.push_back(group);
    }
    this->pimpl->groups.assign(groups.rbegin(), groups.rend());
}

void
SoWxResource::DumpInternals(void) const {
    std::printf("SoWxResource: %u groups searched\n",
                (unsigned) this->pimpl->groups.size());
    for (size_t g = 0; g < this->pimpl->groups.size(); g++) {
        std::printf("  %s\n", (const char *) this->pimpl->groups[g].utf8_str());
    }
}

SoWxResource::~SoWxResource() {
    delete this->pimpl;
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, SbColor & c) const {
    return this->pimpl->find(resName, resClass, c, parseColor);
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, short & i) const {
    return this->pimpl->find(resName, resClass, i, [](const std::string & t, short & v) {
        long l = 0;
        if (!parseLong(t, SHRT_MIN, SHRT_MAX, l)) return false;
        v = (short) l;
        return true;
    });
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, unsigned short & u) const {
    return this->pimpl->find(resName, resClass, u, [](const std::string & t, unsigned short & v) {
        long l = 0;
        if (!parseLong(t, 0, USHRT_MAX, l)) return false;
        v = (unsigned short) l;
        return true;
    });
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, char *& s) const {
    std::string text;
    const SbBool found = this->pimpl->find(resName, resClass, text,
                                           [](const std::string & t, std::string & v) {
        v = t;
        return true;
    });
    if (!found) return FALSE;
    this->pimpl->strings.push_back(text);
    s = &this->pimpl->strings.back()[0];
    return TRUE;
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, SbBool & b) const {
    return this->pimpl->find(resName, resClass, b, parseBool);
}

SbBool
SoWxResource::getResource(const char * resName, const char * resClass, float & f) const {
    return this->pimpl->find(resName, resClass, f, parseFloat);
}
