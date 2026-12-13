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

// An abstraction of a subset of the XML-1.0 standard.

// The only supported encoding is UTF-8.

// Content characters "<", ">", """, "'" and "&" are automatically escaped when
// writing and resolved when reading. All other non-null characters are
// considered legal content.

// Illegal characters in names are replaced with underscores.
//------------------------------------------------------------------------------

#ifndef toolbox_XML_h
#define toolbox_XML_h
//------------------------------------------------------------------------------

#include <map>
#include <string>

#include "Reader.h"
#include "Calculator.h"
//------------------------------------------------------------------------------

namespace toolbox{
    class Xml{
        public:
            struct Attribute{
                std::string name;
                std::string value;
                std::string legal_value;

                Attribute(const char* name, const char* value);
               ~Attribute();
            };
            typedef std::map<std::string, Attribute*> AttributeMap;

        public:
            struct Entity;
            typedef std::multimap<std::string, Entity*> EntityMap;
            struct Entity{
                std::string name;
                std::string comments;
                std::string content;
                std::string legal_content;

                // Child entities, sorted by name; duplicates in insertion order
                EntityMap children;

                // Sorted by name
                AttributeMap attributes;

                // Used by find_child() and next_child()
                EntityMap::iterator current_child;

                Entity(const char* name);
               ~Entity();
            };
            Entity* root; // When changing externally, call clear() first

        private:
            struct Nesting{
                Entity*  entity;
                Nesting* next;

                Nesting(const char* entity_name);
               ~Nesting();
            };
            Nesting* nesting;

            std::string buffer;
            void get_legal_name   (const char * name   , std::string& legal_name   );
            void get_legal_content(std::string& content, std::string& legal_content);
            void save_entity      (Entity     * entity , unsigned     indent = 0   );

            Calculator calc;

            Reader* reader = 0; // Only valid during load()

            void    read_char     ();
            void    read_char     (std::string& buffer);
            bool    read_space    ();
            bool    read_comment  ();
            bool    read_special  ();
            bool    read_name     (std::string& buffer);
            bool    read_content  (std::string& buffer, char end = 0);
            bool    read_attribute(AttributeMap& attributes);
            bool    read_header   ();
            Entity* read_entity   ();

        public:
            Xml();
           ~Xml();

            // Discard all previous data
            void clear();

            // Discard all previous data and creates a new document,
            // with a top entity named "document"
            void new_document(const char* document);

            // Nests a new entity under the current one
            void begin(const char* entity);

            // Adds a new comment to the current entity
            void comment(const char* comment);

            // Adds a new attribute to the current entity
            void attribute(const char* name, int                value); // Decimal
            void attribute(const char* name, bool               value);
            void attribute(const char* name, double             value);
            void attribute(const char* name, unsigned           value); // Hexadecimal
            void attribute(const char* name, const char*        value);
            void attribute(const char* name, const std::string& value);

            // Adds to the existing content of the current entity
            void content(int         value);
            void content(bool        value);
            void content(double      value);
            void content(unsigned    value);
            void content(const char* value);

            // Closes the current entity and goes up one nesting level
            // Once the top level entity is closed, no other operations are possible
            void end();

            // Closes all entities on the nesting stack and saves the document to a file
            bool save(const char* filename);

            // Discards all previous data and loads the file into the current document
            bool load(const char* filename);

            // Finds the entity with name "name" (Memory managed by this class)
            Entity* find_child(Entity* entity, const char* name);
            // After calling find_child, call this to get the next duplicate
            Entity* next_child(Entity* entity, const char* name);

            // Finds the attribute with name "name" (Memory managed by this class)
            Attribute* find_attribute(Entity* entity, const char* name);

            // Use these to read attributes directly
            bool read_attribute(Entity* entity, const char* name, int&         value);
            bool read_attribute(Entity* entity, const char* name, bool&        value);
            bool read_attribute(Entity* entity, const char* name, char*        value, size_t buffer_length);
            bool read_attribute(Entity* entity, const char* name, std::string& value);
            bool read_attribute(Entity* entity, const char* name, double&      value);
            bool read_attribute(Entity* entity, const char* name, unsigned&    value);
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
