# make test
test:
	mkdir -p build
	gcc -O2 -Wall -Wextra -DRUNTIME -I../include -I../../../systems/common/include -o build/sid_test sid_test.c ../src/sid.c -lm
	build/sid_test
