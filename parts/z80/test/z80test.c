// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      z80test.c
//      Purpose :   How long the Z80's instructions take in a ColecoVision, and its interrupts
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each is Zilog's T-states. It is built twice, as code is read through a pointer or not.
//

#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "z80_module.h"

static uint8_t memory[0x10000];
static int ports = 0;
#define Z80_READ(a)             (memory[(uint16_t)(a)])
#define Z80_WRITE(a,d)          { memory[(uint16_t)(a)] = (d); }
#define Z80_FETCH(a)            Z80_READ(a)
#define Z80_M1(a)               Z80_READ(a)
#define Z80_IN(p)               (0xFF)
#define Z80_OUT(p,d)            { ports++; }
#define Z80_NEXTREG(r,d)        { (void)(d); }
#define Z80_RETN()              { }
#define Z80_RETI()              { }
#define Z80_IM()                { }
#define Z80_ACKNOWLEDGE()       (0xFF)
#ifdef PAGES                                                                        // Code through a pointer, or not
#define Z80_PAGES(p)            ((const uint8_t *)memory)
#define Z80_TRAPS               (0)
#endif
#define Z80_NAME                Z80Execute
#include "z80_execute.h"

static int wrong = 0,checks = 0;
static void _Check(const char *name,int is,int should) {
    checks++;
    if (is != should) { wrong++;printf("%-20s %d, and it should be %d\n",name,is,should); }
}

typedef struct { const char *name;uint8_t code[4];int f,states,opcodes; } TIMING;   // B is 1 and BC $0102 at the start, but with f bit 8 B is 2
#define B2  (0x100)
#define BC1 (0x200)
static const TIMING timings[] = {
    { "nop",{ 0x00 },0,4,1 },{ "ld bc,nn",{ 0x01,1,2 },0,10,1 },{ "ld (bc),a",{ 0x02 },0,7,1 },{ "inc bc",{ 0x03 },0,6,1 },
    { "inc b",{ 0x04 },0,4,1 },{ "ld b,n",{ 0x06,1 },0,7,1 },{ "add hl,bc",{ 0x09 },0,11,1 },{ "djnz, no",{ 0x10,5 },0,8,1 },
    { "djnz, yes",{ 0x10,5 },B2,13,1 },{ "jr",{ 0x18,5 },0,12,1 },{ "jr nz, no",{ 0x20,5 },0x40,7,1 },{ "jr nz, yes",{ 0x20,5 },0,12,1 },
    { "ld (nn),hl",{ 0x22,0,0x50 },0,16,1 },{ "ld a,(nn)",{ 0x3A,0,0x50 },0,13,1 },{ "inc (hl)",{ 0x34 },0,11,1 },{ "ld (hl),n",{ 0x36,1 },0,10,1 },
    { "ld a,b",{ 0x78 },0,4,1 },{ "ld a,(hl)",{ 0x7E },0,7,1 },{ "add a,b",{ 0x80 },0,4,1 },{ "add a,(hl)",{ 0x86 },0,7,1 },
    { "ret nz, no",{ 0xC0 },0x40,5,1 },{ "ret nz, yes",{ 0xC0 },0,11,1 },{ "ret",{ 0xC9 },0,10,1 },{ "pop bc",{ 0xC1 },0,10,1 },
    { "push bc",{ 0xC5 },0,11,1 },{ "jp",{ 0xC3,0,0x50 },0,10,1 },{ "jp nz, no",{ 0xC2,0,0x50 },0x40,10,1 },{ "call",{ 0xCD,0,0x50 },0,17,1 },
    { "call nz, no",{ 0xC4,0,0x50 },0x40,10,1 },{ "rst 38",{ 0xFF },0,11,1 },{ "out (n),a",{ 0xD3,0xE0 },0,11,1 },{ "in a,(n)",{ 0xDB,0xFC },0,11,1 },
    { "ex (sp),hl",{ 0xE3 },0,19,1 },{ "jp (hl)",{ 0xE9 },0,4,1 },{ "ex de,hl",{ 0xEB },0,4,1 },{ "ld sp,hl",{ 0xF9 },0,6,1 },{ "di",{ 0xF3 },0,4,1 },
    { "rlc b",{ 0xCB,0x00 },0,8,2 },{ "rlc (hl)",{ 0xCB,0x06 },0,15,2 },{ "bit 0,(hl)",{ 0xCB,0x46 },0,12,2 },{ "set 0,(hl)",{ 0xCB,0xC6 },0,15,2 },
    { "in b,(c)",{ 0xED,0x40 },0,12,2 },{ "out (c),b",{ 0xED,0x41 },0,12,2 },{ "sbc hl,bc",{ 0xED,0x42 },0,15,2 },{ "ld (nn),bc",{ 0xED,0x43,0,0x50 },0,20,2 },
    { "neg",{ 0xED,0x44 },0,8,2 },{ "retn",{ 0xED,0x45 },0,14,2 },{ "ld a,i",{ 0xED,0x57 },0,9,2 },{ "rrd",{ 0xED,0x67 },0,18,2 },
    { "ldi",{ 0xED,0xA0 },0,16,2 },{ "ldir, again",{ 0xED,0xB0 },0,21,2 },{ "ldir, last",{ 0xED,0xB0 },BC1,16,2 },{ "outi",{ 0xED,0xA3 },0,16,2 },
    { "otir, again",{ 0xED,0xB3 },B2,21,2 },{ "otir, last",{ 0xED,0xB3 },0,16,2 },
    { "ld ix,nn",{ 0xDD,0x21,1,2 },0,14,2 },{ "ld a,(ix+d)",{ 0xDD,0x7E,1 },0,19,2 },{ "ld (iy+d),n",{ 0xFD,0x36,1,2 },0,19,2 },
    { "inc (ix+d)",{ 0xDD,0x34,1 },0,23,2 },{ "add ix,bc",{ 0xDD,0x09 },0,15,2 },{ "push ix",{ 0xDD,0xE5 },0,15,2 },{ "jp (ix)",{ 0xDD,0xE9 },0,8,2 },
    { "bit 0,(ix+d)",{ 0xDD,0xCB,1,0x46 },0,20,2 },{ "rlc (ix+d)",{ 0xDD,0xCB,1,0x06 },0,23,2 }
};

static void _Start(const uint8_t *code,int count) {
    Z80Reset();
    memset(memory,0,sizeof(memory));
    memcpy(memory + 0x4000,code,count);
    z80.pc = 0x4000;z80.sp.w = 0x6000;z80.hl.w = z80.de.w = 0x5000;z80.ix.w = z80.iy.w = 0x5100;z80.bc.w = 0x0102;z80.af.w = 0;
}

int main(void) {
    for (int i = 0;i < (int)(sizeof(timings) / sizeof(TIMING));i++) {
        const TIMING *t = &timings[i];
        _Start(t->code,4);
        z80.af.b.l = t->f & 0xFF;
        if (t->f & B2) z80.bc.b.h = 2;
        if (t->f & BC1) z80.bc.w = 1;
        _Check(t->name,Z80Execute(1),t->states);
    }
    static const uint8_t nops[] = { 0,0,0 },halt[] = { 0x76 },ei[] = { 0xFB,0,0 };
    _Start(nops,3);Z80NMI();                                                        // An NMI : 11 and a wait, then the instruction there
    _Check("NMI",Z80Execute(1),11 + 4);_Check("goes to",z80.pc,0x67);_Check("returns to",memory[0x5FFF] << 8 | memory[0x5FFE],0x4000);
    Z80Execute(1);_Check("is only once",z80.pc,0x68);
    _Start(halt,1);Z80Execute(100);_Check("halt",z80.pc,0x4001);
    Z80NMI();Z80Execute(1);_Check("NMI after halt",memory[0x5FFF] << 8 | memory[0x5FFE],0x4001);
    _Start(nops,3);z80.im = 1;Z80SetIRQ(true);Z80Execute(1);_Check("INT, off",z80.pc,0x4001);
    _Start(ei,3);z80.im = 1;Z80SetIRQ(true);Z80Execute(1);_Check("after EI",z80.pc,0x4001);
    Z80Execute(1);_Check("the next goes first",z80.pc,0x4002);
    _Check("INT",Z80Execute(1),13 + 4);_Check("goes to 38",z80.pc,0x39);_Check("and is off",z80.iff1,0);
    printf("%d checks, %d wrong\n",checks,wrong);
    return wrong != 0;
}
