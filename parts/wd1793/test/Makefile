# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the disk controller, as a WD1770 in both densities, and a WD1771.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

TESTS = wd1793test wd1770test fmtest

test: $(addprefix build/,$(TESTS))
	build/wd1793test
	build/wd1770test
	build/fmtest

build/%: %.c ../src/wd1793.c ../include/wd1793_module.h
	mkdir -p build
	$(CC) -O2 -Wall -Werror -DRUNTIME -I../include -I../../../systems/common/include -o $@ $< ../src/wd1793.c

clean:
	rm -rf build

.PHONY: test clean
