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

// This is done manually because std:wstring_convert throws funny errors
//------------------------------------------------------------------------------

#include "Unicode.h"
//------------------------------------------------------------------------------

#include <stdint.h>
//------------------------------------------------------------------------------

using std::string;
using std::u16string;
using std::u32string;
using std::string_view;
using std::u16string_view;
using std::u32string_view;
//------------------------------------------------------------------------------

namespace toolbox::unicode{
//------------------------------------------------------------------------------

static const char32_t max_code_point = 0x10FFFF;
static const char32_t replacement    = 0xFFFD;
//------------------------------------------------------------------------------

// Non-ASCII white space and line terminators: the Unicode space separators
// (category Zs), the line and paragraph separators, and the byte order mark
bool is_unicode_space(char32_t c)
{
    if(0x2000 <= c && c <= 0x200A) return true;

    switch(c){
        case 0x00A0: // No-break space
        case 0x1680: // Ogham space mark
        case 0x2028: // Line separator
        case 0x2029: // Paragraph separator
        case 0x202F: // Narrow no-break space
        case 0x205F: // Medium mathematical space
        case 0x3000: // Ideographic space
        case 0xFEFF: // Byte order mark
            return true;

        default:
            return false;
    }
}
//------------------------------------------------------------------------------

// Only the first code-point in data
char32_t decode_utf8(string_view data, size_t& length)
{
    const uint8_t* s    = (const uint8_t*)data.data();
    size_t         size = data.size();

    int utf8_size = 1;
    if     ((s[0] & 0xE0) == 0xC0) utf8_size = 2;
    else if((s[0] & 0xF0) == 0xE0) utf8_size = 3;
    else if((s[0] & 0xF8) == 0xF0) utf8_size = 4;
    else if((s[0] & 0xFC) == 0xF8) utf8_size = 5; // These cases are invalid,
    else if((s[0] & 0xFE) == 0xFC) utf8_size = 6; // but add them anyway

    if((utf8_size == 1) || ((size_t)utf8_size > size)){
        length = 1;
        return s[0];
    }

    length = utf8_size;
    char32_t result = s[0] & (0xFF >> utf8_size);

    for(int n = 1; n < utf8_size; n++){
        if((s[n] & 0xC0) != 0x80){ // Invalid UTF-8
            length = 1;
            return s[0];
        }
        result = (result << 6) | (s[n] & 0x3F);
    }
    return result;
}
//------------------------------------------------------------------------------

u32string to_utf32(string_view data)
{
    u32string result;
    result.reserve(data.size());

    size_t length = 0;
    for(size_t n = 0; n < data.size(); n += length)
        result += decode_utf8(data.substr(n), length);

    return result;
}
//------------------------------------------------------------------------------

u32string to_utf32(u16string_view data)
{
    u32string result;
    result.reserve(data.size());

    char32_t c;

    for(size_t n = 0; n < data.size(); n++){
        if(
            ((data[n  ] & 0xFC00) == 0xD800) && (n+1 < data.size()) &&
            ((data[n+1] & 0xFC00) == 0xDC00)
        ){
            c  =  data[n++] & 0x3FF;
            c  = (data[n  ] & 0x3FF) | (c << 10) ;
            c += 0x10000;
        }else{
            c  = data[n];
        }
        result += c;
    }
    return result;
}
//------------------------------------------------------------------------------

u16string to_utf16(char32_t c)
{
    if(c > max_code_point) c = replacement;

    u16string result;

    if(c > 0xFFFF){
        c -= 0x10000;
        result += (char16_t)(0xD800 | (c >>    10));
        result += (char16_t)(0xDC00 | (c &  0x3FF));
    }else{
        result += (char16_t)c;
    }
    return result;
}
//------------------------------------------------------------------------------

u16string to_utf16(string_view data)
{
    return to_utf16(to_utf32(data));
}
//------------------------------------------------------------------------------

u16string to_utf16(u32string_view data)
{
    u16string result;
    result.reserve(data.size());

    for(char32_t c: data) result += to_utf16(c);
    return result;
}
//------------------------------------------------------------------------------

string to_utf8(char32_t c)
{
    if(c > max_code_point) c = replacement;

    string result;

    if(c < 0x80){
        result += (char)c;
    }else if(c < 0x800){
        result += (char)(0xC0 |  (c >>  6));
        result += (char)(0x80 |  (c        & 0x3F));
    }else if(c < 0x10000){
        result += (char)(0xE0 |  (c >> 12));
        result += (char)(0x80 | ((c >>  6) & 0x3F));
        result += (char)(0x80 |  (c        & 0x3F));
    }else{
        result += (char)(0xF0 |  (c >> 18));
        result += (char)(0x80 | ((c >> 12) & 0x3F));
        result += (char)(0x80 | ((c >>  6) & 0x3F));
        result += (char)(0x80 |  (c        & 0x3F));
    }
    return result;
}
//------------------------------------------------------------------------------

string to_utf8(u16string_view data)
{
    return to_utf8(to_utf32(data));
}
//------------------------------------------------------------------------------

string to_utf8(u32string_view data)
{
    string result;
    result.reserve(data.size());

    for(char32_t c: data) result += to_utf8(c);
    return result;
}
//------------------------------------------------------------------------------

string to_upper_case(string_view data)
{
    return to_utf8(to_upper_case(to_utf32(data)));
}
//------------------------------------------------------------------------------

u16string to_upper_case(u16string_view data)
{
    return to_utf16(to_upper_case(to_utf32(data)));
}
//------------------------------------------------------------------------------

u32string to_upper_case(u32string_view data)
{
    u32string result;
    result.reserve(data.size());

    for(char32_t c: data) result += to_upper_case(c);
    return result;
}
//------------------------------------------------------------------------------

char32_t to_upper_case(char32_t c)
{
    if     (c >= 0x0061 && c <= 0x007A) c -= 32;
    else if(c >= 0x00E0 && c <= 0x00F6) c -= 32;
    else if(c >= 0x00F8 && c <= 0x00FE) c -= 32;
    else if(c >= 0x023F && c <= 0x0240) c += 10815;
    else if(c >= 0x0256 && c <= 0x0257) c -= 205;
    else if(c >= 0x028A && c <= 0x028B) c -= 217;
    else if(c >= 0x037B && c <= 0x037D) c += 130;
    else if(c >= 0x03AD && c <= 0x03AF) c -= 37;
    else if(c >= 0x03B1 && c <= 0x03C1) c -= 32;
    else if(c >= 0x03C3 && c <= 0x03CB) c -= 32;
    else if(c >= 0x03CD && c <= 0x03CE) c -= 63;
    else if(c >= 0x0430 && c <= 0x044F) c -= 32;
    else if(c >= 0x0450 && c <= 0x045F) c -= 80;
    else if(c >= 0x0561 && c <= 0x0586) c -= 48;
    else if(c >= 0x1F00 && c <= 0x1F07) c += 8;
    else if(c >= 0x1F10 && c <= 0x1F15) c += 8;
    else if(c >= 0x1F20 && c <= 0x1F27) c += 8;
    else if(c >= 0x1F30 && c <= 0x1F37) c += 8;
    else if(c >= 0x1F40 && c <= 0x1F45) c += 8;
    else if(c >= 0x1F60 && c <= 0x1F67) c += 8;
    else if(c >= 0x1F70 && c <= 0x1F71) c += 74;
    else if(c >= 0x1F72 && c <= 0x1F75) c += 86;
    else if(c >= 0x1F76 && c <= 0x1F77) c += 100;
    else if(c >= 0x1F78 && c <= 0x1F79) c += 128;
    else if(c >= 0x1F7A && c <= 0x1F7B) c += 112;
    else if(c >= 0x1F7C && c <= 0x1F7D) c += 126;
    else if(c >= 0x1F80 && c <= 0x1F87) c += 8;
    else if(c >= 0x1F90 && c <= 0x1F97) c += 8;
    else if(c >= 0x1FA0 && c <= 0x1FA7) c += 8;
    else if(c >= 0x1FB0 && c <= 0x1FB1) c += 8;
    else if(c >= 0x1FD0 && c <= 0x1FD1) c += 8;
    else if(c >= 0x1FE0 && c <= 0x1FE1) c += 8;
    else if(c >= 0x2170 && c <= 0x217F) c -= 16;
    else if(c >= 0x24D0 && c <= 0x24E9) c -= 26;
    else if(c >= 0x2C30 && c <= 0x2C5E) c -= 48;
    else if(c >= 0x2D00 && c <= 0x2D25) c -= 7264;
    else if(c >= 0xFF41 && c <= 0xFF5A) c -= 32;

    else if(c == 0x00B5) c += 743;
    else if(c == 0x00FF) c += 121;
    else if(c == 0x0101) c -= 1;
    else if(c == 0x0103) c -= 1;
    else if(c == 0x0105) c -= 1;
    else if(c == 0x0107) c -= 1;
    else if(c == 0x0109) c -= 1;
    else if(c == 0x010B) c -= 1;
    else if(c == 0x010D) c -= 1;
    else if(c == 0x010F) c -= 1;
    else if(c == 0x0111) c -= 1;
    else if(c == 0x0113) c -= 1;
    else if(c == 0x0115) c -= 1;
    else if(c == 0x0117) c -= 1;
    else if(c == 0x0119) c -= 1;
    else if(c == 0x011B) c -= 1;
    else if(c == 0x011D) c -= 1;
    else if(c == 0x011F) c -= 1;
    else if(c == 0x0121) c -= 1;
    else if(c == 0x0123) c -= 1;
    else if(c == 0x0125) c -= 1;
    else if(c == 0x0127) c -= 1;
    else if(c == 0x0129) c -= 1;
    else if(c == 0x012B) c -= 1;
    else if(c == 0x012D) c -= 1;
    else if(c == 0x012F) c -= 1;
    else if(c == 0x0131) c -= 232;
    else if(c == 0x0133) c -= 1;
    else if(c == 0x0135) c -= 1;
    else if(c == 0x0137) c -= 1;
    else if(c == 0x013A) c -= 1;
    else if(c == 0x013C) c -= 1;
    else if(c == 0x013E) c -= 1;
    else if(c == 0x0140) c -= 1;
    else if(c == 0x0142) c -= 1;
    else if(c == 0x0144) c -= 1;
    else if(c == 0x0146) c -= 1;
    else if(c == 0x0148) c -= 1;
    else if(c == 0x014B) c -= 1;
    else if(c == 0x014D) c -= 1;
    else if(c == 0x014F) c -= 1;
    else if(c == 0x0151) c -= 1;
    else if(c == 0x0153) c -= 1;
    else if(c == 0x0155) c -= 1;
    else if(c == 0x0157) c -= 1;
    else if(c == 0x0159) c -= 1;
    else if(c == 0x015B) c -= 1;
    else if(c == 0x015D) c -= 1;
    else if(c == 0x015F) c -= 1;
    else if(c == 0x0161) c -= 1;
    else if(c == 0x0163) c -= 1;
    else if(c == 0x0165) c -= 1;
    else if(c == 0x0167) c -= 1;
    else if(c == 0x0169) c -= 1;
    else if(c == 0x016B) c -= 1;
    else if(c == 0x016D) c -= 1;
    else if(c == 0x016F) c -= 1;
    else if(c == 0x0171) c -= 1;
    else if(c == 0x0173) c -= 1;
    else if(c == 0x0175) c -= 1;
    else if(c == 0x0177) c -= 1;
    else if(c == 0x017A) c -= 1;
    else if(c == 0x017C) c -= 1;
    else if(c == 0x017E) c -= 1;
    else if(c == 0x017F) c -= 300;
    else if(c == 0x0180) c += 195;
    else if(c == 0x0183) c -= 1;
    else if(c == 0x0185) c -= 1;
    else if(c == 0x0188) c -= 1;
    else if(c == 0x018C) c -= 1;
    else if(c == 0x0192) c -= 1;
    else if(c == 0x0195) c += 97;
    else if(c == 0x0199) c -= 1;
    else if(c == 0x019A) c += 163;
    else if(c == 0x019E) c += 130;
    else if(c == 0x01A1) c -= 1;
    else if(c == 0x01A3) c -= 1;
    else if(c == 0x01A5) c -= 1;
    else if(c == 0x01A8) c -= 1;
    else if(c == 0x01AD) c -= 1;
    else if(c == 0x01B0) c -= 1;
    else if(c == 0x01B4) c -= 1;
    else if(c == 0x01B6) c -= 1;
    else if(c == 0x01B9) c -= 1;
    else if(c == 0x01BD) c -= 1;
    else if(c == 0x01BF) c += 56;
    else if(c == 0x01C5) c -= 1;
    else if(c == 0x01C6) c -= 2;
    else if(c == 0x01C8) c -= 1;
    else if(c == 0x01C9) c -= 2;
    else if(c == 0x01CB) c -= 1;
    else if(c == 0x01CC) c -= 2;
    else if(c == 0x01CE) c -= 1;
    else if(c == 0x01D0) c -= 1;
    else if(c == 0x01D2) c -= 1;
    else if(c == 0x01D4) c -= 1;
    else if(c == 0x01D6) c -= 1;
    else if(c == 0x01D8) c -= 1;
    else if(c == 0x01DA) c -= 1;
    else if(c == 0x01DC) c -= 1;
    else if(c == 0x01DD) c -= 79;
    else if(c == 0x01DF) c -= 1;
    else if(c == 0x01E1) c -= 1;
    else if(c == 0x01E3) c -= 1;
    else if(c == 0x01E5) c -= 1;
    else if(c == 0x01E7) c -= 1;
    else if(c == 0x01E9) c -= 1;
    else if(c == 0x01EB) c -= 1;
    else if(c == 0x01ED) c -= 1;
    else if(c == 0x01EF) c -= 1;
    else if(c == 0x01F2) c -= 1;
    else if(c == 0x01F3) c -= 2;
    else if(c == 0x01F5) c -= 1;
    else if(c == 0x01F9) c -= 1;
    else if(c == 0x01FB) c -= 1;
    else if(c == 0x01FD) c -= 1;
    else if(c == 0x01FF) c -= 1;
    else if(c == 0x0201) c -= 1;
    else if(c == 0x0203) c -= 1;
    else if(c == 0x0205) c -= 1;
    else if(c == 0x0207) c -= 1;
    else if(c == 0x0209) c -= 1;
    else if(c == 0x020B) c -= 1;
    else if(c == 0x020D) c -= 1;
    else if(c == 0x020F) c -= 1;
    else if(c == 0x0211) c -= 1;
    else if(c == 0x0213) c -= 1;
    else if(c == 0x0215) c -= 1;
    else if(c == 0x0217) c -= 1;
    else if(c == 0x0219) c -= 1;
    else if(c == 0x021B) c -= 1;
    else if(c == 0x021D) c -= 1;
    else if(c == 0x021F) c -= 1;
    else if(c == 0x0223) c -= 1;
    else if(c == 0x0225) c -= 1;
    else if(c == 0x0227) c -= 1;
    else if(c == 0x0229) c -= 1;
    else if(c == 0x022B) c -= 1;
    else if(c == 0x022D) c -= 1;
    else if(c == 0x022F) c -= 1;
    else if(c == 0x0231) c -= 1;
    else if(c == 0x0233) c -= 1;
    else if(c == 0x023C) c -= 1;
    else if(c == 0x0242) c -= 1;
    else if(c == 0x0247) c -= 1;
    else if(c == 0x0249) c -= 1;
    else if(c == 0x024B) c -= 1;
    else if(c == 0x024D) c -= 1;
    else if(c == 0x024F) c -= 1;
    else if(c == 0x0250) c += 10783;
    else if(c == 0x0251) c += 2588;
    else if(c == 0x0252) c += 10782;
    else if(c == 0x0253) c -= 210;
    else if(c == 0x0254) c -= 206;
    else if(c == 0x0259) c -= 202;
    else if(c == 0x025B) c -= 203;
    else if(c == 0x0260) c -= 205;
    else if(c == 0x0263) c -= 207;
    else if(c == 0x0265) c += 42280;
    else if(c == 0x0268) c -= 209;
    else if(c == 0x0269) c -= 211;
    else if(c == 0x026B) c += 10743;
    else if(c == 0x026F) c -= 211;
    else if(c == 0x0271) c += 10749;
    else if(c == 0x0272) c -= 213;
    else if(c == 0x0275) c -= 214;
    else if(c == 0x027D) c += 10727;
    else if(c == 0x0283) c -= 218;
    else if(c == 0x0288) c -= 218;
    else if(c == 0x0289) c -= 69;
    else if(c == 0x028C) c -= 71;
    else if(c == 0x0292) c -= 219;
    else if(c == 0x0345) c += 84;
    else if(c == 0x0371) c -= 1;
    else if(c == 0x0373) c -= 1;
    else if(c == 0x0377) c -= 1;
    else if(c == 0x03AC) c -= 38;
    else if(c == 0x03C2) c -= 31;
    else if(c == 0x03CC) c -= 64;
    else if(c == 0x03D0) c -= 62;
    else if(c == 0x03D1) c -= 57;
    else if(c == 0x03D5) c -= 47;
    else if(c == 0x03D6) c -= 54;
    else if(c == 0x03D7) c -= 8;
    else if(c == 0x03D9) c -= 1;
    else if(c == 0x03DB) c -= 1;
    else if(c == 0x03DD) c -= 1;
    else if(c == 0x03DF) c -= 1;
    else if(c == 0x03E1) c -= 1;
    else if(c == 0x03E3) c -= 1;
    else if(c == 0x03E5) c -= 1;
    else if(c == 0x03E7) c -= 1;
    else if(c == 0x03E9) c -= 1;
    else if(c == 0x03EB) c -= 1;
    else if(c == 0x03ED) c -= 1;
    else if(c == 0x03EF) c -= 1;
    else if(c == 0x03F0) c -= 86;
    else if(c == 0x03F1) c -= 80;
    else if(c == 0x03F2) c += 7;
    else if(c == 0x03F5) c -= 96;
    else if(c == 0x03F8) c -= 1;
    else if(c == 0x03FB) c -= 1;
    else if(c == 0x0461) c -= 1;
    else if(c == 0x0463) c -= 1;
    else if(c == 0x0465) c -= 1;
    else if(c == 0x0467) c -= 1;
    else if(c == 0x0469) c -= 1;
    else if(c == 0x046B) c -= 1;
    else if(c == 0x046D) c -= 1;
    else if(c == 0x046F) c -= 1;
    else if(c == 0x0471) c -= 1;
    else if(c == 0x0473) c -= 1;
    else if(c == 0x0475) c -= 1;
    else if(c == 0x0477) c -= 1;
    else if(c == 0x0479) c -= 1;
    else if(c == 0x047B) c -= 1;
    else if(c == 0x047D) c -= 1;
    else if(c == 0x047F) c -= 1;
    else if(c == 0x0481) c -= 1;
    else if(c == 0x048B) c -= 1;
    else if(c == 0x048D) c -= 1;
    else if(c == 0x048F) c -= 1;
    else if(c == 0x0491) c -= 1;
    else if(c == 0x0493) c -= 1;
    else if(c == 0x0495) c -= 1;
    else if(c == 0x0497) c -= 1;
    else if(c == 0x0499) c -= 1;
    else if(c == 0x049B) c -= 1;
    else if(c == 0x049D) c -= 1;
    else if(c == 0x049F) c -= 1;
    else if(c == 0x04A1) c -= 1;
    else if(c == 0x04A3) c -= 1;
    else if(c == 0x04A5) c -= 1;
    else if(c == 0x04A7) c -= 1;
    else if(c == 0x04A9) c -= 1;
    else if(c == 0x04AB) c -= 1;
    else if(c == 0x04AD) c -= 1;
    else if(c == 0x04AF) c -= 1;
    else if(c == 0x04B1) c -= 1;
    else if(c == 0x04B3) c -= 1;
    else if(c == 0x04B5) c -= 1;
    else if(c == 0x04B7) c -= 1;
    else if(c == 0x04B9) c -= 1;
    else if(c == 0x04BB) c -= 1;
    else if(c == 0x04BD) c -= 1;
    else if(c == 0x04BF) c -= 1;
    else if(c == 0x04C2) c -= 1;
    else if(c == 0x04C4) c -= 1;
    else if(c == 0x04C6) c -= 1;
    else if(c == 0x04C8) c -= 1;
    else if(c == 0x04CA) c -= 1;
    else if(c == 0x04CC) c -= 1;
    else if(c == 0x04CE) c -= 1;
    else if(c == 0x04CF) c -= 15;
    else if(c == 0x04D1) c -= 1;
    else if(c == 0x04D3) c -= 1;
    else if(c == 0x04D5) c -= 1;
    else if(c == 0x04D7) c -= 1;
    else if(c == 0x04D9) c -= 1;
    else if(c == 0x04DB) c -= 1;
    else if(c == 0x04DD) c -= 1;
    else if(c == 0x04DF) c -= 1;
    else if(c == 0x04E1) c -= 1;
    else if(c == 0x04E3) c -= 1;
    else if(c == 0x04E5) c -= 1;
    else if(c == 0x04E7) c -= 1;
    else if(c == 0x04E9) c -= 1;
    else if(c == 0x04EB) c -= 1;
    else if(c == 0x04ED) c -= 1;
    else if(c == 0x04EF) c -= 1;
    else if(c == 0x04F1) c -= 1;
    else if(c == 0x04F3) c -= 1;
    else if(c == 0x04F5) c -= 1;
    else if(c == 0x04F7) c -= 1;
    else if(c == 0x04F9) c -= 1;
    else if(c == 0x04FB) c -= 1;
    else if(c == 0x04FD) c -= 1;
    else if(c == 0x04FF) c -= 1;
    else if(c == 0x0501) c -= 1;
    else if(c == 0x0503) c -= 1;
    else if(c == 0x0505) c -= 1;
    else if(c == 0x0507) c -= 1;
    else if(c == 0x0509) c -= 1;
    else if(c == 0x050B) c -= 1;
    else if(c == 0x050D) c -= 1;
    else if(c == 0x050F) c -= 1;
    else if(c == 0x0511) c -= 1;
    else if(c == 0x0513) c -= 1;
    else if(c == 0x0515) c -= 1;
    else if(c == 0x0517) c -= 1;
    else if(c == 0x0519) c -= 1;
    else if(c == 0x051B) c -= 1;
    else if(c == 0x051D) c -= 1;
    else if(c == 0x051F) c -= 1;
    else if(c == 0x0521) c -= 1;
    else if(c == 0x0523) c -= 1;
    else if(c == 0x0525) c -= 1;
    else if(c == 0x0527) c -= 1;
    else if(c == 0x1D79) c += 35332;
    else if(c == 0x1D7D) c += 3814;
    else if(c == 0x1E01) c -= 1;
    else if(c == 0x1E03) c -= 1;
    else if(c == 0x1E05) c -= 1;
    else if(c == 0x1E07) c -= 1;
    else if(c == 0x1E09) c -= 1;
    else if(c == 0x1E0B) c -= 1;
    else if(c == 0x1E0D) c -= 1;
    else if(c == 0x1E0F) c -= 1;
    else if(c == 0x1E11) c -= 1;
    else if(c == 0x1E13) c -= 1;
    else if(c == 0x1E15) c -= 1;
    else if(c == 0x1E17) c -= 1;
    else if(c == 0x1E19) c -= 1;
    else if(c == 0x1E1B) c -= 1;
    else if(c == 0x1E1D) c -= 1;
    else if(c == 0x1E1F) c -= 1;
    else if(c == 0x1E21) c -= 1;
    else if(c == 0x1E23) c -= 1;
    else if(c == 0x1E25) c -= 1;
    else if(c == 0x1E27) c -= 1;
    else if(c == 0x1E29) c -= 1;
    else if(c == 0x1E2B) c -= 1;
    else if(c == 0x1E2D) c -= 1;
    else if(c == 0x1E2F) c -= 1;
    else if(c == 0x1E31) c -= 1;
    else if(c == 0x1E33) c -= 1;
    else if(c == 0x1E35) c -= 1;
    else if(c == 0x1E37) c -= 1;
    else if(c == 0x1E39) c -= 1;
    else if(c == 0x1E3B) c -= 1;
    else if(c == 0x1E3D) c -= 1;
    else if(c == 0x1E3F) c -= 1;
    else if(c == 0x1E41) c -= 1;
    else if(c == 0x1E43) c -= 1;
    else if(c == 0x1E45) c -= 1;
    else if(c == 0x1E47) c -= 1;
    else if(c == 0x1E49) c -= 1;
    else if(c == 0x1E4B) c -= 1;
    else if(c == 0x1E4D) c -= 1;
    else if(c == 0x1E4F) c -= 1;
    else if(c == 0x1E51) c -= 1;
    else if(c == 0x1E53) c -= 1;
    else if(c == 0x1E55) c -= 1;
    else if(c == 0x1E57) c -= 1;
    else if(c == 0x1E59) c -= 1;
    else if(c == 0x1E5B) c -= 1;
    else if(c == 0x1E5D) c -= 1;
    else if(c == 0x1E5F) c -= 1;
    else if(c == 0x1E61) c -= 1;
    else if(c == 0x1E63) c -= 1;
    else if(c == 0x1E65) c -= 1;
    else if(c == 0x1E67) c -= 1;
    else if(c == 0x1E69) c -= 1;
    else if(c == 0x1E6B) c -= 1;
    else if(c == 0x1E6D) c -= 1;
    else if(c == 0x1E6F) c -= 1;
    else if(c == 0x1E71) c -= 1;
    else if(c == 0x1E73) c -= 1;
    else if(c == 0x1E75) c -= 1;
    else if(c == 0x1E77) c -= 1;
    else if(c == 0x1E79) c -= 1;
    else if(c == 0x1E7B) c -= 1;
    else if(c == 0x1E7D) c -= 1;
    else if(c == 0x1E7F) c -= 1;
    else if(c == 0x1E81) c -= 1;
    else if(c == 0x1E83) c -= 1;
    else if(c == 0x1E85) c -= 1;
    else if(c == 0x1E87) c -= 1;
    else if(c == 0x1E89) c -= 1;
    else if(c == 0x1E8B) c -= 1;
    else if(c == 0x1E8D) c -= 1;
    else if(c == 0x1E8F) c -= 1;
    else if(c == 0x1E91) c -= 1;
    else if(c == 0x1E93) c -= 1;
    else if(c == 0x1E95) c -= 1;
    else if(c == 0x1E9B) c -= 59;
    else if(c == 0x1EA1) c -= 1;
    else if(c == 0x1EA3) c -= 1;
    else if(c == 0x1EA5) c -= 1;
    else if(c == 0x1EA7) c -= 1;
    else if(c == 0x1EA9) c -= 1;
    else if(c == 0x1EAB) c -= 1;
    else if(c == 0x1EAD) c -= 1;
    else if(c == 0x1EAF) c -= 1;
    else if(c == 0x1EB1) c -= 1;
    else if(c == 0x1EB3) c -= 1;
    else if(c == 0x1EB5) c -= 1;
    else if(c == 0x1EB7) c -= 1;
    else if(c == 0x1EB9) c -= 1;
    else if(c == 0x1EBB) c -= 1;
    else if(c == 0x1EBD) c -= 1;
    else if(c == 0x1EBF) c -= 1;
    else if(c == 0x1EC1) c -= 1;
    else if(c == 0x1EC3) c -= 1;
    else if(c == 0x1EC5) c -= 1;
    else if(c == 0x1EC7) c -= 1;
    else if(c == 0x1EC9) c -= 1;
    else if(c == 0x1ECB) c -= 1;
    else if(c == 0x1ECD) c -= 1;
    else if(c == 0x1ECF) c -= 1;
    else if(c == 0x1ED1) c -= 1;
    else if(c == 0x1ED3) c -= 1;
    else if(c == 0x1ED5) c -= 1;
    else if(c == 0x1ED7) c -= 1;
    else if(c == 0x1ED9) c -= 1;
    else if(c == 0x1EDB) c -= 1;
    else if(c == 0x1EDD) c -= 1;
    else if(c == 0x1EDF) c -= 1;
    else if(c == 0x1EE1) c -= 1;
    else if(c == 0x1EE3) c -= 1;
    else if(c == 0x1EE5) c -= 1;
    else if(c == 0x1EE7) c -= 1;
    else if(c == 0x1EE9) c -= 1;
    else if(c == 0x1EEB) c -= 1;
    else if(c == 0x1EED) c -= 1;
    else if(c == 0x1EEF) c -= 1;
    else if(c == 0x1EF1) c -= 1;
    else if(c == 0x1EF3) c -= 1;
    else if(c == 0x1EF5) c -= 1;
    else if(c == 0x1EF7) c -= 1;
    else if(c == 0x1EF9) c -= 1;
    else if(c == 0x1EFB) c -= 4097;
    else if(c == 0x1EFD) c -= 1;
    else if(c == 0x1EFF) c -= 1;
    else if(c == 0x1F51) c += 8;
    else if(c == 0x1F53) c += 8;
    else if(c == 0x1F55) c += 8;
    else if(c == 0x1F57) c += 8;
    else if(c == 0x1FB3) c += 9;
    else if(c == 0x1FBE) c -= 7205;
    else if(c == 0x1FC3) c += 9;
    else if(c == 0x1FE5) c += 7;
    else if(c == 0x1FF3) c += 9;
    else if(c == 0x214E) c -= 28;
    else if(c == 0x2184) c -= 1;
    else if(c == 0x2C61) c -= 1;
    else if(c == 0x2C65) c -= 10795;
    else if(c == 0x2C66) c -= 10792;
    else if(c == 0x2C68) c -= 1;
    else if(c == 0x2C6A) c -= 1;
    else if(c == 0x2C6C) c -= 1;
    else if(c == 0x2C73) c -= 1;
    else if(c == 0x2C76) c -= 1;
    else if(c == 0x2C81) c -= 1;
    else if(c == 0x2C83) c -= 1;
    else if(c == 0x2C85) c -= 1;
    else if(c == 0x2C87) c -= 1;
    else if(c == 0x2C89) c -= 1;
    else if(c == 0x2C8B) c -= 1;
    else if(c == 0x2C8D) c -= 1;
    else if(c == 0x2C8F) c -= 1;
    else if(c == 0x2C91) c -= 1;
    else if(c == 0x2C93) c -= 1;
    else if(c == 0x2C95) c -= 1;
    else if(c == 0x2C97) c -= 1;
    else if(c == 0x2C99) c -= 1;
    else if(c == 0x2C9B) c -= 1;
    else if(c == 0x2C9D) c -= 1;
    else if(c == 0x2C9F) c -= 1;
    else if(c == 0x2CA1) c -= 1;
    else if(c == 0x2CA3) c -= 1;
    else if(c == 0x2CA5) c -= 1;
    else if(c == 0x2CA7) c -= 1;
    else if(c == 0x2CA9) c -= 1;
    else if(c == 0x2CAB) c -= 1;
    else if(c == 0x2CAD) c -= 1;
    else if(c == 0x2CAF) c -= 1;
    else if(c == 0x2CB1) c -= 1;
    else if(c == 0x2CB3) c -= 1;
    else if(c == 0x2CB5) c -= 1;
    else if(c == 0x2CB7) c -= 1;
    else if(c == 0x2CB9) c -= 1;
    else if(c == 0x2CBB) c -= 1;
    else if(c == 0x2CBD) c -= 1;
    else if(c == 0x2CBF) c -= 1;
    else if(c == 0x2CC1) c -= 1;
    else if(c == 0x2CC3) c -= 1;
    else if(c == 0x2CC5) c -= 1;
    else if(c == 0x2CC7) c -= 1;
    else if(c == 0x2CC9) c -= 1;
    else if(c == 0x2CCB) c -= 1;
    else if(c == 0x2CCD) c -= 1;
    else if(c == 0x2CCF) c -= 1;
    else if(c == 0x2CD1) c -= 1;
    else if(c == 0x2CD3) c -= 1;
    else if(c == 0x2CD5) c -= 1;
    else if(c == 0x2CD7) c -= 1;
    else if(c == 0x2CD9) c -= 1;
    else if(c == 0x2CDB) c -= 1;
    else if(c == 0x2CDD) c -= 1;
    else if(c == 0x2CDF) c -= 1;
    else if(c == 0x2CE1) c -= 1;
    else if(c == 0x2CE3) c -= 1;
    else if(c == 0x2CEC) c -= 1;
    else if(c == 0x2CEE) c -= 1;
    else if(c == 0xA641) c -= 1;
    else if(c == 0xA643) c -= 1;
    else if(c == 0xA645) c -= 1;
    else if(c == 0xA647) c -= 1;
    else if(c == 0xA649) c -= 1;
    else if(c == 0xA64B) c -= 1;
    else if(c == 0xA64D) c -= 1;
    else if(c == 0xA64F) c -= 1;
    else if(c == 0xA651) c -= 1;
    else if(c == 0xA653) c -= 1;
    else if(c == 0xA655) c -= 1;
    else if(c == 0xA657) c -= 1;
    else if(c == 0xA659) c -= 1;
    else if(c == 0xA65B) c -= 1;
    else if(c == 0xA65D) c -= 1;
    else if(c == 0xA65F) c -= 1;
    else if(c == 0xA661) c -= 1;
    else if(c == 0xA663) c -= 1;
    else if(c == 0xA665) c -= 1;
    else if(c == 0xA667) c -= 1;
    else if(c == 0xA669) c -= 1;
    else if(c == 0xA66B) c -= 1;
    else if(c == 0xA66D) c -= 1;
    else if(c == 0xA681) c -= 1;
    else if(c == 0xA683) c -= 1;
    else if(c == 0xA685) c -= 1;
    else if(c == 0xA687) c -= 1;
    else if(c == 0xA689) c -= 1;
    else if(c == 0xA68B) c -= 1;
    else if(c == 0xA68D) c -= 1;
    else if(c == 0xA68F) c -= 1;
    else if(c == 0xA691) c -= 1;
    else if(c == 0xA693) c -= 1;
    else if(c == 0xA695) c -= 1;
    else if(c == 0xA697) c -= 1;
    else if(c == 0xA723) c -= 1;
    else if(c == 0xA725) c -= 1;
    else if(c == 0xA727) c -= 1;
    else if(c == 0xA729) c -= 1;
    else if(c == 0xA72B) c -= 1;
    else if(c == 0xA72D) c -= 1;
    else if(c == 0xA72F) c -= 1;
    else if(c == 0xA733) c -= 1;
    else if(c == 0xA735) c -= 1;
    else if(c == 0xA737) c -= 1;
    else if(c == 0xA739) c -= 1;
    else if(c == 0xA73B) c -= 1;
    else if(c == 0xA73D) c -= 1;
    else if(c == 0xA73F) c -= 1;
    else if(c == 0xA741) c -= 1;
    else if(c == 0xA743) c -= 1;
    else if(c == 0xA745) c -= 1;
    else if(c == 0xA747) c -= 1;
    else if(c == 0xA749) c -= 1;
    else if(c == 0xA74B) c -= 1;
    else if(c == 0xA74D) c -= 1;
    else if(c == 0xA74F) c -= 1;
    else if(c == 0xA751) c -= 1;
    else if(c == 0xA753) c -= 1;
    else if(c == 0xA755) c -= 1;
    else if(c == 0xA757) c -= 1;
    else if(c == 0xA759) c -= 1;
    else if(c == 0xA75B) c -= 1;
    else if(c == 0xA75D) c -= 1;
    else if(c == 0xA75F) c -= 1;
    else if(c == 0xA761) c -= 1;
    else if(c == 0xA763) c -= 1;
    else if(c == 0xA765) c -= 1;
    else if(c == 0xA767) c -= 1;
    else if(c == 0xA769) c -= 1;
    else if(c == 0xA76B) c -= 1;
    else if(c == 0xA76D) c -= 1;
    else if(c == 0xA76F) c -= 1;
    else if(c == 0xA77A) c -= 1;
    else if(c == 0xA77C) c -= 1;
    else if(c == 0xA77F) c -= 1;
    else if(c == 0xA781) c -= 1;
    else if(c == 0xA783) c -= 1;
    else if(c == 0xA785) c -= 1;
    else if(c == 0xA787) c -= 1;
    else if(c == 0xA78C) c -= 1;
    else if(c == 0xA791) c -= 1;
    else if(c == 0xA7A1) c -= 1;
    else if(c == 0xA7A3) c -= 1;
    else if(c == 0xA7A5) c -= 1;
    else if(c == 0xA7A7) c -= 1;
    else if(c == 0xA7A9) c -= 1;

    return c;
}
//------------------------------------------------------------------------------

} // namespace toolbox::unicode
//------------------------------------------------------------------------------

