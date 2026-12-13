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

#ifndef toolbox_FileWrapper_h
#define toolbox_FileWrapper_h
//------------------------------------------------------------------------------

#include <string>

#include "Platform.h"
//------------------------------------------------------------------------------

#if   defined(WINVER)
#elif defined(NIX)
#else
    #error FileWrapper is not implemented for your platform
#endif
//------------------------------------------------------------------------------

namespace toolbox{
    class FileWrapper{
        public:
            enum class Access{
                Read,
                Write,
                Create
            };
        private:
            #if defined(WINVER)
                HANDLE handle;
            #elif defined(NIX)
                std::string filename;
                FILE*       handle;
            #endif

            void get_long_name(const wchar_t* filename, std::wstring& long_name);
            bool create_path (const char* filename);

        public:
            FileWrapper();
           ~FileWrapper();

            bool open (const  char  * filename, Access access); // UTF-8
            bool open (const wchar_t* filename, Access access); // Windows only: UTF-16
            void close();

            uint64_t get_size();

            uint64_t read (      char* buffer, uint64_t must_read);
            uint64_t write(const char* buffer); // Null-terminated
            uint64_t write(const char* buffer, uint64_t must_write);
            bool     flush();

            // Opens, reads and closes the file
            // UTF-8 name; returns null on error; null-terminates the buffer
            // The caller must free the returned buffer with "delete[]"
            uint8_t* read_all(const char* filename, uint64_t* filesize = 0);

            // Opens, writes and closes the file
            // UTF-8 name; also creates the path if it does not exist
            // If "size" is 0, "data" is assumed to be null-terminated
            bool write_all(const char* filename, const uint8_t* data, uint64_t size = 0);

            #ifdef WINVER
                void get_time(FILETIME* creation, FILETIME* access, FILETIME* modified);
                void set_time(
                    const FILETIME* creation,
                    const FILETIME* access,
                    const FILETIME* modified
                );
            #else
                void get_time(time_t* status_change, time_t* access, time_t* modified);
                void set_time(
                    const time_t* status_change,
                    const time_t* access,
                    const time_t* modified
                );
            #endif
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
