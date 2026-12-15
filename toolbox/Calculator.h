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

#ifndef toolbox_Calculator_h
#define toolbox_Calculator_h
//------------------------------------------------------------------------------

#include <map>
#include <string>
//------------------------------------------------------------------------------

namespace toolbox{
    class Calculator{
        public:
            enum class Measure{
                Degrees = 1,
                Radians = 0
            };
        //----------------------------------------------------------------------

        private:
            std::map<std::string, long double> constants;

            enum class Operation{
                Fact     , Power   , Multiply, Divide , Remainder   ,
                Add      , Subtract, Log     , Log2   , Ln, Exp     , Sqrt     ,
                Abs      , Round   , Fix     , Floor  , Ceil        , Rand     ,
                Sin      , ASin    , Cos     , ACos   , Tan         , ATan     ,
                Sec      , ASec    , Cosec   , ACosec , Cot         , ACot     ,
                Sinh     , ASinh   , Cosh    , ACosh  , Tanh        , ATanh    ,
                Sech     , ASech   , Cosech  , ACosech, Coth        , ACoth    ,
                Condition, Greater , Less    , Equal  , GreaterEqual, LessEqual,
                NotEqual , Not     ,
                And      , Or      , Xor     ,
                BitAnd   , BitOr   , BitXor  , BitNot ,
                Var      , Val
            };

            struct Node{
                Operation   operation = Operation::Val;
                long double value     = 0.0;
                std::string name;
                Node*       left      = 0;
                Node*       right     = 0;
                Node*       other     = 0;
            };

            Node* tree = 0;
            char* buffer;
            int   index;

            Node* new_node (Node* root = 0);
            Node* copy_node(Node* root);

            void func_name(std::string& name);

            bool condition_op(Node* root);
            bool logic_op    (Node* root);
            bool add_op      (Node* root);
            bool mul_op      (Node* root);
            bool power_op    (Node* root);
            bool function    (Node* root);
            bool factorial   (Node* root);
            bool exponent    (Node* root);
            bool value       (Node* root);
            bool parse_float (long double* f);

            void        view_tree  (Node* root, std::string& result);
            long double calc_tree  (Node* root, const char* variable, long double value);
            void        delete_tree(Node* root);
            bool        simplify   (Node* root);
            void        diff       (Node* root, const char* variable);
        //----------------------------------------------------------------------

        public:
            Measure measure = Measure::Radians;
            Calculator();
           ~Calculator();

            void        build_tree    (const char * formula);
            long double calculate_tree(const char * variable = "", long double value = 0.);
            void        show_tree     (std::string& result);
            long double calculate     (const char * formula, const char* variable = "",
                                       long double  value = 0.);
    };
}
//------------------------------------------------------------------------------

#endif
//------------------------------------------------------------------------------
