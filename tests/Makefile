#-------------------------------------------------------------------------------

# SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
# SPDX-License-Identifier: MIT
#-------------------------------------------------------------------------------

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

