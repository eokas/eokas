#ifndef _EOKAS_ELANG_C_HEADER_BINDER_H_
#define _EOKAS_ELANG_C_HEADER_BINDER_H_

#include "Base/String.h"

namespace eokas
{
    class sema_program_t;
    class sema_module_t;

    class c_header_binder_t
    {
    public:
        bool bind_file(
            sema_program_t* program,
            const String& modulePath,
            const String& headerPath,
            String& error);

        bool bind_source(
            sema_program_t* program,
            const String& modulePath,
            const String& source,
            String& error);
    };
}

#endif //_EOKAS_ELANG_C_HEADER_BINDER_H_
