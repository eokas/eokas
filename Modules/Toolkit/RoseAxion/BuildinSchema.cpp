#include "./BuildinSchema.h"

namespace eokas::RoseAxion {

    namespace {

        const BuildinSchema kBuildinSchemas[] = {
            { RoseSchemaType::Int, "Int" },
            { RoseSchemaType::Float, "Float" },
            { RoseSchemaType::Bool, "Bool" },
            { RoseSchemaType::String, "String" },
            { RoseSchemaType::String, "Date" },
            { RoseSchemaType::String, "Time" },
            { RoseSchemaType::String, "DateTime" },
            { RoseSchemaType::String, "URL" },
            { RoseSchemaType::String, "Email" },
            { RoseSchemaType::String, "Color" },
            { RoseSchemaType::String, "FilePath" },
            { RoseSchemaType::String, "FolderPath" },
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

    RoseSchemaType buildinSchemaType(u32_t index)
    {
        if (index >= kBuildinSchemaCount)
        {
            return RoseSchemaType::None;
        }
        return kBuildinSchemas[index].type;
    }

    bool ensureBuildinSchemas(RoseLibrary& library)
    {
        for (u32_t i = 0; i < kBuildinSchemaCount; ++i)
        {
            const BuildinSchema& item = kBuildinSchemas[i];
            RoseSchema* schema = library.getSchema(item.name);
            if (schema == nullptr)
            {
                schema = library.addSchema(item.type, String(item.name));
            }
            if (schema == nullptr || schema->type() != item.type)
            {
                return false;
            }
        }
        return true;
    }

}
