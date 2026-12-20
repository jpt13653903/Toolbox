/*------------------------------------------------------------------------------

SPDX-FileCopyrightText: John-Philip Taylor <jpt13653903@gmail.com>
SPDX-License-Identifier: MIT
------------------------------------------------------------------------------*/

#include "Calculator.h"
//------------------------------------------------------------------------------

#include <math.h>
#include <string>
#include <stdint.h>
//------------------------------------------------------------------------------

using std::string;
using namespace toolbox;
//------------------------------------------------------------------------------

static const long double e  = 2.718281828459045235360L;
static const long double pi = 3.141592653589793238463L;
//------------------------------------------------------------------------------

static void operator+= (string& out, double d)
{
    char s[0x100]; snprintf(s, 0x100, "%0.12lg", d); out += s;
}
//------------------------------------------------------------------------------

static void operator+= (string& out, int i)
{
    char s[0x100]; snprintf(s, 0x100, "%d", i); out += s;
}
//------------------------------------------------------------------------------

static void operator+= (string& out, void* p)
{
    char s[0x100]; snprintf(s, 0x100, "%p", p); out += s;
}
//------------------------------------------------------------------------------

static long double fix(long double x)
{
    if(x < 0.0) return ceill(x);
    else        return floorl(x);
}
//------------------------------------------------------------------------------

Calculator::Calculator()
{
    constants["e"        ] = e;
    constants["pi"       ] = pi;
    constants["\\c"      ] = 2.99792458e8L;
    constants["\\cAir"   ] = 2.99702547e8L;
    constants["\\G"      ] = 6.67259e-11L;
    constants["\\g"      ] = 9.80665L;
    constants["\\me"     ] = 9.1093897e-31L;
    constants["\\mp"     ] = 1.6726231e-27L;
    constants["\\mn"     ] = 1.6749286e-27L;
    constants["\\u"      ] = 1.6605402e-27L;
    constants["\\e"      ] = 1.60217646e-19L;
    constants["\\h"      ] = 6.6260689633e-34L;
    constants["\\k"      ] = 1.380650424e-23L;
    constants["\\mu"     ] = pi*4e-7L;
    constants["\\epsilon"] = 8.854187817e-12L;
    constants["\\Phi"    ] = 2.06783461e-15L;
    constants["\\NA"     ] = 6.0221417930e23L;
    constants["\\R"      ] = 8.31447215L;
    constants["\\rhoAl"  ] = 26.53e-9L;
    constants["\\rhoCu"  ] = 16.78e-9L;
    constants["\\F"      ] = 9.6485304e4L;
    constants["\\AU"     ] = 1.4959787e11L;
    constants["\\pc"     ] = 3.0856776e16L;
    constants["\\mil"    ] = 25.4e-6L;
}
//------------------------------------------------------------------------------

Calculator::~Calculator()
{
    delete_tree(tree);
}
//------------------------------------------------------------------------------

void Calculator::delete_tree(Node* root)
{
    if(root){
        delete_tree(root->left );
        delete_tree(root->right);
        delete_tree(root->other);
        delete root;
    }
}
//------------------------------------------------------------------------------

Calculator::Node* Calculator::copy_node(Node* root)
{
    Node* n = new Node;
    if(root){
        n->operation = root->operation;
        n->value     = root->value;
        n->left      = copy_node(root->left );
        n->right     = copy_node(root->right);
        n->other     = copy_node(root->other);
        n->name      =         (root->name );
        return n;
    }
    else{
        return 0;
    }
}
//------------------------------------------------------------------------------

Calculator::Node* Calculator::new_node(Node* root)
{
    Node* n = new Node;
    if(root){
        n->operation = root->operation;
        n->value     = root->value;
        n->left      = root->left;
        n->right     = root->right;
        n->other     = root->other;
        n->name      = root->name;
    }
    return n;
}
//------------------------------------------------------------------------------

bool Calculator::condition_op(Node* root)
{
    if(buffer[index] == '['){
        index++;
        root->operation = Operation::Condition;
        root->left  = new_node();
        root->right = new_node();
        if(!logic_op(root->left)) return false;
        if(buffer[index++] != ']') return false;
        if(!logic_op(root->right)) return false;
        if(buffer[index] == 0){
            return true;
        }
        else{
            root->other = new_node();
            return condition_op(root->other);
        }
    }
    else{
        return logic_op(root);
    }
}
//------------------------------------------------------------------------------

bool Calculator::logic_op(Node* root)
{
    Node* n;

    if(add_op(root)){
        while(buffer[index]){
            switch(buffer[index]){
                case '>':
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    if(buffer[index+1] == '='){
                        root->operation = Operation::GreaterEqual;
                        index += 2;
                    }
                    else{
                        root->operation = Operation::Greater;
                        index += 1;
                    }
                    if(!add_op(root->right)) return false;
                    break;
                case '<':
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    if(buffer[index+1] == '='){
                        root->operation = Operation::LessEqual;
                        index += 2;
                    }
                    else{
                        root->operation = Operation::Less;
                        index += 1;
                    }
                    if(!add_op(root->right)) return false;
                    break;
                case '~':
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    if(buffer[index+1] == '='){
                        root->operation = Operation::NotEqual;
                        index += 2;
                    }
                    else{
                        return false;
                    }
                    if(!add_op(root->right)) return false;
                    break;
                case '=':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Equal;
                    if(!add_op(root->right)) return false;
                    break;
                case '&':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::And;
                    if(!add_op(root->right)) return false;
                    break;
                case '|':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Or;
                    if(!add_op(root->right)) return false;
                    break;
                case ':':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Xor;
                    if(!add_op(root->right)) return false;
                    break;
                case 'a':
                    if((buffer[index+1] == 'n') && (buffer[index+2] == 'd')){
                        index += 3;
                        n = new_node(root);
                        root->left  = n;
                        root->right = new_node();
                        root->operation = Operation::BitAnd;
                        if(!add_op(root->right)) return false;
                    }
                    else{
                        return true;
                    }
                    break;
                case 'o':
                    if(buffer[index+1] == 'r'){
                        index += 2;
                        n = new_node(root);
                        root->left  = n;
                        root->right = new_node();
                        root->operation = Operation::BitOr;
                        if(!add_op(root->right)) return false;
                    }
                    else{
                        return true;
                    }
                    break;
                case 'x':
                    if((buffer[index+1] == 'o') && (buffer[index+2] == 'r')){
                        index += 3;
                        n = new_node(root);
                        root->left  = n;
                        root->right = new_node();
                        root->operation = Operation::BitXor;
                        if(!add_op(root->right)) return false;
                    }
                    else{
                        return true;
                    }
                    break;
                default:
                    return true;
            }
        }
    }
    else{
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Calculator::add_op(Node* root)
{
    Node* n;

    if(mul_op(root)){
        while(buffer[index]){
            switch(buffer[index]){
                case '+':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Add;
                    if(!mul_op(root->right)) return false;
                    break;
                case '-':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Subtract;
                    if(!mul_op(root->right)) return false;
                    break;
                default:
                    return true;
            }
        }
    }
    else{
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Calculator::mul_op(Node* root)
{
    Node* n;

    if(power_op(root)){
        while(buffer[index]){
            switch(buffer[index]){
                case '*':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Multiply;
                    if(!power_op(root->right)) return false;
                    break;
                case '/':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Divide;
                    if(!power_op(root->right)) return false;
                    break;
                case '%':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Remainder;
                    if(!power_op(root->right)) return false;
                    break;
                case 'r':
                    if((buffer[index+1] == 'e') && (buffer[index+2] == 'm')){
                        index += 3;
                        n = new_node(root);
                        root->left  = n;
                        root->right = new_node();
                        root->operation = Operation::Remainder;
                        if(!power_op(root->right)) return false;
                    }
                    else{
                        return true;
                    }
                    break;
                default:
                    return true;
            }
        }
    }
    else{
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

bool Calculator::power_op(Node* root)
{
    Node* n;

    if(function(root)){
        while(buffer[index]){
            switch(buffer[index]){
                case '^':
                    index++;
                    n = new_node(root);
                    root->left  = n;
                    root->right = new_node();
                    root->operation = Operation::Power;
                    if(!function(root->right)) return false;
                    break;
                default:
                    return true;
            }
        }
    }
    else{
        return false;
    }
    return true;
}
//------------------------------------------------------------------------------

void Calculator::func_name(string& name)
{
    name = "";

    int i = index;
    while(
        ((buffer[i] >= 'a') && (buffer[i] <= 'z')) ||
        ((buffer[i] >= 'A') && (buffer[i] <= 'Z')) ||
        ( buffer[i] == '\\'                      )
    ){
        name += buffer[i++];
    }
}
//------------------------------------------------------------------------------

bool Calculator::function(Node* root)
{
    Node*  n;
    string s;
    bool   Minus = false;

    if(buffer[index] == '-'){
        index++;
        Minus = true;
    }
    else if(buffer[index] == '~'){
        index++;
        root->operation = Operation::Not;
        root->right = new_node();
        return factorial(root->right);
    }

    func_name(s);

    if((buffer[index] == 'd') && (buffer[index+1] == '(')){
        index++;
        if(!logic_op(root)) return false;
        if(buffer[index++] != 'd') return false;
        n = new_node();
        if(!value(n)) return false;
        if(n->operation != Operation::Var) return false;
        diff(root, n->name.c_str());
        delete_tree(n);
    }
    else if(s == "log"){
        index += 3;
        root->operation = Operation::Log;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "lb"){
        index += 2;
        root->operation = Operation::Log2;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "ln"){
        index += 2;
        root->operation = Operation::Ln;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "exp"){
        index += 3;
        root->operation = Operation::Exp;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "sqrt"){
        index += 4;
        root->operation = Operation::Sqrt;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "abs"){
        index += 3;
        root->operation = Operation::Abs;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "round"){
        index += 5;
        root->operation = Operation::Round;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "fix"){
        index += 3;
        root->operation = Operation::Fix;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "floor"){
        index += 5;
        root->operation = Operation::Floor;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "ceil"){
        index += 4;
        root->operation = Operation::Ceil;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "rand"){
        index += 4;
        root->operation = Operation::Rand;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "sin"){
        index += 3;
        root->operation = Operation::Sin;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "asin"){
        index += 4;
        root->operation = Operation::ASin;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "cos"){
        index += 3;
        root->operation = Operation::Cos;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acos"){
        index += 4;
        root->operation = Operation::ACos;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "tan"){
        index += 3;
        root->operation = Operation::Tan;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "atan"){
        index += 4;
        root->operation = Operation::ATan;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "sec"){
        index += 3;
        root->operation = Operation::Sec;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "asec"){
        index += 4;
        root->operation = Operation::ASec;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "cosec"){
        index += 5;
        root->operation = Operation::Cosec;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acosec"){
        index += 6;
        root->operation = Operation::ACosec;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "cot"){
        index += 3;
        root->operation = Operation::Cot;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acot"){
        index += 4;
        root->operation = Operation::ACot;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "sinh"){
        index += 4;
        root->operation = Operation::Sinh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "asinh"){
        index += 5;
        root->operation = Operation::ASinh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "cosh"){
        index += 4;
        root->operation = Operation::Cosh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acosh"){
        index += 5;
        root->operation = Operation::ACosh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "tanh"){
        index += 4;
        root->operation = Operation::Tanh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "atanh"){
        index += 5;
        root->operation = Operation::ATanh;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "sech"){
        index += 4;
        root->operation = Operation::Sech;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "asech"){
        index += 5;
        root->operation = Operation::ASech;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "cosech"){
        index += 6;
        root->operation = Operation::Cosech;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acosech"){
        index += 7;
        root->operation = Operation::ACosech;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "coth"){
        index += 4;
        root->operation = Operation::Coth;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "acoth"){
        index += 5;
        root->operation = Operation::ACoth;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else if(s == "not"){
        index += 3;
        root->operation = Operation::BitNot;
        root->right = new_node();
        if(!factorial(root->right)) return false;
    }
    else{
        if(Minus) index--;
        return factorial(root);
    }

    if(Minus){
    n = new_node(root);
    root->operation = Operation::Multiply;
    root->left = new_node();
    root->left->value = -1.;
    root->right = n;
    }

    return true;
}
//------------------------------------------------------------------------------

bool Calculator::factorial(Node* root)
{
Node* n;
if(value(root))
{
    if(buffer[index] == '!'){
        index++;
        n = new_node(root);
        root->left      = 0;
        root->right     = n;
        root->operation = Operation::Fact;
    }
}
else{
    return false;
}
return true;
}
//------------------------------------------------------------------------------

bool Calculator::exponent(Node* root)
{
    int  s = 1;
    int  i;
    bool Binary;

    if     (buffer[index] == 'e' || buffer[index] == 'E') Binary = false;
    else if(buffer[index] == 'p' || buffer[index] == 'P') Binary = true;
    else return true; // It's not an exponent, but not an error either
    index++;

    s = 1;
    if(buffer[index] == '+'){
        index++;
    }
    else if(buffer[index] == '-'){
        index++;
        s = -1;
    }
    i = 0;
    while((buffer[index] >= '0') && (buffer[index] <= '9')){
        i = i * 10 + (buffer[index] - '0');
        index++;
    }
    i *= s;

    if(Binary) root->value *= pow( 2.0, i);
    else       root->value *= pow(10.0, i);

    return true;
}
//------------------------------------------------------------------------------

bool Calculator::value(Node* root)
{
    bool        Minus = false;
    string      s;
    Node*       n;
    long double f;

    if(buffer[index] == '-'){
        index++;
        Minus = true;
    }

    if((buffer[index] == '0') && (buffer[index+1] == 'x')){
        index += 2;
        f = 0;
        while(((buffer[index] >= '0') && (buffer[index] <= '9')) ||
              ((buffer[index] >= 'a') && (buffer[index] <= 'f')) ||
              ((buffer[index] >= 'A') && (buffer[index] <= 'F')) ){
            if(buffer[index] <= '9'){
                f = f * 16. + (buffer[index] - '0');
            }
            else if(buffer[index] <= 'F'){
                f = f * 16. + (buffer[index] - 'A' + 10.);
            }
            else{
                f = f * 16. + (buffer[index] - 'a' + 10.);
            }
            index++;
        }
        if(Minus) f *= -1.;
        root->operation = Operation::Val;
        root->value     = f;
        if(!exponent(root)) return false;
    }
    else if((buffer[index] == '0') && (buffer[index+1] == 'b')){
        index += 2;
        f = 0;
        while(buffer[index] == '0' || buffer[index] == '1'){
            f = f * 2. + buffer[index] - '0';
            index++;
        }
        if(Minus) f *= -1.;
        root->operation = Operation::Val;
        root->value     = f;
        if(!exponent(root)) return false;
    }
    else if(((buffer[index] >= '0') && (buffer[index] <= '9')) ||
             ((buffer[index] == '.') || (buffer[index] == ',')) ){
        if(!parse_float(&f)) return false;
        if(Minus) f *= -1.;
        root->operation = Operation::Val;
        root->value     = f;
        if(!exponent(root)) return false;
    }
    else if(buffer[index] == '('){
        index++;
        if(!logic_op(root)) return false;
        if(buffer[index++] != ')') return false;
        if(Minus){
            n = new_node(root);
            root->operation   = Operation::Multiply;
            root->left        = new_node();
            root->left->value = -1.;
            root->right       = n;
        }
    }
    else{
        func_name(s);
        if(s.length()){
            auto Constant = constants.find(s);
            if(Constant != constants.end()){
                index += Constant->first.length();
                root->operation = Operation::Val;
                root->value = Constant->second;
                if(Minus) root->value *= -1.;
            }
            else{
                index += s.length();
                root->operation = Operation::Var;
                root->name      = s;
                if(Minus){
                    n = new_node(root);
                    root->operation   = Operation::Multiply;
                    root->left        = new_node();
                    root->left->value = -1.;
                    root->right       = n;
                }
            }
        }
        else{
            return false;
        }
    }
    return true;
}
//------------------------------------------------------------------------------

bool Calculator::parse_float(long double* f)
{
    int s = 1;
    int i;
    long double temp;

    temp = 0.0;
    while((buffer[index] >= '0') && (buffer[index] <= '9')){
        temp = temp * 10. + (buffer[index] - '0');
        index++;
    }
    temp *= s;

    if((buffer[index] == '.') || (buffer[index] == ',')){
        index++;
        i = -1;
        while((buffer[index] >= '0') && (buffer[index] <= '9')){
            temp += (buffer[index] - '0') * pow(10., i--);
            index++;
        }
    }
    *f = temp;

    return true;
}
//------------------------------------------------------------------------------

void Calculator::build_tree(const char* formula)
{
    delete_tree(tree);
    tree = 0;
    int j, q;

    for(j = 0; formula[j]; j++);
    buffer = new char[j+1];

    q = 0;
    for(j = 0; formula[j]; j++){
        if(formula[j] != ' ' && formula[j] != '\t') buffer[q++] = formula[j];
    }
    buffer[q] = 0;

    if(q){
        index = 0;
        tree  = new_node();
        if(!condition_op(tree)){
            delete_tree(tree);
            tree = 0;
        }
    }

    delete[] buffer;

    while(simplify(tree));
}
//------------------------------------------------------------------------------

long double Calculator::calc_tree(Node* root, const char* variable,
long double value)
{
    long double a;
    long double b;
    int i1, i2;

    if(root){
        if(root->right){ // function
            switch(root->operation){
                case Operation::Fact:
                    a = calc_tree(root->right, variable, value);
                    if(a < 0.) return NAN;
                    i1 = floor(a);
                    if(a != i1) return NAN;
                    a = 1.;
                    for(; i1 > 1; i1--){
                        a *= i1;
                    }
                    return a;
                case Operation::Power:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    i1 = round(b);
                    if(i1 == b){
                        return pow(a, i1);
                    }
                    else{
                        if(a < 0. || !isfinite(a) || !isfinite(b))
                            return NAN;
                        else
                            return pow(a, b);
                    }
                case Operation::Multiply:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return a * b;
                case Operation::Divide:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(b == 0.){
                        if(a < 0.){
                            return -1*INFINITY;
                        }
                        else if (a > 0.){
                            return INFINITY;
                        }
                        else{
                            return NAN;
                        }
                    }
                    else{
                        return a / b;
                    }
                case Operation::Remainder:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(b == 0.){
                        return NAN;
                    }
                    else{
                        i1 = round(a);
                        i2 = round(b);
                        if((i1 == a) && (i2 == b)){
                            return fmodl(i1, i2);
                        }
                        else{
                            if(((a > 0.) && (b > 0.)) ||
                            ((a < 0.) && (b < 0.)) ){
                                while(a > b) a -= b;
                                return a;
                            }
                            else{
                                while(a < b) a += b;
                                return a;
                            }
                        }
                    }
                case Operation::Add:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return a + b;
                case Operation::Subtract:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return a - b;
                case Operation::Log:
                    a = calc_tree(root->right, variable, value);
                    return log10l(a);
                case Operation::Log2:
                    a = calc_tree(root->right, variable, value);
                    return log2l(a);
                case Operation::Ln:
                    a = calc_tree(root->right, variable, value);
                    return logl(a);
                case Operation::Exp:
                    a = calc_tree(root->right, variable, value);
                    return expl(a);
                case Operation::Sqrt:
                    a = calc_tree(root->right, variable, value);
                    return sqrtl(a);
                case Operation::Abs:
                    a = calc_tree(root->right, variable, value);
                    return fabsl(a);
                case Operation::Round:
                    a = calc_tree(root->right, variable, value);
                    return round(a);
                case Operation::Fix:
                    a = calc_tree(root->right, variable, value);
                    return fix(a);
                case Operation::Floor:
                    a = calc_tree(root->right, variable, value);
                    return floorl(a);
                case Operation::Ceil:
                    a = calc_tree(root->right, variable, value);
                    return ceill(a);
                case Operation::Rand:
                    a = calc_tree(root->right, variable, value);
                    b = rand();
                    b /= RAND_MAX;
                    return a * b;
                case Operation::Sin:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    return sinl(a);
                case Operation::ASin:
                    a = calc_tree(root->right, variable, value);
                    a = asinl(a);
                    if(measure == Measure::Degrees) a *= 180./pi;
                    return a;
                case Operation::Cos:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    return cosl(a);
                case Operation::ACos:
                    a = calc_tree(root->right, variable, value);
                    a = acosl(a);
                    if(measure == Measure::Degrees) a *= 180./pi;
                    return a;
                case Operation::Tan:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    return tanl(a);
                case Operation::ATan:
                    a = calc_tree(root->right, variable, value);
                    a = atanl(a);
                    if(measure == Measure::Degrees) a *= 180./pi;
                    return a;
                case Operation::Sec:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    a = cosl(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ASec:
                    a = calc_tree(root->right, variable, value);
                    if(a == 0.){
                        return NAN;
                    }
                    else{
                        a = 1/a;
                        a = acosl(a);
                        if(measure == Measure::Degrees) a *= 180./pi;
                        return a;
                    }
                case Operation::Cosec:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    a = sinl(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ACosec:
                    a = calc_tree(root->right, variable, value);
                    if(a == 0.){
                        return NAN;
                    }
                    else{
                        a = 1/a;
                        a = asinl(a);
                        if(measure == Measure::Degrees) a *= 180./pi;
                        return a;
                    }
                case Operation::Cot:
                    a = calc_tree(root->right, variable, value);
                    if(measure == Measure::Degrees) a *= pi/180.;
                    a = tanl(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ACot:
                    a = calc_tree(root->right, variable, value);
                    if(a == 0.){
                        switch(measure){
                            case Measure::Degrees: return 90;
                            case Measure::Radians: return pi/2;
                            default:               return NAN;
                        }
                    }
                    else{
                        a = 1/a;
                        a = atanl(a);
                        if(measure == Measure::Degrees) a *= 180./pi;
                        return a;
                    }
                case Operation::Sinh:
                    a = calc_tree(root->right, variable, value);
                    return sinhl(a);
                case Operation::ASinh:
                    a = calc_tree(root->right, variable, value);
                    return logl(a + sqrtl(a*a + 1));
                case Operation::Cosh:
                    a = calc_tree(root->right, variable, value);
                    return coshl(a);
                case Operation::ACosh:
                    a = calc_tree(root->right, variable, value);
                    if(a < 1.){
                        return NAN;
                    }
                    else{
                        return logl(a + sqrt(a*a - 1));
                    }
                case Operation::Tanh:
                    a = calc_tree(root->right, variable, value);
                    return tanhl(a);
                case Operation::ATanh:
                    a = calc_tree(root->right, variable, value);
                    if((-1. < a) && (a < 1.)){
                        return 0.5 * logl((1 + a)/(1 - a));
                    }
                    else{
                        return NAN;
                    }
                case Operation::Sech:
                    a = calc_tree(root->right, variable, value);
                    a = coshl(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ASech:
                    a = calc_tree(root->right, variable, value);
                    if((a <= 0.) || (a > 1.)){
                        return NAN;
                    }
                    else{
                        return logl(1/a + sqrt(1/a/a - 1));
                    }
                case Operation::Cosech:
                    a = calc_tree(root->right, variable, value);
                    a = sinh(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ACosech:
                    a = calc_tree(root->right, variable, value);
                    if(a == 0.){
                        return NAN;
                    }
                    else{
                        return logl(1/a + sqrt(1/a/a + 1));
                    }
                case Operation::Coth:
                    a = calc_tree(root->right, variable, value);
                    a = tanhl(a);
                    if(a == 0.){
                        return INFINITY;
                    }
                    else{
                        return 1/a;
                    }
                case Operation::ACoth:
                    a = calc_tree(root->right, variable, value);
                    if((-1 <= a) && (a <= 1.)){
                        return NAN;
                    }
                    else{
                        return 0.5 * logl((a+1)/(a-1));
                    }
                case Operation::Condition:
                    a = calc_tree(root->left, variable, value);
                    if(a != 0.){
                        return calc_tree(root->right, variable, value);
                    }
                    else{
                        return calc_tree(root->other, variable, value);
                    }
                case Operation::Greater:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a > b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::Less:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a < b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::Equal:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a == b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::GreaterEqual:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a >= b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::LessEqual:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a <= b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::NotEqual:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(a != b){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::Not:
                    a = calc_tree(root->right, variable, value);
                    if(a == 0.){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::BitNot:
                    a = calc_tree(root->right, variable, value);
                    return ~((uint64_t)a);
                case Operation::And:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if((a != 0.) && (b != 0.)){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::Or:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if((a != 0.) || (b != 0.)){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::Xor:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    if(((a != 0.) && (b == 0.)) ||
                    ((a == 0.) && (b != 0.)) ){
                        return 1.;
                    }
                    else{
                        return 0.;
                    }
                case Operation::BitAnd:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return ((uint64_t)a) & ((uint64_t)b);
                case Operation::BitOr:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return ((uint64_t)a) | ((uint64_t)b);
                case Operation::BitXor:
                    a = calc_tree(root->left , variable, value);
                    b = calc_tree(root->right, variable, value);
                    return ((uint64_t)a) ^ ((uint64_t)b);
                default:
                    break;
            }
        }
        else{ // value
            if(root->operation == Operation::Var){
                if(root->name == variable){
                    return value;
                }
                else{
                    return 0.;
                }
            }
            else{
                return root->value;
            }
        }
    }
    else{
        return 0.;
    }
    return 0.;
}
//------------------------------------------------------------------------------

long double Calculator::calculate_tree(const char* variable, long double value)
{
    return calc_tree(tree, variable, value);
}
//------------------------------------------------------------------------------

long double Calculator::calculate(
    const char* formula,
    const char* variable,
    long double value
){
    build_tree(formula);
    return calculate_tree(variable, value);
}
//------------------------------------------------------------------------------

bool Calculator::simplify(Node* root)
{
    Node* n;
    if(root){
        while(simplify(root->left ));
        while(simplify(root->right));

        if(root->right){ // function
            if(root->right->operation == Operation::Val  &&
               root->operation        != Operation::Rand
            ){
                if(root->left            == 0  ||
                   root->left->operation == Operation::Val
                ){
                    root->value = calc_tree(root, 0, 0.);
                    root->operation = Operation::Val;
                    delete_tree(root->left);
                    root->left = 0;
                    delete_tree(root->right);
                    root->right = 0;
                    return true;
                }
            }

            switch(root->operation){
                case Operation::Power:
                    if(root->right->operation == Operation::Val){
                        if(root->right->value == 0.){
                            delete_tree(root->left);
                            root->left = 0;
                            delete_tree(root->right);
                            root->right = 0;
                            root->operation = Operation::Val;
                            root->value = 1.;
                            return true;
                        }
                        else if(root->right->value == 1.){
                            delete_tree(root->right);
                            n = root->left;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    break;

                case Operation::Multiply:
                    if(root->right->operation == Operation::Val){
                        if(root->right->value == 0.){
                            delete_tree(root->left);
                            root->left = 0;
                            delete_tree(root->right);
                            root->right = 0;
                            root->operation = Operation::Val;
                            root->value = 0.;
                            return true;
                        }
                        else if(root->right->value == 1.){
                            delete_tree(root->right);
                            n = root->left;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    else if(root->left->operation == Operation::Val){
                        if(root->left->value == 0.){
                            delete_tree(root->left);
                            root->left = 0;
                            delete_tree(root->right);
                            root->right = 0;
                            root->operation = Operation::Val;
                            root->value = 0.;
                            return true;
                        }
                        else if(root->left->value == 1.){
                            delete_tree(root->left);
                            n = root->right;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    break;

                case Operation::Divide:
                    if(root->right->operation == Operation::Val){
                        if(root->right->value == 1.){
                            delete_tree(root->right);
                            n = root->left;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    else{
                        if(root->left->operation == Operation::Val &&
                        root->left->value     == 0.  ){
                            root->operation = Operation::Val;
                            root->value = 0.;
                            delete_tree(root->left);
                            root->left = 0;
                            delete_tree(root->right);
                            root->right = 0;
                            return true;
                        }
                    }
                    break;

                case Operation::Add:
                    if(root->right->operation == Operation::Val){
                        if(root->right->value == 0.){
                            delete_tree(root->right);
                            n = root->left;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    else if(root->left->operation == Operation::Val){
                        if(root->left->value == 0.){
                            delete_tree(root->left);
                            n = root->right;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    break;

                case Operation::Subtract:
                    if(root->right->operation == Operation::Val){
                        if(root->right->value == 0.){
                            delete_tree(root->right);
                            n = root->left;
                            root->operation = n->operation;
                            root->value     = n->value;
                            root->left      = n->left;
                            root->right     = n->right;
                            root->other     = n->other;
                            root->name      = n->name;
                            delete n;
                            return true;
                        }
                    }
                    break;

                default:
                    break;
            }
        }
    }
    return false;
}
//------------------------------------------------------------------------------

void Calculator::diff(Node* root, const char* variable)
{
    Node* n;
    Node* temp;
    if(root){
        if(root->right){ // function
            switch(root->operation){
                case Operation::Power:
                    n = new_node(root);
                    root->operation = Operation::Add;
                    root->left      = new_node();
                    root->right     = new_node();

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = copy_node(n->left);
                    diff(temp->right, variable);

                    temp            = temp->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = copy_node(n->right);
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Power;
                    temp->left      = copy_node(n->left);
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Subtract;
                    temp->left      = copy_node(n->right);
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = copy_node(n->right);
                    diff(temp->right, variable);

                    temp            = temp->left;
                    temp->operation = Operation::Ln;
                    temp->right     = copy_node(n->left);
                    break;
                case Operation::Multiply:
                    n = new_node(root);
                    root->operation = Operation::Add;
                    root->left      = n;
                    root->right     = copy_node(n);
                    diff(root->left ->left , variable);
                    diff(root->right->right, variable);
                    break;
                case Operation::Divide:
                    n = new_node(root);
                    n->operation = Operation::Multiply;

                    root->operation = Operation::Divide;
                    root->left      = new_node();
                    root->right     = new_node();

                    temp            = root->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = n;
                    temp->right     = copy_node(n);
                    diff(temp->left ->left , variable);
                    diff(temp->right->right, variable);

                    temp            = root->right;
                    temp->operation = Operation::Power;
                    temp->left      = copy_node(n->right);
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::Add:
                    diff(root->left , variable);
                    diff(root->right, variable);
                    break;
                case Operation::Subtract:
                    diff(root->left , variable);
                    diff(root->right, variable);
                    break;
                case Operation::Log:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = n;

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 0.434294481903251828; // log(e)
                    break;
                case Operation::Log2:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = n;

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.44269504088896341; // log2(e)
                    break;
                case Operation::Ln:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = n;
                    root->right     = copy_node(n);
                    diff(root->left, variable);
                    break;
                case Operation::Exp:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Exp;
                    temp->right     = n;
                    break;
                case Operation::Sqrt:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Sqrt;
                    temp->right     = n;
                    break;
                case Operation::Sin:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Cos;
                    temp->right     = n;
                    break;
                case Operation::ASin:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Cos:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Sin;
                    temp->right     = n;
                    break;
                case Operation::ACos:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->left->right->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->left->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Tan:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Sec;
                    temp->right     = n;

                    temp            = root->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::ATan:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Add;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::Sec:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Sec;
                    temp->right     = copy_node(n);

                    temp            = root->left->right;
                    temp->operation = Operation::Tan;
                    temp->right     = n;
                    break;
                case Operation::ASec:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Abs;
                    temp->right     = copy_node(n);

                    temp            = root->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->right->right->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Cosec:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = new_node();

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Cosec;
                    temp->right     = copy_node(n);

                    temp            = root->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = copy_node(n);
                    diff(temp->right, variable);

                    temp            = temp->left;
                    temp->operation = Operation::Cot;
                    temp->right     = n;
                    break;
                case Operation::ACosec:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Abs;
                    temp->right     = copy_node(n);

                    temp            = root->left->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->left->right->right->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->left->right->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Cot:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Cosec;
                    temp->right     = n;

                    temp            = root->left->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::ACot:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1;

                    temp            = root->left->right;
                    temp->operation = Operation::Add;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1;

                    temp            = root->left->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::Sinh:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Cosh;
                    temp->right     = n;
                    break;
                case Operation::ASinh:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Add;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->right->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Cosh:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Sinh;
                    temp->right     = n;
                    break;
                case Operation::ACosh:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->right->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Tanh:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Sech;
                    temp->right     = n;

                    temp            = root->left->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::ATanh:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::Sech:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = new_node();

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Sech;
                    temp->right     = copy_node(n);

                    temp            = root->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = copy_node(n);
                    diff(temp->right, variable);

                    temp            = temp->left;
                    temp->operation = Operation::Tanh;
                    temp->right     = n;
                    break;
                case Operation::ASech:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = copy_node(n);
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->left->right->right->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->left->right->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Cosech:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = new_node();

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Cosech;
                    temp->right     = copy_node(n);

                    temp            = root->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = copy_node(n);
                    diff(temp->right, variable);

                    temp            = temp->left;
                    temp->operation = Operation::Coth;
                    temp->right     = n;
                    break;
                case Operation::ACosech:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Divide;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Abs;
                    temp->right     = copy_node(n);

                    temp            = root->left->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Add;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->left->right->right->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;

                    temp            = root->left->right->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 0.5;
                    break;
                case Operation::Coth:
                    n = root->right;
                    root->operation = Operation::Multiply;
                    root->left      = new_node();
                    root->right     = copy_node(n);
                    diff(root->right, variable);

                    temp            = root->left;
                    temp->operation = Operation::Multiply;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = -1.;

                    temp            = root->left->right;
                    temp->operation = Operation::Power;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Cosech;
                    temp->right     = n;

                    temp            = root->left->right->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                case Operation::ACoth:
                    n = root->right;
                    root->operation = Operation::Divide;
                    root->left      = copy_node(n);
                    root->right     = new_node();
                    diff(root->left, variable);

                    temp            = root->right;
                    temp->operation = Operation::Subtract;
                    temp->left      = new_node();
                    temp->right     = new_node();

                    temp            = temp->left;
                    temp->operation = Operation::Val;
                    temp->value     = 1.;

                    temp            = root->right->right;
                    temp->operation = Operation::Power;
                    temp->left      = n;
                    temp->right     = new_node();

                    temp            = temp->right;
                    temp->operation = Operation::Val;
                    temp->value     = 2.;
                    break;
                default:
                    delete_tree(root->right);
                    root->right = 0;
                    root->operation = Operation::Val;
                    root->value = 0.;
                    break;
            }
            while(simplify(root));
        }
        else{ // value
            if(root->operation == Operation::Var){
                if(root->name == variable){
                    root->operation = Operation::Val;
                    root->value = 1.;
                }
            }
            else{
                root->operation = Operation::Val;
                root->value = 0.;
            }
        }
    }
}
//------------------------------------------------------------------------------

void Calculator::view_tree(Node* root, string& result)
{
    string a, b;

    if(root){
        if(root->right){ // function
            switch(root->operation){
                case Operation::Fact:
                    view_tree(root->right, a);
                    result += a ;
                    result += "!";
                    return;

                case Operation::Power:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += ")^(";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Multiply:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += "*";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Divide:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += "/";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Remainder:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += "rem";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Add:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += "+";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Subtract:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result += "(";
                    result += a ;
                    result += "-";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Log:
                    view_tree(root->right, a);
                    result += "log(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Log2:
                    view_tree(root->right, a);
                    result += "log2(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Ln:
                    view_tree(root->right, a);
                    result += "ln(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Exp:
                    view_tree(root->right, a);
                    result += "exp(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Sqrt:
                    view_tree(root->right, a);
                    result += "sqrt(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Abs:
                    view_tree(root->right, a);
                    result += "abs(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Round:
                    view_tree(root->right, a);
                    result += "round(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Fix:
                    view_tree(root->right, a);
                    result += "fix(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Floor:
                    view_tree(root->right, a);
                    result += "floor(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Ceil:
                    view_tree(root->right, a);
                    result += "ceil(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Rand:
                    view_tree(root->right, a);
                    result += "rand(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Sin:
                    view_tree(root->right, a);
                    result += "sin(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ASin:
                    view_tree(root->right, a);
                    result += "asin(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Cos:
                    view_tree(root->right, a);
                    result += "cos(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACos:
                    view_tree(root->right, a);
                    result += "acos(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Tan:
                    view_tree(root->right, a);
                    result += "tan(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ATan:
                    view_tree(root->right, a);
                    result += "atan(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Sec:
                    view_tree(root->right, a);
                    result += "sec(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ASec:
                    view_tree(root->right, a);
                    result += "asec(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Cosec:
                    view_tree(root->right, a);
                    result += "cosec(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACosec:
                    view_tree(root->right, a);
                    result += "acosec(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Cot:
                    view_tree(root->right, a);
                    result += "cot(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACot:
                    view_tree(root->right, a);
                    result += "acot(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Sinh:
                    view_tree(root->right, a);
                    result += "sinh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ASinh:
                    view_tree(root->right, a);
                    result += "asinh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Cosh:
                    view_tree(root->right, a);
                    result += "cosh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACosh:
                    view_tree(root->right, a);
                    result += "acosh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Tanh:
                    view_tree(root->right, a);
                    result += "tanh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ATanh:
                    view_tree(root->right, a);
                    result += "atanh(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Sech:
                    view_tree(root->right, a);
                    result += "sech(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ASech:
                    view_tree(root->right, a);
                    result += "asech(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Cosech:
                    view_tree(root->right, a);
                    result += "cosech(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACosech:
                    view_tree(root->right, a);
                    result += "acosech(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Coth:
                    view_tree(root->right, a);
                    result += "coth(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::ACoth:
                    view_tree(root->right, a);
                    result += "acoth(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::Condition:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "[";
                    result += a ;
                    result += "]";
                    result += b ;
                    view_tree(root->other, a);
                    result += a ;
                    return;

                case Operation::Greater:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += ">";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Less:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "<";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Equal:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "=";
                    result += b ;
                    result += ")";
                    return;

                case Operation::GreaterEqual:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += ">=";
                    result += b ;
                    result += ")";
                    return;

                case Operation::LessEqual:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "<=";
                    result += b ;
                    result += ")";
                    return;

                case Operation::NotEqual:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "~=";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Not:
                    view_tree(root->right , a);
                    result  = "~(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::BitNot:
                    view_tree(root->right , a);
                    result  = "not(";
                    result += a ;
                    result += ")";
                    return;

                case Operation::And:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "&";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Or:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += "|";
                    result += b ;
                    result += ")";
                    return;

                case Operation::Xor:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "(";
                    result += a ;
                    result += ":";
                    result += b ;
                    result += ")";
                    return;

                case Operation::BitAnd:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "((";
                    result += a ;
                    result += ") and (";
                    result += b ;
                    result += "))";
                    return;

                case Operation::BitOr:
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "((";
                    result += a;
                    result += ") or (";
                    result += b;
                    result += "))";
                    return;

                case Operation::BitXor: {
                    view_tree(root->left , a);
                    view_tree(root->right, b);
                    result  = "((";
                    result += a ;
                    result += ") xor (";
                    result += b ;
                    result += "))";
                    return;
                }

                default:
                    result  = "(Unknown operation: ";
                    result += (int)root->operation;
                    result += ", value: 0x";
                    result += (double)round(root->value);
                    result += ", name: ";
                    result += root->name;
                    result += ", left: ";
                    result += root->left;
                    result += ", right: ";
                    result += root->right;
                    result += ", other: ";
                    result += root->other;
                    result += ")";
                    return;
            }
        }
        else{ // value
            if(root->operation == Operation::Var){
                result = root->name;
                return;
            }
            else if(root->operation == Operation::Val){
                if(root->value < 0.0){
                    result  = '(';
                    result += (double)root->value;
                    result += ')';
                }
                else{
                    result  = "";
                    result += (double)root->value;
                }
                return;
            }
            else{
                result  = "(Invalid node: operation: ";
                result += (int)root->operation;
                result += ", value: ";
                result += (double)root->value;
                result += ", name: ";
                result += root->name;
                result += ", left: ";
                result += root->left;
                result += ", right: ";
                result += root->right;
                result += ", other: ";
                result += root->other;
                result += ")";
                return;
            }
        }
    }
    else{
        result = "";
    }
    result = "";
}
//------------------------------------------------------------------------------

void Calculator::show_tree(string& result)
{
    result = "";
    view_tree(tree, result);
}
//------------------------------------------------------------------------------
