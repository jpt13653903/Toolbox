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
Options = -std=c++20 -Wall -fexceptions -O2 -DDEBUG
#-------------------------------------------------------------------------------

Toolbox = ../Cpp
#-------------------------------------------------------------------------------

Includes   = -I$(Toolbox)
Libraries  =
LibInclude =
#-------------------------------------------------------------------------------

Version = -DMAJOR_VERSION=1 -DMINOR_VERSION=0

Objects += obj/Calculator.o
Objects += obj/Dictionary.o
Objects += obj/FileWrapper.o
Objects += obj/JSON.o
Objects += obj/LLRBTree.o
Objects += obj/General.o
Objects += obj/UTF_Converter.o
Objects += obj/XML.o
Objects += obj/YAML.o

Output += bin/testCalculator.exe
Output += bin/testDebugMessages.exe
Output += bin/testDictionary.exe
Output += bin/testFileWrapper.exe
Output += bin/testJSON.exe
Output += bin/testUTF_Converter.exe
Output += bin/testXML.exe
Output += bin/testYAML.exe

Tests += testCalculator
Tests += testDebugMessages
Tests += testDictionary
Tests += testFileWrapper
Tests += testJSON
Tests += testUTF_Converter
Tests += testXML
Tests += testYAML

Headers += *.h
Headers += $(Toolbox)/*.h
#-------------------------------------------------------------------------------

.PHONY: clean all
.SECONDARY:

all: $(Output)

test: $(Tests)

test%: bin/test%.exe
	mkdir -p testOutput
	$<

clean:
	rm -rf obj
	rm -rf bin
	rm -rf testOutput
#-------------------------------------------------------------------------------

# Binaries

bin/%.exe: %.cpp $(Objects) $(Headers)
	mkdir -p bin
	$(CXX) $(Options) $(Version) $(Includes) $(Objects) $< -s $(LibInclude) $(Libraries) -o $@
#-------------------------------------------------------------------------------

# Objects

obj/%.o: $(Toolbox)/%.cpp $(Headers)
	mkdir -p $(@D)
	$(CXX) $(Options) $(Version) -c $(Includes) $< -o $@
#-------------------------------------------------------------------------------

