/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

#include "Reader.h"
//------------------------------------------------------------------------------

#include <string.h>

#include "fancy_print_macros.h"
#include "Unicode.h"
//------------------------------------------------------------------------------

using namespace toolbox;
using namespace toolbox::unicode;
//------------------------------------------------------------------------------

Reader::Reader(const char* language, const char* buffer, size_t size)
{
    this->language = language;
    this->buffer   = buffer;
    this->size     = size;

    if(starts_with("\xEF\xBB\xBF")){
        position.index      = 3;
        position.line_start = 3;
    }
}
//------------------------------------------------------------------------------

char Reader::peek(ptrdiff_t offset) const
{
    size_t index = position.index + offset;
    return (index < size) ? buffer[index] : 0;
}
//------------------------------------------------------------------------------

char32_t Reader::peek_utf8(size_t& length) const
{
    return decode_utf8(std::string_view(buffer+position.index, size-position.index), length);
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

char Reader::get()
{
    char c = peek();
    if(position.index < size) position.index++;
    return c;
}
//------------------------------------------------------------------------------

void Reader::advance(ptrdiff_t count)
{
    position.index += count;
}
//------------------------------------------------------------------------------

bool Reader::at_end(size_t offset) const
{
    return position.index + offset >= size;
}
//------------------------------------------------------------------------------

bool Reader::starts_with(const char* text) const
{
    size_t length = strlen(text);
    return position.index <= size && length <= size - position.index &&
           !strncmp(buffer + position.index, text, length);
}
//------------------------------------------------------------------------------

void Reader::new_line()
{
    if(peek() == '\r'){
        position.index++;
        if(peek() == '\n') position.index++;
    }else if(peek() == '\n'){
        position.index++;
        if(peek() == '\r') position.index++; // Some file have \n\r endings
    }
    position.line++;
    position.line_start = position.index;
}
//------------------------------------------------------------------------------

std::string_view Reader::since(size_t start) const
{
    return std::string_view(buffer + start, position.index - start);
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

void Reader::report_error(const char* message)
{
    if(error_reported) return;
    error("%s error on line %u, column %d:\n  %s",
          language, position.line, column()+1, message);
    error_reported = true;
}
//------------------------------------------------------------------------------

