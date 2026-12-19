#ifndef _EOKAS_SEMA_BUILTINS_H_
#define _EOKAS_SEMA_BUILTINS_H_

#include "SemaHeader.h"
#include "SemaType.h"
#include "SemaSymbol.h"

namespace eokas
{
    /**
     * Owns the shared kernel builtins that are implicitly visible to every
     * module: primitive type names, plus operator capability Schemas loaded
     * from the eokas.kernel package (Add, Sub, Equals, ...).
     *
     * Primitive types live in `SemaTypeRegistry`; this class injects the
     * primitive type names, bound kernel schema names, and other kernel
     * exports (structs, vals, funcs) into a module's root scope.
     */
    class SemaBuiltins
    {
    public:
        explicit SemaBuiltins(SemaTypeRegistry* registry);
        ~SemaBuiltins();

        // Registers exported schemas from the analyzed eokas.kernel module.
        // Schema type objects stay owned by that module.
        bool bindFromKernel(SemaModule* kernel, String& error);

        // Compiler-provided Heap factory/release. Called only when creating
        // the eokas.kernel SemaModule; writes make/drop into that module's exports.
        void installKernelHeapExports(SemaModule* kernel);

        // Injects builtin type names into the given module root scope.
        void inject(SemaModule* module);

        SemaTypeSchema* getSchema(const String& name) const;
        // Closes a kernel generic schema such as Equals / Compare with one type argument.
        SemaTypeSchema* closedSchema(const String& name, SemaType* arg);
        bool isKernelSchema(SemaTypeSchema* schema) const;

        // The names of the operator schemas, keyed by operator.
        static String binaryOpSchema(AstBinaryOper op);
        static String binaryOpMethod(AstBinaryOper op);
        static String unaryOpSchema(AstUnaryOper op);
        static String unaryOpMethod(AstUnaryOper op);

    private:
        SemaTypeRegistry* registry;
        SemaModule* kernelModule = nullptr;
        std::map<String, SemaTypeSchema*> schemas = {};
        std::map<String, SemaTypeSchema*> closedSchemas = {};
        std::vector<SemaTypeSymbol*> types = {};
    };
}

#endif //_EOKAS_SEMA_BUILTINS_H_
