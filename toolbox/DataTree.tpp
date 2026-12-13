/*==============================================================================
Copyright (C) John-Philip Taylor
jpt13653903@gmail.com

This file is part of a library

This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at http://mozilla.org/MPL/2.0/.
==============================================================================*/

#ifndef toolbox_DataTree_h
    #error "Include DataTree.h instead"
#endif
//------------------------------------------------------------------------------

template<class Derived>
bool DataTree<Derived>::read_utf16_sequence(char32_t& result)
{
    uint32_t character;
    if(!reader->read_hex(4, character)) return false;

    if((character & 0xFC00) == 0xD800){ // High surrogate
        uint32_t low;
        auto position = reader->save();

        if(reader->starts_with("\\u")){
            reader->advance(2);
            if(reader->read_hex(4, low) && ((low & 0xFC00) == 0xDC00)){
                character = 0x10000 + ((character - 0xD800) << 10) + (low - 0xDC00);

            }else{ // Read the next escape on its own
                reader->restore(position);
                character = 0xFFFD;
            }
        }else{
            character = 0xFFFD;
        }

    }else if((character & 0xFC00) == 0xDC00){ // Lone low surrogate
        character = 0xFFFD;
    }

    result = character;
    return true;
}
//--------------------------------------------------------------------------

template<class Derived>
bool DataTree<Derived>::read_number(int base, const char* text, bool sign, double& result)
{
    double value = 0;
    int    digit = 0;

    if(!text[0]) return false;

    while(*text){
        if     ('0' <= *text && *text <= '9') digit = *text - '0';
        else if('a' <= *text && *text <= 'f') digit = *text - 'a' + 10;
        else if('A' <= *text && *text <= 'F') digit = *text - 'A' + 10;
        else return false;

        if(digit >= base) return false;

        value = value*base + digit;
        text++;
    }
    if(sign) result = -value;
    else     result =  value;
    return true;
}
//--------------------------------------------------------------------------

template<class Derived>
bool DataTree<Derived>::read_number(const char* text, double& result)
{
    bool sign = false;
    if(text[0] == '-'){
        sign = true;
        text++;
    }else if(text[0] == '+'){
        text++;
    }

    if(text[0] == '0'){
        switch(text[1]){
            case 'o': return read_number( 8, text+2, sign, result);
            case 'x': return read_number(16, text+2, sign, result);
            default: break;
        }
    }
    if(!text[0]) return false;
    if(text[0] == '.' && text[1] == 0) return false;

    double value    = 0;
    double fraction = 0;
    double exponent = 0;

    bool has_integer  = false;
    bool has_fraction = false;

    while(*text){
        if(*text < '0' || *text > '9') break;
        value = 10.0*value + (*text - '0');
        text++;
        has_integer = true;
    }

    if(*text == '.'){
        text++;
        fraction = 0.1;
        while(*text){
            if(*text < '0' || *text > '9') break;
            value += fraction * (*text - '0');
            fraction /= 10.0;
            text++;
            has_fraction = true;
        }
    }

    bool exponent_sign = false;
    if(*text == 'e' || *text == 'E'){
        text++;
        if(!text[0]) return false;
        if(*text == '-'){
            exponent_sign = true;
            text++;
        }else if(*text == '+'){
            text++;
        }
        if(!text[0]) return false;
        while(*text){
            if(*text < '0' || *text > '9') break;
            exponent = 10.0*exponent + (*text - '0');
            text++;
        }
    }
    if(text[0]) return false;
    if(!has_integer && !has_fraction) return false;

    if(exponent_sign)   exponent *= -1.0;
    if(exponent != 0.0) value    *= pow(10.0, exponent);
    if(sign)            value    *= -1.0;

    result = value;
    return true;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::clear()
{
    string = "";
    number = 0;

    for(auto& [key, value]: objects) delete value;
    objects.clear();

    for(auto& item: items) delete item;
    items.clear();

    type = Type::Null;
}
//--------------------------------------------------------------------------

template<class Derived> template<class Other>
void DataTree<Derived>::operator=(const DataTree<Other>& value)
{
    if((void*)&value == (void*)this) return;

    clear();
    type = (Type)value.type;

    switch(type){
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
            for(auto& [key, object]: value.objects){
                Derived* child = new Derived;
                *child = *object;
                objects[key] = child;
            }
            break;

        case Type::Array:
            for(auto& item: value.items){
                Derived* child = new Derived;
                *child = *item;
                items.push_back(child);
            }
            break;

        default:
            break;
    }
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::operator=(const char* value)
{
    clear();
    type   = Type::String;
    string = value;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::operator=(int value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::operator=(unsigned value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::operator=(double value)
{
    clear();
    type   = Type::Number;
    number = value;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::operator=(bool value)
{
    clear();
    if(value) type = Type::True;
    else      type = Type::False;
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const Derived& value)
{
    if(value.type == Type::Object){
        for(auto& [name, object]: value.objects)
            add_or_update(name.c_str(), *(object));
    }else{
        *self() = value;
    }
    return self();
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, const Derived& value)
{
    type = Type::Object;

    Derived* existing = operator[](name);
    if(existing) return existing->add_or_update(value);

    Derived* object = new Derived(value);
    objects[name]   = object;

    return object;
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, const char* value)
{
    Derived temp(value); return add_or_update(name, temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, int value)
{
    Derived temp(value); return add_or_update(name, temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, unsigned value)
{
    Derived temp(value); return add_or_update(name, temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, double value)
{
    Derived temp(value); return add_or_update(name, temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name, bool value)
{
    Derived temp(value); return add_or_update(name, temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::add_or_update(const char* name)
{
    Derived* existing = operator[](name);
    if(existing) return existing;
    Derived  null;   return add_or_update(name, null);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::operator[] (const char* name)
{
    auto object = objects.find(name);
    if(object == objects.end()) return 0;
    return object->second;
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(const Derived& value)
{
    // if the array is empty, add any existing object as the first item in the array
    if(items.empty() && type != Type::Null && type != Type::Array){
        Derived* item = new Derived(*self());
        items.push_back(item);
    }
    type = Type::Array;

    Derived* item = new Derived(value);
    items.push_back(item);
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(const char* value)
{
    Derived temp(value); append(temp);
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(int value)
{
    Derived temp(value); append(temp);
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(unsigned value)
{
    Derived temp(value); append(temp);
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(double value)
{
    Derived temp(value); append(temp);
}
//--------------------------------------------------------------------------

template<class Derived>
void DataTree<Derived>::append(bool value)
{
    Derived temp(value); append(temp);
}
//--------------------------------------------------------------------------

template<class Derived>
Derived* DataTree<Derived>::operator[] (int index)
{
    if(index < 0 || (size_t)index >= items.size()) return 0;
    return items[index];
}
//------------------------------------------------------------------------------
