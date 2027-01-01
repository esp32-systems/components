// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      display_module.h
//      Purpose :   Display : the board's HDMI output, a 1280 x 720 60Hz RGB888 frame buffer.
//      Date :      11th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#include "common_module.h"

#ifdef DSP_MODES                                                                    // A system that can have another size says so, in the
typedef struct {                                                                    // CMakeLists.txt for the board and for the PC.
    int width,height;
} DSPMODE;
extern DSPMODE dspMode;
#define DSP_WIDTH           (dspMode.width)                                         // Pixels across
#define DSP_HEIGHT          (dspMode.height)                                        // Lines down
bool DSPSetMode(int width,int height);                                              // 1280 x 720, 1152 x 864 or 1024 x 1024. On the board, before
                                                                                    // it is started ; the PC can change. false : it can't be
#else
#define DSP_WIDTH           (1280)                                                  // Pixels across
#define DSP_HEIGHT          (720)                                                   // Lines down
#endif
#define DSP_MOST_WIDTH      (1280)                                                  // The widest that it can be
#ifdef ROW_LINES                                                                    // The most lines that DSPRowOutput() can do :
#define DSP_ROW_LINES       (ROW_LINES)                                             // a system's CMakeLists.txt can say
#else
#define DSP_ROW_LINES       (8)
#endif
#define DSP_BYTES_PER_PIXEL (3)                                                     // RGB888 : blue, green, red in memory.
#define DSP_STRIDE          (DSP_WIDTH * DSP_BYTES_PER_PIXEL)                       // Bytes from one line to the next.

void DSPSetRefresh(int hertz);                                                      // (Board) 50 or 60, before it is started
int DSPGetRefresh(void);
bool DSPGetSync(uint64_t *at,uint32_t *period);                                     // When its last frame began, and how long
                                                                                    // one is, in microseconds. false : not known
APIX void DSPInitialise(void);                                                      // Start the display, all black.
APIX uint8_t *DSPGetFrameBuffer(void);                                              // The frame buffer, which is shown.
APIX void DSPFlush(int y,int lines);                                                // Make lines written show (cache).
void DSPSetWait(void (*wait)(void));                                                // (Board) DSPGetFrameBuffer() calls it first.
APIX uint8_t *DSPRowBuffer(void);                                                   // A row to build (DSP_STRIDE bytes),
APIX void DSPRowOutput(uint8_t *row,int x,int width,int y,int rows);                // then out : bytes x.. of rows y..
void DSPRowOutputSpans(uint8_t *row,const uint16_t *spans,int count,int y,int rows); // Or only some : (first byte, bytes) pairs
APIX void DSPRowDiscard(uint8_t *row);                                              // Or not at all
//
//      Only with DSP_THREE_BUFFERS (display_three.c) :
//
int DSPStartFrame(void);                                                            // The rows from now on are a new frame's,
void DSPShowFrame(void);                                                            // which is all there : show it.
void DSPSetBuffers(int count);                                                      // (Board) 1 or 3
int DSPGetBuffers(void);                                                            // Those in use. 1 on the PC
bool DSPIsWaiting(void);                                                            // DSPShowFrame() is, for the one before to be shown

#define DSP_BUFFERS         (3)                                                     // DSPStartFrame() returns less than this
#define DSP_NO_TIME         (0x7FFFFFFF)

typedef struct {
    int buffers;                                                                    // In use. 0 on the PC
    int frames;                                                                     // Drawn
    int longest;                                                                    // To draw one, microseconds
    int lateLines,margin,worstLine;                                                 // With 1 : rows drawn after the display got there, and
                                                                                    // the least time any had, and which
    int repeated,missed,spare;                                                      // With 3 : frames shown again, those never shown, and the
} DSPTIMING;                                                                        // least time one was ready before it was wanted

void DSPGetTiming(DSPTIMING *t);                                                    // Since the last time
APIX void DSPSetPixel(int x,int y,uint32_t rgb);                                    // Write one pixel, $RRGGBB (not flushed).
APIX void DSPFillRect(int x,int y,int w,int h,uint32_t rgb);                        // Fill a rectangle (not flushed).
