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

// Conversion between UTF-8 (std::string), UTF-16 (std::u16string) and
// UTF-32 (std::u32string).
//
// All functions are stateless and thread-safe, and return their results by
// value.  Code points above U+10FFFF are replaced with U+FFFD.
//------------------------------------------------------------------------------

#ifndef toolbox_Unicode_h
#define toolbox_Unicode_h
//------------------------------------------------------------------------------

#include <string>
#include <string_view>
//------------------------------------------------------------------------------

namespace toolbox::unicode{
    bool is_unicode_space(char32_t c);

    char32_t decode_utf8(std::string_view data, size_t& length);

    std::u32string to_utf32(std::string_view    data);
    std::u32string to_utf32(std::u16string_view data);

    std::u16string to_utf16(char32_t            code_point);
    std::u16string to_utf16(std::string_view    data);
    std::u16string to_utf16(std::u32string_view data);

    std::string    to_utf8 (char32_t            code_point);
    std::string    to_utf8 (std::u16string_view data);
    std::string    to_utf8 (std::u32string_view data);

    char32_t       to_upper_case(char32_t            code_point);
    std::string    to_upper_case(std::string_view    data);
    std::u16string to_upper_case(std::u16string_view data);
    std::u32string to_upper_case(std::u32string_view data);
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
