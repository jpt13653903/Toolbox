/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
================================================================================

The data model shared by Json and Yaml: a tree of null, true, false, string,
number, object (named children) and array (ordered children) values.

The derived class passes itself as the template parameter, so that the
children of a Json are Json objects and the children of a Yaml are Yaml
objects.  The derived class adds the parser and stringifier.

Trees of different types can be assigned to one another, which converts
between formats, e.g.

    Json json;
    json.parse("{\"a\": [1, 2, 3]}");

    Yaml yaml;
    yaml = json;
    printf("%s", yaml.stringify());
------------------------------------------------------------------------------*/

#ifndef toolbox_DataTree_h
#define toolbox_DataTree_h
//------------------------------------------------------------------------------

#include <map>
#include <string>
#include <vector>
#include <math.h>

#include "Reader.h"
//------------------------------------------------------------------------------

namespace toolbox{
    template<class Derived> class DataTree{
        public: // Object type
            enum class Type{
                Null  , True, False,
                String, Number,
                Object, Array,
            } type = Type::Null;
        //----------------------------------------------------------------------

        public: // Base types
            std::string string;
            double      number = 0;

            // These functions make copies of the value
            void operator= (const char*        value);
            void operator= (const std::string& value);
            void operator= (int                value);
            void operator= (unsigned           value);
            void operator= (double             value);
            void operator= (bool               value);

            // Deep copy of another tree, which may be of a different type
            template<class Other> void operator= (const DataTree<Other>& value);
        //----------------------------------------------------------------------

        public: // Object-related functions
            std::map<std::string, Derived*> objects;

            // Adds a new key-value pair, or updates the existing
            // - If "value" is "Type::Object", the update is recursive (i.e. old
            //   values are not deleted, while new ones are added or updated)
            // - These functions make copies of the value.
            // - Returns the object containing the value.
            // - If no "value" is provided, it either creates a new object with
            //   value "null", or returns the value of the current object.
            // - If no "name" is provided, the update operation is on the root object
            Derived* add_or_update(const char* name);
            Derived* add_or_update(const Derived& value);
            Derived* add_or_update(const char* name, const Derived& value);

            template<class Value>
            Derived* add_or_update(const char* name, const Value& value);

            // Cannot return a reference, because it could be null (i.e. not in the list)
            Derived* operator[] (const char* name) const;
        //----------------------------------------------------------------------

        public: // Array-related functions
            std::vector<Derived*> items;

            // These functions make copies of the value
            // If the type is not "null" and not "Array", the current value becomes
            // the first item of the array and the provided "value" the second.
            // Returns a pointer to the new addition
            Derived* append(); // Null
            Derived* append(const Derived& value);
            Derived* append(const char*    value);
            Derived* append(int            value);
            Derived* append(unsigned       value);
            Derived* append(double         value);
            Derived* append(bool           value);

            // Cannot return a reference, because it could be null (i.e. not in the array)
            Derived* operator[] (int index) const;
        //----------------------------------------------------------------------

        protected:
            std::string stringification; // Used to return from stringify()

            Reader* reader = 0; // Only valid during parse()
            bool read_utf16_sequence(char32_t& result);
            bool read_number(int base, const char* text, bool sign, double& result);
            bool read_number(const char* text, double& result);

        private:
            Derived* self(){ return static_cast<Derived*>(this); }
        //----------------------------------------------------------------------

        public:
            DataTree(){}
            DataTree(const char*        value){ operator=(value); }
            DataTree(const std::string& value){ operator=(value); }
            DataTree(int                value){ operator=(value); }
            DataTree(unsigned           value){ operator=(value); }
            DataTree(double             value){ operator=(value); }
            DataTree(bool               value){ operator=(value); }

            // Deep copy of another tree, which may be of a different type
            template<class Other> DataTree(const DataTree<Other>& value){ operator=(value); }

            // Must be user-defined: the implicit versions would share children
            DataTree(const DataTree& value){ operator=(value); }
            DataTree& operator=(const DataTree& value){ operator=<Derived>(value); return *this; }

           ~DataTree(){ clear(); }

            void clear();
    };
    //--------------------------------------------------------------------------

    #include "DataTree.tpp"
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
