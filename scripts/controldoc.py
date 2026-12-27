#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      controldoc.py
#       Purpose :   Writes a system's documents/control.md, from its control.py and machine.py
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       controldoc.py <system's directory>
#
# *******************************************************************************************

import os,sys

root = os.path.abspath(sys.argv[1])
sys.dont_write_bytecode = True
sys.path.insert(0,os.path.join(root,"source","scripts"))
import control

TITLES = { "files":"Files","media":"Disks, tapes and cartridges","machine":"The machine","memory":"Memory and registers",
           "input":"Keys and joysticks","picture":"The picture" }

def Cell(text):
    return text.replace("|","\\|").replace("\n","\\n")

lines = """# control.py

`source/scripts/control.py` controls the emulator from a PC, while it runs. It is the same for all of these emulators. What is only for this one is in `machine.py`, beside it.

- **The board** is controlled through its USB-C port, the one that it is programmed by. It needs pyserial (`pip install pyserial`). `--port` is for a port that isn't {port}. The board's log is off while it talks.
- **The PC version** has to have been started with `-control`. Then use `-r`, or `--port tcp:localhost:<port>` for another port.

```
python3 source/scripts/control.py <command> ...         the board
python3 source/scripts/control.py -r <command> ...      the PC version
```

`-h` lists the commands. `-t <seconds>` is how long `run` waits, and `-v` shows what is sent.

Numbers are in hex (`$` or `0x` may go before them, `#` for decimal), but counts of frames and seconds are in decimal.
""".format(port = control.DEFAULT_PORT).split("\n")

for group,commands in control.HelpGroups():
    lines += [ "## " + TITLES[group],"","| Command | What it does |","| --- | --- |" ]
    lines += [ "| `{0}` | {1} |".format(Cell(usage),Cell(text)) for usage,text in commands ] + [ "" ]
old = control.OldWords()
if old: lines += [ "Old words that still work : " + ", ".join("`{0}` ({1})".format(o,n) for o,n in old) + ".","" ]
lines += [ "A script can use it too : `import control`, `link = control.Link(\"tcp:localhost:6565\")`, then `control.Run(link,[ \"type\",\"hello\\n\" ])`." ]
with open(os.path.join(root,"documents","control.md"),"w") as f: f.write("\n".join(lines) + "\n")
