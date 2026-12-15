# Builds every engine source in src/ (all but src/main.cpp, the game's entry point) into one
# static archive, incrementally, so the harnesses and the self-test can link the real engine.
# Upstream has no library target (one add_executable in CMake, one binary in Makefile.simple);
# this follows src/Makefile.simple: same sources, same pkg-config flags.
#   make -f mayhem/engine.mk OBJDIR=<dir> EXTRA_CXXFLAGS="<flags>"
OBJDIR ?= build/engine
EXTRA_CXXFLAGS ?=
CXX ?= clang++
SRCS := $(filter-out src/main.cpp,$(wildcard src/*.cpp src/*/*.cpp src/*/*/*.cpp))
OBJS := $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(SRCS))
CXXFLAGS_ALL := -std=c++11 -w $(shell pkg-config --cflags sdl yaml-cpp) $(EXTRA_CXXFLAGS)

$(OBJDIR)/libopenxcom.a: $(OBJS)
	rm -f $@
	ar rcs $@ $(OBJS)

$(OBJDIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_ALL) -MMD -MP -c -o $@ $<

-include $(OBJS:.o=.d)
