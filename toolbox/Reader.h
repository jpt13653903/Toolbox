/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
--------------------------------------------------------------------------------

A cursor over a text buffer, shared by the parsers.  It tracks the line and
column for error messages, and returns 0 when peeking outside the buffer, so
that the parsers do not need their own bounds checks.
------------------------------------------------------------------------------*/

#ifndef toolbox_Reader_h
#define toolbox_Reader_h
//------------------------------------------------------------------------------

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <string_view>
//------------------------------------------------------------------------------

namespace toolbox{
    class Reader{
        public:
            struct Position{
                size_t   index      = 0;
                unsigned line       = 1;
                size_t   line_start = 0;
            };
        //----------------------------------------------------------------------

        private:
            std::string_view buffer;
            std::string      language; // Used in error messages, e.g. "JSON"
            Position         position;
            bool             error_reported = false;
        //----------------------------------------------------------------------

        public:
            // Stores the buffer and calls reset()
            Reader(const std::string_view language, std::string_view buffer);

            // Reset to the beginning of the buffer
            // Also skips a leading UTF-8 byte-order mark, if present
            void reset();

            // The character at "offset" from the current position;
            // 0 if that is outside the buffer
            char     peek(ptrdiff_t offset = 0) const;
            char32_t peek_utf8(size_t& length) const;

            // Is the character at "offset" a ...?
            bool is_digit    (ptrdiff_t offset = 0) const;
            bool is_hex_digit(ptrdiff_t offset = 0) const;
            bool is_letter   (ptrdiff_t offset = 0) const;
            bool is_newline  (ptrdiff_t offset = 0) const;

            // Returns the current character and moves past it
            char get();

            // Reads till the end of the current line and moves past it
            // Also strips trailing white-space
            std::string get_line();

            // Moves "count" characters forward (backward if negative).
            // Does not track lines: use new_line() to move past line breaks.
            void advance(ptrdiff_t count = 1);

            // Whether the current position (plus "offset") is past the end
            bool at_end(size_t offset = 0) const;

            // Whether the buffer continues with "text" at the current position
            bool starts_with(const std::string_view text) const;

            // Moves past one line break ("\n", "\r\n" or "\r"), if present,
            // and starts a new line
            void new_line();

            size_t   index () const { return position.index; }
            unsigned line  () const { return position.line;  }
            int      column() const { return (int)(position.index - position.line_start); }

            // The text from "start" up to the current position
            std::string_view since(size_t start) const;

            // Used to back-track
            Position save   () const { return position; }
            void     restore(const Position& saved){ position = saved; }

            // Reads exactly "digits" hexadecimal digits.  On failure, the
            // position is left at the offending character.
            bool read_hex(int digits, uint32_t& value);

            // Reports the first error only, with the current line and column
            void report_error(const std::string_view message);

            // Reports a warning, with line and column information
            void report_warning(const std::string_view message);

            // Whether report_error() has been called
            bool has_error() const { return error_reported; }
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
