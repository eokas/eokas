#ifndef _EOKAS_ROSE_AXION_BUILDIN_SCHEMA_H_
#define _EOKAS_ROSE_AXION_BUILDIN_SCHEMA_H_

#include "./Header.h"

#include "Rose/RoseLibrary.h"

namespace eokas::RoseAxion {

    struct BuildinSchema
    {
        RoseSchemaType type;
        const char* name;
    };

    bool isBuildinSchema(const String& name);
    u32_t buildinSchemaCount();
    const char* buildinSchemaName(u32_t index);
    RoseSchemaType buildinSchemaType(u32_t index);
    bool ensureBuildinSchemas(RoseLibrary& library);

}

#endif
