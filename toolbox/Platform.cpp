/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "Platform.h"
//------------------------------------------------------------------------------

#include <string.h>
//------------------------------------------------------------------------------

namespace toolbox{
    #ifdef WINVER
        static char error_string[0x1000];

        const char* get_error_string(int code)
        {
            error_string[0] = 0;

            FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, code, 0, error_string, 0x1000, 0);

            int n = strlen(error_string);
            for(n = strlen(error_string)-1; n >= 0; n--){
                switch(error_string[n]){
                    case ' ' :
                    case '\t':
                    case '\r':
                    case '\n': error_string[n] = 0; break;
                    default  : return error_string;
                }
            }
            return error_string;
        }
    #else
        const char* get_error_string(int code) { return strerror(code); }
    #endif
}
//------------------------------------------------------------------------------

#ifdef NIX
    uint32_t GetTickCount()
    {
        struct timespec now;
        if(clock_gettime(CLOCK_MONOTONIC, &now)) return 0;
        return now.tv_sec * 1000LL + now.tv_nsec / 1000000LL;
    }
    uint64_t GetTickCount64()
    {
        struct timespec now;
        if(clock_gettime(CLOCK_MONOTONIC, &now)) return 0;
        return now.tv_sec * 1000LL + now.tv_nsec / 1000000LL;
    }
    //--------------------------------------------------------------------------

    unsigned long GetCurrentDirectory(
        unsigned long buffer_length,
        char*         buffer
    ){
        if(!getcwd(buffer, buffer_length)) return 0;
        return strlen(buffer);
    }
#endif
//------------------------------------------------------------------------------

