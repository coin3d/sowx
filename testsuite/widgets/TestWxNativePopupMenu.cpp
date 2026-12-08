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

#define BOOST_TEST_NO_LIB 1
#include <boost/test/unit_test.hpp>
#include "Inventor/Wx/SoWx.h"
#include "Inventor/Wx/widgets/SoWxPopupMenu.h"

BOOST_AUTO_TEST_SUITE(TestWxNativePopupMenu)

// The menus are real wxMenu objects: wxWidgets is initialized in
// TestSuiteMain.cpp.

BOOST_AUTO_TEST_CASE(itemsAreEnabledByDefault) {
    SoWxPopupMenu * menu = SoWxPopupMenu::createInstance();
    const int root = menu->newMenu("root", 0);
    const int item = menu->newMenuItem("item");
    // before and after being attached to a menu
    BOOST_CHECK(menu->getMenuItemEnabled(item));
    menu->addMenuItem(root, item);
    BOOST_CHECK(menu->getMenuItemEnabled(item));
    BOOST_CHECK(!menu->getMenuItemMarked(item));

    menu->setMenuItemEnabled(item, FALSE);
    BOOST_CHECK(!menu->getMenuItemEnabled(item));
    delete menu;
}

BOOST_AUTO_TEST_CASE(markedItemsAreToggles) {
    SoWxPopupMenu * menu = SoWxPopupMenu::createInstance();
    const int root = menu->newMenu("root", 0);
    const int item = menu->newMenuItem("item");
    // marked before being attached: the mark must survive the attach
    menu->setMenuItemMarked(item, TRUE);
    menu->addMenuItem(root, item);
    BOOST_CHECK(menu->getMenuItemMarked(item));
    menu->setMenuItemMarked(item, FALSE);
    BOOST_CHECK(!menu->getMenuItemMarked(item));
    delete menu;
}

BOOST_AUTO_TEST_CASE(radioGroupItems) {
    SoWxPopupMenu * menu = SoWxPopupMenu::createInstance();
    const int root = menu->newMenu("root", 0);
    const int a = menu->newMenuItem("a");
    const int b = menu->newMenuItem("b");
    menu->addMenuItem(root, a);
    menu->addMenuItem(root, b);
    const int group = menu->newRadioGroup();
    menu->addRadioGroupItem(group, a);
    menu->addRadioGroupItem(group, b);

    menu->setMenuItemMarked(a, TRUE);
    BOOST_CHECK(menu->getMenuItemMarked(a));
    BOOST_CHECK(!menu->getMenuItemMarked(b));
    // marking an item of the group unmarks the others
    menu->setMenuItemMarked(b, TRUE);
    BOOST_CHECK(!menu->getMenuItemMarked(a));
    BOOST_CHECK(menu->getMenuItemMarked(b));
    BOOST_CHECK_EQUAL(menu->getRadioGroupSize(group), 2);
    delete menu;
}

BOOST_AUTO_TEST_CASE(separatorAfterSubmenu) {
    SoWxPopupMenu * menu = SoWxPopupMenu::createInstance();
    const int root = menu->newMenu("root", 0);
    const int sub = menu->newMenu("sub");
    const int subitem = menu->newMenuItem("subitem");
    const int item = menu->newMenuItem("item");
    menu->addMenuItem(sub, subitem);
    menu->addMenu(root, sub);
    menu->addSeparator(root);
    menu->addMenuItem(root, item);
    BOOST_CHECK_EQUAL(menu->getMenu("sub"), sub);
    BOOST_CHECK_EQUAL(menu->getMenuItem("item"), item);
    delete menu;
}

BOOST_AUTO_TEST_CASE(popupMenuLifeCycle) {
    SoWxPopupMenu * menu = SoWxPopupMenu::createInstance();
    BOOST_REQUIRE(menu != 0);

    const int root = menu->newMenu("root", 0);
    const int sub = menu->newMenu("sub");
    const int sub2 = menu->newMenu("sub2");

    const int item1 = menu->newMenuItem("item1");
    const int item2 = menu->newMenuItem("item2");
    const int item3 = menu->newMenuItem("item3");

    // submenus appended and inserted at a position
    menu->addMenu(root, sub);
    menu->addMenu(root, sub2, 0);

    // separators appended (default position) and inserted
    menu->addMenuItem(root, item1);
    menu->addSeparator(root);
    menu->addSeparator(root, 1);
    menu->addMenuItem(sub, item2);
    menu->addMenuItem(sub2, item3);

    // items are not marked unless requested
    BOOST_CHECK(!menu->getMenuItemMarked(item1));
    menu->setMenuItemMarked(item1, TRUE);
    BOOST_CHECK(menu->getMenuItemMarked(item1));
    menu->setMenuItemMarked(item1, FALSE);
    BOOST_CHECK(!menu->getMenuItemMarked(item1));

    // enabling does not change the mark
    BOOST_CHECK(menu->getMenuItemEnabled(item2));
    menu->setMenuItemEnabled(item2, FALSE);
    BOOST_CHECK(!menu->getMenuItemEnabled(item2));
    BOOST_CHECK(!menu->getMenuItemMarked(item2));
    menu->setMenuItemEnabled(item2, TRUE);
    BOOST_CHECK(menu->getMenuItemEnabled(item2));

    // titles
    menu->setMenuItemTitle(item1, "first");
    BOOST_CHECK_EQUAL(std::string(menu->getMenuItemTitle(item1)), "first");
    menu->setMenuTitle(sub, "submenu");
    BOOST_CHECK_EQUAL(std::string(menu->getMenuTitle(sub)), "submenu");

    // detach and attach again
    menu->removeMenuItem(item1);
    menu->addMenuItem(root, item1);
    menu->removeMenu(sub2);
    menu->addMenu(root, sub2);
    // a detached submenu must be deleted too
    menu->removeMenu(sub);

    // must not double delete the attached submenus
    delete menu;
}

BOOST_AUTO_TEST_SUITE_END()
