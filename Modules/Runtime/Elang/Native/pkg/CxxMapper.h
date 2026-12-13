#ifndef _EOKAS_ELANG_CXX_MAPPER_H_
#define _EOKAS_ELANG_CXX_MAPPER_H_

#include "Base/String.h"

namespace eokas
{
    class SemaProgram;
    class SemaModule;

    class CxxMapper
    {
    public:
        bool bindFile(
            SemaProgram* program,
            const String& modulePath,
            const String& headerPath,
            String& error);

        bool bindSource(
            SemaProgram* program,
            const String& modulePath,
            const String& source,
            String& error);
    };
}

#endif //_EOKAS_ELANG_CXX_MAPPER_H_
