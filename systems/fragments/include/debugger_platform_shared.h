// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      debugger_platform_shared.h
//      Purpose :   What every debugger's platform.c has : the screen that it takes over, and puts back.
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
static void _Fill(uint8_t *fb,int x,int y,int w,int h,int colour);
#ifndef DBG_NO_SaveRestore
static void _SaveRestore(uint8_t *fb,bool save);
#endif

#ifndef DBG_OWN_DBGPlatformStart
/**
 * @brief      Set up the colours.
 */
void DBGPlatformStart(void) {
    for (int i = 0;i < 5;i++) {                                                     // 0xRGB -> blue, green, red bytes.
        int c = dbgColours[i];
        colourBytes[i][0] = (c & 15) * 17;
        colourBytes[i][1] = ((c >> 4) & 15) * 17;
        colourBytes[i][2] = ((c >> 8) & 15) * 17;
    }
}
#endif

#ifndef DBG_OWN_DBGPlatformSound
/**
 * @brief      Sound on (running) or off (stopped) : the sound stops with the CPU.
 */
void DBGPlatformSound(bool on) {
    SNDMute(!on);
}
#endif

/**
 * @brief      Fill a rectangle of the frame buffer with a colour.
 */
static void _Fill(uint8_t *fb,int x,int y,int w,int h,int colour) {
    const uint8_t *c = colourBytes[colour];
    for (int j = 0;j < h;j++) {
        uint8_t *p = fb + (y + j) * DSP_STRIDE + x * DSP_BYTES_PER_PIXEL;
        for (int i = 0;i < w;i++) {
            *p++ = c[0];*p++ = c[1];*p++ = c[2];
        }
    }
}

#ifndef DBG_OWN_SaveRestore
/**
 * @brief      Copy the area the grid covers between the frame buffer and the saved copy.
 *
 * @param[in]  save  true to save it, false to put it back.
 */
static void _SaveRestore(uint8_t *fb,bool save) {
    if (saved == NULL) saved = malloc(AREA_WIDTH * BOX_HEIGHT * DSP_BYTES_PER_PIXEL);
    if (saved == NULL) return;
    for (int y = 0;y < BOX_HEIGHT;y++) {
        uint8_t *screen = fb + (BOX_TOP + y) * DSP_STRIDE + X_ORIGIN * DSP_BYTES_PER_PIXEL;
        uint8_t *copy = saved + y * AREA_WIDTH * DSP_BYTES_PER_PIXEL;
        if (save) memcpy(copy,screen,AREA_WIDTH * DSP_BYTES_PER_PIXEL);
        else memcpy(screen,copy,AREA_WIDTH * DSP_BYTES_PER_PIXEL);
    }
}
#endif

#ifndef DBG_OWN_DBGPlatformShow
/**
 * @brief      Show the grid on the display if the debugger is showing (drawing the rows
 *             that have changed), or put back what was there if it is not.
 */
void DBGPlatformShow(void) {
    uint8_t *fb = DSPGetFrameBuffer();
    if (fb == NULL) return;
    if (!dbg.showing) {                                                             // Gone : what was there, back.
        if (onDisplay) {
            _SaveRestore(fb,false);
            DSPFlush(BOX_TOP,BOX_HEIGHT);
            onDisplay = false;
        }
        return;
    }
    bool all = !onDisplay;
    if (all) {                                                                      // Newly shown : keep what is under it.
        _SaveRestore(fb,true);
        _Fill(fb,X_ORIGIN,BOX_TOP,AREA_WIDTH,MARGIN,DBG_BACKGROUND);
        _Fill(fb,X_ORIGIN,Y_ORIGIN + AREA_HEIGHT,AREA_WIDTH,MARGIN,DBG_BACKGROUND);
        DSPFlush(BOX_TOP,BOX_HEIGHT);
        onDisplay = true;
    }
    int first = -1,last = -1;
    for (int row = 0;row < GRID_HEIGHT;row++) {
        bool changed = all || paintedShift[row] != dbgRowShift[row] ||
                       memcmp(painted[row],dbgGrid[row],sizeof(painted[row])) != 0;
        if (changed) {
            _DrawRow(fb,row);
            memcpy(painted[row],dbgGrid[row],sizeof(painted[row]));
            paintedShift[row] = dbgRowShift[row];
            if (first < 0) first = row;
            last = row;
        }
    }
    if (first >= 0) {
        DSPFlush(Y_ORIGIN + first * CELL_HEIGHT * SCALE,(last - first + 1) * CELL_HEIGHT * SCALE);
    }
}
#endif
