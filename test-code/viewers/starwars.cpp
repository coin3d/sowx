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

// Text crawling into the distance over a field of stars, in the style of
// the opening of a well known space film. A render area without viewer:
// the camera does not move.
// Usage: starwars [file.txt] (the lines of the file, or a text of SoWx)

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/SbTime.h>
#include <Inventor/nodes/SoCoordinate3.h>
#include <Inventor/nodes/SoDrawStyle.h>
#include <Inventor/nodes/SoFont.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoPointSet.h>
#include <Inventor/nodes/SoRotationXYZ.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoText3.h>
#include <Inventor/nodes/SoTranslation.h>
#include <Inventor/sensors/SoTimerSensor.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

const char * const defaultText[] = {
    "SoWx",
    "",
    "Episode 0.7",
    "",
    "A NEW VIEWER",
    "",
    "It is a period of portable code.",
    "Scene graphs, built with Coin,",
    "have found a new home among",
    "the native windows of wxWidgets.",
    "",
    "Examiner, plane, fly and walk",
    "viewers now run on Linux,",
    "Windows and macOS alike, while",
    "the thumbwheels spin and the",
    "popup menu waits for a",
    "right click to restore",
    "freedom to the 3D view...",
};

struct Crawl {
    SoTranslation * translation;
    float end;
};

void
crawlCB(void * data, SoSensor *) {
    Crawl * crawl = static_cast<Crawl *>(data);
    SbVec3f t = crawl->translation->translation.getValue();
    t[1] += 0.02f;
    if (t[1] > crawl->end) t[1] = -8.0f;
    crawl->translation->translation = t;
}

SoSeparator *
stars(void) {
    SoSeparator * sep = new SoSeparator;
    SoCoordinate3 * coords = new SoCoordinate3;
    std::srand(1);
    for (int i = 0; i < 400; i++) {
        const float x = -30.0f + 60.0f * (std::rand() / (float) RAND_MAX);
        const float y = -30.0f + 60.0f * (std::rand() / (float) RAND_MAX);
        coords->point.set1Value(i, x, y, -40.0f);
    }
    SoDrawStyle * style = new SoDrawStyle;
    style->pointSize = 2.0f;
    SoMaterial * white = new SoMaterial;
    white->diffuseColor.setValue(1, 1, 1);
    white->emissiveColor.setValue(1, 1, 1);
    sep->addChild(white);
    sep->addChild(style);
    sep->addChild(coords);
    sep->addChild(new SoPointSet);
    return sep;
}

} // namespace

int
main(int argc, char ** argv)
{
    wxWindow * window = SoWx::init(argv[0]);
    if (window == NULL) return 1;   // no display: SoWx::init() failed

    std::vector<std::string> lines;
    if (argc > 1) {
        std::ifstream in(argv[1]);
        if (!in) {
            std::fprintf(stderr, "Cannot read %s\n", argv[1]);
            return 1;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            lines.push_back(line);
        }
    } else {
        lines.assign(defaultText, defaultText + sizeof(defaultText) / sizeof(defaultText[0]));
    }

    SoSeparator * root = new SoSeparator;
    root->ref();

    SoPerspectiveCamera * camera = new SoPerspectiveCamera;
    camera->position.setValue(0, 0, 10);
    camera->heightAngle = 0.8f;
    camera->nearDistance = 0.5f;
    camera->farDistance = 100.0f;
    root->addChild(camera);
    root->addChild(stars());

    SoSeparator * text = new SoSeparator;
    SoRotationXYZ * tilt = new SoRotationXYZ;
    tilt->axis = SoRotationXYZ::X;
    tilt->angle = -1.1f;
    SoTranslation * translation = new SoTranslation;
    translation->translation.setValue(0, -8, 0);
    SoMaterial * yellow = new SoMaterial;
    yellow->diffuseColor.setValue(1.0f, 0.85f, 0.1f);
    yellow->emissiveColor.setValue(1.0f, 0.85f, 0.1f);
    SoFont * font = new SoFont;
    font->name = "Times-Roman";
    font->size = 1.0f;
    SoText3 * text3 = new SoText3;
    text3->justification = SoText3::CENTER;
    text3->parts = SoText3::FRONT;
    for (size_t i = 0; i < lines.size(); i++) {
        text3->string.set1Value((int) i, lines[i].c_str());
    }
    text->addChild(tilt);
    text->addChild(translation);
    text->addChild(yellow);
    text->addChild(font);
    text->addChild(text3);
    root->addChild(text);

    SoWxRenderArea * area = new SoWxRenderArea(window);
    area->setBackgroundColor(SbColor(0, 0, 0));
    area->setSceneGraph(root);
    area->setTitle("SoWx crawl");
    area->show();
    SoWx::show(window);
    window->SetClientSize(800, 600);

    Crawl crawl = { translation, lines.size() * 1.5f + 20.0f };
    SoTimerSensor * timer = new SoTimerSensor(crawlCB, &crawl);
    timer->setInterval(SbTime(1.0 / 60.0));
    timer->schedule();

    SoWx::mainLoop();

    delete timer;
    delete area;
    root->unref();
    return 0;
}
