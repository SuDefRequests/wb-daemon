# wb-daemon - wireless device batteries as a Linux service.
#
#   make          build wb-daemon and wb
#   make clean
#
# Fedora: sudo dnf install gcc-c++ make pkgconf-pkg-config glib2-devel
# Ubuntu: sudo apt install g++ make pkg-config libglib2.0-dev

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers
CPPFLAGS += -Isrc -Iinclude
GIO_CFLAGS := $(shell pkg-config --cflags gio-2.0 gio-unix-2.0)
GIO_LIBS   := $(shell pkg-config --libs gio-2.0 gio-unix-2.0)

PLUGINS    := $(filter-out src/plugins/registry.cpp,$(wildcard src/plugins/*.cpp))
DAEMON_SRC := src/hid_linux.cpp src/core.cpp src/plugins/registry.cpp $(PLUGINS) src/daemon.cpp
DAEMON_OBJ := $(patsubst src/%.cpp,build/%.o,$(DAEMON_SRC))

CLI_SRC := cli/wb.cpp src/wb_client.cpp
CLI_OBJ := build/cli_wb.o build/wb_client.o

all: wb-daemon wb

wb-daemon: $(DAEMON_OBJ)
	$(CXX) $^ -o $@ $(GIO_LIBS)

wb: $(CLI_OBJ)
	$(CXX) $^ -o $@ $(GIO_LIBS)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(GIO_CFLAGS) -c $< -o $@

build/cli_wb.o: cli/wb.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(GIO_CFLAGS) -c $< -o $@

test: build/test_core
	./build/test_core

build/test_core: tests/test_core.cpp src/core.cpp src/plugins/registry.cpp $(PLUGINS) src/hid_linux.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $^ -o $@

clean:
	rm -rf build wb-daemon wb

.PHONY: all clean test
