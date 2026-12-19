#ifndef _EOKAS_SEMA_SYMBOL_H_
#define _EOKAS_SEMA_SYMBOL_H_

#include "SemaHeader.h"

namespace eokas
{
    /**
     * A value symbol: a named binding to a value of a given type (variable,
     * constant, function, parameter, imported value, ...).
     */
    struct SemaValueSymbol
    {
        String name = "";
        SemaType* type = nullptr;
        bool mutability = false;     // true for `var`, false for `val`
        bool isParameter = false;
        bool compileTimeConstant = false;
        bool exported = false;
        bool isBuiltin = false;      // primitive / kernel schema injected into every module
        bool nativeImport = false;   // bound from a C++ package header
        bool externC = false;        // C ABI (`extern "C"`), not C++ mangling
        SemaFunc* func = nullptr;    // native or named function, when this symbol is a func
        AstNode* decl = nullptr;  // originating AST declaration (optional)
        SemaScope* scope = nullptr;
    };

    /**
     * A type symbol: a named binding to a type (struct / enum / schema / type
     * parameter / imported type).
     */
    struct SemaTypeSymbol
    {
        String name = "";
        SemaType* type = nullptr;
        bool exported = false;
        bool isBuiltin = false;
    };
}

#endif //_EOKAS_SEMA_SYMBOL_H_
