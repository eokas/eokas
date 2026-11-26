#include "./SchemaOptions.h"
#include "./InstanceKind.h"
#include "./SchemaValue.h"

namespace eokas::RoseAxion {

    namespace {

        String hexFromRoseOptionColor(u32_t value)
        {
            Color color(
                static_cast<float>(value & 0xff) / 255.0f,
                static_cast<float>((value >> 8) & 0xff) / 255.0f,
                static_cast<float>((value >> 16) & 0xff) / 255.0f,
                static_cast<float>((value >> 24) & 0xff) / 255.0f);
            return formatColor(color);
        }

    }

    String joinSelected(const std::vector<String>& labels)
    {
        String out = String::empty;
        for (const String& label : labels)
        {
            String piece = trimCopy(label);
            if (piece.isEmpty())
            {
                continue;
            }
            if (!out.isEmpty())
            {
                out = out + ", ";
            }
            out = out + piece;
        }
        return out;
    }

    std::vector<String> splitSelected(const String& text)
    {
        std::vector<String> out;
        size_t start = 0;
        while (start <= text.length())
        {
            size_t comma = text.find(',', start);
            if (comma == String::npos)
            {
                String piece = trimCopy(text.substr(start, text.length() - start));
                if (!piece.isEmpty())
                {
                    out.push_back(piece);
                }
                break;
            }
            String piece = trimCopy(text.substr(start, comma - start));
            if (!piece.isEmpty())
            {
                out.push_back(piece);
            }
            start = comma + 1;
        }
        return out;
    }

    bool selectedContains(const std::vector<String>& labels, const String& label)
    {
        for (const String& item : labels)
        {
            if (item == label)
            {
                return true;
            }
        }
        return false;
    }

    RoseSchema* optionsSchemaFor(RoseSchema* storage)
    {
        if (isOptionsSchemaKind(storage))
        {
            return storage;
        }
        if (isMultiOptionsListSchema(storage))
        {
            return storage->getElementSchema();
        }
        return nullptr;
    }

    std::vector<SchemaOption> schemaOptionsFrom(RoseSchema* schema)
    {
        std::vector<SchemaOption> out;
        if (!isOptionsSchemaKind(schema))
        {
            return out;
        }
        u32_t count = schema->getOptionCount();
        for (u32_t index = 0; index < count; ++index)
        {
            RoseSchema::Option* option = schema->getOption(index);
            if (option == nullptr)
            {
                continue;
            }
            SchemaOption item;
            item.name = option->name;
            item.label = option->name;
            item.color = hexFromRoseOptionColor(option->color);
            out.push_back(item);
        }
        return out;
    }

}