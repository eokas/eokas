#include "./BuildinSchema.h"

namespace eokas::RoseAxion {

    namespace {

        const BuildinSchema kBuildinSchemas[] = {
            { RoseSchemaKind::Int, "Int" },
            { RoseSchemaKind::Float, "Float" },
            { RoseSchemaKind::Bool, "Bool" },
            { RoseSchemaKind::String, "String" },
            { RoseSchemaKind::String, "Date" },
            { RoseSchemaKind::String, "Time" },
            { RoseSchemaKind::String, "DateTime" },
            { RoseSchemaKind::String, "URL" },
            { RoseSchemaKind::String, "Email" },
            { RoseSchemaKind::String, "Color" },
            { RoseSchemaKind::String, "FilePath" },
            { RoseSchemaKind::String, "FolderPath" },
        };

        const u32_t kBuildinSchemaCount = static_cast<u32_t>(sizeof(kBuildinSchemas) / sizeof(kBuildinSchemas[0]));

    }

    bool isBuildinSchema(const String& name)
    {
        for (u32_t i = 0; i < kBuildinSchemaCount; ++i)
        {
            if (name == kBuildinSchemas[i].name)
            {
                return true;
            }
        }
        return false;
    }

    u32_t buildinSchemaCount()
    {
        return kBuildinSchemaCount;
    }

    const char* buildinSchemaName(u32_t index)
    {
        if (index >= kBuildinSchemaCount)
        {
            return "";
        }
        return kBuildinSchemas[index].name;
    }

    RoseSchemaKind buildinSchemaKind(u32_t index)
    {
        if (index >= kBuildinSchemaCount)
        {
            return RoseSchemaKind::None;
        }
        return kBuildinSchemas[index].kind;
    }

    bool ensureBuildinSchemas(RoseLibrary& library)
    {
        for (u32_t i = 0; i < kBuildinSchemaCount; ++i)
        {
            const BuildinSchema& item = kBuildinSchemas[i];
            RoseSchema* schema = library.getSchema(item.name);
            if (schema == nullptr)
            {
                schema = library.addSchema(item.kind, String(item.name));
            }
            if (schema == nullptr || schema->kind() != item.kind)
            {
                return false;
            }
        }
        return true;
    }

}
