/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

// API-compatible YAML counterpart of the Json class.
//
// Supported subset of YAML 1.2:
// - Block mappings and sequences (including compact "- key: value" entries)
// - Flow mappings and sequences ({...} and [...]), which also makes most
//   JSON documents valid input
// - Plain, single-quoted and double-quoted scalars, including multi-line
//   folding and the full set of double-quoted escape sequences
// - Literal (|) and folded (>) block scalars, with chomping (+ -) and
//   indentation indicators
// - Comments, anchors (&name), aliases (*name) and merge keys (<<)
// - An optional "---" document start and "..." document end marker
// - Core-schema resolution of plain scalars: null, ~, true, false,
//   decimal, 0x hexadecimal and 0o octal numbers, .inf and .nan
//
// Not supported (reported as errors):
// - Tags (!tag, !!str, etc.)
// - Complex keys ("? key") and collections or aliases used as keys
// - Single-pair mappings inside flow sequences ([key: value])
// - Multiple documents in one stream
//
// Other differences from the Json class:
// - Duplicate keys are reported as errors, instead of the last one winning.
// - Each call to parse() reports its own first error, with line and column.
// - stringify() writes block-style YAML (2-space indentation), not JSON.
//------------------------------------------------------------------------------

#ifndef YAML_h
#define YAML_h
//------------------------------------------------------------------------------

#include <map>
#include <string>
#include <vector>
//------------------------------------------------------------------------------

#include "General.h"
//------------------------------------------------------------------------------

class Yaml{
    public: // Object type
        enum class Type{
            Null  , True, False,
            String, Number,
            Object, Array,
        } type;
//------------------------------------------------------------------------------

    public: // Base types
        std::string string;
        double      number;

        // These functions make copies of the value
        void operator= (const char* value);
        void operator= (int         value);
        void operator= (unsigned    value);
        void operator= (double      value);
        void operator= (bool        value);
//------------------------------------------------------------------------------

    public: // Object-related functions
        std::map<std::string, Yaml*> objects;

        // Adds a new key-value pair, or updates the existing
        // - If "Value" is "typeObject", the update is recursive (i.e. old
        //   values are not deleted, while new ones are added or updated)
        // - These functions make copies of the value.
        // - Returns the YAML object containing the value.
        // - If no "Value" is provided, it either creates a new object with
        //   value "null", or returns the value of the current object.
        // - If no "Name" is provided, the update operation is on the root object
        Yaml* addOrUpdate(                  Yaml&       value);
        Yaml* addOrUpdate(const char* name, Yaml&       value);
        Yaml* addOrUpdate(const char* name, const char* value);
        Yaml* addOrUpdate(const char* name, int         value);
        Yaml* addOrUpdate(const char* name, unsigned    value);
        Yaml* addOrUpdate(const char* name, double      value);
        Yaml* addOrUpdate(const char* name, bool        value);
        Yaml* addOrUpdate(const char* name);

        // Cannot return a reference, because it could be null (i.e. not in the list)
        Yaml* operator[] (const char* name);
//------------------------------------------------------------------------------

    public: // Array-related functions
        std::vector<Yaml*> items;

        // These functions make copies of the value
        // If the type is not "null" and not "Array", the current value becomes
        // the first item of the array and the provided "Value" the second.
        void append(Yaml&       value);
        void append(const char* value);
        void append(int         value);
        void append(unsigned    value);
        void append(double      value);
        void append(bool        value);

        // Cannot return a reference, because it could be null (i.e. not in the array)
        Yaml* operator[] (int index);
//------------------------------------------------------------------------------

    private: // Private stuff
        std::string stringification; // Used to return from Stringify()

        void writeScalar    (std::string& out, bool flow = false);
        void writeValue     (std::string& out, int indent, bool afterDash);
        void writeCollection(std::string& out, int indent, bool skipFirstIndent);
//------------------------------------------------------------------------------

    private: // Parser
        const char* readBuffer;
        unsigned    readSize;
        unsigned    readIndex;
        unsigned    readLine;
        unsigned    readLineStart;      // Buffer index of the start of the current line
        bool        readErrorReported;

        std::map<std::string, Yaml*> anchors; // Copies of anchored nodes

        void readError(const char* message);

        char readChar  (unsigned offset = 0); // Returns 0 beyond the end of the buffer
        int  readColumn();                    // Zero-based

        bool readAtMarker       (const char* marker); // "---" or "..." in column 0
        bool readAtEnd          ();                   // End of buffer or document marker
        bool readAtSequenceEntry();
        bool readLookingAtKey   ();                   // Block context implicit key ahead

        void readNewLine      ();
        void readInlineSpace  ();
        void readComment      ();
        bool readBlankLines   (); // From the start of a line to the next content
        bool readToNextContent(); // From the end of a value to the next content
        void readFlowSpace    ();

        bool readProperties    (std::string* anchor, bool flow);
        void readAnchorName    (std::string* name);
        void readRegisterAnchor(const std::string& name, Yaml* value);
        bool readAlias         (Yaml* value);

        bool readHexEscape  (int digits, uint32_t* value);
        bool readQuoted     (std::string* value);
        void readPlainLine  (std::string* value);
        bool readPlainBlock (Yaml* value, int parentIndent);
        void readPlainFlow  (std::string* value);
        bool readBlockScalar(Yaml* value, int parentIndent);

        bool readBlockNode    (Yaml* value, int parentIndent, bool compact, bool sequenceAtParentIndent);
        bool readBlockContent (Yaml* value, int parentIndent, bool compact);
        bool readBlockMapping (Yaml* map, int indent);
        bool readBlockSequence(Yaml* sequence, int indent);
        bool readFlowNode     (Yaml* value);
        bool readFlowMapping  (Yaml* map);
        bool readFlowSequence (Yaml* sequence);
        bool readMerges       (Yaml* map, std::vector<Yaml*>& merges);
        bool readDocument     ();
//------------------------------------------------------------------------------

    public:
        Yaml();
        Yaml(Yaml&       value);
        Yaml(const char* value);
        Yaml(int         value);
        Yaml(unsigned    value);
        Yaml(double      value);
        Yaml(bool        value);
       ~Yaml();

        // If "length" is 0, "strlen" is used to determine the length
        bool parse(const char* yaml, unsigned length = 0);

        // This function makes a copy of the contents
        void operator=(Yaml& yaml);

        // Discard all previous data
        void clear();

        // Converts to a YAML string (internal allocation, do not free)
        const char* stringify();
};
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
