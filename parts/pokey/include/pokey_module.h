// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      pokey_module.h
//      Purpose :   POKEY : the timers, keypad, serial port, sticks, random numbers, and sound.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define POK_CHANNELS    (4)
#define POK_NEVER       (INT64_MAX / 2)

enum {                                                                              // IRQEN and IRQST
    POK_TIMER1 = 0x01,POK_TIMER2 = 0x02,POK_TIMER4 = 0x04,POK_ALL_SENT = 0x08,POK_CAN_SEND = 0x10,POK_RECEIVED = 0x20,
    POK_KEY = 0x40,POK_BREAK = 0x80
};
enum { POK_AUDF1 = 0,POK_AUDCTL = 8,POK_STIMER = 9,POK_SKREST = 10,POK_POTGO = 11,POK_SEROUT = 13,POK_IRQEN = 14,POK_SKCTL = 15 };

typedef struct {
    uint8_t reg[16];                                                                // As written
    uint8_t irqEnabled,irqWaiting;                                                  // (Waiting : 1 for each. What the 6502 reads is the other way up.)
    uint8_t keyCode;
    int key;                                                                        // On the keypad, now : 1 to 15, or -1
    bool isTop;                                                                     // The top button is pressed.
    int64_t scanAt;                                                                 // When it next looks at a key. POK_NEVER : it isn't looking
    uint8_t scan,compared,scanState;                                                // The one that is next, the one it saw, and how sure it is
    bool isKeyDown,isShiftDown,isControlDown,isBreakDown;                           // What it has seen
    uint8_t serialIn;
    bool isOverrun,isFramingBad,isKeyLost;
    bool isLineLow;                                                                 // The serial input, now
    bool isKeyboard;                                                                // POKKey() says what is down : it doesn't look itself
    int64_t timerAt[POK_CHANNELS];                                                  // When each next reaches zero
    int64_t noiseFrom;                                                              // When the random numbers started
    int64_t sentAt;                                                                 // When the byte being sent has gone,
    int toSend,sending;                                                             // and the next, or -1
    void (*sent)(uint8_t d,int64_t at,int bitCycles);                               // A byte has gone.
    uint8_t pot[8];                                                                 // What each would be, now
    uint8_t potSeen[8];                                                             // and was, when they were last looked at
    int64_t potsFrom;
} POKEY;

bool POKInitialise(void);                                                           // Tables
void POKReset(POKEY *p,int64_t now);
uint8_t POKRead(POKEY *p,int reg,int64_t now);
void POKWrite(POKEY *p,int reg,uint8_t d,int64_t now);
void POKRun(POKEY *p,int64_t now);
int64_t POKNext(const POKEY *p);                                                    // When it could next interrupt, or send a byte
bool POKInterrupt(const POKEY *p);
void POKKeypad(POKEY *p,int key,bool isTop,int64_t now);                             // What is down on the controller that it sees
void POKKey(POKEY *p,int code,bool isShift);                                        // Down, or -1 for none
void POKBreak(POKEY *p);
void POKReceive(POKEY *p,uint8_t d);                                                // A byte has come in on the serial port.
int POKBitCycles(const POKEY *p);                                                   // Of what it sends

//
//      The sound, which is separate, so that core 1 can have its own
//
typedef struct {
    uint8_t reg[16];
    uint32_t left[POK_CHANNELS];                                                    // Cycles until each next reaches zero
    uint8_t out[POK_CHANNELS],latch[2];
    uint32_t time;                                                                  // Of the noise, in cycles
} POKEYSOUND;

void POKSoundReset(POKEYSOUND *s);
void POKSoundWrite(POKEYSOUND *s,int reg,uint8_t d);
float POKSoundRun(POKEYSOUND *s,int cycles);                                        // The average level, 0 to 1, over that many
