# The shared components

What the emulators in [esp32-systems](https://github.com/esp32-systems) have in common. They are for the Olimex ESP32-P4-PC, with ESP-IDF 5.5, and on a PC the same calls are made by each project's `source/runtime`, with SDL3.

`systems` is what an emulator runs on, such as the display and USB. `parts` is the chips of the machines, each named by its number, such as `65c02` and `6522`.

| | |
| --- | --- |
| `systems/common` | Time, the serial link, memory, a worker on the other core |
| `systems/common/runtime` | The PC version's command line : `<program> game.zip`, or `-start` and a file on the storage |
| `systems/display` | 1280 x 720 by HDMI, a few lines at a time |
| `systems/hid`, `usb` | Keyboards, mice and gamepads by USB, and what each gamepad's buttons are |
| `systems/keyboard` | USB keys as characters |
| `systems/network` | Ethernet, sockets and HTTP |
| `systems/roms` | Finding ROM files, and knowing them by their SHA-256 |
| `systems/sound` | Samples, by I2S |
| `systems/storage` | The SD card's files and directories |
| `parts/1802` | The RCA 1802 processor. COMX-35, CyberVision, RCA Studio II and IV |
| `parts/6502-simple` | The 6502, smaller, for machines which don't need that. Atom, Atari 5200, CreatiVision |
| `parts/6502` | The 6502 with the time of every access, and its undocumented instructions. Apple II, Atari 8-bit, BBC, Commodores, Oric |
| `parts/6522` | The VIA : timers, ports, shift register. 13 systems and the 1541 drives |
| `parts/65816` | The 65816. Commander X16 and Foenix F256 |
| `parts/65c02` | The 65C02. C02_LEFT_AFTER gives accesses the time after the instruction, not before |
| `parts/68000` | The 68000. Atari ST and Genesis (CPU_TAS_LOSES_WRITE) |
| `parts/6809` | The 6809. CPU_EACH_BYTE gives the exact time of each byte (Vectrex) |
| `parts/8080` | The 8080 processor. DAI and Interact |
| `parts/antic` | The Atari's display processor |
| `parts/apple-video` | The Apple II's picture, and a IIgs's of it |
| `parts/ay-3-8912` | The AY-3-8912 sound chip |
| `parts/cia` | The 6526 and 8521, in the Commodores |
| `parts/disk-ii` | The Apple Disk II |
| `parts/drive1541` | The 1541 disk drive, on the other core |
| `parts/f8` | The F8 processor. Channel F and VideoBrain |
| `parts/gtia` | The Atari's colours, players and missiles |
| `parts/pia6821` | The 6821. CoCo and Dragons |
| `parts/pokey` | POKEY, with the computers' keyboard or the 5200's keypads |
| `parts/sid` | The SID, 6581 and 8580. SID_IN_RAM in the build puts its code in the chip's own memory |
| `parts/tms5220` | The speech chip. TI-99/4A and 99/8 |
| `parts/tms9918` | The TMS9918 display |
| `parts/tms9995` | The TMS9995. With CPU_NO_CHIP_RAM it is one without RAM of its own (TI-99/8) |
| `parts/upd765` | The disk controller. Amstrad CPC and Spectrum +3 |
| `parts/vic-iie` | The VIC-IIe, and the C65's use of it |
| `parts/wd1793` | The WD1770, 1771, 1772, 1793 and 2797 disk controllers. 10 systems |
| `parts/ym2151` | The YM2151 (OPM). YM_CLOCK is its clock |
| `parts/ym2413` | The YM2413 (OPLL), and the VRC7's instruments |
| `parts/z80-msx` | The Z80 and the R800, for the ColecoVision, Genesis and MSX |
| `parts/z80-spectrum` | The Z80 with what is done in each T-state, for the Spectrum and ZX81 |
| `parts/z80` | The Z80, which reads code through a pointer if the machine lets it. The Spectrum Next's instructions with Z80N. 14 systems |

Some of the chips have a `debugger` too, which the Scroll Lock key shows.

| Directory | What is in it |
| --- | --- |
| `runtime` | The PC version of an emulator, with SDL 3 : what replaces the board's hardware. A file in a system's own `source/runtime/source` is used instead of the one with its name here |
| `environment` | The build. `parts.cmake` finds what a system's `source/components/parts.cmake` lists, for both versions. `library.cmake` is the library on the board ; `board.make` and `emulator.make` are the `make` commands |
| `systems/fragments` | Code that is the same in every system's `control.c`, `menu.c` and debugger, which they include |

A system says what it is made of once, in `source/components/parts.cmake` : `LIBRARY_PARTS`, and the debugger.
| `systems/archive` | Files inside ZIP archives |
| `scripts/control.py` | Controls an emulator from the PC : the same file in each. What is one system's own is in the `machine.py` beside it |
| `scripts/controldoc.py` | Writes a project's `documents/control.md` from those two |
| `scripts/adopt.py` | Makes a system use this, in place of its own copies |
| `scripts/adoptpart.py` | Makes a system use a chip that is in `parts`, in place of its own copy |
| `sync.py` | Shows how the copies in the systems beside this directory differ from it |

**A system has this repository as a submodule**, at `source/shared`, so a clone needs `--recurse-submodules`, or `git submodule update --init` afterwards. Its build fetches it if it was forgotten. A system that has its own version of a part, in `source/components`, uses that and not the one here. `ROW_LINES`, in a system's `CMakeLists.txt`, is how many display lines each waiting row has : fewer take less internal RAM.

Each system stays at the commit that it was tried with, until it is moved on and tried again. So a change here breaks nothing, but the calls that are here shouldn't be taken away or changed.

All 74 systems use this now. `scripts/adopt.py <system>` is what moved them, and does a new one.

The licence is MIT : see [LICENSE](LICENSE) and [NOTICE](NOTICE).
