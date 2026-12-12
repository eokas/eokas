#pragma once
#include "./Header.h"

namespace eokas {

#define _ascii_in_range(c, a, b)        ((c) >= (a) && (c) <= (b))
#define _ascii_is_ascii(c)                _ascii_in_range(c, 0x00, 0x7F)
#define _ascii_is_control(c)            (_ascii_in_range(c, 0x01, 0x1F) || (c) == 0x7F)
#define _ascii_is_space(c)                ((c) == 0x20)
#define _ascii_is_number(c)                _ascii_in_range(c, 0x30, 0x39)
#define _ascii_is_upper(c)                _ascii_in_range(c, 0x41, 0x5A)
#define _ascii_is_lower(c)                _ascii_in_range(c, 0x61, 0x7A)
#define _ascii_is_punct(c)                (\
                                        _ascii_in_range(c, 0x21, 0x2F) || \
                                        _ascii_in_range(c, 0x3A, 0x40) || \
                                        _ascii_in_range(c, 0x5B, 0x60) || \
                                        _ascii_in_range(c, 0x7B, 0x7E) \
                                        )
#define _ascii_is_alpha(c)                (_ascii_is_upper(c) || _ascii_is_lower(c))
#define _ascii_is_alpha_number(c)        (_ascii_is_alpha(c) || _ascii_is_number(c))
#define _ascii_is_hex(c)                (_ascii_is_number(c) || _ascii_in_range(c, 'A', 'F') || _ascii_in_range(c, 'a', 'f'))
#define _ascii_is_alpha_(c)                (_ascii_is_alpha(c) || (c) == '_')
#define _ascii_is_alpha_number_(c)        (_ascii_is_alpha_number(c) || (c) == '_')
    
    struct Ascii {
        char value;
        
        Ascii(char c)
            : value(c) {
        }
        
        Ascii& operator=(char c) {
            this->value = c;
            return *this;
        }
        
        operator char() {
            return this->value;
        }
        
        inline bool inRange(char a, char b) {
            return _ascii_in_range(this->value, a, b);
        }
        
        inline bool isAscii() {
            return _ascii_is_ascii(this->value);
        }
        
        inline bool isControl() {
            return _ascii_is_control(this->value);
        }
        
        inline bool isSpace() {
            return _ascii_is_space(this->value);
        }
        
        inline bool isNumber() {
            return _ascii_is_number(this->value);
        }
        
        inline bool isUpper() {
            return _ascii_is_upper(this->value);
        }
        
        inline bool isLower() {
            return _ascii_is_lower(this->value);
        }
        
        inline bool isPunct() {
            return _ascii_is_punct(this->value);
        }
        
        inline bool isAlpha() {
            return _ascii_is_alpha(this->value);
        }
        
        inline bool isHex() {
            return _ascii_is_hex(this->value);
        }
        
        inline bool isAlphaNumber() {
            return _ascii_is_alpha_number(this->value);
        }
        
        inline bool isAlpha_() {
            return _ascii_is_alpha_(this->value);
        }
        
        inline bool isAlphaNumber_() {
            return _ascii_is_alpha_number_(this->value);
        }
    };
    
}
