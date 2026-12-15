#-------------------------------------------------------------------------------

# SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------

CXX     = g++
Options = -std=c++20 -Wall -fexceptions -O2 -MMD -MP
#-------------------------------------------------------------------------------

Includes = -I.
#-------------------------------------------------------------------------------

Source  := $(wildcard toolbox/*.cpp)
Objects := $(Source:%.cpp=obj/%.o)
Output   = lib/libtoolbox.a
#-------------------------------------------------------------------------------

.PHONY: all test clean
.SECONDARY:

all: $(Output)

test:
	$(MAKE) -C tests

test%:
	$(MAKE) -C tests $@

clean:
	rm -rf obj
	rm -rf lib
	$(MAKE) -C tests clean
#-------------------------------------------------------------------------------

$(Output): $(Objects)
	mkdir -p $(@D)
	rm -f $@
	ar -rcs $@ $(Objects)

obj/%.o: %.cpp
	mkdir -p $(@D)
	$(CXX) $(Options) -c $(Includes) $< -o $@
#-------------------------------------------------------------------------------

-include $(Objects:.o=.d)
#-------------------------------------------------------------------------------

