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

#include <string.h>

#include <memory>
#include <string>

#include "test.h"
#include "toolbox/XML.h"
#include "toolbox/FileWrapper.h"
//------------------------------------------------------------------------------

using namespace toolbox;
//------------------------------------------------------------------------------

bool test_load()
{
    start("Testing loading XML files");

    Xml xml;
    assert(xml.load("Resources/XML.xml"), return false);

    assert(xml.save("testOutput/XML.xml"), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_build()
{
    start("Testing building XML files");

    Xml xml;

    xml.new_document("MyDocument");
        xml.comment("Comment 1");
        xml.comment("Comment 2");
        xml.begin("Entity 1");
            xml.comment("Comment 2");
            xml.comment("Comment 3");
            xml.attribute("Integer" , -12345);
            xml.attribute("Boolean" , true);
            xml.attribute("Double"  , 123.456);
            xml.attribute("Unsigned", 12345);
            xml.attribute("char_p"  , "Hello World");
        xml.end();
        xml.begin("Entity 2");
            xml.begin("Entity 2-1");
                xml.comment("Comment 4");
                xml.comment("Comment 5");
                xml.attribute("Integer" , -12345);
                xml.attribute("Boolean" , true);
                xml.attribute("Double"  , 123.456);
                xml.attribute("Unsigned", 12345);
                xml.attribute("char_p"  , "Hello World");
            xml.end();
            xml.begin("Entity 3-1");
                xml.comment("Comment 6");
                xml.comment("Comment 7");
                xml.attribute("Integer" , -12345);
                xml.attribute("Boolean" , true);
                xml.attribute("Double"  , 123.456);
                xml.attribute("Unsigned", 12345);
                xml.attribute("char_p"  , "Hello World");
            xml.end();
            xml.comment("Comment 8");
            xml.comment("Comment 9");
            xml.attribute("Integer" , -12345);
            xml.attribute("Boolean" , true);
            xml.attribute("Double"  , 123.456);
            xml.attribute("Unsigned", 12345);
            xml.attribute("char_p"  , "Hello World");
        xml.end();
        xml.begin("Entity 3");
            xml.comment("Comment 10");
            xml.comment("Comment 11");
            xml.attribute("Integer" , -12345);
            xml.attribute("Boolean" , true);
            xml.attribute("Double"  , 123.456);
            xml.attribute("Unsigned", 12345);
            xml.attribute("char_p"  , "Hello World");
            xml.content  (-12345);        xml.content("\n");
            xml.content  (true);          xml.content("\n");
            xml.content  (123.456);       xml.content("\n");
            xml.content  (12345);         xml.content("\n");
            xml.content  ("Hello World"); xml.content("\n");
        xml.end();
    xml.end();

    assert(xml.save("testOutput/Build.xml"), return false);
    assert(xml.load("testOutput/Build.xml"), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

// Writes "text" to "filename" and loads it
static bool load_text(Xml* xml, const char* filename, const char* text)
{
    FileWrapper file;
    if(!file.write_all(filename, (const uint8_t*)text)) return false;
    return xml->load(filename);
}
//------------------------------------------------------------------------------

bool test_entities()
{
    start("Testing entity references");

    const char* special = "<tag attr=\"a & b\" other='c'>";

    Xml xml;
    xml.new_document("Document");
        xml.attribute("Special", special);
        xml.content  (special);
    xml.end();
    assert(xml.save("testOutput/Entities.xml"), return false);

    // The references must be written in full, including the ";"
    FileWrapper file;
    std::unique_ptr<uint8_t[]> saved(file.read_all("testOutput/Entities.xml"));
    assert(saved, return false);
    assert(strstr((const char*)saved.get(),
        "&lt;tag attr=&quot;a &amp; b&quot; other=&apos;c&apos;&gt;"), return false);

    // ...and resolved again when loading
    Xml loaded;
    assert(loaded.load("testOutput/Entities.xml"), return false);
    // save() puts the content on its own line, so it gains a trailing "\n"
    assert(loaded.root->content.starts_with(special), return false);
    assert(loaded.find_attribute(loaded.root, "Special")->value == special, return false);

    // Files written by older versions, without the ";", must still load
    assert(load_text(&loaded, "testOutput/Legacy.xml",
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<Document>&lt&amp&gt</Document>"), return false);
    assert(loaded.root->content == "<&>", return false);

    // Unknown references are kept as is
    assert(load_text(&loaded, "testOutput/Unknown.xml",
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<Document>a &copy; b</Document>"), return false);
    assert(loaded.root->content == "a &copy; b", return false);

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_errors()
{
    start("Testing error reporting (the errors below are expected)");

    const char* header = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    const char* documents[] = {
        "<a>\n  <b>\n  </c>\n</a>",  // Mismatched closing tag in a child
        "<a b=\"1\"\n   b=\"2\"/>",  // Duplicate attribute
        "<a b \"1\"/>",              // Missing "="
        "<a b=\"1",                  // Truncated
        "<a>",                       // No closing tag
    };

    for(auto document: documents){
        Xml xml;
        assert(!load_text(&xml, "testOutput/Error.xml",
                          (std::string(header) + document).c_str()), return false);
        assert(!xml.root, return false); // Nothing partially loaded
    }

    done(); return true;
}
//------------------------------------------------------------------------------

bool test_unicode_filename()
{
    start("Testing a non-ASCII file name");

    const char* filename = "testOutput/Λορεμ Ιπσθμ.xml";

    Xml xml;
    xml.new_document("Document");
        xml.content("Γειά σου Κόσμε!");
    xml.end();
    assert(xml.save(filename), return false);

    Xml loaded;
    assert(loaded.load(filename), return false);
    assert(loaded.root->content.starts_with("Γειά σου Κόσμε!"), return false);

    done(); return true;
}
//------------------------------------------------------------------------------

int main()
{
    setup_terminal();

    printf("\n\n");
    if(!test_load            ()) goto MainError;
    if(!test_build           ()) goto MainError;
    if(!test_entities        ()) goto MainError;
    if(!test_errors          ()) goto MainError;
    if(!test_unicode_filename()) goto MainError;

    info(ANSI_FG_GREEN "All OK"); done();
    return 0;

    MainError:
        fflush(stdout);
        Sleep(100);
        done(); info(ANSI_FG_BRIGHT_RED "There were errors");
        return -1;
}
//------------------------------------------------------------------------------

