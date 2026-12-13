/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
================================================================================

Supported subset of YAML 1.2:

- Block mappings and sequences (including compact "- key: value" entries)
- Flow mappings and sequences ({...} and [...])
- Plain, single-quoted and double-quoted scalars, including multi-line
  folding and the full set of double-quoted escape sequences
- Literal (|) and folded (>) block scalars, with chomping (+ -) and
  indentation indicators
- Comments, anchors (&name), aliases (*name) and merge keys (<<)
- An optional "---" document start and "..." document end marker
- Core-schema resolution of plain scalars: null, ~, true, false,
  decimal, 0x hexadecimal and 0o octal numbers, .inf and .nan

Not supported (reported as errors):

- Tags (!tag, !!str, etc.)
- Complex keys ("? key") and collections or aliases used as keys
- Single-pair mappings inside flow sequences ([key: value])
- Multiple documents in one stream
------------------------------------------------------------------------------*/

#ifndef toolbox_Yaml_h
#define toolbox_Yaml_h
//------------------------------------------------------------------------------

#include "DataTree.h"
//------------------------------------------------------------------------------

namespace toolbox{
    class Yaml: public DataTree<Yaml>{
        public:
            using DataTree::DataTree;
            using DataTree::operator=;
            using DataTree::read_number;

            Yaml(){}
            Yaml(const Yaml& value){ DataTree::operator=(value); }

            // This function makes a copy of the contents
            void operator=(const Yaml& value){ DataTree::operator=(value); }

           ~Yaml();
        //----------------------------------------------------------------------

        private: // Private stuff
            bool is_plain_safe(const std::string& s, bool flow);

            void write_string    (std::string& out, const std::string& s, bool flow = false);
            void write_scalar    (std::string& out, bool flow = false);
            void write_value     (std::string& out, int indent, bool after_dash);
            void write_collection(std::string& out, int indent, bool skip_first_indent);

        //----------------------------------------------------------------------

        private: // Parser
            std::map<std::string, Yaml*> anchors;

            bool read_at_marker        (const char* marker);
            bool read_at_end           ();
            bool read_at_sequence_entry();
            bool read_looking_at_key   ();

            void read_inline_space   ();
            void read_comment        ();
            bool read_blank_lines    ();
            bool read_to_next_content();
            void read_flow_space     ();

            bool read_properties     (std::string& anchor, bool flow);
            void read_anchor_name    (std::string& name);
            void read_register_anchor(const std::string& name, Yaml* value);
            bool read_alias          (Yaml* value);

            bool read_string      (std::string& value);
            void resolve_plain    (Yaml* value, const std::string& text);
            void read_plain_line  (std::string& value);
            bool read_plain_block (Yaml* value, int parent_indent);
            void read_plain_flow  (std::string& value);
            bool read_block_scalar(Yaml* value, int parent_indent);

            bool read_block_node    (Yaml* value, int parent_indent, bool compact, bool sequence_at_parent_indent);
            bool read_block_content (Yaml* value, int parent_indent, bool compact);
            bool read_block_mapping (Yaml* map, int indent);
            bool read_block_sequence(Yaml* sequence, int indent);
            bool read_flow_node     (Yaml* value);
            bool read_flow_mapping  (Yaml* map);
            bool read_flow_sequence (Yaml* sequence);
            bool read_merges        (Yaml* map, std::vector<Yaml*>& merges);
            bool read_document      ();
        //----------------------------------------------------------------------

        public:
            // If "length" is 0, "strlen" is used to determine the length
            bool parse(const char* yaml, size_t length = 0);

            // Converts to a YAML string (internal allocation, do not free)
            const char* stringify();
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
