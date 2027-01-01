// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu_keys_shared.h
//      Purpose :   What the keys do in a menu : this is included after its list of items.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      This is code, for one file of each system to include, after its own includes, constants and variables. What they all
//      have is always here. A system that hasn't one of the others, or has its own, defines MEN_OWN_<name> first.
//

#pragma once

//
//      (They are used before they are met.)
//
#ifndef MEN_NO_MenuKey
static void _MenuKey(uint8_t code);
#endif

#ifndef MEN_OWN_MenuKey
/**
 * @brief      A key, when the menu is.
 */
static void _MenuKey(uint8_t code) {
    const ITEM *item = &items[selected];
    int direction = (code == KEY_LEFT) ? -1 : 1;
    switch (code) {
        case KEY_UP: case KEY_DOWN:                                                 // Past any gap, and round
            direction = (code == KEY_UP) ? ITEMS - 1 : 1;
            do { selected = (selected + direction) % ITEMS; } while (items[selected].name == NULL);
            break;
        case KEY_ENTER: case KEY_KPENTER:
            if (item->choose != NULL) { item->choose();break; }
            // Fall through : the same as right
            __attribute__((fallthrough));
        case KEY_LEFT: case KEY_RIGHT:
            if (item->change != NULL) { item->change(direction);settingsChanged = true; }
            break;
        case KEY_ESC:
            _Close();break;
    }
}
#endif
