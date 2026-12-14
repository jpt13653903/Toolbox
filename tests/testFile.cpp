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

#include "test.h"
#include "toolbox/Platform.h"
#include "toolbox/File.h"
//------------------------------------------------------------------------------

using namespace toolbox;
//------------------------------------------------------------------------------

bool test_file_wrapper()
{
    start("File Class");

    #ifdef WINVER
        const  char  * file_name_utf8  =  "Resources/Lorem Ipsum.txt";
        const wchar_t* file_name_utf16 = L"Resources/Λορεμ Ιπσθμ.txt";
    #else
        const char* file_name_utf8  = "Resources/Lorem Ipsum.txt";
        const char* file_name_greek = "Resources/Λορεμ Ιπσθμ.txt";
    #endif

    info("UTF-8 encoded file name...");
    File file;
    if(!file.open(file_name_utf8, File::Access::Read)){
        error("Cannot open file \"%s\"", file_name_utf8);
        return false;
    }
    uint64_t size = file.get_size();
    info("file size = %u", (unsigned)size);
    char* buffer = new char[size+1];

    file.read(buffer, size); buffer[size] = 0;
    info("file contents:\n\"\"\"\n%s\n\"\"\"", buffer);

    delete[] buffer;
    file.close();
    done();

    #ifdef WINVER
        info("UTF-16 encoded file name...");
        if(!file.open(file_name_utf16, File::Access::Read)){
            error("Cannot open file \"%s\"", "Resources/Λορεμ Ιπσθμ.txt");
            return false;
        }
    #else
        info("Greek file name...");
        if(!file.open(file_name_greek, File::Access::Read)){
            error("Cannot open file \"%s\"", "Resources/Λορεμ Ιπσθμ.txt");
            return false;
        }
    #endif
    size = file.get_size();
    info("file size = %u", (unsigned)size);
    buffer = new char[size+1];

    file.read(buffer, size); buffer[size] = 0;
    info("file contents:\n\"\"\"\n%s\n\"\"\"", buffer);

    delete[] buffer;
    file.close();

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_path_creation()
{
    start("Path Creation");

    File file;

    check(file.write_all("testOutput/A/B/C/D/E/file.txt", (const uint8_t*)"Hello World!\n"), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    if(!test_file_wrapper ()) goto MainError;
    if(!test_path_creation()) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------

