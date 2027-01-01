# *******************************************************************************************
# *******************************************************************************************
#
#      Name :      Makefile
#      Purpose :   Host test of the 6821. Needs gcc.
#      Date :      16th December 2026
#      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

LIB = ../../../systems
CFLAGS = -O2 -Wall -Werror -DRUNTIME -I../include -I$(LIB)/common/include
SOURCES = test.c ../src/pia6821.c

test: all

all: $(SOURCES)
	mkdir -p build
	gcc $(CFLAGS) $(SOURCES) -o build/test
	build/test

clean:
	rm -rf build

.PHONY: all test clean
