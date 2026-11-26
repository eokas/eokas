#include "./InstanceKind.h"
#include "./BuildinSchema.h"

namespace eokas::RoseAxion {

    bool isOptionsSchemaKind(const RoseSchema* schema)
    {
        return schema != nullptr && schema->is(RoseSchemaKind::Options);
    }

    bool isMultiOptionsListSchema(const RoseSchema* schema)
    {
        return schema != nullptr
            && schema->is(RoseSchemaKind::List)
            && isOptionsSchemaKind(schema->getElementSchema());
    }

    RoseInstanceKind classifyInstanceKind(const RoseSchema* schema)
    {
        if (schema == nullptr)
        {
            return RoseInstanceKind::Unsupported;
        }
        if (schema->is(RoseSchemaKind::Struct))
        {
            return RoseInstanceKind::Struct;
        }
        if (isMultiOptionsListSchema(schema))
        {
            return RoseInstanceKind::ListOptions;
        }
        if (schema->is(RoseSchemaKind::List))
        {
            return RoseInstanceKind::ListElement;
        }
        if (isOptionsSchemaKind(schema))
        {
            return RoseInstanceKind::Options;
        }
        if (schema->is(RoseSchemaKind::Int))
        {
            return RoseInstanceKind::Int;
        }
        if (schema->is(RoseSchemaKind::Float))
        {
            return RoseInstanceKind::Float;
        }
        if (schema->is(RoseSchemaKind::Bool))
        {
            return RoseInstanceKind::Boolean;
        }
        const String& name = schema->name();
        if (isUrlSchemaName(name))
        {
            return RoseInstanceKind::Url;
        }
        if (isEmailSchemaName(name))
        {
            return RoseInstanceKind::Email;
        }
        if (isTemporalSchemaName(name))
        {
            return RoseInstanceKind::DateTime;
        }
        if (isColorSchemaName(name))
        {
            return RoseInstanceKind::Color;
        }
        if (isFilePathSchemaName(name))
        {
            return RoseInstanceKind::FilePath;
        }
        if (isFolderPathSchemaName(name))
        {
            return RoseInstanceKind::FolderPath;
        }
        if (isJsonSchemaName(name))
        {
            return RoseInstanceKind::Json;
        }
        return RoseInstanceKind::Text;
    }

}