/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

#ifndef toolbox_Json_h
#define toolbox_Json_h
//------------------------------------------------------------------------------

#include "DataTree.h"
//------------------------------------------------------------------------------

namespace toolbox{
    class Json: public DataTree<Json>{
        public:
            using DataTree::DataTree;
            using DataTree::operator=;
            using DataTree::read_number;

            Json(){}
            Json(const Json& value){ DataTree::operator=(value); }

            // This function makes a copy of the contents
            void operator=(const Json& value){ DataTree::operator=(value); }
        //----------------------------------------------------------------------

        private: // Parser
            void read_space();
            void read_line_comment();
            void read_block_comment();

            bool read_identifier_char(std::string& string, bool first);

            bool read_hexadecimal(Json* value, bool sign);
            bool read_identifier (std::string& value);
            bool read_string     (std::string& value);
            bool read_string     (Json* value);
            bool read_nan_or_inf (Json* value);
            bool read_number     (Json* value);
            bool read_object     (Json* object_list);
            bool read_array      (Json* object_list);
            bool read_value      (Json* value);
        //----------------------------------------------------------------------

        public:
            // If "length" is 0, "strlen" is used to determine the length
            bool parse(const char* json, size_t length = 0);

            // Converts to a JSON string (internal allocation, do not free)
            std::string stringify();
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
