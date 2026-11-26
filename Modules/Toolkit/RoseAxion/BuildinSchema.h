#ifndef _EOKAS_ROSE_AXION_BUILDIN_SCHEMA_H_
#define _EOKAS_ROSE_AXION_BUILDIN_SCHEMA_H_

#include "./Header.h"

#include "Rose/RoseLibrary.h"

namespace eokas::RoseAxion {

    // Simple scalar storage types (Int/Bool/Float/String-backed names).
    // Struct, List, and Options are user-defined and not builtin.
    struct BuildinSchema
    {
        RoseSchemaKind kind;
        const char* name;
        const char* label;
    };

    bool isBuildinSchema(const String& name);
    const char* buildinSchemaLabel(const String& name);
    u32_t buildinSchemaCount();
    const char* buildinSchemaName(u32_t index);
    RoseSchemaKind buildinSchemaKind(u32_t index);
    bool ensureBuildinSchemas(RoseLibrary& library);

    bool isDateSchemaName(const String& name);
    bool isTimeSchemaName(const String& name);
    bool isDateTimeSchemaName(const String& name);
    bool isTemporalSchemaName(const String& name);
    bool isPathSchemaName(const String& name);
    bool isFilePathSchemaName(const String& name);
    bool isFolderPathSchemaName(const String& name);
    bool isJsonSchemaName(const String& name);
    bool isColorSchemaName(const String& name);
    bool isUrlSchemaName(const String& name);
    bool isEmailSchemaName(const String& name);
    bool isIntSchemaName(const String& name);
    bool isFloatSchemaName(const String& name);
    bool isBoolSchemaName(const String& name);

    bool pickerEditorFor(const RoseSchema* storage);
    bool pickerEditorForSchemaName(const String& schemaName, const RoseSchema* storage);

}

#endif
