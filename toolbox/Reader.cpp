/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "Reader.h"
//------------------------------------------------------------------------------

#include "FancyPrint.h"
#include "Unicode.h"
//------------------------------------------------------------------------------

using std::string;
using std::string_view;
using namespace toolbox;
using namespace toolbox::unicode;
//------------------------------------------------------------------------------

Reader::Reader(const string_view language, string_view buffer)
{
    this->buffer   = buffer;
    this->language = language;

    reset();
}
//------------------------------------------------------------------------------

void Reader::reset()
{
    error_reported      = false;
    position.index      = 0;
    position.line       = 1;
    position.line_start = 0;

    if(starts_with("\xEF\xBB\xBF")){
        position.index      = 3;
        position.line_start = 3;
    }
}
//------------------------------------------------------------------------------

char Reader::peek(ptrdiff_t offset) const
{
    size_t index = position.index + offset;
    return (index < buffer.size()) ? buffer[index] : 0;
}
//------------------------------------------------------------------------------

char32_t Reader::peek_utf8(size_t& length) const
{
    return decode_utf8(buffer.substr(position.index), length);
}
//------------------------------------------------------------------------------

bool Reader::is_digit(ptrdiff_t offset) const
{
    char c = peek(offset);
    return '0' <= c && c <= '9';
}
//------------------------------------------------------------------------------

bool Reader::is_hex_digit(ptrdiff_t offset) const
{
    char c = peek(offset);
    return ('0' <= c && c <= '9')
        || ('a' <= c && c <= 'f')
        || ('A' <= c && c <= 'F');
}
//------------------------------------------------------------------------------

bool Reader::is_letter(ptrdiff_t offset) const
{
    char c = peek(offset);
    return ('a' <= c && c <= 'z')
        || ('A' <= c && c <= 'Z');
}
//------------------------------------------------------------------------------

bool Reader::is_newline(ptrdiff_t offset) const
{
    char c = peek(offset);
    return c == '\r' || c == '\n';
}
//------------------------------------------------------------------------------

char Reader::get()
{
    char c = peek();
    if(position.index < buffer.size()) position.index++;
    return c;
}
//------------------------------------------------------------------------------

string Reader::get_line()
{
    string result;

    char c = peek();
    while(position.index < buffer.size() && c != '\r' && c != '\n'){
        result += c;
        position.index++;
        c = peek();
    }
    new_line();
    result.erase(result.find_last_not_of(" \t\r\n\f\v") + 1);
    return result;
}
//------------------------------------------------------------------------------

void Reader::advance(ptrdiff_t count)
{
    position.index += count;
}
//------------------------------------------------------------------------------

bool Reader::at_end(size_t offset) const
{
    return position.index + offset >= buffer.size();
}
//------------------------------------------------------------------------------

bool Reader::starts_with(const string_view text) const
{
    return buffer.substr(position.index).starts_with(text);
}
//------------------------------------------------------------------------------

void Reader::new_line()
{
    if(peek() == '\r'){
        position.index++;
        if(peek() == '\n') position.index++;
    }
    else if(peek() == '\n'){
        position.index++;
        if(peek() == '\r') position.index++; // Some file have \n\r endings
    }
    position.line++;
    position.line_start = position.index;
}
//------------------------------------------------------------------------------

std::string_view Reader::since(size_t start) const
{
    return buffer.substr(start, position.index - start);
}
//------------------------------------------------------------------------------

bool Reader::read_hex(int digits, uint32_t& value)
{
    value = 0;
    for(int n = 0; n < digits; n++){
        char c = peek();
        int  digit;

        if     ('0' <= c && c <= '9') digit = c - '0';
        else if('a' <= c && c <= 'f') digit = c - 'a' + 10;
        else if('A' <= c && c <= 'F') digit = c - 'A' + 10;
        else return false;

        value = (value << 4) | digit;
        position.index++;
    }
    return true;
}
//------------------------------------------------------------------------------

void Reader::report_error(const string_view message)
{
    if(error_reported) return;
    error("%s\n       " ANSI_FG_BRIGHT_BLACK "%s line %u, column %d",
          string(message).c_str(), language.c_str(), position.line, column()+1);
    error_reported = true;
}
//------------------------------------------------------------------------------

void Reader::report_warning(const string_view message)
{
    warning("%s\n         " ANSI_FG_BRIGHT_BLACK "%s line %u, column %d",
            string(message).c_str(), language.c_str(), position.line, column()+1);
}
//------------------------------------------------------------------------------

