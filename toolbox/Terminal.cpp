//==============================================================================
// Copyright (C) John-Philip Taylor
// jpt13653903@gmail.com
//
// This file is part of a library
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
//==============================================================================

#include "Terminal.h"
//------------------------------------------------------------------------------

#include "Platform.h"
#include "FancyPrint.h"
//------------------------------------------------------------------------------

namespace toolbox{
    void setup_terminal()
    {
        #ifdef WINVER
            #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
                #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
            #endif

            HANDLE terminal_handle = GetStdHandle(STD_OUTPUT_HANDLE);
            if(terminal_handle == INVALID_HANDLE_VALUE){
                error("Invalid terminal handle");
                return;
            }

            // Set output mode to handle ANSI terminal sequences
            DWORD dw_mode = 0;
            if(!GetConsoleMode(terminal_handle, &dw_mode)){
                // This is OK, because the terminal in question is
                // probably a MinTTY (or similar)
                return;
            }
            dw_mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            if(!SetConsoleMode(terminal_handle, dw_mode)){
                error("Unable to set terminal mode");
                return;
            }

            // Set the console encoding to UTF-8
            if(!SetConsoleOutputCP(CP_UTF8)){
                error("Unable to set terminal to UTF-8");
                return;
            }
        #endif
    }
    //--------------------------------------------------------------------------

    void pause()
    {
        printf("\nPress Enter to continue\n");
        getchar();
    }
}
//------------------------------------------------------------------------------

