# *******************************************************************************************
#
#       The TMS9995 emulation, checked on the host. Needs gcc, python3 and as9995 (tools/as9995, built to build/as9995).
#
#       make        : runs the checks (tests.py), printing each failure and a total.
#
# *******************************************************************************************

LIB = ../../../systems
BUILD = build

test: all

all: $(BUILD)/harness $(BUILD)/plain
	python3 tests.py $(BUILD)
	python3 tests.py $(BUILD) --no-chip

$(BUILD)/harness: harness.c ../src/tms9995.c ../include/cpu_execute.h ../include/tms9995_module.h
	mkdir -p $(BUILD)
	gcc -O2 -Wall -Werror -Wno-unused-result -DRUNTIME -I$(LIB)/common/include -I../include harness.c ../src/tms9995.c -o $@

$(BUILD)/plain: harness.c ../src/tms9995.c ../include/cpu_execute.h ../include/tms9995_module.h
	mkdir -p $(BUILD)
	gcc -O2 -Wall -Werror -Wno-unused-result -DRUNTIME -DCPU_NO_CHIP_RAM -I$(LIB)/common/include -I../include harness.c ../src/tms9995.c -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
