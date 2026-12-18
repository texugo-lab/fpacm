CFLAGS := -Wall -Wextra -DFLTCC_VERSION='"$(shell fltcc -v)"'
PREFIX := /usr

TARGET := build/fpacm
CFLAGS += -g

SRCS := src/lua.c src/source.c src/init.c src/repo.c src/essentials.c src/utilities.cpp
OBJS := $(SRCS:.c=.o)
OBJS := $(OBJS:.cpp=.o)

all: build/fpacm

$(TARGET): $(OBJS) src/vec.o src/str.o src/libtoml.a
	mkdir -p build
	git submodule update --init
	echo $(OBJS)
	$(CXX) $(CFLAGS) $^ -Lsrc/ -ltoml -llua5.4 -o $@

src/%.o: src/%.c
	$(CC) $(CFLAGS) $< -c -o $@
src/%.o: src/%.cpp
	$(CXX) $(CFLAGS) $< -c -o $@

src/vec.o: c-vector/vec.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/str.o: c-string-library/str.c
	$(CC) $(CFLAGS) $^ -c -o $@
src/libtoml.a: tomlc17/src/tomlc17.c
	$(MAKE) -C tomlc17
	cp tomlc17/src/libtomlc17.a $@

install: build/fpacm
	cp $^ $(PREFIX)/bin/fpacm
