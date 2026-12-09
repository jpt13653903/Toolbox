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

#ifndef fancy_print_macros_h
#define fancy_print_macros_h
//------------------------------------------------------------------------------

#include <stdio.h>

#include "Terminal.h"
//------------------------------------------------------------------------------

#if defined(DEBUG)
    #define debug(...) do {                                          \
        printf(ANSI_FG_GREEN "Debug: " ANSI_RESET __VA_ARGS__);      \
        printf(ANSI_FG_BRIGHT_BLACK " [%s +%d \"%s(...)\"]\n"        \
               ANSI_RESET, __FILE__, __LINE__, __func__);            \
        fflush(stdout);                                              \
    }while(0)
#else
    #define debug(...)
#endif

#define info(...) do {                                    \
    printf(ANSI_FG_CYAN "Info: " ANSI_RESET __VA_ARGS__); \
    printf(ANSI_RESET "\n");                              \
    fflush(stdout);                                       \
}while(0)

#define warning(...) do {                                      \
    printf(ANSI_FG_YELLOW "Warning: " ANSI_RESET __VA_ARGS__); \
    printf(ANSI_FG_BRIGHT_BLACK " [%s +%d \"%s(...)\"]\n"      \
           ANSI_RESET, __FILE__, __LINE__, __func__);          \
    fflush(stdout);                                            \
}while(0)

#define error(...) do {                                          \
    printf(ANSI_FG_BRIGHT_RED "Error: " ANSI_RESET __VA_ARGS__); \
    printf(ANSI_FG_BRIGHT_BLACK " [%s +%d \"%s(...)\"]\n"        \
           ANSI_RESET, __FILE__, __LINE__, __func__);            \
    fflush(stdout);                                              \
}while(0)

#define assert(condition, ...) do {                           \
    if(!(condition)){                                         \
        printf(ANSI_FG_BRIGHT_RED "Failed assertion: ");      \
        printf(ANSI_RESET "%s", #condition);                  \
        printf(ANSI_FG_BRIGHT_BLACK " [%s +%d \"%s(...)\"]\n" \
               ANSI_RESET, __FILE__, __LINE__, __func__);     \
        fflush(stdout);                                       \
        __VA_ARGS__;                                          \
    }                                                         \
}while(0)
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
