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

/*!
  \class WxNativePopupMenu Inventor/Wx/widgets/WxNativePopupMenu.h
  \brief The WxNativePopupMenu class implements a common interface for pop-up
  menu management for all the Coin GUI toolkit libraries.
*/

#include "WxNativePopupMenu.h"
#include "sowxdefs.h"

struct MenuRecord {
    int menuid;
    std::string name;
    std::string title;
    wxMenu* menu;
    wxMenu* parent;
    wxMenuItem* item; // item of the submenu in parent (NULL if detached)
};
struct ItemRecord {
    int itemid;
    int flags;
    std::string name;
    std::string title;
    wxMenu* parent;
    wxMenuItem * action;
};

#define ITEM_MARKED       0x0001
#define ITEM_SEPARATOR    0x0002
#define ITEM_ENABLED      0x0004

/*!
  The constructor.
*/
WxNativePopupMenu::WxNativePopupMenu(void) {
    this->menus = new SbPList;
    this->items = new SbPList;
}

/*!
  Destructor.
*/
WxNativePopupMenu::~WxNativePopupMenu() {
    const int numMenus = this->menus->getLength();

    int i;
    for (i = 0; i < numMenus; i++) {
        MenuRecord * rec = (MenuRecord *) (*this->menus)[i];
        // An attached submenu is owned (and deleted) by its parent menu:
        // delete only the menus that are not attached (the root included).
        if (rec->parent == NULL) {
            delete rec->menu;
        }
        delete rec;
    }

    const int numItems = this->items->getLength();
    for (i = 0; i < numItems; i++) {
        ItemRecord * rec = (ItemRecord *) (*this->items)[i];
        delete rec;
    }

    delete this->menus;
    delete this->items;

}

/*!
*/
int
WxNativePopupMenu::newMenu(const char * name,
                           int menuid) {
    // FIXME: this function is the same in the other So-libraries --

    int id = menuid;
    if (id == -1) {
        id = 1;
        while (this->getMenuRecord(id) != NULL) id++;
    } else {
        assert(this->getMenuRecord(id) == NULL &&
               "requested menuid already taken");
    }

    // id contains ok ID
    MenuRecord * rec = this->createMenuRecord(name);
    rec->menuid = id;
    this->menus->append((void *) rec);
    return id;
}

/*!
*/
int
WxNativePopupMenu::getMenu(const char * name) {
    const int numMenus = this->menus->getLength();
    int i;
    for (i = 0; i < numMenus; i++) {
        MenuRecord * rec = (MenuRecord *) (*this->menus)[i];
        if (rec->name == name)
            return rec->menuid;
    }
    return -1;
}

/*!
*/
void
WxNativePopupMenu::setMenuTitle(int menuid,
                                const char * title) {
    MenuRecord * rec = this->getMenuRecord(menuid);
    assert(rec && "no such menu");
    rec->title = title;

    if (rec->parent && rec->item)  {
        rec->item->SetItemLabel(rec->title);
    }
}

/*!
*/
const char *
WxNativePopupMenu::getMenuTitle(int menuid) {
    MenuRecord * rec = this->getMenuRecord(menuid);
    assert(rec && "no such menu");
    return rec->title.c_str();
}

/*!
*/
int
WxNativePopupMenu::newMenuItem(const char * name,
                               int itemid) {
    int id = itemid;
    if (id == -1) {
        id = 1;
        while (this->getItemRecord(id) != NULL) id++;
    } else {
        assert(this->getItemRecord(itemid) == NULL &&
               "requested itemid already taken");
    }
    ItemRecord * rec = createItemRecord(name);
    rec->itemid = id;
    this->items->append(rec);
    return id;
}

/*!
*/
int
WxNativePopupMenu::getMenuItem(const char * name) {
    const int numItems = this->items->getLength();
    int i;
    for (i = 0; i < numItems; i++) {
        ItemRecord * rec = (ItemRecord *) (*this->items)[i];
        if (rec->name == name)
            return rec->itemid;
    }
    return -1;
}

/*!
*/
void
WxNativePopupMenu::setMenuItemTitle(int itemid,
                                    const char * title) {
    ItemRecord * rec = this->getItemRecord(itemid);
    assert(rec && "no such menu");
    rec->title = title;
    if (rec->parent && rec->action) {
        rec->action->SetItemLabel(rec->title);
    }
}

/*!
*/
const char *
WxNativePopupMenu::getMenuItemTitle(int itemid) {
    ItemRecord * rec = this->getItemRecord(itemid);
    assert(rec && "no such menu");
    return rec->title.c_str();
}

/*!
*/
void
WxNativePopupMenu::setMenuItemEnabled(int itemid,
                                      SbBool enabled) {
    ItemRecord * rec = this->getItemRecord(itemid);
    if (rec == NULL)
        return;
    if (enabled)
        rec->flags |= ITEM_ENABLED;
    else
        rec->flags &= ~ITEM_ENABLED;

    if (rec->parent && rec->action) {
        rec->action->Enable(enabled ? true : false);
    }
}

/*!
*/
SbBool
WxNativePopupMenu::getMenuItemEnabled(int itemid) {
    ItemRecord * rec = this->getItemRecord(itemid);

    if (rec) {
        if (rec->parent && rec->action)
            return (rec->action->IsEnabled());
        return (rec->flags & ITEM_ENABLED) ? TRUE : FALSE;
    }
    return (FALSE);
}

/*!
*/
void
WxNativePopupMenu::_setMenuItemMarked(int itemid, SbBool marked) {
    ItemRecord * rec = this->getItemRecord(itemid);
    if (rec == NULL)
        return;
    if (marked)
        rec->flags |= ITEM_MARKED;
    else
        rec->flags &= ~ITEM_MARKED;

    if (rec->parent  && rec->action) {
        rec->action->Check(marked != 0);
    }
}

/*!
*/
SbBool
WxNativePopupMenu::getMenuItemMarked( int itemid) {
    ItemRecord * rec = this->getItemRecord(itemid);
    assert(rec && "no such menu");
    if (rec->parent == NULL || rec->action == NULL)
        return (rec->flags & ITEM_MARKED) ? TRUE : FALSE;

    return (rec->action->IsChecked());
}

/*!
*/
void
WxNativePopupMenu::addMenu(int menuid,
                           int submenuid,
                           int pos) {
    MenuRecord * super = this->getMenuRecord(menuid);
    MenuRecord * sub = this->getMenuRecord(submenuid);
    assert(super && sub && "no such menu");

    wxMenuItem* action = 0;
    if (pos == -1) {
        action = super->menu->AppendSubMenu(sub->menu, sub->title);
    }
    else {
        action = super->menu->Insert(pos, wxID_ANY, sub->title, sub->menu);
    }
    assert(action);
    sub->item = action;
    sub->parent = super->menu;
}

/*!
*/
void
WxNativePopupMenu::addMenuItem(int menuid,
                               int itemid,
                               int pos) {
    MenuRecord * menu = this->getMenuRecord(menuid);
    assert(menu && "invalid parent menu id");
    ItemRecord * item = this->getItemRecord(itemid);
    assert(item && "invalid child menu id");

    if (pos == -1) {
        item->action = menu->menu->AppendCheckItem(itemid, item->title);
    }
    else {
        item->action =  menu->menu->InsertCheckItem(pos,itemid,  item->title);
    }
    assert(item->action);
    item->parent = menu->menu;

    item->action->Check((item->flags & ITEM_MARKED) ? true : false);
    item->action->Enable((item->flags & ITEM_ENABLED) ? true : false);
}

void
WxNativePopupMenu::addSeparator(int menuid,
                                int pos) {
    MenuRecord * menu = this->getMenuRecord(menuid);
    assert(menu && "no such menu");

    ItemRecord * rec = createItemRecord("separator");
    if (pos == -1)
        menu->menu->AppendSeparator();
    else
        menu->menu->InsertSeparator(pos);
    rec->flags |= ITEM_SEPARATOR;
    this->items->append(rec);
}

/*!
  This method removes the submenu with the given \a menuid.

  A removed menu can be attached again later - its menu id will still be
  allocated.
*/
void
WxNativePopupMenu::removeMenu(int menuid) {
    MenuRecord * rec = this->getMenuRecord(menuid);
    assert(rec && "no such menu");

    if (rec->menuid == 0) {
#if SOWX_DEBUG && 0
        SoDebugError::postInfo("WxNativePopupMenu::RemoveMenu", "can't remove root");
#endif
        return;
    }
    if (rec->parent == NULL) {
#if SOWX_DEBUG && 0
        SoDebugError::postInfo("WxNativePopupMenu::RemoveMenu", "menu not attached");
#endif
        return;
    }
    // Detach the submenu from its item before deleting the item, so that the
    // menu can be attached again later.
    wxMenuItem * item = rec->item ? rec->parent->Remove(rec->item) : NULL;
    if (item) {
        item->SetSubMenu(NULL);
        delete item;
    }
    rec->item = NULL;
    rec->parent = NULL;
}

/*!
  This method removes the menu item with the given \a itemid.

  A removed menu item can be attached again later - its item id will still
  be allocated.
*/
void
WxNativePopupMenu::removeMenuItem(int itemid) {
    ItemRecord * rec = this->getItemRecord(itemid);
    assert(rec && "no such item");

    if (rec->parent == NULL) {
#if SOWX_DEBUG && 0
        SoDebugError::postInfo("WxNativePopupMenu::RemoveMenu", "item not attached");
#endif
        return;
    }
    if (rec->action) {
        delete rec->parent->Remove(rec->action);
    }
    rec->action = NULL;
    rec->parent = NULL;
}

// Doc in superclass.
void
WxNativePopupMenu::popUp(wxWindow * inside, int x, int y) {
    MenuRecord * rec = this->getMenuRecord(0);
    if (!rec || !inside)
        return;
    // x and y are in the physical pixels of the GL area: wxWidgets uses
    // logical (client) coordinates.
    const double scale = inside->GetContentScaleFactor();
    inside->PopupMenu(rec->menu, wxPoint((int) (x / scale), (int) (y / scale)));
}

/*!
*/
MenuRecord *
WxNativePopupMenu::getMenuRecord(int menuid) {
    const int numMenus = this->menus->getLength();
    int i;
    for (i = 0; i < numMenus; i++)
        if (((MenuRecord *) (*this->menus)[i])->menuid == menuid)
            return (MenuRecord *) (*this->menus)[i];
    return (MenuRecord *) NULL;
}

/*!
*/
ItemRecord *
WxNativePopupMenu::getItemRecord(int itemid) {
    const int numItems = this->items->getLength();
    for (int i = 0; i < numItems; i++) {
        const int recid = ((ItemRecord *) (*this->items)[i])->itemid;
        if (recid == itemid) {
            return (ItemRecord *) (*this->items)[i];
        }
    }
    return (ItemRecord *) NULL;
}

/*!
*/
MenuRecord *
WxNativePopupMenu::createMenuRecord(const char * name) {
    MenuRecord * rec = new MenuRecord;
    rec->menuid = -1;
    rec->name =  name;
    rec->title = name;

    rec->menu = new  wxMenu("");
    rec->menu->Bind(wxEVT_MENU, &WxNativePopupMenu::itemActivation, this);

    rec->parent = NULL;
    rec->item = NULL;
    return rec;
}

/*!
*/
ItemRecord *
WxNativePopupMenu::createItemRecord(const char * name) {
    ItemRecord * rec = new ItemRecord;
    rec->itemid = -1;
    rec->flags = ITEM_ENABLED;
    rec->name = name;
    rec->title =  name;
    rec->parent = NULL;
    rec->action = NULL;
    return rec;
}

void
WxNativePopupMenu::itemActivation(wxCommandEvent& action) {
    ItemRecord *rec = this->getItemRecord(action.GetId());
    if (rec == NULL) {
        action.Skip();
        return;
    }
    inherited::invokeMenuSelection(rec->itemid);
}

