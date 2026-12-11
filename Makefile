CFLAGS :=

# CFLAGS += -g

fpacm: src/init.c src/utilities.cpp
	git submodule update --init
	make all
	$(CXX) $(CFLAGS) src/init.o src/utils.o -Ltomlc17/src/ -ltomlc17 src/string.o src/vec.o -o $@

all:
	make src/init.o
	make src/vec.o
	make src/str.o
	make src/utils.o
	make src/toml.o

src/init.o: src/init.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/vec.o: c-vector/vec.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/str.o: c-string-library/str.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/utils.o: src/utilities.cpp
	$(CXX) $(CFLAGS) $^ -c -o $@
src/libtomlc17.a: tomlc17/src/tomlc17.c
	make -C tomlc17
