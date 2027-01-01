// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu_shared.h
//      Purpose :   What every menu has : its text, the lists of files, and its keys.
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
#ifndef MEN_NO_Say
static void _Say(const char *format,...);
#endif
#ifndef MEN_NO_Last
static const char *_Last(const char *name);
#endif
#ifndef MEN_NO_Volume
static void _Volume(char *buffer,int size);
#endif
#ifndef MEN_NO_ChangeVolume
static void _ChangeVolume(int direction);
#endif
#ifndef MEN_NO_Compare
static int _Compare(const void *a,const void *b);
#endif
#ifndef MEN_NO_AddEntry
static void _AddEntry(const char *name,bool isDirectory);
#endif
#ifndef MEN_NO_AddFound
static void _AddFound(const char *name,bool isDirectory,bool isWanted);
#endif
#ifndef MEN_NO_Print
static void _Print(int row,int column,const char *s);
#endif
#ifndef MEN_NO_DrawCharacter
static void _DrawCharacter(uint8_t *fb,int column,int row,uint8_t c,uint32_t ink,uint32_t paper);
#endif
#ifndef MEN_NO_IsOther
static bool _IsOther(int row);
#endif
#ifndef MEN_NO_BrowseKey
static void _BrowseKey(uint8_t code);
#endif

#ifndef MEN_OWN_Say
static void _Say(const char *format,...) {
    va_list args;
    va_start(args,format);
    vsnprintf(message,sizeof(message),format,args);
    va_end(args);
}
#endif

#ifndef MEN_OWN_Last
static const char *_Last(const char *name) {                                        // Without its directory
    const char *slash = strrchr(name,'/');
    return (slash == NULL || slash[1] == '\0') ? name : slash + 1;
}
#endif

#ifndef MEN_OWN_Volume
static void _Volume(char *buffer,int size) { snprintf(buffer,size,"%d%%",SETGetVolume()); }
#endif

#ifndef MEN_OWN_ChangeVolume
static void _ChangeVolume(int direction) { SETSetVolume((SETGetVolume() / 10 * 10 + direction * 10 + 110) % 110); }
#endif

#ifndef MEN_OWN_Compare
static int _Compare(const void *a,const void *b) {
    const ENTRY *ea = a,*eb = b;
    if (ea->isDirectory != eb->isDirectory) return ea->isDirectory ? -1 : 1;
    if (ea->isOther != eb->isOther) return ea->isOther ? 1 : -1;
    return strcasecmp(ea->name,eb->name);
}
#endif

#ifndef MEN_OWN_AddEntry
static void _AddEntry(const char *name,bool isDirectory) {
    strcpy(entries[entryCount].name,name);
    entries[entryCount].isOther = false;entries[entryCount++].isDirectory = isDirectory;
}
#endif

#ifndef MEN_OWN_AddFound
/**
 * @brief      Add what is in the directory. All of it is shown, so that one with nothing for this in it doesn't look
 *             empty. What can't be used is grey, after the rest, and doesn't take the last quarter of the room.
 */
static void _AddFound(const char *name,bool isDirectory,bool isWanted) {
    if (!isDirectory && !isWanted && entryCount >= MAX_ENTRIES * 3 / 4) return;
    _AddEntry(name,isDirectory);
    entries[entryCount - 1].isOther = !isDirectory && !isWanted;
}
#endif

#ifndef MEN_OWN_Print
static void _Print(int row,int column,const char *s) {
    for (;*s != '\0' && column < COLUMNS;column++,s++) if (column >= 0) text[row][column] = *s;
}
#endif

#ifndef MEN_OWN_DrawCharacter
/**
 * @brief      Draw a character on the frame buffer.
 */
static void _DrawCharacter(uint8_t *fb,int column,int row,uint8_t c,uint32_t ink,uint32_t paper) {
    uint8_t *start = fb + (BOX_Y + (row + 1) * CELL_HEIGHT) * DSP_STRIDE + (BOX_X + (column + 1) * CELL_WIDTH) * DSP_BYTES_PER_PIXEL;
    const uint8_t *glyph = commonFont + ((c < 0x20 || c > 0x7E ? '?' : c) - 0x20) * 5;
    for (int line = 0;line < CELL_HEIGHT;line++) {
        uint8_t *p = start + line * DSP_STRIDE;
        for (int i = 0;i < CELL_WIDTH;i++) {
            const bool on = i / SCALE < 5 && (glyph[i / SCALE] & (1 << (line / SCALE)));
            const uint32_t colour = on ? ink : paper;
            *p++ = colour;*p++ = colour >> 8;*p++ = colour >> 16;
        }
    }
}
#endif

#ifndef MEN_OWN_IsOther
/**
 * @brief      Is a row of the list a file that can't be used ?
 */
static bool _IsOther(int row) {
    const int i = top + row - FIRST_ROW;
    return browsing && row >= FIRST_ROW && row < FIRST_ROW + LIST_ROWS && i < entryCount && entries[i].isOther;
}
#endif

#ifndef MEN_OWN_BrowseKey
/**
 * @brief      A key, when the list of files is shown.
 */
static void _BrowseKey(uint8_t code) {
    switch (code) {
        case KEY_UP:        entry--;break;
        case KEY_DOWN:      entry++;break;
        case KEY_PAGEUP:    entry -= LIST_ROWS;break;
        case KEY_PAGEDOWN:  entry += LIST_ROWS;break;
        case KEY_ENTER: case KEY_KPENTER: _ChooseEntry();break;
        case KEY_ESC:       browsing = false;break;
        default:
            if (code >= KEY_A && code <= KEY_Z) for (int i = 1;i <= entryCount;i++) { // The first name with that letter, or the next
                const int e = (entry + i) % entryCount;
                if ((entries[e].name[0] | 0x20) == code - KEY_A + 'a') { entry = e;break; }
            }
    }
    if (entry >= entryCount) entry = entryCount - 1;
    if (entry < 0) entry = 0;
}
#endif

#ifndef MEN_OWN_MENUpdate
/**
 * @brief      Use any keys pressed, and draw it if it has changed. Call it all the time.
 *
 * @return     true if it is open, so the machine is stopped.
 */
bool MENUpdate(void) {
    while (keysOut != __atomic_load_n(&keysIn,__ATOMIC_ACQUIRE)) {
        const uint8_t code = keyQueue[keysOut++ % KEYS];
        if (code == KEY_SYSRQ) { if (open) _Close(); else _Open(); }
        else if (open) {
            changed = true;message[0] = '\0';
            if (browsing) _BrowseKey(code); else _MenuKey(code);
        }
    }
    if (open && changed) { changed = false;_Draw(); }
    return open;
}
#endif

#ifndef MEN_OWN_MENKey
/**
 * @brief      A key has been pressed (in the keyboard's handler).
 *
 * @param[in]  code  Its USB code
 *
 * @return     true if it is for the menu, and the machine shouldn't have it.
 */
bool MENKey(uint8_t code) {
    if (!open && code != KEY_SYSRQ) return false;
    keyQueue[keysIn % KEYS] = code;
    __atomic_store_n(&keysIn,keysIn + 1,__ATOMIC_RELEASE);
    return true;
}
#endif
