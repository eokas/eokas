#ifndef _EOKAS_SEMA_BUILTINS_H_
#define _EOKAS_SEMA_BUILTINS_H_

#include "SemaHeader.h"
#include "SemaType.h"
#include "SemaSymbol.h"

namespace eokas
{
    /**
     * Owns the shared kernel builtins that are implicitly visible to every
     * module: the operator capability Schemas (Add, Sub, Equals, ...).
     *
     * Primitive types live in `SemaTypeRegistry`; this class injects the
     * primitive type names plus the schema names into a module's root scope.
     */
    class SemaBuiltins
    {
    public:
        explicit SemaBuiltins(SemaTypeRegistry* registry);
        ~SemaBuiltins();

        // Injects builtin type names into the given module root scope.
        void inject(SemaModule* module);

        SemaTypeSchema* getSchema(const String& name) const;

        // The names of the operator schemas, keyed by operator.
        static String binaryOpSchema(AstBinaryOper op);
        static String binaryOpMethod(AstBinaryOper op);
        static String unaryOpSchema(AstUnaryOper op);
        static String unaryOpMethod(AstUnaryOper op);

    private:
        SemaTypeSchema* declareSchema(const String& name, const std::vector<String>& typeParams);

    private:
        SemaTypeRegistry* registry;
        std::map<String, SemaTypeSchema*> schemas = {};
        std::vector<SemaType*> ownedTypes = {};
        std::vector<SemaTypeSymbol*> types = {};
    };
}

#endif //_EOKAS_SEMA_BUILTINS_H_
