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

#ifndef toolbox_Platform_h
#define toolbox_Platform_h
//------------------------------------------------------------------------------

#if (defined __WIN32 ) || \
    (defined __WIN64 ) || \
    (defined _WIN32  ) || \
    (defined _WIN64  ) || \
    (defined _MSC_VER)

    #ifndef WINVER
        #define  WINVER        0x0601 // Windows 7
    #endif
    #ifndef NTDDI_VERSION
        #define  NTDDI_VERSION 0x06010000
    #endif
    #ifndef _WIN32_IE
        #define  _WIN32_IE     WINVER
    #endif
    #ifndef _WIN32_WINNT
        #define  _WIN32_WINNT  WINVER
    #endif
    #ifndef UNICODE
        #define UNICODE
    #endif
#endif
//------------------------------------------------------------------------------

#include <math.h>
#include <stdint.h>
//------------------------------------------------------------------------------

#ifdef WINVER
    #include <Windows.h>

    #ifndef errno
        #define errno GetLastError()
    #endif
//------------------------------------------------------------------------------

#else // Linux || macOS || other
    #if defined(__linux__) || defined(__APPLE__)
        #ifndef NIX
            #define NIX
        #endif
    #endif
    #include <errno.h>
    #include <fcntl.h>
    #include <unistd.h>
    #include <signal.h>
    #include <pthread.h>
    #include <semaphore.h>
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <sys/time.h>
    #include <sys/ioctl.h>

    #ifndef __APPLE__
        #include <linux/string.h>
    #endif

    #define  Sleep(ms) usleep(1000*(ms))
    #define  GetLastError() errno
    uint32_t GetTickCount();
    uint64_t GetTickCount64();
    unsigned long GetCurrentDirectory(unsigned long buffer_length, char* buffer);
#endif
//------------------------------------------------------------------------------

namespace toolbox{
    const char* get_error_string(int code);
}

#endif
//------------------------------------------------------------------------------
