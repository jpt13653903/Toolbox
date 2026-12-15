/*==============================================================================

Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

#include "Json.h"
//------------------------------------------------------------------------------

#include <math.h>
#include <stdio.h>
#include <string>
#include <string.h>

#include "Reader.h"
#include "Unicode.h"
//------------------------------------------------------------------------------

using std::string_view;
using namespace toolbox;
using namespace toolbox::unicode;
//------------------------------------------------------------------------------

void Json::read_line_comment()
{
    reader->advance(2);
    while(!reader->at_end()){
        char c = reader->peek();
        if(c == '\n' || c == '\r'){
            reader->new_line();
            return;
        }
        reader->advance();
    }
}
//------------------------------------------------------------------------------

void Json::read_block_comment()
{
    reader->advance(2);
    while(!reader->at_end()){
        switch(reader->peek()){
            case '\n':
            case '\r':
                reader->new_line();
                break;

            case '*':
                reader->advance();
                if(reader->peek() == '/'){
                    reader->advance();
                    return;
                }
                break;

            default:
                reader->advance();
                break;
        }
    }
    reader->report_error("Incomplete block comment");
}
//------------------------------------------------------------------------------

void Json::read_space()
{
    while(!reader->at_end()){
        switch(reader->peek()){
            case '\n':
            case '\r':
                reader->new_line();
                break;

            case '\t':
            case '\v':
            case '\f':
            case ' ' :
                reader->advance();
                break;

            case '/':
                switch(reader->peek(1)){
                    case '/':
                        read_line_comment();
                        break;
                    case '*':
                        read_block_comment();
                        break;
                    default:
                        return;
                }
                break;

            default:{ // Non-ASCII white space
                size_t length;
                if(!is_unicode_space(reader->peek_utf8(length))) return;
                reader->advance(length);
                break;
            }
        }
    }
}
//------------------------------------------------------------------------------

static bool is_identifier_char(char32_t c, bool first)
{
    if(c < 0x80){
        return ('A' <= c && c <= 'Z')
            || ('a' <= c && c <= 'z')
            || c == '$'
            || c == '_'
            || (!first && ('0' <= c && c <= '9'));
    }

    if(c <= 0x9F) return false; // C1 control characters
    if(c == 0x200C) return !first; // Zero-width non-joiner
    if(c == 0x200D) return !first; // Zero-width joiner
    if((c & 0xF800) == 0xD800) return false; // Surrogates
    if(c == 0xFFFD) return false; // Replacement character
    if(c >  0x10FFFF) return false;
    if(is_unicode_space(c)) return false;

    return true;
}
//------------------------------------------------------------------------------

bool Json::read_identifier_char(std::string& string, bool first)
{
    bool     escaped = false;
    size_t   length  = 0;
    char32_t character;

    if(reader->peek() == '\\'){
        auto start = reader->save();
        reader->advance();
        if(reader->get() != 'u' || !read_utf16_sequence(character)){
            reader->restore(start);
            reader->report_error("Invalid escape sequence in name");
            return false;
        }
        escaped = true;
    }else{
        character = reader->peek_utf8(length);
    }

    if(is_identifier_char(character, first)){
        string += to_utf8(character);
        reader->advance(length);
        return true;
    }
    if(escaped) reader->report_error("Invalid escaped character in name");
    return false;
}
//------------------------------------------------------------------------------

bool Json::read_identifier(std::string& string)
{
    read_space();
    if(reader->at_end()) return false;

    string.clear();

    if(!read_identifier_char(string, true)) return false;
    while(read_identifier_char(string, false));

    return !reader->has_error();
}
//------------------------------------------------------------------------------

bool Json::read_string(std::string& value)
{
    auto read_start = reader->save();

    // Reports the error and back-tracks to the start of the string
    auto fail = [&](const char* message){
        reader->report_error(message);
        reader->restore(read_start);
        return false;
    };

    read_space();

    char quote = reader->peek();
    if(quote != '"' && quote != '\'') return false;
    reader->advance();

    value.clear();

    uint32_t code;
    char32_t character; // Result of "\u" escapes

    while(!reader->at_end()){
        char c = reader->peek();

        if(c == quote){
            reader->advance();
            return true;
        }

        switch(c){
            case '\\':
                reader->advance();
                if(reader->at_end()) return fail("Incomplete escape sequence");
                c = reader->peek();
                if(c == '\n' || c == '\r'){ // Line continuation
                    reader->new_line();
                    break;
                }
                if(reader->starts_with("\u2028") || reader->starts_with("\u2029")){
                    reader->advance(3); // Line continuation (LS or PS)
                    break;
                }
                reader->advance();
                switch(c){
                    case 'b' : value += '\b'; break;
                    case 'f' : value += '\f'; break;
                    case 'n' : value += '\n'; break;
                    case 'r' : value += '\r'; break;
                    case 't' : value += '\t'; break;
                    case 'v' : value += '\v'; break;

                    case '0':
                        if(reader->is_digit()){
                            reader->advance(-1);
                            return fail("Digit after \"\\0\" in escape sequence");
                        }
                        value += '\0';
                        break;

                    case '1': case '2': case '3': case '4': case '5':
                    case '6': case '7': case '8': case '9':
                        reader->advance(-1);
                        return fail("Unrecognised escape sequence");

                    case 'x':
                        if(!reader->read_hex(2, code)) return fail("Incomplete hexadecimal escape sequence");
                        value += to_utf8(code);
                        break;

                    case 'u':
                        if(!read_utf16_sequence(character)) return fail("Incomplete Unicode escape sequence");
                        value += to_utf8(character);
                        break;

                    default: // Any other character stands for itself, which
                             // includes quotes, "\\" and "/".  The rest of a
                             // multi-byte character is copied by the main loop.
                        value += c;
                        break;
                }
                break;

            case '\n':
            case '\r':
                return fail("Unexpected line break in string");

            default:
                value += c;
                reader->advance();
                break;
        }
    }
    return fail("Incomplete string");
}
//------------------------------------------------------------------------------

bool Json::read_string(Json* value)
{
    if(read_string(value->string)){
        value->type = Type::String;
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Json::read_hexadecimal(Json* value, bool sign)
{
    double result = 0;
    int    digits = 0;

    while(true){
        char c = reader->peek();

        if     ('0' <= c && c <= '9') result = 16.0*result + (c - '0');
        else if('a' <= c && c <= 'f') result = 16.0*result + (c - 'a' + 10);
        else if('A' <= c && c <= 'F') result = 16.0*result + (c - 'A' + 10);
        else break;

        digits++;
        reader->advance();
    }
    value->number = sign ? -result : result;
    return digits > 0;
}
//------------------------------------------------------------------------------

bool Json::read_nan_or_inf(Json* value)
{
    auto read_start = reader->save();

    // Reports the error and back-tracks to the start of the number
    auto fail = [&](const char* message){
        reader->report_error(message);
        reader->restore(read_start);
        return false;
    };

    read_space();
    if(reader->at_end()) return false;

    bool sign = false;
    if(reader->peek() == '-'){
        sign = true;
        reader->advance();
    }else if(reader->peek() == '+'){
        sign = false;
        reader->advance();
    }
    if(reader->at_end()) return fail("Incomplete number");

    if(reader->starts_with("NaN")){
        reader->advance(3);
        value->type   = Type::Number;
        value->number = sign ? -NAN : NAN;
        return true;
    }

    if(reader->starts_with("Infinity")){
        reader->advance(8);
        value->type   = Type::Number;
        value->number = sign ? -INFINITY : INFINITY;
        return true;
    }
    reader->restore(read_start);
    return false;
}
//------------------------------------------------------------------------------

bool Json::read_number(Json* value)
{
    auto read_start = reader->save();

    char c = reader->peek();
    if(!reader->is_digit() && c != '.' && c != '-' && c != '+') return false;
    if(c == '0' && reader->is_digit(1)) return false;
    if((c == '-' || c == '+') && reader->peek(1) == '0' && reader->is_digit(2)) return false;

    std::string text;
    while(!reader->at_end()){
        char c = reader->peek();
        if(
            ('0' <= c && c <= '9') ||
            ('a' <= c && c <= 'f') ||
            ('A' <= c && c <= 'F') ||
            c == '.' || c == '-' || c == '+' || c == 'x'
        ){
            text += c;
            reader->advance();
        }else if(c == 'X'){
            text += 'x';
            reader->advance();
        }else{
            break;
        }
    }

    double result;
    if(read_number(text.c_str(), result)){
        *value = result;
        return true;
    }

    reader->restore(read_start);
    reader->report_error("Invalid number");
    return false;
}
//------------------------------------------------------------------------------

bool Json::read_object(Json* object_list)
{
    auto read_start = reader->save();

    // Reports the error and back-tracks to the start of the object
    auto fail = [&](const std::string& message){
        reader->report_error(message.c_str());
        reader->restore(read_start);
        return false;
    };

    read_space();
    if(reader->peek() != '{') return false;
    reader->advance();

    object_list->clear();
    object_list->type = Type::Object;

    std::string name;

    read_space();
    if(reader->peek() == '}'){
        reader->advance();
        return true;
    }

    while(!reader->at_end()){
        if(!read_string(name)){
            if(!read_identifier(name)) return fail("String or Identifier expected");
        }
        read_space();
        if(reader->peek() != ':') return fail("\":\" expected");
        reader->advance();

        if(reader->at_end()) return fail("Incomplete object");

        // As in JavaScript, a duplicate key replaces the earlier value

        if(!read_value(object_list->add_or_update(name.c_str()))) return fail("Value expected");

        read_space();
        if(reader->peek() == '}'){
            reader->advance();
            return true;
        }
        if(reader->peek() != ',') return fail("\",\" expected");
        reader->advance();

        read_space();
        if(reader->peek() == '}'){
            reader->advance();
            return true;
        }
    }
    return fail("Incomplete object");
}
//------------------------------------------------------------------------------

bool Json::read_array(Json* object_list)
{
    auto read_start = reader->save();

    // Reports the error and back-tracks to the start of the array
    auto fail = [&](const char* message){
        reader->report_error(message);
        reader->restore(read_start);
        return false;
    };

    read_space();
    if(reader->peek() != '[') return false;
    reader->advance();

    object_list->clear();
    object_list->type = Type::Array;

    Json value;

    read_space();
    if(reader->peek() == ']'){
        reader->advance();
        return true;
    }

    while(!reader->at_end()){
        if(!read_value(&value)) return fail("Value expected");

        object_list->append(value);

        read_space();
        if(reader->peek() == ']'){
            reader->advance();
            return true;
        }
        if(reader->peek() != ',') return fail("\",\" expected");
        reader->advance();

        read_space();
        if(reader->peek() == ']'){
            reader->advance();
            return true;
        }
    }
    return fail("Incomplete array");
}
//------------------------------------------------------------------------------

bool Json::read_value(Json* value)
{
    value->clear(); // "value" may be re-used, or hold a duplicate key's value

    read_space();
    if(reader->at_end()) return false;

    if(read_string    (value)) return true;
    if(read_nan_or_inf(value)) return true;
    if(read_number    (value)) return true;
    if(read_object    (value)) return true;
    if(read_array     (value)) return true;

    if(reader->starts_with("true")){
        reader->advance(4);
        value->type = Type::True;
        return true;
    }
    if(reader->starts_with("false")){
        reader->advance(5);
        value->type = Type::False;
        return true;
    }
    if(reader->starts_with("null")){
        reader->advance(4);
        value->type = Type::Null;
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Json::parse(const char* json, size_t length)
{
    clear();

    Reader json_reader("JSON", string_view(json, length ? length : strlen(json)));
    reader = &json_reader;

    bool result = read_value(this) && !reader->has_error();
    if(result){
        read_space();
        if(!reader->at_end()) reader->report_error("Unexpected text after the value");
        result = !reader->has_error();
    }
    if(!result){
        clear();
        reader->report_error("Cannot parse file");
    }

    reader = 0;
    return result;
}
//------------------------------------------------------------------------------

const char* Json::stringify()
{
    int  n;
    char s[0x100];

    switch(type){
        case Type::Null:
            stringification = "null";
            break;

        case Type::True:
            stringification = "true";
            break;

        case Type::False:
            stringification = "false";
            break;

        case Type::String:
            stringification  = '"';
            for(n = 0; string[n]; n++){
                switch(string[n]){
                    case  '"': stringification += "\\\""   ; break;
                    case '\\': stringification += "\\\\"   ; break;
                    case  '/': stringification += "\\/"    ; break;
                    case '\b': stringification += "\\b"    ; break;
                    case '\f': stringification += "\\f"    ; break;
                    case '\n': stringification += "\\n"    ; break;
                    case '\r': stringification += "\\r"    ; break;
                    case '\t': stringification += "\\t"    ; break;
                    default  : stringification += string[n]; break;
                }
            }
            stringification += '"';
            break;

        case Type::Number:
            snprintf(s, 0x100, "%.14g", number);
            stringification = s;
            break;

        case Type::Object: {
            stringification = '{';
            bool first = true;
            for(auto& [key, value]: objects){
                if(!first) stringification += ",";
                stringification += '"';
                stringification += key;
                stringification += '"';
                stringification += ':';
                stringification += value->stringify();
                first = false;
            }
            stringification += '}';
            break;
        }

        case Type::Array: {
            stringification = "[";
            bool first = true;
            for(auto& item: items){
                if(!first) stringification += ",";
                stringification += item->stringify();
                first = false;
            }
            stringification += "]";
            break;
        }

        default:
            break;
    }
    return stringification.c_str();
}
//------------------------------------------------------------------------------

