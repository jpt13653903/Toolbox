/*==============================================================================

Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

#include "YAML.h"
//------------------------------------------------------------------------------

// Character classes

static bool isSpace(char c){ return c == ' '  || c == '\t'; }
static bool isBreak(char c){ return c == '\n' || c == '\r'; }

// Whitespace, line break or end of input (readChar returns 0 at the end)
static bool isBlank(char c){ return c == 0 || isSpace(c) || isBreak(c); }

static bool isFlowIndicator(char c)
{
    return c == ',' || c == '[' || c == ']' || c == '{' || c == '}';
}
//------------------------------------------------------------------------------

// Converts UTF-32 to UTF-8 and appends it to the string
static void appendUtf8(std::string& s, uint32_t c)
{
    if(c > 0x10FFFF) c = 0xFFFD; // Replacement character

    if(c < 0x80){
        s += (char)c;
    }else if(c < 0x800){
        s += (char)(0xC0 |  (c >>  6));
        s += (char)(0x80 |  (c        & 0x3F));
    }else if(c < 0x10000){
        s += (char)(0xE0 |  (c >> 12));
        s += (char)(0x80 | ((c >>  6) & 0x3F));
        s += (char)(0x80 |  (c        & 0x3F));
    }else{
        s += (char)(0xF0 |  (c >> 18));
        s += (char)(0x80 | ((c >> 12) & 0x3F));
        s += (char)(0x80 | ((c >>  6) & 0x3F));
        s += (char)(0x80 |  (c        & 0x3F));
    }
}
//------------------------------------------------------------------------------

// Removes trailing spaces and tabs, but never below "keep" characters
static void trimRight(std::string& s, size_t keep = 0)
{
    while(s.size() > keep && isSpace(s.back())) s.pop_back();
}
//------------------------------------------------------------------------------

// YAML 1.2 core schema numbers:
// [-+]? ( \.[0-9]+ | [0-9]+ ( \.[0-9]* )? ) ( [eE] [-+]? [0-9]+ )?
// 0x[0-9a-fA-F]+, 0o[0-7]+, [-+]? \.inf, \.nan
static bool parseNumber(const std::string& text, double* result)
{
    const char* s = text.c_str();
    const char* p = s;

    if(text == ".nan" || text == ".NaN" || text == ".NAN"){
        *result = NAN;
        return true;
    }

    bool negative = false;
    if(*p == '+' || *p == '-'){
        negative = (*p == '-');
        p++;
    }
    if(!strcmp(p, ".inf") || !strcmp(p, ".Inf") || !strcmp(p, ".INF")){
        *result = negative ? -INFINITY : INFINITY;
        return true;
    }

    if(s[0] == '0' && (s[1] == 'x' || s[1] == 'o')){
        int    base  = (s[1] == 'x') ? 16 : 8;
        double value = 0;

        if(!s[2]) return false;

        for(p = s+2; *p; p++){
            int digit;
            if     ('0' <= *p && *p <= '9') digit = *p - '0';
            else if('a' <= *p && *p <= 'f') digit = *p - 'a' + 10;
            else if('A' <= *p && *p <= 'F') digit = *p - 'A' + 10;
            else return false;

            if(digit >= base) return false;
            value = base*value + digit;
        }
        *result = value;
        return true;
    }

    p = s;
    if(*p == '+' || *p == '-') p++;

    int integerDigits  = 0;
    int fractionDigits = 0;

    while('0' <= *p && *p <= '9'){ p++; integerDigits++; }
    if(*p == '.'){
        p++;
        while('0' <= *p && *p <= '9'){ p++; fractionDigits++; }
    }
    if(!integerDigits && !fractionDigits) return false;

    if(*p == 'e' || *p == 'E'){
        p++;
        if(*p == '+' || *p == '-') p++;
        if(*p < '0' || *p > '9') return false;
        while('0' <= *p && *p <= '9') p++;
    }
    if(*p) return false;

    // Note: strtod uses the decimal point of the current C locale
    *result = strtod(s, 0);
    return true;
}
//------------------------------------------------------------------------------

// Assigns the core-schema type of a plain (unquoted) scalar
static void resolvePlain(Yaml* value, const std::string& text)
{
    value->clear();

    if(text.empty() || text == "~"    ||
       text == "null" || text == "Null" || text == "NULL") return;

    if(text == "true" || text == "True" || text == "TRUE"){
        value->type = Yaml::Type::True;
        return;
    }
    if(text == "false" || text == "False" || text == "FALSE"){
        value->type = Yaml::Type::False;
        return;
    }

    double number;
    if(parseNumber(text, &number)){
        value->type   = Yaml::Type::Number;
        value->number = number;
        return;
    }

    value->type   = Yaml::Type::String;
    value->string = text;
}
//------------------------------------------------------------------------------

Yaml::Yaml()
{
    type   = Type::Null;
    string = "";
    number = 0;
}
//------------------------------------------------------------------------------

Yaml::Yaml(Yaml& value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::Yaml(const char* value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::Yaml(int value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::Yaml(unsigned value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::Yaml(double value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::Yaml(bool value)
{
    type    = Type::Null;
    string  = "";
    number  = 0;
    operator=(value);
}
//------------------------------------------------------------------------------

Yaml::~Yaml()
{
    clear();

    for(auto& [name, anchor]: anchors) delete anchor;
    anchors.clear();
}
//------------------------------------------------------------------------------

void Yaml::clear()
{
    string = "";
    number = 0;

    for(
        auto object = objects.begin();
        object != objects.end();
        object++
    ) delete object->second;
    objects.clear();

    for(size_t n = 0; n < items.size(); n++) delete items[n];
    items.clear();

    type = Type::Null;
}
//------------------------------------------------------------------------------

void Yaml::operator=(Yaml& value)
{
    if(&value == this) return;

    clear();
    type = value.type;

    switch(value.type){
        case Type::Null:
        case Type::True:
        case Type::False:
            break;

        case Type::String:
            string = value.string;
            break;

        case Type::Number:
            number = value.number;
            break;

        case Type::Object:
            for(
                auto object = value.objects.begin();
                object != value.objects.end();
                object++
            ) addOrUpdate(object->first.c_str(), *(object->second));
            break;

        case Type::Array:
            for(size_t n = 0; n < value.items.size(); n++) append(*(value.items[n]));
            break;

        default:
            break;
    }
}
//------------------------------------------------------------------------------

void Yaml::operator=(const char* value)
{
    clear();
    type   = Type::String;
    string = value;
}
//------------------------------------------------------------------------------

void Yaml::operator=(int value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//------------------------------------------------------------------------------

void Yaml::operator=(unsigned value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//------------------------------------------------------------------------------

void Yaml::operator=(double value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//------------------------------------------------------------------------------

void Yaml::operator=(bool value)
{
    clear();
    if(value) type = Type::True;
    else      type = Type::False;
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(Yaml& value)
{
    if(value.type == Type::Object){
        for(auto& [name, object]: value.objects)
            addOrUpdate(name.c_str(), *(object));
    }else{
        operator=(value);
    }
    return this;
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, Yaml& value)
{
    type = Type::Object;

    Yaml* yaml = operator[](name);
    if(yaml) return yaml->addOrUpdate(value);

    Yaml* object  = new Yaml(value);
    objects[name] = object;

    return object;
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, const char* value)
{
    Yaml yaml(value); return addOrUpdate(name, yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, int value)
{
    Yaml yaml(value); return addOrUpdate(name, yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, unsigned value)
{
    Yaml yaml(value); return addOrUpdate(name, yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, double value)
{
    Yaml yaml(value); return addOrUpdate(name, yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name, bool value)
{
    Yaml yaml(value); return addOrUpdate(name, yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::addOrUpdate(const char* name)
{
    Yaml* yaml = operator[](name);
    if(yaml)   return yaml;
    Yaml null; return addOrUpdate(name, null);
}
//------------------------------------------------------------------------------

Yaml* Yaml::operator[] (const char* name)
{
    auto object = objects.find(name);
    if(object == objects.end()) return 0;
    return object->second;
}
//------------------------------------------------------------------------------

void Yaml::append(Yaml& value)
{
    // if the array is empty, add any existing object as the first item in the array
    if(items.empty() && type != Type::Null && type != Type::Array){
        Yaml* item = new Yaml(*this);
        items.push_back(item);
    }
    type = Type::Array;

    Yaml* item = new Yaml(value);
    items.push_back(item);
}
//------------------------------------------------------------------------------

void Yaml::append(const char* value)
{
    Yaml yaml(value); append(yaml);
}
//------------------------------------------------------------------------------

void Yaml::append(int value)
{
    Yaml yaml(value); append(yaml);
}
//------------------------------------------------------------------------------

void Yaml::append(unsigned value)
{
    Yaml yaml(value); append(yaml);
}
//------------------------------------------------------------------------------

void Yaml::append(double value)
{
    Yaml yaml(value); append(yaml);
}
//------------------------------------------------------------------------------

void Yaml::append(bool value)
{
    Yaml yaml(value); append(yaml);
}
//------------------------------------------------------------------------------

Yaml* Yaml::operator[] (int index)
{
    if(index < 0 || (size_t)index >= items.size()) return 0;
    return items[index];
}
//------------------------------------------------------------------------------

// Parser: low-level helpers
//------------------------------------------------------------------------------

void Yaml::readError(const char* message)
{
    if(readErrorReported) return;
    readErrorReported = true;
    error("YAML error on line %u, column %d:\n  %s", readLine, readColumn()+1, message);
}
//------------------------------------------------------------------------------

char Yaml::readChar(unsigned offset)
{
    unsigned index = readIndex + offset;
    return (index < readSize) ? readBuffer[index] : 0;
}
//------------------------------------------------------------------------------

int Yaml::readColumn()
{
    return (int)(readIndex - readLineStart);
}
//------------------------------------------------------------------------------

bool Yaml::readAtMarker(const char* marker)
{
    return readColumn() == 0 && readIndex + 3 <= readSize &&
           !strncmp(readBuffer + readIndex, marker, 3) && isBlank(readChar(3));
}
//------------------------------------------------------------------------------

bool Yaml::readAtEnd()
{
    return readIndex >= readSize || readAtMarker("---") || readAtMarker("...");
}
//------------------------------------------------------------------------------

bool Yaml::readAtSequenceEntry()
{
    return readChar() == '-' && isBlank(readChar(1));
}
//------------------------------------------------------------------------------

// Scans the rest of the line (without consuming anything) to determine
// whether the content at the current position is an implicit mapping key,
// i.e. a plain or quoted scalar followed by ':' and whitespace.
bool Yaml::readLookingAtKey()
{
    unsigned i     = readIndex;
    char     quote = readChar();

    if(quote == '"' || quote == '\''){
        for(i++; i < readSize && !isBreak(readBuffer[i]); i++){
            if(readBuffer[i] == quote){
                if(quote == '\'' && i+1 < readSize && readBuffer[i+1] == '\''){
                    i++;
                    continue;
                }
                break;
            }
            if(quote == '"' && readBuffer[i] == '\\') i++;
        }
        if(i >= readSize || readBuffer[i] != quote) return false;
        i++;
        while(i < readSize && isSpace(readBuffer[i])) i++;

    }else{
        for(; i < readSize && !isBreak(readBuffer[i]); i++){
            if(readBuffer[i] == '#' && i > readIndex && isSpace(readBuffer[i-1])) return false;
            if(readBuffer[i] == ':' && (i+1 >= readSize || isBlank(readBuffer[i+1]))) return true;
        }
        return false;
    }
    return i < readSize && readBuffer[i] == ':' &&
           (i+1 >= readSize || isBlank(readBuffer[i+1]));
}
//------------------------------------------------------------------------------

void Yaml::readNewLine()
{
    if(readChar() == '\r'){
        readIndex++;
        if(readChar() == '\n') readIndex++;
    }else if(readChar() == '\n'){
        readIndex++;
    }
    readLine++;
    readLineStart = readIndex;
}
//------------------------------------------------------------------------------

void Yaml::readInlineSpace()
{
    while(isSpace(readChar())) readIndex++;
}
//------------------------------------------------------------------------------

// Skips to the end of the line (not consuming the line break)
void Yaml::readComment()
{
    while(readIndex < readSize && !isBreak(readChar())) readIndex++;
}
//------------------------------------------------------------------------------

// Starting at the beginning of a line, skips empty and comment-only lines and
// stops at the first content character, so that readColumn() is its indent.
bool Yaml::readBlankLines()
{
    while(readIndex < readSize){
        bool tab = false;
        while(isSpace(readChar())){
            if(readChar() == '\t') tab = true;
            readIndex++;
        }
        if(readChar() == '#') readComment();
        if(readIndex >= readSize) return true;

        if(isBreak(readChar())){
            readNewLine();
            continue;
        }
        if(tab){
            readError("Tabs are not allowed in indentation");
            return false;
        }
        return true;
    }
    return true;
}
//------------------------------------------------------------------------------

// After a value: allows trailing space and a comment, requires the end of the
// line, and then moves to the next content line.
bool Yaml::readToNextContent()
{
    readInlineSpace();
    if(readChar() == '#') readComment();
    if(readIndex >= readSize) return true;

    if(!isBreak(readChar())){
        readError("Unexpected content after value");
        return false;
    }
    readNewLine();
    return readBlankLines();
}
//------------------------------------------------------------------------------

// Inside flow collections, line breaks and comments are whitespace
void Yaml::readFlowSpace()
{
    while(readIndex < readSize){
        char c = readChar();
        if     (isSpace(c)) readIndex++;
        else if(isBreak(c)) readNewLine();
        else if(c == '#'  ) readComment();
        else return;
    }
}
//------------------------------------------------------------------------------

// Parser: anchors and aliases
//------------------------------------------------------------------------------

bool Yaml::readProperties(std::string* anchor, bool flow)
{
    while(true){
        char c = readChar();

        if(c == '&'){
            if(!anchor->empty()){
                readError("A node can only have one anchor");
                return false;
            }
            readIndex++;
            readAnchorName(anchor);
            if(anchor->empty()){
                readError("Anchor name expected");
                return false;
            }
        }else if(c == '!'){
            readError("Tags are not supported");
            return false;
        }else{
            return true;
        }

        if(flow) readFlowSpace();
        else     readInlineSpace();
    }
}
//------------------------------------------------------------------------------

void Yaml::readAnchorName(std::string* name)
{
    name->clear();
    while(readIndex < readSize && !isBlank(readChar()) && !isFlowIndicator(readChar())){
        *name += readBuffer[readIndex++];
    }
}
//------------------------------------------------------------------------------

void Yaml::readRegisterAnchor(const std::string& name, Yaml* value)
{
    auto anchor = anchors.find(name);
    if(anchor != anchors.end()) delete anchor->second; // Redefinition is allowed
    anchors[name] = new Yaml(*value);
}
//------------------------------------------------------------------------------

bool Yaml::readAlias(Yaml* value)
{
    readIndex++; // '*'

    std::string name;
    readAnchorName(&name);
    if(name.empty()){
        readError("Alias name expected");
        return false;
    }

    auto anchor = anchors.find(name);
    if(anchor == anchors.end()){
        readError(("Unknown anchor \"" + name + "\"").c_str());
        return false;
    }
    *value = *(anchor->second);
    return true;
}
//------------------------------------------------------------------------------

// Parser: scalars
//------------------------------------------------------------------------------

bool Yaml::readHexEscape(int digits, uint32_t* value)
{
    *value = 0;
    for(int n = 0; n < digits; n++){
        char c = readChar();
        int  digit;

        if     ('0' <= c && c <= '9') digit = c - '0';
        else if('a' <= c && c <= 'f') digit = c - 'a' + 10;
        else if('A' <= c && c <= 'F') digit = c - 'A' + 10;
        else{
            readError("Invalid hexadecimal escape sequence");
            return false;
        }
        *value = (*value << 4) | digit;
        readIndex++;
    }
    return true;
}
//------------------------------------------------------------------------------

// Single- or double-quoted scalar, starting at the quote.  Line breaks are
// folded: one break becomes a space, n breaks become n-1 newlines.
bool Yaml::readQuoted(std::string* value)
{
    char     quote     = readChar();
    size_t   keep      = 0; // Escaped characters that must not be trimmed
    unsigned startLine = readLine;

    readIndex++;
    value->clear();

    while(readIndex < readSize){
        char c = readChar();

        if(c == quote){
            if(quote == '\'' && readChar(1) == '\''){
                *value    += '\'';
                readIndex += 2;
                continue;
            }
            readIndex++;
            return true;
        }

        if(isBreak(c)){
            trimRight(*value, keep);
            int breaks = 0;
            while(isBreak(readChar())){
                readNewLine();
                breaks++;
                readInlineSpace();
            }
            if(readAtMarker("---") || readAtMarker("...")) break;

            if(breaks == 1) *value += ' ';
            else            value->append(breaks-1, '\n');
            continue;
        }

        if(quote == '"' && c == '\\'){
            readIndex++;
            c = readChar();

            if(isBreak(c)){ // Escaped line break: join without a space
                readNewLine();
                readInlineSpace();
                keep = value->size();
                continue;
            }

            uint32_t code;
            readIndex++;
            switch(c){
                case '0' : *value += '\0'  ; break;
                case 'a' : *value += '\a'  ; break;
                case 'b' : *value += '\b'  ; break;
                case 't' :
                case '\t': *value += '\t'  ; break;
                case 'n' : *value += '\n'  ; break;
                case 'v' : *value += '\v'  ; break;
                case 'f' : *value += '\f'  ; break;
                case 'r' : *value += '\r'  ; break;
                case 'e' : *value += '\x1B'; break;
                case ' ' : *value += ' '   ; break;
                case '"' : *value += '"'   ; break;
                case '/' : *value += '/'   ; break;
                case '\\': *value += '\\'  ; break;
                case 'N' : appendUtf8(*value, 0x0085); break;
                case '_' : appendUtf8(*value, 0x00A0); break;
                case 'L' : appendUtf8(*value, 0x2028); break;
                case 'P' : appendUtf8(*value, 0x2029); break;

                case 'x':
                    if(!readHexEscape(2, &code)) return false;
                    appendUtf8(*value, code);
                    break;

                case 'u':
                    if(!readHexEscape(4, &code)) return false;
                    if(code >= 0xD800 && code <= 0xDBFF &&
                       readChar() == '\\' && readChar(1) == 'u'){ // Surrogate pair
                        uint32_t low;
                        readIndex += 2;
                        if(!readHexEscape(4, &low)) return false;
                        if(low >= 0xDC00 && low <= 0xDFFF){
                            code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                        }else{
                            appendUtf8(*value, code);
                            code = low;
                        }
                    }
                    appendUtf8(*value, code);
                    break;

                case 'U':
                    if(!readHexEscape(8, &code)) return false;
                    appendUtf8(*value, code);
                    break;

                default:
                    readIndex--;
                    readError("Unrecognised escape sequence");
                    return false;
            }
            keep = value->size();
            continue;
        }

        *value += c;
        readIndex++;
    }
    char message[0x80];
    snprintf(message, sizeof(message),
             "Unterminated quoted string (opened on line %u)", startLine);
    readError(message);
    return false;
}
//------------------------------------------------------------------------------

// One line of a block-context plain scalar, appended to "value".  Stops at the
// end of the line, at ": " and at " #".
void Yaml::readPlainLine(std::string* value)
{
    unsigned start = readIndex;

    while(readIndex < readSize){
        char c = readChar();
        if(isBreak(c)) break;
        if(c == ':' && isBlank(readChar(1))) break;
        if(c == '#' && readIndex > start && isSpace(readBuffer[readIndex-1])) break;
        readIndex++;
    }
    value->append(readBuffer + start, readIndex - start);
    trimRight(*value);
}
//------------------------------------------------------------------------------

// Block-context plain scalar, which may continue on following lines that are
// indented more than the parent node.
bool Yaml::readPlainBlock(Yaml* value, int parentIndent)
{
    char c = readChar();
    if(c == '%' || c == '@' || c == '`'){
        readError("A plain value cannot start with a reserved indicator (use quotes)");
        return false;
    }

    std::string text;
    readPlainLine(&text);

    while(isBreak(readChar())){
        unsigned index     = readIndex;
        unsigned line      = readLine;
        unsigned lineStart = readLineStart;
        int      breaks    = 0;

        int indent = 0; // Spaces only: tabs do not count as indentation
        while(isBreak(readChar())){
            readNewLine();
            breaks++;
            while(readChar() == ' ') readIndex++;
            indent = readColumn();
            readInlineSpace();
        }
        if(readIndex >= readSize || readChar() == '#' || indent <= parentIndent ||
           readAtMarker("---") || readAtMarker("...")){
            readIndex     = index;
            readLine      = line;
            readLineStart = lineStart;
            break;
        }
        if(breaks == 1) text += ' ';
        else            text.append(breaks-1, '\n');
        readPlainLine(&text);
    }
    resolvePlain(value, text);
    return true;
}
//------------------------------------------------------------------------------

// Flow-context plain scalar.  Also stops at flow indicators, and may continue
// on following lines.
void Yaml::readPlainFlow(std::string* value)
{
    value->clear();

    while(true){
        unsigned start = readIndex;

        while(readIndex < readSize){
            char c = readChar();
            if(isBreak(c) || isFlowIndicator(c)) break;
            if(c == ':' && (isBlank(readChar(1)) || isFlowIndicator(readChar(1)))) break;
            if(c == '#' && readIndex > start && isSpace(readBuffer[readIndex-1])) break;
            readIndex++;
        }
        value->append(readBuffer + start, readIndex - start);
        trimRight(*value);

        if(!isBreak(readChar())) return;

        unsigned index     = readIndex;
        unsigned line      = readLine;
        unsigned lineStart = readLineStart;
        int      breaks    = 0;

        while(isBreak(readChar())){
            readNewLine();
            breaks++;
            readInlineSpace();
        }
        char c = readChar();
        if(readIndex >= readSize || isFlowIndicator(c) || c == '#' ||
           (c == ':' && (isBlank(readChar(1)) || isFlowIndicator(readChar(1))))){
            readIndex     = index;
            readLine      = line;
            readLineStart = lineStart;
            return;
        }
        if(breaks == 1) *value += ' ';
        else            value->append(breaks-1, '\n');
    }
}
//------------------------------------------------------------------------------

// Literal (|) or folded (>) block scalar, starting at the indicator
bool Yaml::readBlockScalar(Yaml* value, int parentIndent)
{
    bool folded = (readChar() == '>');
    readIndex++;

    // Header: chomping indicator and indentation indicator, in either order
    char chomping  = 0;
    int  indicator = 0;
    for(int n = 0; n < 2; n++){
        char c = readChar();
        if((c == '+' || c == '-') && !chomping){
            chomping = c;
            readIndex++;
        }else if('1' <= c && c <= '9' && !indicator){
            indicator = c - '0';
            readIndex++;
        }
    }
    readInlineSpace();
    if(readChar() == '#') readComment();
    if(readIndex < readSize && !isBreak(readChar())){
        readError("Invalid block scalar header");
        return false;
    }
    if(readIndex < readSize) readNewLine();

    int indent = indicator ? ((parentIndent < 0 ? 0 : parentIndent) + indicator) : -1;

    std::vector<std::string> lines;
    bool finalBreak = false;

    while(readIndex < readSize){
        unsigned i      = readIndex;
        int      spaces = 0;
        while(i < readSize && readBuffer[i] == ' '){ i++; spaces++; }

        if(i >= readSize || isBreak(readBuffer[i])){ // Empty line
            if(indent >= 0 && spaces > indent) lines.push_back(std::string(spaces - indent, ' '));
            else                               lines.push_back("");
            readIndex = i;
            if(readIndex >= readSize) break;
            readNewLine();
            continue;
        }
        if(spaces == 0 && (readAtMarker("---") || readAtMarker("..."))) break;

        if(indent < 0){ // Auto-detect from the first non-empty line
            if(spaces <= parentIndent) break;
            indent = spaces;
        }
        if(spaces < indent) break;

        readIndex += indent;
        unsigned start = readIndex;
        while(readIndex < readSize && !isBreak(readChar())) readIndex++;
        lines.push_back(std::string(readBuffer + start, readIndex - start));

        finalBreak = (readIndex < readSize);
        if(!finalBreak) break;
        readNewLine();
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
    }else{
        // Line breaks between two "normal" lines become spaces; empty lines
        // become newlines; more-indented lines keep their line breaks.
        bool first        = true;
        bool previousMore = false;
        int  empty        = 0;

        for(auto& line: lines){
            if(line.empty()){
                empty++;
                continue;
            }
            bool more = isSpace(line[0]);

            if(first){
                body.append(empty, '\n');
            }else if(more || previousMore){
                body += '\n';
                body.append(empty, '\n');
            }else if(empty){
                body.append(empty, '\n');
            }else{
                body += ' ';
            }
            body        += line;
            first        = false;
            previousMore = more;
            empty        = 0;
        }
    }

    bool content = !lines.empty();
    if(chomping == '+'){
        if(content && finalBreak) body += '\n';
        body.append(trailing, '\n');
    }else if(chomping != '-'){ // Clip
        if(content && finalBreak) body += '\n';
    }

    value->clear();
    value->type   = Type::String;
    value->string = body;

    return readBlankLines();
}
//------------------------------------------------------------------------------

// Parser: block collections
//------------------------------------------------------------------------------

// A node in block context, positioned just after "key:", "- ", "---" or at
// the start of the document.  On success, the position is at the next content
// line (or the end).
// - parentIndent:           indent of the enclosing collection (-1 for root)
// - compact:                whether a sequence or mapping may start on this line
// - sequenceAtParentIndent: allows "key:\n- item" (sequence at the key's indent)
bool Yaml::readBlockNode(Yaml* value, int parentIndent, bool compact, bool sequenceAtParentIndent)
{
    readInlineSpace();

    std::string anchor;
    if(!readProperties(&anchor, false)) return false;

    bool result = true;

    if(readIndex >= readSize || isBreak(readChar()) || readChar() == '#'){
        // The value starts on a following line (or is empty)
        if(!readToNextContent()) return false;

        if(readAtEnd()){
            value->clear();
        }else{
            int column = readColumn();
            if(column > parentIndent){
                result = readBlockContent(value, parentIndent, true);
            }else if(column == parentIndent && sequenceAtParentIndent && readAtSequenceEntry()){
                result = readBlockSequence(value, column);
            }else{
                value->clear();
            }
        }
    }else{
        result = readBlockContent(value, parentIndent, compact);
    }

    if(result && !anchor.empty()) readRegisterAnchor(anchor, value);
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::readBlockContent(Yaml* value, int parentIndent, bool compact)
{
    int  column = readColumn();
    char c      = readChar();

    if(c == '-' && isBlank(readChar(1))){
        if(!compact){
            readError("A block sequence cannot start on the same line as its key");
            return false;
        }
        return readBlockSequence(value, column);
    }
    if(c == '?' && isBlank(readChar(1))){
        readError("Complex mapping keys are not supported");
        return false;
    }
    if(c == '|' || c == '>') return readBlockScalar(value, parentIndent);

    if(c == '[' || c == '{'){
        if(!readFlowNode(value)) return false;
        return readToNextContent();
    }
    if(c == '*'){
        if(!readAlias(value)) return false;
        return readToNextContent();
    }
    if(readLookingAtKey()){
        if(!compact){
            readError("A nested mapping must start on a new line "
                      "(quote the value if it contains \": \")");
            return false;
        }
        return readBlockMapping(value, column);
    }
    if(c == '"' || c == '\''){
        value->clear();
        value->type = Type::String;
        if(!readQuoted(&value->string)) return false;
        return readToNextContent();
    }
    if(!readPlainBlock(value, parentIndent)) return false;
    return readToNextContent();
}
//------------------------------------------------------------------------------

bool Yaml::readBlockMapping(Yaml* map, int indent)
{
    map->clear();
    map->type = Type::Object;

    std::vector<Yaml*> merges;
    bool result = true;

    while(true){
        if(readChar() == '?' && isBlank(readChar(1))){
            readError("Complex mapping keys are not supported");
            result = false;
            break;
        }
        if(readAtSequenceEntry()){
            readError("Sequence entry not expected here (check the indentation)");
            result = false;
            break;
        }
        if(!readLookingAtKey()){
            readError("Mapping key expected (\"key: value\")");
            result = false;
            break;
        }

        std::string key;
        char quote  = readChar();
        bool quoted = (quote == '"' || quote == '\'');
        if(quoted){
            if(!readQuoted(&key)){
                result = false;
                break;
            }
        }else{
            readPlainLine(&key);
            if(key.empty()){
                readError("Empty mapping key");
                result = false;
                break;
            }
        }
        readInlineSpace();
        readIndex++; // ':' (guaranteed by readLookingAtKey)

        Yaml* child = new Yaml;
        if(!quoted && key == "<<"){
            merges.push_back(child);
        }else{
            if(map->objects.count(key)){
                delete child;
                readError(("Duplicate key \"" + key + "\"").c_str());
                result = false;
                break;
            }
            map->objects[key] = child;
        }

        if(!readBlockNode(child, indent, false, true)){
            result = false;
            break;
        }

        if(readAtEnd()) break;
        int column = readColumn();
        if(column < indent) break;
        if(column > indent){
            readError("Bad indentation of a mapping entry");
            result = false;
            break;
        }
    }

    if(result) result = readMerges(map, merges);
    for(auto merge: merges) delete merge;
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::readBlockSequence(Yaml* sequence, int indent)
{
    sequence->clear();
    sequence->type = Type::Array;

    while(true){
        readIndex++; // '-'

        Yaml* item = new Yaml;
        sequence->items.push_back(item);
        if(!readBlockNode(item, indent, true, false)) return false;

        if(readAtEnd()) return true;
        int column = readColumn();
        if(column < indent) return true;
        if(column > indent){
            readError("Bad indentation of a sequence entry");
            return false;
        }
        if(!readAtSequenceEntry()) return true; // Next key of a parent mapping
    }
}
//------------------------------------------------------------------------------

// Merge keys (<<): keys from the merged mapping(s) are added only where the
// mapping does not already have them; earlier mappings in a list take
// precedence over later ones.
bool Yaml::readMerges(Yaml* map, std::vector<Yaml*>& merges)
{
    for(auto merge: merges){
        std::vector<Yaml*> sources;
        if     (merge->type == Type::Object) sources.push_back(merge);
        else if(merge->type == Type::Array ) sources = merge->items;

        if(sources.empty() && merge->type != Type::Array){
            readError("The value of a merge key (<<) must be a mapping or a list of mappings");
            return false;
        }
        for(auto source: sources){
            if(source->type != Type::Object){
                readError("The value of a merge key (<<) must be a mapping or a list of mappings");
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

// Parser: flow collections
//------------------------------------------------------------------------------

bool Yaml::readFlowNode(Yaml* value)
{
    readFlowSpace();

    std::string anchor;
    if(!readProperties(&anchor, true)) return false;

    bool result = true;
    char c      = readChar();

    if(c == '['){
        result = readFlowSequence(value);

    }else if(c == '{'){
        result = readFlowMapping(value);

    }else if(c == '*'){
        result = readAlias(value);

    }else if(c == '"' || c == '\''){
        value->clear();
        value->type = Type::String;
        result = readQuoted(&value->string);

    }else if(readIndex >= readSize || c == ',' || c == ']' || c == '}'){
        readError("Value expected");
        return false;

    }else if(c == '#' || c == '|' || c == '>' || c == '%' || c == '@' || c == '`' ||
             ((c == '-' || c == '?' || c == ':') &&
              (isBlank(readChar(1)) || isFlowIndicator(readChar(1))))){
        readError("Unexpected character (use quotes if this is part of a value)");
        return false;

    }else{
        std::string text;
        readPlainFlow(&text);
        resolvePlain(value, text);
    }

    if(result && !anchor.empty()) readRegisterAnchor(anchor, value);
    return result;
}
//------------------------------------------------------------------------------

bool Yaml::readFlowSequence(Yaml* sequence)
{
    readIndex++; // '['

    sequence->clear();
    sequence->type = Type::Array;

    while(true){
        readFlowSpace();
        if(readIndex >= readSize){
            readError("Unterminated flow sequence (\"]\" expected)");
            return false;
        }
        if(readChar() == ']'){
            readIndex++;
            return true;
        }

        Yaml* item = new Yaml;
        sequence->items.push_back(item);
        if(!readFlowNode(item)) return false;

        readFlowSpace();
        if(readChar() == ':'){
            readError("Unexpected \":\" in a flow sequence: either a \"]\" is missing, "
                      "or a mapping entry needs braces ([{key: value}])");
            return false;
        }
        if(readChar() == ','){
            readIndex++;
            continue;
        }
        if(readChar() == ']'){
            readIndex++;
            return true;
        }
        readError("\",\" or \"]\" expected");
        return false;
    }
}
//------------------------------------------------------------------------------

bool Yaml::readFlowMapping(Yaml* map)
{
    readIndex++; // '{'

    map->clear();
    map->type = Type::Object;

    std::vector<Yaml*> merges;
    bool result = false;

    while(true){
        readFlowSpace();
        if(readIndex >= readSize){
            readError("Unterminated flow mapping (\"}\" expected)");
            break;
        }

        char c = readChar();
        if(c == '}'){
            readIndex++;
            result = true;
            break;
        }
        if(c == '?' && isBlank(readChar(1))){
            readError("Complex mapping keys are not supported");
            break;
        }

        std::string key;
        bool quoted = false;

        if(c == '"' || c == '\''){
            quoted = true;
            if(!readQuoted(&key)) break;

        }else if(c == '[' || c == '{' || c == '*' || c == '&' || c == '!' || c == ',' ||
                 (c == ':' && (isBlank(readChar(1)) || isFlowIndicator(readChar(1))))){
            readError("Mapping key expected");
            break;

        }else{
            readPlainFlow(&key);
        }

        readFlowSpace();

        Yaml* child = new Yaml;
        if(!quoted && key == "<<"){
            merges.push_back(child);
        }else{
            if(map->objects.count(key)){
                delete child;
                readError(("Duplicate key \"" + key + "\"").c_str());
                break;
            }
            map->objects[key] = child;
        }

        if(readChar() == ':'){
            readIndex++;
            readFlowSpace();
            if(readChar() != ',' && readChar() != '}'){
                if(!readFlowNode(child)) break;
            }
        }else if(readChar() != ',' && readChar() != '}'){
            readError("\":\" expected");
            break;
        }

        readFlowSpace();
        if(readChar() == ','){
            readIndex++;
            continue;
        }
        if(readChar() == '}'){
            readIndex++;
            result = true;
            break;
        }
        readError("\",\" or \"}\" expected");
        break;
    }

    if(result) result = readMerges(map, merges);
    for(auto merge: merges) delete merge;
    return result;
}
//------------------------------------------------------------------------------

// Parser: document
//------------------------------------------------------------------------------

bool Yaml::readDocument()
{
    // Byte order mark
    if(readSize >= 3 && !strncmp(readBuffer, "\xEF\xBB\xBF", 3)){
        readIndex     = 3;
        readLineStart = 3;
    }
    if(!readBlankLines()) return false;

    // Directives (%YAML, %TAG) are skipped
    while(readIndex < readSize && readColumn() == 0 && readChar() == '%'){
        readComment();
        if(!readToNextContent()) return false;
    }

    bool explicitStart = readAtMarker("---");
    if(explicitStart) readIndex += 3;

    if(!explicitStart && readAtEnd()){
        clear();
    }else{
        if(!readBlockNode(this, -1, true, false)) return false;
    }

    if(readAtMarker("...")){
        readIndex += 3;
        if(!readToNextContent()) return false;
    }
    if(readIndex < readSize){
        if(readAtMarker("---")) readError("Multiple documents are not supported");
        else                    readError("Unexpected content (check the indentation)");
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Yaml::parse(const char* yaml, unsigned length)
{
    clear();

    if(length) readSize = length;
    else       readSize = strlen(yaml);

    readBuffer        = yaml;
    readIndex         = 0;
    readLine          = 1;
    readLineStart     = 0;
    readErrorReported = false;

    bool result = readDocument();
    if(!result) readError("Cannot parse YAML file");

    for(auto& [name, anchor]: anchors) delete anchor;
    anchors.clear();

    return result;
}
//------------------------------------------------------------------------------

// Emitter
//------------------------------------------------------------------------------

// Whether a string can be written without quotes and still read back as the
// same string
static bool isPlainSafe(const std::string& s, bool flow)
{
    if(s.empty()) return false;
    if(strchr("-?:,[]{}#&*!|>'\"%@`", s[0])) return false; // Also catches '\0'
    if(isSpace(s[0]) || isSpace(s.back())) return false;
    if(s == "<<" || !s.compare(0, 3, "...")) return false;

    for(size_t n = 0; n < s.size(); n++){
        unsigned char c = s[n];
        if(c < 0x20 || c == 0x7F) return false;
        if(c == ':' && (n+1 == s.size() || isSpace(s[n+1]))) return false;
        if(c == '#' && n > 0 && isSpace(s[n-1])) return false;
        if(flow && isFlowIndicator(c)) return false;
    }

    Yaml test;
    resolvePlain(&test, s);
    return test.type == Yaml::Type::String;
}
//------------------------------------------------------------------------------

static void writeQuoted(std::string& out, const std::string& s)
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
                }else{
                    out += (char)c;
                }
                break;
        }
    }
    out += '"';
}
//------------------------------------------------------------------------------

static void writeString(std::string& out, const std::string& s, bool flow = false)
{
    if(isPlainSafe(s, flow)) out += s;
    else                     writeQuoted(out, s);
}
//------------------------------------------------------------------------------

static void writeNumber(std::string& out, double number)
{
    if(isnan(number)){
        out += ".nan";
    }else if(isinf(number)){
        out += (number < 0) ? "-.inf" : ".inf";
    }else{
        char s[0x40];
        snprintf(s, sizeof(s), "%.14g", number);
        out += s;
    }
}
//------------------------------------------------------------------------------

void Yaml::writeScalar(std::string& out, bool flow)
{
    switch(type){
        case Type::Null  : out += "null" ; break;
        case Type::True  : out += "true" ; break;
        case Type::False : out += "false"; break;
        case Type::String: writeString(out, string, flow); break;
        case Type::Number: writeNumber(out, number); break;
        case Type::Object: out += "{}"   ; break; // Only called when empty
        case Type::Array : out += "[]"   ; break; // Only called when empty
        default          : break;
    }
}
//------------------------------------------------------------------------------

// Writes the value after "key:" or "-" (which the caller has written)
void Yaml::writeValue(std::string& out, int indent, bool afterDash)
{
    bool collection = (type == Type::Object && !objects.empty()) ||
                      (type == Type::Array  && !items  .empty());

    if(!collection){
        out += ' ';
        writeScalar(out);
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
            item->writeScalar(flow, true);
        }
        if(!flow.empty() && flow.size() <= 60){
            out += ' ';
            out += flow;
            out += "]\n";
            return;
        }
    }

    if(afterDash){ // Compact: "- key: value" or "- - item"
        out += ' ';
        writeCollection(out, indent + 2, true);

    }else{
        out += '\n';
        writeCollection(out, indent + 2, false);
    }
}
//------------------------------------------------------------------------------

void Yaml::writeCollection(std::string& out, int indent, bool skipFirstIndent)
{
    bool first = true;

    if(type == Type::Object){
        for(auto& [name, object]: objects){
            if(!(first && skipFirstIndent)) out.append(indent, ' ');
            writeString(out, name);
            out += ':';
            object->writeValue(out, indent, false);
            first = false;
        }
    }else{
        for(auto item: items){
            if(!(first && skipFirstIndent)) out.append(indent, ' ');
            out += '-';
            item->writeValue(out, indent, true);
            first = false;
        }
    }
}
//------------------------------------------------------------------------------

const char* Yaml::stringify()
{
    stringification.clear();

    bool collection = (type == Type::Object && !objects.empty()) ||
                      (type == Type::Array  && !items  .empty());

    if(collection){
        writeCollection(stringification, 0, false);
    }else{
        writeScalar(stringification);
        stringification += '\n';
    }
    return stringification.c_str();
}
//------------------------------------------------------------------------------

