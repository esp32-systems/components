# The shared components

What the emulators in [esp32-systems](https://github.com/esp32-systems) have in common : the master copy of each file. They are for the Olimex ESP32-P4-PC, with ESP-IDF 5.5, and on a PC the same calls are made by each project's `source/runtime`, with SDL3.

| | |
| --- | --- |
| `components/common` | Time, the serial link, memory, a worker on the other core |
| `components/display` | 1280 x 720 by HDMI, a few lines at a time |
| `components/hid`, `usb` | Keyboards, mice and gamepads by USB, and what each gamepad's buttons are |
| `components/keyboard` | USB keys as characters |
| `components/network` | Ethernet, sockets and HTTP |
| `components/roms` | Finding ROM files, and knowing them by their SHA-256 |
| `components/sound` | Samples, by I2S |
| `components/storage` | The SD card's files and directories |
| `scripts/control.py` | Controls an emulator from the PC : the same file in each. What is one system's own is in the `machine.py` beside it |
| `scripts/controldoc.py` | Writes a project's `documents/control.md` from those two |
| `sync.py` | Shows how the projects beside this directory differ from it, and copies it to them |

**Each project has its own copy**, so that a clone of one is all that is needed to build it. Nothing builds from here.

`python3 sync.py` lists how many lines of each project's copies differ, `python3 sync.py --diff <project>` shows them, and `python3 sync.py --copy <project>` copies these over them. A change is made here first, tried in one project, and then copied.

The licence is MIT : see [LICENSE](LICENSE) and [NOTICE](NOTICE).
