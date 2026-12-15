/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#ifndef toolbox_FancyPrint_h
#define toolbox_FancyPrint_h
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
    printf(ANSI_RESET "\n");                                   \
    fflush(stdout);                                            \
}while(0)

#define error(...) do {                                          \
    printf(ANSI_FG_BRIGHT_RED "Error: " ANSI_RESET __VA_ARGS__); \
    printf(ANSI_RESET "\n");                                     \
    fflush(stdout);                                              \
}while(0)

#define check(condition, ...) do {                           \
    if(!(condition)){                                         \
        printf(ANSI_FG_BRIGHT_RED "Failed check: ");      \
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
