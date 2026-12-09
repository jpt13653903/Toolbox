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
#include "toolbox/JSON.h"
#include "toolbox/YAML.h"
#include "toolbox/FileWrapper.h"
//------------------------------------------------------------------------------

using namespace toolbox;
//------------------------------------------------------------------------------

static bool load(const char* filename, Yaml* yaml)
{
    FileWrapper file;
    if(!file.open(filename, FileWrapper::Access::Read)){
        error("Cannot open \"%s\" for reading", filename);
        return false;
    }

    int   size   = (int)file.get_size();
    char* buffer = new char[size + 1];
    file.read(buffer, size);
    buffer[size] = 0;

    info("Buffer =\n%s", buffer);

    bool result = yaml->parse(buffer);
    delete[] buffer;

    if(!result) error("Parse error");
    return result;
}
//------------------------------------------------------------------------------

// Checks that the stringified output parses back to the same output
static bool round_trip(Yaml* yaml)
{
    std::string first = yaml->stringify();

    Yaml copy;
    if(!copy.parse(first.c_str())){
        error("Cannot parse the stringified output");
        return false;
    }
    assert(first == copy.stringify(), return false);
    return true;
}
//------------------------------------------------------------------------------

bool test_build()
{
    start("Testing yaml building and access functions");

    Yaml yaml;
    yaml.add_or_update("String", "MyString");
    yaml.add_or_update("Number", 123.456);
    yaml.add_or_update("Wierd" , "\\\"/\b\f\n\r\t and some more...");

    info("yaml[\"String\"] = %s", yaml["String"]->stringify());
    info("yaml[\"Number\"] = %s", yaml["Number"]->stringify());
    info("yaml[\"Wierd\" ] = %s", yaml["Wierd" ]->stringify());
    info("yaml =\n%s", yaml.stringify());

    *yaml["Number"] = 789.456;
    info("yaml[\"Number\"] = %s", yaml["Number"]->stringify());

    Yaml* my_array = yaml.add_or_update("MyArray");
    info("yaml[\"MyArray\"] = %s", yaml["MyArray"]->stringify());
    for(int j = 0; j < 10; j++)    yaml["MyArray"]->append(j);
    info("yaml[\"MyArray\"] = %s", my_array        ->stringify());

    info("yaml =\n%s", yaml.stringify());
    assert(!strcmp(yaml.stringify(),
        "MyArray: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]\n"
        "Number: 789.456\n"
        "String: MyString\n"
        "Wierd: \"\\\\\\\"/\\b\\f\\n\\r\\t and some more...\"\n"
    ), return false);

    if(!round_trip(&yaml)) return false;

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_load()
{
    start("Testing loading from file");

    Yaml yaml;
    if(!load("Resources/YAML.yaml", &yaml)) return false;

    info("yaml =\n%s", yaml.stringify());
    assert(!strcmp(yaml.stringify(),
        "array: [one, two, three, four]\n"
        "number: 123.456\n"
        "object:\n"
        "  array: [one, two, three, four]\n"
        "  array2: []\n"
        "  integer: 123\n"
        "  number: 123.456\n"
        "  object: {}\n"
        "  state1: true\n"
        "  state2: false\n"
        "  state3: null\n"
        "  string: String\n"
        "state1: true\n"
        "state2: false\n"
        "state3: null\n"
        "string: String with unicode...Ω...\n"
        "wierd: \"\\\\\\\"/\\b\\f\\n\\r\\t and some more...\"\n"
    ), return false);

    if(!round_trip(&yaml)) return false;

    done();
    start("Testing recursive addOrUpdate");

    Yaml new_yaml;
    new_yaml.parse(
        "string: New String\n"
        "state4: true\n"
        "array : [ 1, 2, 3, 4 ]\n"
        "object:\n"
        "  number: 987.654\n"
        "  object: Changed the type to a string\n"
        "  array2: [ 8, 7, 6, 5, 4, 3, 2, 1 ]\n"
    );

    info("Updating with:\n%s", new_yaml.stringify());
    yaml.add_or_update(new_yaml);
    info("After update:\n%s", yaml.stringify());
    assert(!strcmp(yaml.stringify(),
        "array: [1, 2, 3, 4]\n"
        "number: 123.456\n"
        "object:\n"
        "  array: [one, two, three, four]\n"
        "  array2: [8, 7, 6, 5, 4, 3, 2, 1]\n"
        "  integer: 123\n"
        "  number: 987.654\n"
        "  object: Changed the type to a string\n"
        "  state1: true\n"
        "  state2: false\n"
        "  state3: null\n"
        "  string: String\n"
        "state1: true\n"
        "state2: false\n"
        "state3: null\n"
        "state4: true\n"
        "string: New String\n"
        "wierd: \"\\\\\\\"/\\b\\f\\n\\r\\t and some more...\"\n"
    ), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_script()
{
    start("Testing a Gerber2PDF script (anchors, merge keys, block scalars)");

    Yaml yaml;
    if(!load("Resources/Gerber2PDF.yaml", &yaml)) return false;

    info("yaml =\n%s", yaml.stringify());

    Yaml* pages = yaml["pages"];
    assert(pages && pages->type == Yaml::Type::Array && pages->items.size() == 4, return false);

    Yaml* bottom = (*pages)[1];
    assert((*bottom)["mirror"]->type == Yaml::Type::True, return false);

    Yaml* layer = (*(*bottom)["layers"])[0];
    assert((*layer)["file"]->string == "bottom_copper.grb", return false);
    assert((*(*layer)["colour"])[1]->number == 128, return false);

    assert((*pages)[2]->string == "top_silk.grb", return false);

    assert(yaml["notes"  ]->string == "Literal block scalar,\n  keeping line breaks.\n", return false);
    assert(yaml["summary"]->string == "Folded block scalar, joined into one line."      , return false);

    if(!round_trip(&yaml)) return false;

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_scalars()
{
    start("Testing core-schema scalar resolution");

    Yaml yaml;
    assert(yaml.parse(
        "- ~\n"
        "- Null\n"
        "- TRUE\n"
        "- false\n"
        "- 0x1F\n"
        "- 0o17\n"
        "- -1.5e2\n"
        "- .inf\n"
        "- yes\n"       // YAML 1.2: a string, not a boolean
        "- 0,128,0\n"
        "- 1.2.3\n"
        "- '123'\n"
    ), return false);

    info("yaml =\n%s", yaml.stringify());

    assert(yaml[ 0]->type   == Yaml::Type::Null  , return false);
    assert(yaml[ 1]->type   == Yaml::Type::Null  , return false);
    assert(yaml[ 2]->type   == Yaml::Type::True  , return false);
    assert(yaml[ 3]->type   == Yaml::Type::False , return false);
    assert(yaml[ 4]->number == 31                , return false);
    assert(yaml[ 5]->number == 15                , return false);
    assert(yaml[ 6]->number == -150              , return false);
    assert(isinf(yaml[7]->number)                , return false);
    assert(yaml[ 8]->string == "yes"             , return false);
    assert(yaml[ 9]->string == "0,128,0"         , return false);
    assert(yaml[10]->string == "1.2.3"           , return false);
    assert(yaml[11]->type   == Yaml::Type::String, return false);

    if(!round_trip(&yaml)) return false;

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_errors()
{
    start("Testing error reporting (the errors below are expected)");

    const char* invalid[] = {
        "a: 1\na: 2\n",           // Duplicate key
        "a:\n    b: 1\n  c: 2\n", // Bad indentation
        "a: 1\n\tb: 2\n",         // Tab indentation
        "a: *missing\n",          // Unknown anchor
        "a: !!str 1\n",           // Tags are not supported
        "a: \"open\nb: 2\n",      // Unterminated string
        "a: [1, 2\nb: 3\n",       // Unterminated flow sequence
        "title: Note: this\n",    // Unquoted ": " in a value
        "a: 1\n---\nb: 2\n",      // Multiple documents
    };

    for(auto text: invalid){
        Yaml yaml;
        assert(!yaml.parse(text), return false);
    }

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_conversion()
{
    start("Testing conversion between JSON and YAML");

    const char* source = "{\"a\":[1,2,{\"b\":true,\"c\":null}],\"d\":\"text\"}";

    Json json;
    assert(json.parse(source), return false);

    Yaml yaml;
    yaml = json;
    info("yaml =\n%s", yaml.stringify());

    assert(yaml["a"]->type == Yaml::Type::Array && yaml["a"]->items.size() == 3, return false);
    assert((*(*yaml["a"])[2])["b"]->type == Yaml::Type::True, return false);
    assert((*(*yaml["a"])[2])["c"]->type == Yaml::Type::Null, return false);
    assert(yaml["d"]->string == "text", return false);

    Json back(yaml);
    info("back = %s", back.stringify());
    assert(!strcmp(back.stringify(), source), return false);

    // Self-assignment must leave the value intact
    back = back;
    assert(!strcmp(back.stringify(), source), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    if(!test_build     ()) goto MainError;
    if(!test_load      ()) goto MainError;
    if(!test_script    ()) goto MainError;
    if(!test_scalars   ()) goto MainError;
    if(!test_errors    ()) goto MainError;
    if(!test_conversion()) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        fflush(stdout);
        Sleep(100);
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------
