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
#include "toolbox/Md5.h"
//------------------------------------------------------------------------------

#include <string.h>

using namespace toolbox;

Md5 md5;
//------------------------------------------------------------------------------

bool md5_test(const char* data, bool with_length, const char* expected)
{
    uint32_t result[4];

    if(with_length) md5.digest((uint8_t*)data, strlen(data), result);
    else            md5.digest(          data,               result);

    char result_string[64];
    for(int n = 0; n < 4; n++){
        for(int b = 0; b < 8; b += 2){
            snprintf(result_string + 8*n + b, 64, "%02x", (result[n] >> 4*b) & 0xFF);
        }
    }
    result_string[32] = 0;

    info("Data     = \"%s\"", data);
    info("Result   = %s"    , result_string);
    info("Expected = %s"    , expected);
    printf("\n");
    return !strcmp(result_string, expected);
}
//------------------------------------------------------------------------------

bool run_tests(bool with_length)
{
    bool result = true;

    if(with_length) start("Testing with length...");
    else            start("Testing without length...");

    // Test suite from RFC 1321
    check(md5_test("", with_length,
                   "d41d8cd98f00b204e9800998ecf8427e"), result = false);

    check(md5_test("a", with_length,
                   "0cc175b9c0f1b6a831c399e269772661"), result = false);

    check(md5_test("abc", with_length,
                   "900150983cd24fb0d6963f7d28e17f72"), result = false);

    check(md5_test("message digest", with_length,
                   "f96b697d7cb7938d525a2f31aaf161d0"), result = false);

    check(md5_test("abcdefghijklmnopqrstuvwxyz", with_length,
                   "c3fcd3d76192e4007dfb496cca67e13b"), result = false);

    check(md5_test("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", with_length,
                   "d174ab98d277d9f5a5611c2c9f419d9f"), result = false);

    check(md5_test("12345678901234567890123456789012345678901234567890123456789012345678901234567890", with_length,
                   "57edf4a22be3c955ac49da2e2107b67a"), result = false);

    // Tests from Wikipedia
    check(md5_test("The quick brown fox jumps over the lazy dog", with_length,
                   "9e107d9d372bb6826bd81d3542a419d6"), result = false);

    check(md5_test("The quick brown fox jumps over the lazy dog.", with_length,
                   "e4d909c290d0fb1ca068ffaddf22cbd0"), result = false);

    done(); return result;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    info("Running test on Md5...");

    if(!run_tests(true )) goto MainError;
    if(!run_tests(false)) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        fflush(stdout);
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------

