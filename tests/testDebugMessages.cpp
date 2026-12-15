/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "test.h"
#include "toolbox/Platform.h"
//------------------------------------------------------------------------------

using namespace toolbox;
//------------------------------------------------------------------------------

bool test_debug_messages()
{
    start("Debug Messages");

    debug  ("Testing debug %d"  , 123);
    info   ("Testing info %d"   , 123);
    warning("Testing warning %d", 123);
    error  ("Testing error %d"  , 123);
    check  (true );
    check  (true , printf("This should never print\n"));
    check  (false);
    check  (false, info("Do something about the failed check"));
    check  (!strcmp("foo", "bar"));

    error("Testing get_error_string(): \"%s\"", get_error_string(123));

    done(); return true;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    if(!test_debug_messages()) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------

