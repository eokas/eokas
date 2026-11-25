#include "./InstanceKind.h"
#include "./FieldTypes.h"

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
        FieldKind kind = fieldKindFromSchemaName(schema->name());
        switch (kind)
        {
        case FieldKind::Url:
            return RoseInstanceKind::Url;
        case FieldKind::Email:
            return RoseInstanceKind::Email;
        case FieldKind::Date:
        case FieldKind::Time:
        case FieldKind::DateTime:
            return RoseInstanceKind::DateTime;
        case FieldKind::Color:
            return RoseInstanceKind::Color;
        case FieldKind::FilePath:
            return RoseInstanceKind::FilePath;
        case FieldKind::FolderPath:
            return RoseInstanceKind::FolderPath;
        case FieldKind::Integer:
            return RoseInstanceKind::Int;
        case FieldKind::Float:
            return RoseInstanceKind::Float;
        case FieldKind::Boolean:
            return RoseInstanceKind::Boolean;
        default:
            return RoseInstanceKind::Text;
        }
    }

}