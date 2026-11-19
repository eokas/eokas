#include "./InstanceKind.h"
#include "./FieldTypes.h"

namespace eokas::RoseAxion {

    bool isOptionsSchemaType(const RoseSchema* schema)
    {
        return schema != nullptr && schema->is(RoseSchemaType::Options);
    }

    bool isMultiOptionsListSchema(const RoseSchema* schema)
    {
        return schema != nullptr
            && schema->is(RoseSchemaType::List)
            && isOptionsSchemaType(schema->getElementSchema());
    }

    RoseInstanceKind classifyInstanceKind(const RoseSchema* schema)
    {
        if (schema == nullptr)
        {
            return RoseInstanceKind::Unsupported;
        }
        if (schema->is(RoseSchemaType::Struct))
        {
            return RoseInstanceKind::Struct;
        }
        if (isMultiOptionsListSchema(schema))
        {
            return RoseInstanceKind::ListOptions;
        }
        if (schema->is(RoseSchemaType::List))
        {
            return RoseInstanceKind::ListElement;
        }
        if (isOptionsSchemaType(schema))
        {
            return RoseInstanceKind::Options;
        }
        if (schema->is(RoseSchemaType::Int))
        {
            return RoseInstanceKind::Int;
        }
        if (schema->is(RoseSchemaType::Float))
        {
            return RoseInstanceKind::Float;
        }
        if (schema->is(RoseSchemaType::Bool))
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