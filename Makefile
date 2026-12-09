#===============================================================================
# Copyright (C) John-Philip Taylor
# jpt13653903@gmail.com
#
# This file is part of a library
#
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at http://mozilla.org/MPL/2.0/.
#===============================================================================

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

