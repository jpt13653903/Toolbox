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
Options = -std=c++20 -Wall -fexceptions -O2
#-------------------------------------------------------------------------------

Toolbox = ..
Library = $(Toolbox)/lib/libtoolbox.a

Includes   = -I$(Toolbox)
LibInclude = -L$(Toolbox)/lib
Libraries  = -ltoolbox
#-------------------------------------------------------------------------------

Source  := $(wildcard test*.cpp)
Tests   := $(Source:%.cpp=%)
#-------------------------------------------------------------------------------

.PHONY: test clean FORCE
.SECONDARY:

test: $(Tests)

test%: bin/test%.exe
	mkdir -p testOutput
	$<

clean:
	rm -rf bin
	rm -rf testOutput
#-------------------------------------------------------------------------------

$(Library): FORCE
	$(MAKE) -C $(Toolbox) all

bin/%.exe: %.cpp $(Library)
	mkdir -p $(@D)
	$(CXX) $(Options) -DDEBUG -MMD -MP -MF $(@:.exe=.d) -MT $@ $(Includes) $< $(LibInclude) $(Libraries) -o $@
#-------------------------------------------------------------------------------

-include $(Tests:%=bin/%.d)
#-------------------------------------------------------------------------------

