// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      debugger_shared.h
//      Purpose :   What every debugger.c has : stopping, its keys, and what it is told about the machine.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      This is code, for one file of each system to include, after its own includes, constants and variables. What they all
//      have is always here. A system that hasn't one of the others, or has its own, defines DBG_OWN_<name> first.
//

#pragma once

//
//      (They are used before they are met.)
//
#ifndef DBG_NO_Redraw
static void _Redraw(void);
#endif
#ifndef DBG_NO_TakeKeys
static void _TakeKeys(void);
#endif

#ifndef DBG_OWN_DBGSetMachine
/**
 * @brief      The machine's part : reading memory, its own lines, and resetting it.
 */
void DBGSetMachine(uint8_t (*peek)(uint16_t address),DBGINFOFUNCTION info,void (*reset)(void)) {
    dbgPeek = peek;dbgInfo = info;machineReset = reset;
}
#endif

#ifndef DBG_OWN_DBGStartStopped
/**
 * @brief      Start stopped, in the debugger, rather than running.
 */
void DBGStartStopped(void) {
    startStopped = true;
}
#endif

#ifndef DBG_OWN_Redraw
/**
 * @brief      Draw the screen, now, and show it (or take it off).
 */
static void _Redraw(void) {
    DBGDrawScreen();
    DBGPlatformShow();
    lastDraw = COMClock();
}
#endif

#ifndef DBG_OWN_DBGIsShowing
/**
 * @return     true if the debugger's screen is on the display : the application should
 *             not draw.
 */
bool DBGIsShowing(void) {
    return dbg.showing;
}
#endif

#ifndef DBG_OWN_DBGKeyPressed
/**
 * @brief      A key has been pressed. (This is in the keyboard's task.) It is kept until the debugger looks, so one that is
 *             let go again before that isn't missed.
 *
 * @param[in]  code  Its USB code
 */
void DBGKeyPressed(uint8_t code) { pressed[code] = true; }
#endif

#ifndef DBG_OWN_TakeKeys
/**
 * @brief      Take the keys pressed since last time, into hit[].
 */
static void _TakeKeys(void) {
    for (int i = 0;i < 256;i++) {
        hit[i] = pressed[i];
        if (hit[i]) pressed[i] = false;
    }
}
#endif

#ifndef DBG_OWN_DBGSetIdle
void DBGSetIdle(void (*function)(void)) { idle = function; }
#endif

#ifndef DBG_OWN_DBGIsStopped
bool DBGIsStopped(void) {
    return !dbg.running;
}
#endif

#ifndef DBG_OWN_DBGSetPages
/**
 * @brief      The machine's memory in pages, for the dump to show.
 *
 * @param[in]  read   Reads a page
 * @param[in]  pages  How many there are
 * @param[in]  first  The one shown first
 */
void DBGSetPages(uint8_t (*read)(int page,uint16_t offset),int pages,int first) {
    pageRead = read;pageCount = pages;pageShown = first;
}
#endif

#ifndef DBG_OWN_DBGReadData
/**
 * @return     A byte for the memory dump.
 */
uint8_t DBGReadData(uint16_t address) {
    return (dbg.page >= 0) ? pageRead(dbg.page,address) : dbgPeek(address);
}
#endif
