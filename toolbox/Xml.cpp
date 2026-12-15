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

#include "Xml.h"
//------------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>
#include <memory>

#include "FancyPrint.h"
#include "File.h"
#include "Unicode.h"
//------------------------------------------------------------------------------

using std::map;
using std::string;
using std::string_view;
using std::u32string;
using std::unique_ptr;

using namespace toolbox;
using namespace toolbox::unicode;
//------------------------------------------------------------------------------

static const char* en_dash = "\xE2\x80\x93";
static const char* em_dash = "\xE2\x80\x94";
//------------------------------------------------------------------------------

// The predefined entity references, e.g. "&lt;"
static const struct{
    const char* name;
    char        value;
} entities[] = {
    {"quot", '"' },
    {"apos", '\''},
    {"lt"  , '<' },
    {"gt"  , '>' },
    {"amp" , '&' },
};
//------------------------------------------------------------------------------

Xml::Entity::Entity(const char* name)
{
    this->name   += name;
    current_child = children.end();
}
//------------------------------------------------------------------------------

Xml::Entity::~Entity()
{
    for(auto& [name, child]: children) delete child;
    children.clear();

    for(auto& [name, attribute]: attributes) delete attribute;
    attributes.clear();
}
//------------------------------------------------------------------------------

Xml::Attribute::Attribute(const char* name, const char* value)
{
    this->name  += name;
    this->value += value;
}
//------------------------------------------------------------------------------

Xml::Attribute::~Attribute()
{
}
//------------------------------------------------------------------------------

Xml::Nesting::Nesting(const char* entity_name)
{
    next   = 0;
    entity = new Entity(entity_name);
}
//------------------------------------------------------------------------------

Xml::Nesting::~Nesting()
{
    // This happens when end() is called.
    // Entity deleted later.
}
//------------------------------------------------------------------------------

Xml::Xml()
{
    nesting = 0;
    root    = 0;
}
//------------------------------------------------------------------------------

Xml::~Xml()
{
    clear();
}
//------------------------------------------------------------------------------

void Xml::clear()
{
    while(nesting) end();
    if   (root   ) delete root;
    root = 0;
}
//------------------------------------------------------------------------------

void Xml::new_document(const char* document)
{
    clear();

    string legal_name;
    get_legal_name(document, legal_name);

    nesting = new Nesting(legal_name.c_str());
    root    = nesting->entity;
}
//------------------------------------------------------------------------------

void Xml::begin(const char* entity)
{
    if(!nesting) return;

    string legal_name;
    get_legal_name(entity, legal_name);

    Nesting* temp = new Nesting(legal_name.c_str());
    nesting->entity->children.emplace(temp->entity->name, temp->entity);

    temp->next = nesting;
    nesting    = temp;
}
//------------------------------------------------------------------------------

void Xml::comment(const char* comment)
{
    if(!nesting) return;

    nesting->entity->comments += "<!-- ";

    int n;
    for(n = 0; comment[n]; n++){
        if(comment[n] != '-' || comment[n+1] != '-'){
            if(comment[n] == '\n') nesting->entity->comments += "\n     ";
            else                   nesting->entity->comments += comment[n];

        }else{
            if(comment[n+2] == '-'){
                nesting->entity->comments += em_dash;
                n += 2;
            }else{
                nesting->entity->comments += en_dash;
                n++;
            }
        }
    }
    nesting->entity->comments += " -->\n";
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, int value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "%d", value);
    attribute(name, s);
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, bool value)
{
    if(!nesting) return;

    if(value) attribute(name, "1");
    else      attribute(name, "0");
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, double value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "%g", value);
    attribute(name, s);
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, unsigned value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "0x%08X", value);
    attribute(name, s);
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, const char* value)
{
    if(!nesting) return;

    string legal_name;
    get_legal_name(name, legal_name);

    // Setting an existing attribute replaces its value
    Attribute*& attribute = nesting->entity->attributes[legal_name];
    delete attribute;
    attribute = new Attribute(legal_name.c_str(), value);
}
//------------------------------------------------------------------------------

void Xml::attribute(const char* name, const string& value)
{
    attribute(name, value.c_str());
}
//------------------------------------------------------------------------------

void Xml::content(int value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "%d", value);
    content(s);
}
//------------------------------------------------------------------------------

void Xml::content(bool value)
{
    if(!nesting) return;

    if(value) content("1");
    else      content("0");
}
//------------------------------------------------------------------------------

void Xml::content(double value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "%g", value);
    content(s);
}
//------------------------------------------------------------------------------

void Xml::content(unsigned value)
{
    if(!nesting) return;

    char s[0x100];
    snprintf(s, 0x100, "0x%08X", value);
    content(s);
}
//------------------------------------------------------------------------------

void Xml::content(const char* value)
{
    if(!nesting) return;
    if(!value  ) return;

    nesting->entity->content += value;
}
//------------------------------------------------------------------------------

void Xml::end()
{
    if(!nesting) return;

    Nesting* temp = nesting;
    nesting = nesting->next;
    delete temp;
}
//------------------------------------------------------------------------------

static bool is_name_start_char(char32_t c)
{
    return  c == ':'
        ||  c == '_'
        || (c >= 'A'     && c <= 'Z'    )
        || (c >= 'a'     && c <= 'z'    )
        || (c >= 0x000C0 && c <= 0x000D6)
        || (c >= 0x000D8 && c <= 0x000F6)
        || (c >= 0x000F8 && c <= 0x002FF)
        || (c >= 0x00370 && c <= 0x0037D)
        || (c >= 0x0037F && c <= 0x01FFF)
        || (c >= 0x0200C && c <= 0x0200D)
        || (c >= 0x02070 && c <= 0x0218F)
        || (c >= 0x02C00 && c <= 0x02FEF)
        || (c >= 0x03001 && c <= 0x0D7FF)
        || (c >= 0x0F900 && c <= 0x0FDCF)
        || (c >= 0x0FDF0 && c <= 0x0FFFD)
        || (c >= 0x10000 && c <= 0xEFFFF);
}

static bool is_name_char(char32_t c)
{
    return is_name_start_char(c)
        ||  c == '-'
        ||  c == '.'
        ||  c == 0xB7
        || (c >= '0'    && c <= '9'   )
        || (c >= 0x0300 && c <= 0x036F)
        || (c >= 0x203F && c <= 0x2040);
}

void Xml::get_legal_name(const char* name, string& legal_name)
{
    string temp;
    temp = name;

    legal_name.clear();

    u32string code_points = to_utf32(name);
    if(code_points.empty()) code_points = U"_";

    bool first = true;
    for(auto& c: code_points){
        bool legal = first ? is_name_start_char(c) : is_name_char(c);
        legal_name += to_utf8(legal ? c : U'_');
        first = false;
    }
}
//------------------------------------------------------------------------------

void Xml::get_legal_content(
    string& content,
    string& legal_content
){
    legal_content = "";

    int         n;
    const char* temp = content.c_str();
    for(n = 0; temp[n]; n++){
        switch(temp[n]){
            case '<':
                legal_content += "&lt;";
                break;

            case '>':
                legal_content += "&gt;";
                break;

            case '"':
                legal_content += "&quot;";
                break;

            case '\'':
                legal_content += "&apos;";
                break;

            case '&':
                legal_content += "&amp;";
                break;

            default:
                legal_content += temp[n];
                break;
        }
    }
}
//------------------------------------------------------------------------------

void Xml::save_entity(Entity* entity, unsigned indent)
{
    unsigned n;

    if(!entity->comments.empty()){
        const char* s  = entity->comments.c_str();
        unsigned    i1 = 0;
        unsigned    i2 = 0;

        // Comments are "\n\0" terminated
        while(s[i2]){
            if(s[i2] == '\n'){
                for(n = 0; n < indent; n++) buffer += "  ";
                while(i1 < i2) buffer += s[i1++];
                i1      = ++i2;
                buffer += '\n';

            }else{
                i2++;
            }
        }
    }

    for(n = 0; n < indent; n++) buffer += "  ";
    buffer += '<';
    buffer += entity->name;

    // Add Attributes
    if(!entity->attributes.empty()){
        unsigned equal_pos = 0;
        for(auto& [name, temp]: entity->attributes){
            get_legal_content(temp->value, temp->legal_value);
            n = temp->name.length();
            if(equal_pos < n) equal_pos = n;
        }

        for(auto& [name, temp]: entity->attributes){
            buffer += "\n  ";
            for(n = 0; n < indent; n++) buffer += "  ";
            buffer += temp->name;

            n = temp->name.length();
            for(; n < equal_pos ; n++) buffer += ' ';
            buffer += " = \"";

            buffer += temp->legal_value;
            buffer += '"';
        }
        buffer += '\n';
        for(n = 0; n < indent; n++) buffer += "  ";
    }

    // Add children and then the content
    if(!entity->content.empty() || !entity->children.empty()){
        buffer += ">\n";

        if(!entity->content.empty()){
            get_legal_content(entity->content, entity->legal_content);

            const char* s  = entity->legal_content.c_str();
            unsigned    i1 = 0;
            unsigned    i2 = 0;

            while(true){
                if(s[i2] == '\n'){
                    for(n = 0; n <= indent; n++) buffer += "  ";
                    while(i1 < i2) buffer += s[i1++];
                    i1      = ++i2;
                    buffer += '\n';

                }else if(s[i2] == 0){
                    for(n = 0; n <= indent; n++) buffer += "  ";
                    if(s[i1]) buffer += s + i1;
                    buffer += '\n';
                    break;

                }else{
                    i2++;
                }
            }
        }

        for(auto& [name, child]: entity->children) save_entity(child, indent + 1);
        for(n = 0; n < indent; n++) buffer += "  ";
        buffer += "</";
        buffer += entity->name;
        buffer += ">\n";

    }else{
        buffer += "/>\n";
    }
}
//------------------------------------------------------------------------------

bool Xml::save(const char* filename)
{
    if(!root) return false;

    while(nesting) end();

    buffer = "<?"
             "xml version ""= \"1.0\" "
             "encoding "   "= \"UTF-8\" "
             "standalone " "= \"yes\" "
             "?>\n";
    save_entity(root);

    File file;
    bool result = file.write_all(filename, (const uint8_t*)buffer.data(), buffer.size());

    // Clear memory
    buffer.clear();
    buffer.shrink_to_fit();

    return result;
}
//------------------------------------------------------------------------------

void Xml::read_char()
{
    char c = reader->peek();

    if(c == '\n' || c == '\r'){
        reader->new_line(); // Also consumes the '\n' of "\r\n"
    }else{
        reader->advance();
    }
}
//------------------------------------------------------------------------------

void Xml::read_char(string& buffer)
{
    size_t start = reader->index();
    read_char();
    buffer.append(reader->since(start));
}
//------------------------------------------------------------------------------

bool Xml::read_space()
{
    if(reader->at_end()) return false;

    char c = reader->peek();
    if(c == ' ' || c == '\t' || c == '\r' || c == '\n'){
        read_char();
        return true;
    }
    if(reader->starts_with("\xEF\xBB\xBF")){ // Zero-width no-break space
        reader->advance(3);
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_comment()
{
    if(!reader->starts_with("<!--")) return false;
    reader->advance(4);

    while(!reader->at_end()){
        if(reader->starts_with("-->")){
            reader->advance(3);
            return true;
        }
        read_char();
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_special()
{
    if(!reader->starts_with("<!") || reader->peek(2) == '-') return false;
    reader->advance(3);

    int nest_level = 1;

    while(!reader->at_end()){
        switch(reader->peek()){
            case '<':
                nest_level++;
                break;

            case '>':
                nest_level--;
                if(!nest_level){
                    reader->advance();
                    return true;
                }
                break;

            default:
                break;
        }
        read_char();
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_name(string& buffer)
{
    buffer = "";

    while(read_space() || read_comment());

    while(!reader->at_end()){
        char c = reader->peek();
        if(
            c <= ' ' || c == '=' || c == '<' || c == '>' ||
            c == '?' || c == '!' || c == '/'
        ){
            break;
        }
        buffer += reader->get();
    }

    return buffer.length();
}
//------------------------------------------------------------------------------

bool Xml::read_content(string& buffer, char end)
{
    while(!reader->at_end()){
        char c = reader->peek();

        if(c == '<' || c == '>' || c == end) break;

        if(c == '&'){
            reader->advance();

            bool found = false;
            for(auto& entity: entities){
                if(reader->starts_with(entity.name)){
                    reader->advance(strlen(entity.name));
                    if(reader->peek() == ';') reader->advance();
                    buffer += entity.value;
                    found   = true;
                    break;
                }
            }
            if(!found) buffer += '&'; // Not a known reference: keep it as is

        }else{
            read_char(buffer);
        }
    }

    return buffer.length();
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(AttributeMap& attributes)
{
    Attribute* temp = new Attribute("", "");

    // Reports the error and discards the attribute
    auto fail = [&](const char* message){
        reader->report_error(message);
        delete temp;
        return false;
    };

    if(!read_name(temp->name)){ // No name
        delete temp;
        return false;
    }

    while(read_space() || read_comment());

    if(reader->peek() != '=') return fail("No Assignment");
    reader->advance();

    while(read_space() || read_comment());

    char end = reader->peek();
    if(end != '"' && end != '\'') return fail("No Value");
    reader->advance();

    read_content(temp->value, end);

    if(reader->peek() != end) return fail("Open String");
    reader->advance();

    if(attributes.count(temp->name)) return fail("Duplicate Attribute");

    attributes.emplace(temp->name, temp);
    return true;
}
//------------------------------------------------------------------------------

bool Xml::read_header()
{
    while(read_space() || read_comment());

    if(reader->starts_with("<?xml")){
        reader->advance(5);

        // The entity owns, and therefore cleans up, the attributes
        Entity header("xml");

        while(read_attribute(header.attributes));
        if(reader->has_error()) return false;

        while(read_space() || read_comment());

        if(reader->starts_with("?>")){
            reader->advance(2);

            if(!header.attributes.count("version")){
                reader->report_error("No version");
                return false;
            }

            auto encoding = header.attributes.find("encoding");
            if(encoding == header.attributes.end()){
                warning("No encoding, assuming UTF-8");
                return true;
            }
            if(encoding->second->value != "UTF-8"){
                reader->report_error("Encoding other than UTF-8");
                return false;
            }
            return true;
        }
    }
    warning("No header, assuming defaults");
    return true;
}
//------------------------------------------------------------------------------

Xml::Entity* Xml::read_entity()
{
    while(read_space() || read_comment() || read_special());

    if(reader->peek() != '<' || reader->peek(1) == '/') return 0; // Not an opening tag
    reader->advance();

    string buffer;
    if(!read_name(buffer)){
        reader->report_error("Invalid tag");
        return 0;
    }

    Entity* entity = new Entity(buffer.c_str());

    // Reports the error (unless an earlier one was already reported)
    // and discards the entity
    auto fail = [&](const char* message) -> Entity*{
        reader->report_error(message);
        delete entity;
        return 0;
    };

    while(read_attribute(entity->attributes));
    if(reader->has_error()) return fail("Invalid attribute");

    while(read_space() || read_comment());

    if(reader->starts_with("/>")){
        reader->advance(2);
        return entity;
    }

    if(reader->peek() != '>') return fail("Invalid tag");
    reader->advance();

    while(!reader->at_end()){
        bool found_body = false;

        while(read_space() || read_comment());

        if(reader->starts_with("</")){
            reader->advance(2);

            buffer = "";
            if(!read_name(buffer)    ) return fail("Invalid closing tag");
            if(reader->peek() != '>' ) return fail("Invalid closing tag");
            reader->advance();
            if(buffer != entity->name) return fail("Closing tag does not match opening tag");

            return entity;
        }

        Entity* child = read_entity();
        if(reader->has_error()) return fail("Invalid child entity");
        if(child){
            entity->children.emplace(child->name, child);
            found_body = true;
        }

        buffer = "";
        if(read_content(buffer)){
            entity->content += buffer;
            found_body = true;
        }

        if(!found_body) break;
    }
    return fail("No closing tag");
}
//------------------------------------------------------------------------------

bool Xml::load(const char* filename)
{
    clear();

    File file;
    uint64_t    size;
    unique_ptr<uint8_t[]> data(file.read_all(filename, &size));
    if(!data) return false;

    Reader xml_reader("XML", string_view((const char*)data.get(), size));
    reader = &xml_reader;

    if(!read_header()){
        reader->report_error("No header");
    }else{
        root = read_entity();
        if(!root) reader->report_error("No root entity");
    }

    // Any error, even one the parser recovered from, fails the load
    bool result = !reader->has_error();
    reader = 0;

    if(!result) clear();
    return result;
}
//------------------------------------------------------------------------------

Xml::Entity* Xml::find_child(Entity* entity, const char* name)
{
    if(!entity) return 0;

    string legal_name;
    get_legal_name(name, legal_name);

    // lower_bound, because find() is not guaranteed to return the first duplicate
    auto& children = entity->children;
    entity->current_child = children.lower_bound(legal_name);

    if(entity->current_child == children.end() ||
       entity->current_child->first != legal_name){
        entity->current_child = children.end();
        return 0;
    }
    return entity->current_child->second;
}
//------------------------------------------------------------------------------

Xml::Entity* Xml::next_child(Entity* entity, const char* name)
{
    if(!entity) return 0;

    string legal_name;
    get_legal_name(name, legal_name);

    auto& children = entity->children;
    if(entity->current_child == children.end()) return 0;

    entity->current_child++;
    if(entity->current_child == children.end() ||
       entity->current_child->first != legal_name){
        entity->current_child = children.end();
        return 0;
    }
    return entity->current_child->second;
}
//------------------------------------------------------------------------------

Xml::Attribute* Xml::find_attribute(
    Entity* entity, const char* name
){
    if(!entity) return 0;

    string legal_name;
    get_legal_name(name, legal_name);

    auto attribute = entity->attributes.find(legal_name);
    if(attribute == entity->attributes.end()) return 0;
    return attribute->second;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    int&        value
){
    Attribute* a = find_attribute(entity, name);
    if(a){
        value = calc.calculate(a->value.c_str());
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    bool&       value
){
    int temp;
    if(read_attribute(entity, name, temp)){
        value = temp;
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    char*       value,
    size_t      buffer_length
){
    Attribute* a = find_attribute(entity, name);
    if(a){
        strncpy(value, a->value.c_str(), buffer_length);
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    string&     value
){
    Attribute* a = find_attribute(entity, name);
    if(a){
        value = a->value;
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    double&     value
){
    Attribute* a = find_attribute(entity, name);
    if(a){
        value = calc.calculate(a->value.c_str());
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

bool Xml::read_attribute(
    Entity*     entity,
    const char* name,
    unsigned&   value
){
    Attribute* a = find_attribute(entity, name);
    if(a){
        value = calc.calculate(a->value.c_str());
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------
