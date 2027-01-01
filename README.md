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
| `parts/6522` | The VIA : timers, ports, shift register. 13 systems and the 1541 drives |
| `scripts/control.py` | Controls an emulator from the PC : the same file in each. What is one system's own is in the `machine.py` beside it |
| `scripts/controldoc.py` | Writes a project's `documents/control.md` from those two |
| `scripts/adopt.py` | Makes a system use this, in place of its own copies |
| `scripts/adoptpart.py` | Makes a system use a chip that is in `parts`, in place of its own copy |
| `sync.py` | Shows how the copies in the systems beside this directory differ from it |

**A system has this repository as a submodule**, at `source/shared`, so a clone needs `--recurse-submodules`, or `git submodule update --init` afterwards. Its build fetches it if it was forgotten. A system that has its own version of a part, in `source/components`, uses that and not the one here. `ROW_LINES`, in a system's `CMakeLists.txt`, is how many display lines each waiting row has : fewer take less internal RAM.

Each system stays at the commit that it was tried with, until it is moved on and tried again. So a change here breaks nothing, but the calls that are here shouldn't be taken away or changed.

All 74 systems use this now. `scripts/adopt.py <system>` is what moved them, and does a new one.

The licence is MIT : see [LICENSE](LICENSE) and [NOTICE](NOTICE).
