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

// SoWxWalkViewer: walk among the columns of a courtyard. Keep the left
// button pressed and move the mouse up and down to walk, left and right to
// turn; the "Height" wheel moves the eye up and down.

#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/viewers/SoWxWalkViewer.h>
#include <Inventor/nodes/SoCube.h>
#include <Inventor/nodes/SoCylinder.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoSeparator.h>
#include <Inventor/nodes/SoTranslation.h>

int
main(int, char ** argv)
{
    wxWindow * window = SoWx::init(argv[0]);
    if (window == NULL) return 1;

    SoSeparator * root = new SoSeparator;
    root->ref();
    // the floor, at y = 0
    SoSeparator * floor = new SoSeparator;
    SoTranslation * down = new SoTranslation;
    down->translation.setValue(0.0f, -0.05f, 0.0f);
    SoCube * slab = new SoCube;
    slab->width = 20.0f;
    slab->height = 0.1f;
    slab->depth = 20.0f;
    floor->addChild(down);
    floor->addChild(slab);
    root->addChild(floor);
    // two rows of columns, 3 high
    SoMaterial * stone = new SoMaterial;
    stone->diffuseColor.setValue(0.8f, 0.7f, 0.5f);
    root->addChild(stone);
    for (int i = 0; i < 8; i++) {
        SoSeparator * column = new SoSeparator;
        SoTranslation * place = new SoTranslation;
        place->translation.setValue(i % 2 ? 3.0f : -3.0f, 1.5f, -8.0f + 2.0f * (i / 2) * 2.0f);
        SoCylinder * shaft = new SoCylinder;
        shaft->radius = 0.3f;
        shaft->height = 3.0f;
        column->addChild(place);
        column->addChild(shaft);
        root->addChild(column);
    }

    SoWxWalkViewer * viewer = new SoWxWalkViewer(window);
    viewer->setSceneGraph(root);
    viewer->setTitle("Walk Viewer");
    viewer->show();
    SoWx::show(window);

    SoWx::mainLoop();

    delete viewer;
    root->unref();
    return 0;
}
