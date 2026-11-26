#include "./BuildinSchema.h"

namespace eokas::RoseAxion {

    namespace {

        const BuildinSchema kBuildinSchemas[] = {
            { RoseSchemaKind::Int, "Int", "Integer" },
            { RoseSchemaKind::Float, "Float", "Float" },
            { RoseSchemaKind::Bool, "Bool", "Boolean" },
            { RoseSchemaKind::String, "String", "Text" },
            { RoseSchemaKind::String, "Date", "Date" },
            { RoseSchemaKind::String, "Time", "Time" },
            { RoseSchemaKind::String, "DateTime", "DateTime" },
            { RoseSchemaKind::String, "URL", "URL" },
            { RoseSchemaKind::String, "Email", "Email" },
            { RoseSchemaKind::String, "Color", "Color" },
            { RoseSchemaKind::String, "FilePath", "FilePath" },
            { RoseSchemaKind::String, "FolderPath", "FolderPath" },
            { RoseSchemaKind::String, "Json", "Json" },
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

    const char* buildinSchemaLabel(const String& name)
    {
        for (u32_t i = 0; i < kBuildinSchemaCount; ++i)
        {
            if (name == kBuildinSchemas[i].name)
            {
                return kBuildinSchemas[i].label;
            }
        }
        return "Text";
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

    bool isDateSchemaName(const String& name) { return name == "Date"; }
    bool isTimeSchemaName(const String& name) { return name == "Time"; }
    bool isDateTimeSchemaName(const String& name) { return name == "DateTime"; }
    bool isTemporalSchemaName(const String& name)
    {
        return isDateSchemaName(name) || isTimeSchemaName(name) || isDateTimeSchemaName(name);
    }
    bool isFilePathSchemaName(const String& name) { return name == "FilePath"; }
    bool isFolderPathSchemaName(const String& name) { return name == "FolderPath"; }
    bool isPathSchemaName(const String& name)
    {
        return isFilePathSchemaName(name) || isFolderPathSchemaName(name);
    }
    bool isJsonSchemaName(const String& name) { return name == "Json"; }
    bool isColorSchemaName(const String& name) { return name == "Color"; }
    bool isUrlSchemaName(const String& name) { return name == "URL"; }
    bool isEmailSchemaName(const String& name) { return name == "Email"; }
    bool isIntSchemaName(const String& name) { return name == "Int"; }
    bool isFloatSchemaName(const String& name) { return name == "Float"; }
    bool isBoolSchemaName(const String& name) { return name == "Bool"; }

    bool pickerEditorFor(const RoseSchema* storage)
    {
        if (storage == nullptr)
        {
            return false;
        }
        if (storage->is(RoseSchemaKind::Bool))
        {
            return true;
        }
        const String& name = storage->name();
        return isColorSchemaName(name) || isTemporalSchemaName(name)
            || isPathSchemaName(name) || isJsonSchemaName(name);
    }

    bool pickerEditorForSchemaName(const String& schemaName, const RoseSchema* storage)
    {
        if (storage != nullptr && pickerEditorFor(storage))
        {
            return true;
        }
        return isBoolSchemaName(schemaName) || isColorSchemaName(schemaName)
            || isTemporalSchemaName(schemaName) || isPathSchemaName(schemaName)
            || isJsonSchemaName(schemaName);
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