CFLAGS := -Wall -Wextra -DFLTCC_VERSION='"$(shell fltcc -v)"'
PREFIX := /usr

# CFLAGS += -g

build/fpacm: $(wildcard src/*.c) $(wildcard src/*.h)
	git submodule update --init
	$(MAKE) all
	mkdir -p build
	$(CXX) $(CFLAGS) $(wildcard src/o/*.o) -Lsrc/o/ -ltoml -llua5.4 -o $@

all:
	mkdir -p src/o
	$(MAKE) src/o/main.o
	$(MAKE) src/o/vec.o
	$(MAKE) src/o/str.o
	$(MAKE) src/o/utils.o
	$(MAKE) src/o/repos.o
	$(MAKE) src/o/essentials.o
	$(MAKE) src/o/lua.o
	$(MAKE) src/o/libtoml.a

src/o/essentials.o: src/essentials.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/main.o: src/source.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/vec.o: c-vector/vec.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/str.o: c-string-library/str.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/lua.o: src/lua.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/repos.o: src/init.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/o/utils.o: src/utilities.cpp
	$(CXX) $(CFLAGS) $^ -c -o $@
src/o/libtoml.a: tomlc17/src/tomlc17.c
	$(MAKE) -C tomlc17
	cp tomlc17/src/libtomlc17.a $@

install: build/fpacm
	cp $^ $(PREFIX)/bin/fpacm
