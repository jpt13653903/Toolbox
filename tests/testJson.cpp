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

#include <math.h>
#include <string>
#include <string.h>

#include "test.h"
#include "toolbox/Json.h"
#include "toolbox/File.h"
//------------------------------------------------------------------------------

using namespace toolbox;
//------------------------------------------------------------------------------

bool test_build()
{
    start("Testing json building and access functions");

    Json json;
    json.add_or_update("String", "MyString");
    json.add_or_update("Number", 123.456);
    json.add_or_update("Wierd" , "\\\"/\b\f\n\r\t and some more...");

    info("json[\"String\"] = %s", json["String"]->stringify().c_str());
    info("json[\"Number\"] = %s", json["Number"]->stringify().c_str());
    info("json[\"Wierd\" ] = %s", json["Wierd" ]->stringify().c_str());
    info("json = %s", json.stringify().c_str());

    *json["Number"] = 789.456;
    info("json[\"Number\"] = %s", json["Number"]->stringify().c_str());

    Json* my_array = json.add_or_update("MyArray");
    info("json[\"MyArray\"] = %s", json["MyArray"]->stringify().c_str());
    for(int j = 0; j < 10; j++)    json["MyArray"]->append(j);
    info("json[\"MyArray\"] = %s", my_array       ->stringify().c_str());

    info("json = %s", json.stringify().c_str());
    check(json.stringify() ==
          "{"
              "\"MyArray\":[0,1,2,3,4,5,6,7,8,9],"
              "\"Number\":789.456,"
              "\"String\":\"MyString\","
              "\"Wierd\":\"\\\\\\\"\\/\\b\\f\\n\\r\\t and some more...\""
          "}", return false);

    Json bool_true(true);
    Json bool_false(false);
    Json number(123.456);
    Json string("My String Object");

    json.add_or_update("true",   bool_true);
    json.add_or_update("false",  bool_false);
    json.add_or_update("number", number);
    json.add_or_update("string", string);

    info("json = %s", json.stringify().c_str());
    check(json.stringify() ==
          "{"
              "\"MyArray\":[0,1,2,3,4,5,6,7,8,9],"
              "\"Number\":789.456,"
              "\"String\":\"MyString\","
              "\"Wierd\":\"\\\\\\\"\\/\\b\\f\\n\\r\\t and some more...\","
              "\"false\":false,"
              "\"number\":123.456,"
              "\"string\":\"My String Object\","
              "\"true\":true"
          "}", return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_load()
{
    start("Testing loading from file");

    File file;
    if(!file.open("Resources/JSON.json", File::Access::Read)){
        error("Cannot open \"Resources/JSON.json\" for reading");
        return false;
    }

    int   size   = (int)file.get_size();
    char* buffer = new char[size + 1];
    file.read(buffer, size);
    buffer[size] = 0;

    info("Buffer = %s", buffer);

    Json json;
    if(!json.parse(buffer)){
        error("Parse error");
        return false;
    }
    delete[] buffer;

    info("json = %s", json.stringify().c_str());
    check(json.stringify() ==
          "{"
              "\"array\":[\"one\",\"two\",\"three\",\"four\"],"
              "\"number\":123.456,"
              "\"object\":{"
                  "\"array\":[\"one\",\"two\",\"three\",\"four\"],"
                  "\"array2\":[],"
                  "\"integer\":123,"
                  "\"number\":123.456,"
                  "\"object\":{},"
                  "\"state1\":true,"
                  "\"state2\":false,"
                  "\"state3\":null,"
                  "\"string\":\"String\""
              "},"
              "\"state1\":true,"
              "\"state2\":false,"
              "\"state3\":null,"
              "\"string\":\"String with unicode...Ω...\","
              "\"wierd\":\"\\\\\\\"\\/\\b\\f\\n\\r\\t and some more...\""
          "}", return false);

    done();
    start("Testing recursive addOrUpdate");

    Json new_json;
    new_json.parse("{"
                  "  \"string\": \"New String\","
                  "  \"state4\": true,"
                  "  \"array\" : [ 1, 2, 3, 4 ],"
                  "  \"object\": {"
                  "    \"number\": 987.654,"
                  "    \"object\": \"Changed the type to a string\","
                  "    \"array2\": [ 8, 7, 6, 5, 4, 3, 2, 1 ]"
                  "  }"
                  "}");

    info("Updating with: %s", new_json.stringify().c_str());
    json.add_or_update(new_json);
    info("After update: %s", json.stringify().c_str());
    check(json.stringify() ==
          "{"
              "\"array\":[1,2,3,4],"
              "\"number\":123.456,"
              "\"object\":{"
                  "\"array\":[\"one\",\"two\",\"three\",\"four\"],"
                  "\"array2\":[8,7,6,5,4,3,2,1],"
                  "\"integer\":123,"
                  "\"number\":987.654,"
                  "\"object\":\"Changed the type to a string\","
                  "\"state1\":true,"
                  "\"state2\":false,"
                  "\"state3\":null,"
                  "\"string\":\"String\""
              "},"
              "\"state1\":true,"
              "\"state2\":false,"
              "\"state3\":null,"
              "\"state4\":true,"
              "\"string\":\"New String\","
              "\"wierd\":\"\\\\\\\"\\/\\b\\f\\n\\r\\t and some more...\""
          "}", return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_json5()
{
    start("Testing JSON5 extensions");

    File file;
    if(!file.open("Resources/JSON5.json", File::Access::Read)){
        error("Cannot open \"Resources/JSON5.json\" for reading");
        return false;
    }

    int   size   = (int)file.get_size();
    char* buffer = new char[size + 1];
    file.read(buffer, size);
    buffer[size] = 0;

    info("Buffer = %s", buffer);

    Json json;
    if(!json.parse(buffer)){
        error("Parse error");
        return false;
    }
    delete[] buffer;

    info("json = %s", json.stringify().c_str());
    check(json.stringify() ==
          "{"
              "\"array\":[\"one\",\"two\",\"three\",\"four\"],"
              "\"number\":123.456,"
              "\"object\":{"
                  "\"array\":[\"one\",\"two\",\"three\",\"four\"],"
                  "\"array2\":[],"
                  "\"integer\":123,"
                  "\"number2\":912559,"
                  "\"number3\":-12648430,"
                  "\"object\":{},"
                  "\"onlyFractionPart\":0.456,"
                  "\"state1\":true,"
                  "\"state2\":false,"
                  "\"state3\":null,"
                  "\"string\":\"String\","
                  "\"withExponent\":0.0123,"
                  "\"withFractionPart\":-123.456"
              "},"
              "\"state1\":true,"
              "\"state2\":false,"
              "\"state3\":null,"
              "\"string\":\"String with unicode...Ω...\","
              "\"wierd\":\"\\\\\\\"\\/\\b\\f\\n\\r\\t and some more...\""
          "}", return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_errors()
{
    start("Testing error reporting (the errors below are expected)");

    const char* invalid[] = {
        "{ a 1 }",                // Missing ":"
        "{ a:",                   // Incomplete object
        "{ a: }",                 // Missing value
        "{ a: 1 b: 2 }",          // Missing ","
        "{ a: \"open\n, b: 2 }",  // Unterminated string
        "{ a: [1, 2,\nb: 3 }"     // Unterminated array
    };

    for(auto text: invalid){
        Json json;
        check(!json.parse(text), return false);
    }

    // Not an error: as in JavaScript, a duplicate key replaces the earlier value
    Json json;
    check(json.parse("{ a: [1, 2], a: 3 }"), return false);
    check(json.stringify() == "{\"a\":3}", return false);

    done(); return true;
}
//------------------------------------------------------------------------------
// JSON5 conformance tests (https://spec.json5.org)
//------------------------------------------------------------------------------

// Makes control and non-ASCII bytes visible in failure messages
static std::string printable(const char* text, size_t size)
{
    std::string result;
    for(size_t n = 0; n < size; n++){
        unsigned char c = text[n];
        if(c == '\\') result += "\\\\";
        else if(c < 0x20 || c >= 0x7F){ char s[8]; snprintf(s, 8, "\\x%02X", c); result += s; }
        else result += c;
    }
    return result;
}
static std::string printable(const std::string& text){ return printable(text.data(), text.size()); }
static std::string printable(const char*        text){ return printable(text, strlen(text)); }
//------------------------------------------------------------------------------

struct DocumentTest{
    const char* input;
    const char* expected; // The stringified result, or 0 if parsing must fail
};

// Returns the number of failures
static int check_documents(const DocumentTest* tests, size_t count)
{
    int failures = 0;

    for(size_t n = 0; n < count; n++){
        auto& test = tests[n];

        Json json;
        bool ok = json.parse(test.input);
        std::string got = ok ? json.stringify() : "<error>";

        if(test.expected ? (!ok || got != test.expected) : ok){
            error("Input: %s\n  Expected: %s\n  Got:      %s",
                  printable(test.input).c_str(),
                  test.expected ? printable(test.expected).c_str() : "<error>",
                  printable(got).c_str());
            failures++;
        }
        // A failed parse must not leave anything behind
        if(!ok && json.type != Json::Type::Null){
            error("Input: %s\n  Failed parse left a value", printable(test.input).c_str());
            failures++;
        }
    }
    return failures;
}
//------------------------------------------------------------------------------

bool test_json5_names()
{
    start("Testing JSON5 object names (the errors below are expected)");

    static const DocumentTest tests[] = {
        // Valid
        {"{a:1,}",                         "{\"a\":1}"},
        {"{$_a1:1}",                       "{\"$_a1\":1}"},
        {"{while:1}",                      "{\"while\":1}"},
        {"{a1:1}",                         "{\"a1\":1}"},
        {"{'a b':1}",                      "{\"a b\":1}"},
        {"{\"a\":1}",                      "{\"a\":1}"},
        {"{\xC3\xBC" "ber:1}",             "{\"\xC3\xBC" "ber\":1}"},          // 2-byte UTF-8
        {"{\xCE\xA9:1}",                   "{\"\xCE\xA9\":1}"},                // 2-byte UTF-8
        {"{\xE2\x84\xA6:1}",               "{\"\xE2\x84\xA6\":1}"},            // 3-byte UTF-8
        {"{\xF0\x9D\x90\x80:1}",           "{\"\xF0\x9D\x90\x80\":1}"},        // 4-byte UTF-8
        {"{a\xE2\x80\x8C" "b:1}",          "{\"a\xE2\x80\x8C" "b\":1}"},       // ZWNJ after the first
        {"{\\u0061b:1}",                   "{\"ab\":1}"},
        {"{a\\u0062:1}",                   "{\"ab\":1}"},
        {"{\\u0024:1}",                    "{\"$\":1}"},
        {"{a\\u0031:1}",                   "{\"a1\":1}"},                      // Escaped digit after the first
        {"{a\\u200Cb:1}",                  "{\"a\xE2\x80\x8C" "b\":1}"},
        {"{\\uD835\\uDC00:1}",             "{\"\xF0\x9D\x90\x80\":1}"},        // Escaped surrogate pair
        {"{a/*c*/:1}",                     "{\"a\":1}"},
        {"{a\xC2\xA0:1}",                  "{\"a\":1}"},                       // NBSP ends the name
        {"{a\xE2\x80\xA8:1}",              "{\"a\":1}"},                       // LS ends the name

        // Duplicate names: the last one wins
        {"{a:1,a:2}",                      "{\"a\":2}"},
        {"{a:[1,2],a:{b:1},a:NaN,a:true}", "{\"a\":true}"},
        {"{a:{b:1,b:2}}",                  "{\"a\":{\"b\":2}}"},
        {"{a:1,'a':2,\"a\":3}",            "{\"a\":3}"},

        // Invalid
        {"{1a:1}",                         0}, // Digit first
        {"{a-b:1}",                        0},
        {"{a|b:1}",                        0},
        {"{@a:1}",                         0},
        {"{a b:1}",                        0},
        {"{\\x61:1}",                      0}, // Only "\u" escapes in names
        {"{\\u00:1}",                      0},
        {"{\\:1}",                         0},
        {"{\\u0031a:1}",                   0}, // Escaped digit first
        {"{a\\u0020b:1}",                  0}, // Escaped space
        {"{\\u002D:1}",                    0}, // Escaped "-"
        {"{a\\u00A0:1}",                   0}, // Escaped NBSP
        {"{\\u200Cb:1}",                   0}, // Escaped ZWNJ first
        {"{\\uD835:1}",                    0}, // Lone surrogate
        {"{\xE2\x80\x8C" "a:1}",           0}, // ZWNJ first
        {"{a\xC2\x85:1}",                  0}, // C1 control character
        {"{\x80:1}",                       0}, // Stray continuation byte
        {"{a\xE2\x84:1}",                  0}, // Truncated UTF-8
        {"{\xC0\x80:1}",                   0}, // Overlong NUL
        {"{\xED\xA0\x80:1}",               0}, // UTF-8 encoded surrogate
        {"{\xF5\x80\x80\x80:1}",           0}, // Beyond U+10FFFF
    };
    check(!check_documents(tests, sizeof(tests)/sizeof(*tests)), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_json5_strings()
{
    start("Testing JSON5 strings (the errors below are expected)");

    struct Test{
        const char* input;
        const char* expected; // 0 if parsing must fail
        size_t      size;     // Only needed if "expected" contains NUL
    };
    static const Test tests[] = {
        // Quotes
        {"'it\\'s'",                     "it's"},
        {"'say \"hi\"'",                 "say \"hi\""},
        {"\"it's\"",                     "it's"},
        {"'\\\"'",                       "\""},

        // Escapes
        {"\"\\b\\f\\n\\r\\t\\v\"",       "\b\f\n\r\t\v"},
        {"\"a\\0b\"",                    "a\0b", 3},
        {"\"\\0\"",                      "\0",   1},
        {"\"\\x41\"",                    "A"},
        {"\"\\xE9\"",                    "\xC3\xA9"},
        {"\"\\xff\"",                    "\xC3\xBF"},
        {"\"\\a\\q\"",                   "aq"},           // Any other character stands for itself
        {"\"\\/\\'\\\"\\\\\"",           "/'\"\\"},
        {"\"\\\xC3\xA9\"",               "\xC3\xA9"},     // ...including multi-byte characters
        {"\"\\\xE2\x82\xAC\"",           "\xE2\x82\xAC"},

        // Unicode escapes
        {"\"\\u00E9\"",                  "\xC3\xA9"},
        {"\"\\uD83D\\uDE00\"",           "\xF0\x9F\x98\x80"},
        {"\"\\ud83d\\ude00\"",           "\xF0\x9F\x98\x80"},
        {"\"a\\uD83D\\uDE00" "b\"",      "a\xF0\x9F\x98\x80" "b"},
        {"\"\\uDBFF\\uDFFF\"",           "\xF4\x8F\xBF\xBF"},
        {"\"\\uD83D\"",                  "\xEF\xBF\xBD"}, // Lone surrogates become U+FFFD
        {"\"\\uD83Dx\"",                 "\xEF\xBF\xBDx"},
        {"\"\\uD83D\\u0041\"",           "\xEF\xBF\xBD" "A"},
        {"\"\\uD83D\\uD83D\\uDE00\"",    "\xEF\xBF\xBD\xF0\x9F\x98\x80"},
        {"\"\\uDE00\"",                  "\xEF\xBF\xBD"},
        {"\"\\uD83D\\n\"",               "\xEF\xBF\xBD\n"},

        // Line continuations
        {"\"a\\\nb\"",                   "ab"},
        {"\"a\\\r\nb\"",                 "ab"},
        {"\"a\\\rb\"",                   "ab"},
        {"\"a\\\xE2\x80\xA8" "b\"",      "ab"},           // LS
        {"\"a\\\xE2\x80\xA9" "b\"",      "ab"},           // PS

        // Raw characters: only LF and CR are not allowed
        {"\"a\xE2\x80\xA8" "b\"",        "a\xE2\x80\xA8" "b"},
        {"\"a\xE2\x80\xA9" "b\"",        "a\xE2\x80\xA9" "b"},
        {"\"a\fb\"",                     "a\fb"},
        {"\"a\bb\"",                     "a\bb"},
        {"\"a\tb\"",                     "a\tb"},
        {"\"a\vb\"",                     "a\vb"},
        {"\"a\x01" "b\"",                "a\x01" "b"},

        // Invalid
        {"\"\\00\"",                     0},
        {"\"\\01\"",                     0},
        {"\"\\1\"",                      0},
        {"\"\\9\"",                      0},
        {"[\"\\1\"]",                    0},
        {"\"\\x4\"",                     0},
        {"\"\\xG1\"",                    0},
        {"\"\\uD83D\\u12\"",             0},
        {"\"\\u12\"",                    0},
        {"\"a\nb\"",                     0},
        {"\"a\rb\"",                     0},
        {"\"abc",                        0},
        {"'abc\"",                       0},
        {"\"abc\\",                      0},
    };

    int failures = 0;
    for(auto& test: tests){
        Json json;
        bool ok = json.parse(test.input);

        std::string expected;
        if(test.expected) expected.assign(test.expected, test.size ? test.size : strlen(test.expected));

        bool pass = test.expected ?
            (ok && json.type == Json::Type::String && json.string == expected) : !ok;

        if(!pass){
            error("Input: %s\n  Expected: %s\n  Got:      %s",
                  printable(test.input).c_str(),
                  test.expected ? printable(expected).c_str() : "<error>",
                  ok ? printable(json.string).c_str() : "<error>");
            failures++;
        }
    }
    check(!failures, return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_json5_numbers()
{
    start("Testing JSON5 numbers (the errors below are expected)");

    static const DocumentTest tests[] = {
        // Valid
        {"0",                     "0"},
        {"-0",                    "-0"},
        {"0.",                    "0"},
        {"0e5",                   "0"},
        {"0.5",                   "0.5"},
        {".5",                    "0.5"},
        {"5.",                    "5"},
        {"+1",                    "1"},
        {"+.5",                   "0.5"},
        {"5.e2",                  "500"},
        {"1E+2",                  "100"},
        {"1e-2",                  "0.01"},
        {"1.5E-3",                "0.0015"},
        {"1e007",                 "10000000"},
        {"1.05",                  "1.05"},
        {"0.3",                   "0.3"},
        {"0.000001",              "1e-06"},
        {"123456789012345678901234567890", "1.2345678901235e+29"},
        {"[0.1, 1e-7, 123.456]",  "[0.1,1e-07,123.456]"},
        {"[0,1]",                 "[0,1]"},
        {"{a:0}",                 "{\"a\":0}"},
        {"0x1F",                  "31"},
        {"0XAB",                  "171"},
        {"-0x1F",                 "-31"},
        {"-0X1f",                 "-31"},
        {"0x001F",                "31"},
        {"[0x10, 0]",             "[16,0]"},
        {"[[1,2], 0x5]",          "[[1,2],5]"},

        // Invalid
        {".",                     0},
        {"-.",                    0},
        {".e5",                   0},
        {"-e5",                   0},
        {"[1e]",                  0},
        {"1e+",                   0},
        {"01",                    0}, // Leading zeros
        {"00",                    0},
        {"-01",                   0},
        {"00.5",                  0},
        {"-",                     0}, // A sign without a number
        {"+",                     0},
        {"+ 1",                   0},
        {"[-]",                   0},
        {"-true",                 0},
        {"+[1]",                  0},
        {"-{}",                   0},
        {"[-null]",               0},
        {"0x",                    0}, // Hexadecimal without digits
        {"-0x",                   0},
        {"[0x]",                  0},
        {"0xG",                   0},
        {"0x[1]",                 0},
        {"-0x{}",                 0},
        {"0xtrue",                0},
        {"[0x[2]]",               0},
        {"{a:0x}",                0},
        {"[0x, 1]",               0},
        {"Infinityx",             0},
        {"NaNa",                  0},
        {"123abc",                0},
    };
    check(!check_documents(tests, sizeof(tests)/sizeof(*tests)), return false);

    // Values that stringify cannot write as JSON5, so check them directly
    struct Special{ const char* input; double expected; };
    static const Special specials[] = {
        {"Infinity",  INFINITY},
        {"+Infinity", INFINITY},
        {"-Infinity", -INFINITY},
        {"NaN",       NAN},
        {"+NaN",      NAN},
        {"-NaN",      NAN},
        {"1e400",     INFINITY},
        {"-1e-400",   -0.0},
    };
    for(auto& test: specials){
        Json json;
        check(json.parse(test.input), return false);
        check(json.type == Json::Type::Number, return false);
        if(isnan(test.expected)){
            check(isnan(json.number), return false);
        }else{
            check(json.number == test.expected, return false);
            check(signbit(json.number) == signbit(test.expected), return false);
        }
    }

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_json5_documents()
{
    start("Testing JSON5 white space, comments and documents (the errors below are expected)");

    static const DocumentTest tests[] = {
        // Values
        {"true",                         "true"},
        {"[1,null]",                     "[1,null]"},
        {"{a:1}",                        "{\"a\":1}"},
        {"[1 , 2]",                      "[1,2]"},
        {"[1,2,]",                       "[1,2]"},
        {"[[1,2],{a:1},0x5,true,null]",  "[[1,2],{\"a\":1},5,true,null]"}, // Re-used array item

        // White space
        {"\f1\f",                        "1"},
        {"\v1",                          "1"},
        {"\xC2\xA0" "1",                 "1"},  // NBSP
        {"\xE1\x9A\x80" "1",             "1"},  // Ogham space mark
        {"\xE2\x80\x80" "1",             "1"},  // En quad
        {"\xE2\x80\x8A" "1",             "1"},  // Hair space
        {"\xE2\x80\xA8" "1",             "1"},  // LS
        {"\xE2\x80\xA9" "1",             "1"},  // PS
        {"\xE2\x80\xAF" "1",             "1"},  // Narrow no-break space
        {"\xE2\x81\x9F" "1",             "1"},  // Medium mathematical space
        {"\xE3\x80\x80" "1",             "1"},  // Ideographic space
        {"\xEF\xBB\xBF" "1",             "1"},  // BOM at the start
        {"[1,\xEF\xBB\xBF" "2]",         "[1,2]"}, // BOM later on
        {"[1]\xC2\xA0",                  "[1]"},

        // Comments
        {"// c\n1",                      "1"},
        {"/* c */1",                     "1"},
        {"1 // c",                       "1"},
        {"1 /* c */ ",                   "1"},
        {"  [1, 2] // ok",               "[1,2]"},

        // Invalid
        {"",                             0},
        {"   ",                          0},
        {"// c",                         0},
        {"x",                            0},
        {"tru",                          0},
        {"[1] x",                        0}, // Text after the value
        {"1 2",                          0},
        {"1 /* c",                       0}, // Unterminated comment
        {"[1 /* c",                      0},
        {"\xE2\x80\x8B" "1",             0}, // Zero-width space is not white space
        {"\xE2\x80\x8C" "1",             0}, // Neither is ZWNJ
        {"\xC2" "1",                     0}, // Invalid UTF-8
        {"1 \xE2\x80",                   0},
    };
    check(!check_documents(tests, sizeof(tests)/sizeof(*tests)), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    if(!test_build          ()) goto MainError;
    if(!test_load           ()) goto MainError;
    if(!test_json5          ()) goto MainError;
    if(!test_errors         ()) goto MainError;
    if(!test_json5_names    ()) goto MainError;
    if(!test_json5_strings  ()) goto MainError;
    if(!test_json5_numbers  ()) goto MainError;
    if(!test_json5_documents()) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        fflush(stdout);
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------

