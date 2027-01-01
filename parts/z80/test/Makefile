# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the Z80 : how long each instruction takes, and ZEXDOC and ZEXALL.
#       Date :      29th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

test: build/flat build/pages
	build/flat
	build/pages

build/flat build/pages: z80test.c $(wildcard ../src/*.[ch] ../include/*.h)
	mkdir -p build
	$(CC) -O2 -Wall -Werror -Wno-unused-function -DRUNTIME $(if $(findstring pages,$@),-DPAGES) -I../include -I../src -I../../../systems/common/include -o $@ z80test.c ../src/z80.c

#
#       ZEXDOC or ZEXALL, if there is a copy (ZEX is the file) : its 67 tests, as many at once as there are processors.
#
ZEX = ../../../../colecovision/disks/z80/zexall.com
zex: build/zex
	seq 0 66 | xargs -P $$(nproc) -I{} build/zex $(ZEX) {} | sort -n | tee build/zex.log
	test $$(grep -c "OK" build/zex.log) = 67

build/zex: zex.c $(wildcard ../src/*.[ch] ../include/*.h)
	mkdir -p build
	$(CC) -O2 -Wall -Werror -DRUNTIME -I../include -I../src -I../../../systems/common/include -o $@ zex.c ../src/z80.c

clean:
	rm -rf build

.PHONY: test zex clean
