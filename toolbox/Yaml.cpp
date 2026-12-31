/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "Yaml.h"
//------------------------------------------------------------------------------

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Reader.h"
#include "Unicode.h"
//------------------------------------------------------------------------------

using std::string_view;
using namespace toolbox;
using namespace toolbox::unicode;
//------------------------------------------------------------------------------

static bool is_space(char c){ return c == ' '  || c == '\t'; }
static bool is_break(char c){ return c == '\n' || c == '\r'; }
static bool is_blank(char c){ return c == 0 || is_space(c) || is_break(c); }
//------------------------------------------------------------------------------

static bool is_flow_indicator(char c)
{
    return c == ',' || c == '[' || c == ']' || c == '{' || c == '}';
}
//------------------------------------------------------------------------------

static void trim_right(std::string& s, size_t keep = 0)
{
    while(s.size() > keep && is_space(s.back())) s.pop_back();
}
//------------------------------------------------------------------------------

Yaml::~Yaml()
{
    for(auto& [name, anchor]: anchors) delete anchor;
    anchors.clear();
}
//------------------------------------------------------------------------------

bool Yaml::read_at_marker(const char* marker)
{
    return reader->column() == 0 && reader->starts_with(marker) &&
           is_blank(reader->peek(3));
}
//------------------------------------------------------------------------------

bool Yaml::read_at_end()
{
    return reader->at_end() || read_at_marker("---") || read_at_marker("...");
}
//------------------------------------------------------------------------------

bool Yaml::read_at_sequence_entry()
{
    return reader->peek() == '-' && is_blank(reader->peek(1));
}
//------------------------------------------------------------------------------

// Scans the rest of the line (without consuming anything) to determine
// whether the content at the current position is an implicit mapping key,
// i.e. a plain or quoted scalar followed by ':' and whitespace.
bool Yaml::read_looking_at_key()
{
    size_t i     = 0; // Offset from the current position
    char   quote = reader->peek();

    if(quote == '"' || quote == '\''){
        for(i++; !reader->at_end(i) && !is_break(reader->peek(i)); i++){
            if(reader->peek(i) == quote){
                if(quote == '\'' && reader->peek(i+1) == '\''){
                    i++;
                    continue;
                }
                break;
            }
            if(quote == '"' && reader->peek(i) == '\\') i++;
        }
        if(reader->at_end(i) || reader->peek(i) != quote) return false;
        i++;
        while(is_space(reader->peek(i))) i++;
    }
    else{
        for(; !reader->at_end(i) && !is_break(reader->peek(i)); i++){
            if(reader->peek(i) == '#' && i > 0 && is_space(reader->peek(i-1))) return false;
            if(reader->peek(i) == ':' && is_blank(reader->peek(i+1))) return true;
        }
        return false;
    }
    // peek() returns 0 past the end, which is_blank() accepts
    return reader->peek(i) == ':' && is_blank(reader->peek(i+1));
}
//------------------------------------------------------------------------------

void Yaml::read_inline_space()
{
    while(is_space(reader->peek())) reader->advance();
}
//------------------------------------------------------------------------------

void Yaml::read_comment()
{
    while(!reader->at_end() && !is_break(reader->peek())) reader->advance();
}
//------------------------------------------------------------------------------

bool Yaml::read_blank_lines()
{
    while(!reader->at_end()){
        bool tab = false;
        while(is_space(reader->peek())){
            if(reader->peek() == '\t') tab = true;
            reader->advance();
        }
        if(reader->peek() == '#') read_comment();
        if(reader->at_end()) return true;

        if(is_break(reader->peek())){
            reader->new_line();
            continue;
        }
        if(tab){
            reader->report_error("Tabs are not allowed in indentation");
            return false;
        }
        return true;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Yaml::read_to_next_content()
{
    read_inline_space();
    if(reader->peek() == '#') read_comment();
    if(reader->at_end()) return true;

    if(!is_break(reader->peek())){
        reader->report_error("Unexpected content after value");
        return false;
    }
    reader->new_line();
    return read_blank_lines();
}
//------------------------------------------------------------------------------

void Yaml::read_flow_space()
{
    while(!reader->at_end()){
        char c = reader->peek();
        if     (is_space(c)) reader->advance();
        else if(is_break(c)) reader->new_line();
        else if(c == '#'   ) read_comment();
        else return;
    }
}
//------------------------------------------------------------------------------

bool Yaml::read_properties(std::string& anchor, bool flow)
{
    while(true){
        char c = reader->peek();

        if(c == '&'){
            if(!anchor.empty()){
                reader->report_error("A node can only have one anchor");
                return false;
            }
            reader->advance();
            read_anchor_name(anchor);
            if(anchor.empty()){
                reader->report_error("Anchor name expected");
                return false;
            }
        }
        else if(c == '!'){
            reader->report_error("Tags are not supported");
            return false;
        }
        else{
            return true;
        }

        if(flow) read_flow_space();
        else     read_inline_space();
    }
}
//------------------------------------------------------------------------------

void Yaml::read_anchor_name(std::string& name)
{
    name.clear();
    while(!reader->at_end() && !is_blank(reader->peek()) && !is_flow_indicator(reader->peek())){
        name += reader->get();
    }
}
//------------------------------------------------------------------------------

void Yaml::read_register_anchor(const std::string& name, Yaml* value)
{
    auto anchor = anchors.find(name);
    if(anchor != anchors.end()) delete anchor->second; // Redefinition is allowed
    anchors[name] = new Yaml(*value);
}
//------------------------------------------------------------------------------

bool Yaml::read_alias(Yaml* value)
{
    reader->advance(); // '*'

    std::string name;
    read_anchor_name(name);
    if(name.empty()){
        reader->report_error("Alias name expected");
        return false;
    }

    auto anchor = anchors.find(name);
    if(anchor == anchors.end()){
        reader->report_error(("Unknown anchor \"" + name + "\"").c_str());
        return false;
    }
    *value = *(anchor->second);
    return true;
}
//------------------------------------------------------------------------------

bool Yaml::read_string(std::string& value)
{
    auto read_start = reader->save();

    // Reports the error and back-tracks to the start of the string
    auto fail = [&](const char* message){
        reader->report_error(message);
        reader->restore(read_start);
        return false;
    };

    char     quote      = reader->peek();
    size_t   keep       = 0; // Escaped characters that must not be trimmed
    unsigned start_line = reader->line();

    reader->advance();
    value.clear();

    while(!reader->at_end()){
        char c = reader->peek();

        if(c == quote){
            if(quote == '\'' && reader->peek(1) == '\''){
                value += '\'';
                reader->advance(2);
                continue;
            }
            reader->advance();
            return true;
        }

        if(is_break(c)){
            trim_right(value, keep);
            int breaks = 0;
            while(is_break(reader->peek())){
                reader->new_line();
                breaks++;
                read_inline_space();
            }
            if(read_at_marker("---") || read_at_marker("...")) break;

            if(breaks == 1) value += ' ';
            else            value.append(breaks-1, '\n');
            continue;
        }

        if(quote == '"' && c == '\\'){
            reader->advance();
            c = reader->peek();

            if(is_break(c)){ // Escaped line break: join without a space
                reader->new_line();
                read_inline_space();
                keep = value.size();
                continue;
            }

            uint32_t code;
            char32_t character;
            reader->advance();
            switch(c){
                case '0' : value += '\0'  ; break;
                case 'a' : value += '\a'  ; break;
                case 'b' : value += '\b'  ; break;
                case 't' :
                case '\t': value += '\t'  ; break;
                case 'n' : value += '\n'  ; break;
                case 'v' : value += '\v'  ; break;
                case 'f' : value += '\f'  ; break;
                case 'r' : value += '\r'  ; break;
                case 'e' : value += '\x1B'; break;
                case ' ' : value += ' '   ; break;
                case '"' : value += '"'   ; break;
                case '/' : value += '/'   ; break;
                case '\\': value += '\\'  ; break;
                case 'N' : value += to_utf8(U'\u0085'); break;
                case '_' : value += to_utf8(U'\u00A0'); break;
                case 'L' : value += to_utf8(U'\u2028'); break;
                case 'P' : value += to_utf8(U'\u2029'); break;

                case 'x':
                    if(!reader->read_hex(2, code)) return fail("Incomplete hexadecimal escape sequence");
                    value += to_utf8(code);
                    break;

                case 'u':
                    if(!read_utf16_sequence(character)) return fail("Incomplete Unicode escape sequence");
                    value += to_utf8(character);
                    break;

                case 'U':
                    if(!reader->read_hex(8, code)) return fail("Incomplete Unicode escape sequence");
                    value += to_utf8(code);
                    break;

                default:
                    return fail("Unrecognised escape sequence");
            }
            keep = value.size();
            continue;
        }

        value += c;
        reader->advance();
    }
    char message[0x80];
    snprintf(message, sizeof(message),
             "Unterminated quoted string (opened on line %u)", start_line);
    return fail(message);
}
//------------------------------------------------------------------------------

static bool read_nan_or_inf(const char* text, double& result)
{
    if(!strcmp(text, ".nan") || !strcmp(text, ".NaN") || !strcmp(text, ".NAN")){
        result = NAN;
        return true;
    }

    bool sign = false;
    if(*text == '-'){
        sign = true;
        text++;
    }
    else if(*text == '+'){
        text++;
    }

    if(!strcmp(text, ".inf") || !strcmp(text, ".Inf") || !strcmp(text, ".INF")){
        result = sign ? -INFINITY : INFINITY;
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------

void Yaml::resolve_plain(Yaml* value, const std::string& text)
{
    value->clear();

    if(text.empty() || text == "~" ||
       text == "null" || text == "Null" || text == "NULL"){
        value->type = Yaml::Type::Null;
        return;
    }
    if(text == "true" || text == "True" || text == "TRUE"){
        value->type = Yaml::Type::True;
        return;
    }
    if(text == "false" || text == "False" || text == "FALSE"){
        value->type = Yaml::Type::False;
        return;
    }

    double number;
    if(read_nan_or_inf(text.c_str(), number) ||
       read_number(text.c_str(), number)) {
        value->type   = Yaml::Type::Number;
        value->number = number;
        return;
    }

    value->type   = Yaml::Type::String;
    value->string = text;
}
//------------------------------------------------------------------------------

void Yaml::read_plain_line(std::string& value)
{
    size_t start = reader->index();

    while(!reader->at_end()){
        char c = reader->peek();
        if(is_break(c)) break;
        if(c == ':' && is_blank(reader->peek(1))) break;
        if(c == '#' && reader->index() > start && is_space(reader->peek(-1))) break;
        reader->advance();
    }
    value.append(reader->since(start));
    trim_right(value);
}
//------------------------------------------------------------------------------

bool Yaml::read_plain_block(Yaml* value, int parent_indent)
{
    char c = reader->peek();
    if(c == '%' || c == '@' || c == '`'){
        reader->report_error("A plain value cannot start with a reserved indicator (use quotes)");
        return false;
    }

    std::string text;
    read_plain_line(text);

    while(is_break(reader->peek())){
        auto position = reader->save();
        int  breaks   = 0;

        int indent = 0; // Spaces only: tabs do not count as indentation
        while(is_break(reader->peek())){
            reader->new_line();
            breaks++;
            while(reader->peek() == ' ') reader->advance();
            indent = reader->column();
            read_inline_space();
        }
        if(reader->at_end() || reader->peek() == '#' || indent <= parent_indent ||
           read_at_marker("---") || read_at_marker("...")){
            reader->restore(position);
            break;
        }
        if(breaks == 1) text += ' ';
        else            text.append(breaks-1, '\n');
        read_plain_line(text);
    }
    resolve_plain(value, text);
    return true;
}
//------------------------------------------------------------------------------

void Yaml::read_plain_flow(std::string& value)
{
    value.clear();

    while(true){
        size_t start = reader->index();

        while(!reader->at_end()){
            char c = reader->peek();
            if(is_break(c) || is_flow_indicator(c)) break;
            if(c == ':' && (is_blank(reader->peek(1)) || is_flow_indicator(reader->peek(1)))) break;
            if(c == '#' && reader->index() > start && is_space(reader->peek(-1))) break;
            reader->advance();
        }
        value.append(reader->since(start));
        trim_right(value);

        if(!is_break(reader->peek())) return;

        auto position = reader->save();
        int  breaks   = 0;

        while(is_break(reader->peek())){
            reader->new_line();
            breaks++;
            read_inline_space();
        }
        char c = reader->peek();
        if(reader->at_end() || is_flow_indicator(c) || c == '#' ||
           (c == ':' && (is_blank(reader->peek(1)) || is_flow_indicator(reader->peek(1))))){
            reader->restore(position);
            return;
        }
        if(breaks == 1) value += ' ';
        else            value.append(breaks-1, '\n');
    }
}
//------------------------------------------------------------------------------

bool Yaml::read_block_scalar(Yaml* value, int parent_indent)
{
    bool folded = (reader->peek() == '>');
    reader->advance();

    // Header: chomping indicator and indentation indicator, in either order
    char chomping  = 0;
    int  indicator = 0;
    for(int n = 0; n < 2; n++){
        char c = reader->peek();
        if((c == '+' || c == '-') && !chomping){
            chomping = c;
            reader->advance();
        }
        else if('1' <= c && c <= '9' && !indicator){
            indicator = c - '0';
            reader->advance();
        }
    }
    read_inline_space();
    if(reader->peek() == '#') read_comment();
    if(!reader->at_end() && !is_break(reader->peek())){
        reader->report_error("Invalid block scalar header");
        return false;
    }
    if(!reader->at_end()) reader->new_line();

    int indent = indicator ? ((parent_indent < 0 ? 0 : parent_indent) + indicator) : -1;

    std::vector<std::string> lines;
    bool final_break = false;

    while(!reader->at_end()){
        int spaces = 0;
        while(reader->peek(spaces) == ' ') spaces++;

        if(reader->at_end(spaces) || is_break(reader->peek(spaces))){ // Empty line
            if(indent >= 0 && spaces > indent) lines.push_back(std::string(spaces - indent, ' '));
            else                               lines.push_back("");
            reader->advance(spaces);
            if(reader->at_end()) break;
            reader->new_line();
            continue;
        }
        if(spaces == 0 && (read_at_marker("---") || read_at_marker("..."))) break;

        if(indent < 0){ // Auto-detect from the first non-empty line
            if(spaces <= parent_indent) break;
            indent = spaces;
        }
        if(spaces < indent) break;

        reader->advance(indent);
        size_t start = reader->index();
        while(!reader->at_end() && !is_break(reader->peek())) reader->advance();
        lines.push_back(std::string(reader->since(start)));

        final_break = (!reader->at_end());
        if(!final_break) break;
        reader->new_line();
    }

    int trailing = 0;
    while(!lines.empty() && lines.back().empty()){
        lines.pop_back();
        trailing++;
    }

    std::string body;
    if(!folded){
        for(size_t n = 0; n < lines.size(); n++){
            if(n) body += '\n';
            body += lines[n];
        }
    }
    else{
        bool first         = true;
        bool previous_more = false;
        int  empty         = 0;

        for(auto& line: lines){
            if(line.empty()){
                empty++;
                continue;
            }
            bool more = is_space(line[0]);

            if(first){
                body.append(empty, '\n');
            }
            else if(more || previous_more){
                body += '\n';
                body.append(empty, '\n');
            }
            else if(empty){
                body.append(empty, '\n');
            }
            else{
                body += ' ';
            }
            body        += line;
            first         = false;
            previous_more = more;
            empty         = 0;
        }
    }

    bool content = !lines.empty();
    if(chomping == '+'){
        if(content && final_break) body += '\n';
        body.append(trailing, '\n');
    }
    else if(chomping != '-'){
        if(content && final_break) body += '\n';
    }

    value->clear();
    value->type   = Type::String;
    value->string = body;

    return read_blank_lines();
}
//------------------------------------------------------------------------------

bool Yaml::read_block_node(Yaml* value, int parent_indent, bool compact, bool sequence_at_parent_indent)
{
    read_inline_space();

    std::string anchor;
    if(!read_properties(anchor, false)) return false;

    bool result = true;

    if(reader->at_end() || is_break(reader->peek()) || reader->peek() == '#'){
        if(!read_to_next_content()) return false;

        if(read_at_end()){
            value->clear();
        }
        else{
            int column = reader->column();
            if(column > parent_indent){
                result = read_block_content(value, parent_indent, true);
            }
            else if(column == parent_indent && sequence_at_parent_indent && read_at_sequence_entry()){
                result = read_block_sequence(value, column);
            }
            else{
                value->clear();
            }
        }
    }
    else{
        result = read_block_content(value, parent_indent, compact);
    }

    if(result && !anchor.empty()) read_register_anchor(anchor, value);
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::read_block_content(Yaml* value, int parent_indent, bool compact)
{
    int  column = reader->column();
    char c      = reader->peek();

    if(c == '-' && is_blank(reader->peek(1))){
        if(!compact){
            reader->report_error("A block sequence cannot start on the same line as its key");
            return false;
        }
        return read_block_sequence(value, column);
    }
    if(c == '?' && is_blank(reader->peek(1))){
        reader->report_error("Complex mapping keys are not supported");
        return false;
    }
    if(c == '|' || c == '>') return read_block_scalar(value, parent_indent);

    if(c == '[' || c == '{'){
        if(!read_flow_node(value)) return false;
        return read_to_next_content();
    }
    if(c == '*'){
        if(!read_alias(value)) return false;
        return read_to_next_content();
    }
    if(read_looking_at_key()){
        if(!compact){
            reader->report_error("A nested mapping must start on a new line "
                      "(quote the value if it contains \": \")");
            return false;
        }
        return read_block_mapping(value, column);
    }
    if(c == '"' || c == '\''){
        value->clear();
        value->type = Type::String;
        if(!read_string(value->string)) return false;
        return read_to_next_content();
    }
    if(!read_plain_block(value, parent_indent)) return false;
    return read_to_next_content();
}
//------------------------------------------------------------------------------

bool Yaml::read_block_mapping(Yaml* map, int indent)
{
    map->clear();
    map->type = Type::Object;

    std::vector<Yaml*> merges;
    bool result = true;

    while(true){
        if(reader->peek() == '?' && is_blank(reader->peek(1))){
            reader->report_error("Complex mapping keys are not supported");
            result = false;
            break;
        }
        if(read_at_sequence_entry()){
            reader->report_error("Sequence entry not expected here (check the indentation)");
            result = false;
            break;
        }
        if(!read_looking_at_key()){
            reader->report_error("Mapping key expected (\"key: value\")");
            result = false;
            break;
        }

        std::string key;
        char quote  = reader->peek();
        bool quoted = (quote == '"' || quote == '\'');
        if(quoted){
            if(!read_string(key)){
                result = false;
                break;
            }
        }
        else{
            read_plain_line(key);
            if(key.empty()){
                reader->report_error("Empty mapping key");
                result = false;
                break;
            }
        }
        read_inline_space();
        reader->advance(); // ':' (guaranteed by read_looking_at_key)

        Yaml* child = new Yaml;
        if(!quoted && key == "<<"){
            merges.push_back(child);
        }
        else{
            if(map->objects.count(key)){
                delete child;
                reader->report_error(("Duplicate key \"" + key + "\"").c_str());
                result = false;
                break;
            }
            map->objects[key] = child;
        }

        if(!read_block_node(child, indent, false, true)){
            result = false;
            break;
        }

        if(read_at_end()) break;
        int column = reader->column();
        if(column < indent) break;
        if(column > indent){
            reader->report_error("Bad indentation of a mapping entry");
            result = false;
            break;
        }
    }

    if(result) result = read_merges(map, merges);
    for(auto merge: merges) delete merge;
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::read_block_sequence(Yaml* sequence, int indent)
{
    sequence->clear();
    sequence->type = Type::Array;

    while(true){
        reader->advance(); // '-'

        Yaml* item = new Yaml;
        sequence->items.push_back(item);
        if(!read_block_node(item, indent, true, false)) return false;

        if(read_at_end()) return true;
        int column = reader->column();
        if(column < indent) return true;
        if(column > indent){
            reader->report_error("Bad indentation of a sequence entry");
            return false;
        }
        if(!read_at_sequence_entry()) return true; // Next key of a parent mapping
    }
}
//------------------------------------------------------------------------------

bool Yaml::read_merges(Yaml* map, std::vector<Yaml*>& merges)
{
    for(auto merge: merges){
        std::vector<Yaml*> sources;
        if     (merge->type == Type::Object) sources.push_back(merge);
        else if(merge->type == Type::Array ) sources = merge->items;

        if(sources.empty() && merge->type != Type::Array){
            reader->report_error("The value of a merge key (<<) must be a mapping or a list of mappings");
            return false;
        }
        for(auto source: sources){
            if(source->type != Type::Object){
                reader->report_error("The value of a merge key (<<) must be a mapping or a list of mappings");
                return false;
            }
            for(auto& [name, object]: source->objects){
                if(!map->objects.count(name)) map->objects[name] = new Yaml(*object);
            }
        }
    }
    return true;
}
//------------------------------------------------------------------------------

bool Yaml::read_flow_node(Yaml* value)
{
    read_flow_space();

    std::string anchor;
    if(!read_properties(anchor, true)) return false;

    bool result = true;
    char c      = reader->peek();

    if(c == '['){
        result = read_flow_sequence(value);
    }
    else if(c == '{'){
        result = read_flow_mapping(value);
    }
    else if(c == '*'){
        result = read_alias(value);
    }
    else if(c == '"' || c == '\''){
        value->clear();
        value->type = Type::String;
        result = read_string(value->string);
    }
    else if(reader->at_end() || c == ',' || c == ']' || c == '}'){
        reader->report_error("Value expected");
        return false;
    }
    else if(c == '#' || c == '|' || c == '>' || c == '%' || c == '@' || c == '`' ||
             ((c == '-' || c == '?' || c == ':') &&
              (is_blank(reader->peek(1)) || is_flow_indicator(reader->peek(1))))){
        reader->report_error("Unexpected character (use quotes if this is part of a value)");
        return false;
    }
    else{
        std::string text;
        read_plain_flow(text);
        resolve_plain(value, text);
    }

    if(result && !anchor.empty()) read_register_anchor(anchor, value);
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::read_flow_sequence(Yaml* sequence)
{
    reader->advance(); // '['

    sequence->clear();
    sequence->type = Type::Array;

    while(true){
        read_flow_space();
        if(reader->at_end()){
            reader->report_error("Unterminated flow sequence (\"]\" expected)");
            return false;
        }
        if(reader->peek() == ']'){
            reader->advance();
            return true;
        }

        Yaml* item = new Yaml;
        sequence->items.push_back(item);
        if(!read_flow_node(item)) return false;

        read_flow_space();
        if(reader->peek() == ':'){
            reader->report_error("Unexpected \":\" in a flow sequence: either a \"]\" is missing, "
                      "or a mapping entry needs braces ([{key: value}])");
            return false;
        }
        if(reader->peek() == ','){
            reader->advance();
            continue;
        }
        if(reader->peek() == ']'){
            reader->advance();
            return true;
        }
        reader->report_error("\",\" or \"]\" expected");
        return false;
    }
}
//------------------------------------------------------------------------------

bool Yaml::read_flow_mapping(Yaml* map)
{
    reader->advance(); // '{'

    map->clear();
    map->type = Type::Object;

    std::vector<Yaml*> merges;
    bool result = false;

    while(true){
        read_flow_space();
        if(reader->at_end()){
            reader->report_error("Unterminated flow mapping (\"}\" expected)");
            break;
        }

        char c = reader->peek();
        if(c == '}'){
            reader->advance();
            result = true;
            break;
        }
        if(c == '?' && is_blank(reader->peek(1))){
            reader->report_error("Complex mapping keys are not supported");
            break;
        }

        std::string key;
        bool quoted = false;

        if(c == '"' || c == '\''){
            quoted = true;
            if(!read_string(key)) break;
        }
        else if(c == '[' || c == '{' || c == '*' || c == '&' || c == '!' || c == ',' ||
                 (c == ':' && (is_blank(reader->peek(1)) || is_flow_indicator(reader->peek(1))))){
            reader->report_error("Mapping key expected");
            break;
        }
        else{
            read_plain_flow(key);
        }

        read_flow_space();

        Yaml* child = new Yaml;
        if(!quoted && key == "<<"){
            merges.push_back(child);
        }
        else{
            if(map->objects.count(key)){
                delete child;
                reader->report_error(("Duplicate key \"" + key + "\"").c_str());
                break;
            }
            map->objects[key] = child;
        }

        if(reader->peek() == ':'){
            reader->advance();
            read_flow_space();
            if(reader->peek() != ',' && reader->peek() != '}'){
                if(!read_flow_node(child)) break;
            }
        }
        else if(reader->peek() != ',' && reader->peek() != '}'){
            reader->report_error("\":\" expected");
            break;
        }

        read_flow_space();
        if(reader->peek() == ','){
            reader->advance();
            continue;
        }
        if(reader->peek() == '}'){
            reader->advance();
            result = true;
            break;
        }
        reader->report_error("\",\" or \"}\" expected");
        break;
    }

    if(result) result = read_merges(map, merges);
    for(auto merge: merges) delete merge;
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::read_document()
{
    // The Reader skips the byte-order mark
    if(!read_blank_lines()) return false;

    // Directives (%YAML, %TAG) are skipped
    while(!reader->at_end() && reader->column() == 0 && reader->peek() == '%'){
        read_comment();
        if(!read_to_next_content()) return false;
    }

    bool explicit_start = read_at_marker("---");
    if(explicit_start) reader->advance(3);

    if(!explicit_start && read_at_end()){
        clear();
    }
    else{
        if(!read_block_node(this, -1, true, false)) return false;
    }

    if(read_at_marker("...")){
        reader->advance(3);
        if(!read_to_next_content()) return false;
    }
    if(!reader->at_end()){
        if(read_at_marker("---")) reader->report_error("Multiple documents are not supported");
        else                      reader->report_error("Unexpected content (check the indentation)");
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Yaml::parse(const char* yaml, size_t length)
{
    clear();

    Reader yaml_reader("YAML", string_view(yaml, length ? length : strlen(yaml)));
    reader = &yaml_reader;

    bool result = read_document() && !reader->has_error();
    if(!result){
        clear();
        reader->report_error("Cannot parse file");
    }

    for(auto& [name, anchor]: anchors) delete anchor;
    anchors.clear();

    reader = 0;
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::is_plain_safe(const std::string& s, bool flow)
{
    if(s.empty()) return false;
    if(strchr("-?:,[]{}#&*!|>'\"%@`", s[0])) return false; // Also catches '\0'
    if(is_space(s[0]) || is_space(s.back())) return false;
    if(s == "<<" || !s.compare(0, 3, "...")) return false;

    for(size_t n = 0; n < s.size(); n++){
        unsigned char c = s[n];
        if(c < 0x20 || c == 0x7F) return false;
        if(c == ':' && (n+1 == s.size() || is_space(s[n+1]))) return false;
        if(c == '#' && n > 0 && is_space(s[n-1])) return false;
        if(flow && is_flow_indicator(c)) return false;
    }

    Yaml test;
    resolve_plain(&test, s);
    return test.type == Yaml::Type::String;
}
//------------------------------------------------------------------------------

static void write_quoted(std::string& out, const std::string& s)
{
    out += '"';
    for(unsigned char c: s){
        switch(c){
            case '"' : out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\0': out += "\\0" ; break;
            case '\a': out += "\\a" ; break;
            case '\b': out += "\\b" ; break;
            case '\t': out += "\\t" ; break;
            case '\n': out += "\\n" ; break;
            case '\v': out += "\\v" ; break;
            case '\f': out += "\\f" ; break;
            case '\r': out += "\\r" ; break;
            case 0x1B: out += "\\e" ; break;
            default:
                if(c < 0x20 || c == 0x7F){
                    char hex[8];
                    snprintf(hex, sizeof(hex), "\\x%02X", c);
                    out += hex;
                }
                else{
                    out += (char)c;
                }
                break;
        }
    }
    out += '"';
}
//------------------------------------------------------------------------------

void Yaml::write_string(std::string& out, const std::string& s, bool flow)
{
    if(is_plain_safe(s, flow)) out += s;
    else write_quoted(out, s);
}
//------------------------------------------------------------------------------

static void write_number(std::string& out, double number)
{
    if(isnan(number)){
        out += ".nan";
    }
    else if(isinf(number)){
        out += (number < 0) ? "-.inf" : ".inf";
    }
    else{
        char s[0x40];
        snprintf(s, sizeof(s), "%.14g", number);
        out += s;
    }
}
//------------------------------------------------------------------------------

void Yaml::write_scalar(std::string& out, bool flow)
{
    switch(type){
        case Type::Null  : out += "null" ; break;
        case Type::True  : out += "true" ; break;
        case Type::False : out += "false"; break;
        case Type::String: write_string(out, string, flow); break;
        case Type::Number: write_number(out, number); break;
        case Type::Object: out += "{}"   ; break; // Only called when empty
        case Type::Array : out += "[]"   ; break; // Only called when empty
        default          : break;
    }
}
//------------------------------------------------------------------------------

void Yaml::write_value(std::string& out, int indent, bool after_dash)
{
    bool collection = (type == Type::Object && !objects.empty()) ||
                      (type == Type::Array  && !items  .empty());

    if(!collection){
        out += ' ';
        write_scalar(out);
        out += '\n';
        return;
    }

    // Short lists of scalars are written in flow style, e.g. [0, 128, 0]
    if(type == Type::Array){
        std::string flow = "[";
        for(size_t n = 0; n < items.size() && flow.size() <= 60; n++){
            Yaml* item = items[n];
            if((item->type == Type::Object && !item->objects.empty()) ||
               (item->type == Type::Array  && !item->items  .empty())){
                flow.clear();
                break;
            }
            if(n) flow += ", ";
            item->write_scalar(flow, true);
        }
        if(!flow.empty() && flow.size() <= 60){
            out += ' ';
            out += flow;
            out += "]\n";
            return;
        }
    }

    if(after_dash){ // Compact: "- key: value" or "- - item"
        out += ' ';
        write_collection(out, indent + 2, true);
    }
    else{
        out += '\n';
        write_collection(out, indent + 2, false);
    }
}
//------------------------------------------------------------------------------

void Yaml::write_collection(std::string& out, int indent, bool skip_first_indent)
{
    bool first = true;

    if(type == Type::Object){
        for(auto& [name, object]: objects){
            if(!(first && skip_first_indent)) out.append(indent, ' ');
            write_string(out, name);
            out += ':';
            object->write_value(out, indent, false);
            first = false;
        }
    }
    else{
        for(auto item: items){
            if(!(first && skip_first_indent)) out.append(indent, ' ');
            out += '-';
            item->write_value(out, indent, true);
            first = false;
        }
    }
}
//------------------------------------------------------------------------------

std::string Yaml::stringify(int indent)
{
    std::string result;

    bool collection = (type == Type::Object && !objects.empty()) ||
                      (type == Type::Array  && !items  .empty());

    if(collection){
        write_collection(result, indent, false);
    }
    else{
        write_scalar(result);
        result += '\n';
    }
    return result;
}
//------------------------------------------------------------------------------
