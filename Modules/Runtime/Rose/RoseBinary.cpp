#include "./RoseBinary.h"
#include "./RoseLibrary.h"
#include "./RoseSchema.h"
#include "./RoseValue.h"
#include "Base/Stream.h"

#include <vector>

namespace eokas
{
    bool RoseBinaryParser::parse(RoseLibrary& library, BinaryStream& stream)
    {
        static const String MAGIC = "ROSE";

        if (!stream.isOpen())
        {
            return false;
        }

        String magic{};
        if (!stream.read(magic))
            return false;
        i32_t fileVersion = 0;
        if (!stream.read(fileVersion))
            return false;
        if (magic != MAGIC || fileVersion != RoseLibrary::version)
            return false;

        u32_t schemaCount = 0;
        if (!stream.read(schemaCount)) return false;

        struct PendingListElement
        {
            RoseSchema *schema;
            u32_t elementSchemaIndex;
        };
        struct PendingStructMember
        {
            RoseSchema *owner;
            String name;
            u32_t schemaIndex;
        };
        std::vector<PendingListElement> pendingLists;
        std::vector<PendingStructMember> pendingMembers;
        pendingLists.reserve(schemaCount);
        pendingMembers.reserve(schemaCount * 2);

        RoseSchemaHeap& schemaHeap = library.mSchemaHeap;
        RoseValueHeap& valueHeap = library.mValueHeap;
        auto& root = library.mRoot;

        for (u32_t schemaIndex = 0; schemaIndex < schemaCount; schemaIndex++)
        {
            RoseSchemaKind type;
            if (!stream.read(type)) return false;
            String name;
            if (!stream.read(name)) return false;

            RoseSchema *schema = schemaHeap.add(type, name);
            if (schema == nullptr)
            {
                schema = schemaHeap.get(name);
            }
            if (schema == nullptr)
            {
                return false;
            }

            if (type == RoseSchemaKind::List)
            {
                u32_t elementSchemaIndex = -1;
                if (!stream.read(elementSchemaIndex)) return false;
                pendingLists.push_back({schema, elementSchemaIndex});
            }
            else if (type == RoseSchemaKind::Struct)
            {
                u32_t memberCount = 0;
                if (!stream.read(memberCount)) return false;
                for (u32_t memberIndex = 0; memberIndex < memberCount; memberIndex++)
                {
                    String memberName;
                    u32_t memberSchemaIndex = -1;
                    if (!stream.read(memberName)) return false;
                    if (!stream.read(memberSchemaIndex)) return false;
                    pendingMembers.push_back({schema, memberName, memberSchemaIndex});
                }
            }
            else if (type == RoseSchemaKind::Options)
            {
                u32_t optionCount = 0;
                if (!stream.read(optionCount)) return false;
                for (u32_t optionIndex = 0; optionIndex < optionCount; optionIndex++)
                {
                    String optionName;
                    u32_t color = 0;
                    if (!stream.read(optionName)) return false;
                    if (!stream.read(color)) return false;
                    if (!schema->addOption(optionName, color))
                        return false;
                }
            }
        }

        for (const PendingListElement &entry : pendingLists)
        {
            RoseSchema *elementSchema = schemaHeap.get(entry.elementSchemaIndex);
            if (elementSchema == nullptr)
            {
                return false;
            }
            entry.schema->setElementSchema(elementSchema);
        }
        for (const PendingStructMember &member : pendingMembers)
        {
            RoseSchema *memberSchema = schemaHeap.get(member.schemaIndex);
            if (memberSchema == nullptr)
            {
                return false;
            }
            if (!member.owner->addMember(member.name, memberSchema))
            {
                return false;
            }
        }

        auto readValue = [&schemaHeap](BinaryStream &s, RoseValue &value)-> bool
        {
            u32_t schemaIndex = -1;
            u64_t valueU64 = 0;
            if (!s.read(schemaIndex)) return false;
            if (!s.read(valueU64)) return false;
            value.schema = schemaHeap.get(schemaIndex);
            value.value.u64 = valueU64;
            return true;
        };

        auto readValueList = [&readValue](BinaryStream &s, auto &list)-> bool
        {
            u32_t count = -1;
            if (!s.read(count)) return false;
            for (u32_t index = 0; index < count; index++)
            {
                RoseValue &value = list.emplace_back();
                if (!readValue(s, value))
                    return false;
            }
            return true;
        };

        auto readValueMap = [&readValue](BinaryStream &s, std::map<String, RoseValue> &map)-> bool
        {
            u32_t count = -1;
            if (!s.read(count)) return false;
            for (u32_t index = 0; index < count; index++)
            {
                String name;
                if (!s.read(name)) return false;
                RoseValue &value = map[name];
                if (!readValue(s, value)) return false;
            }
            return true;
        };

        if (!readValueList(stream, valueHeap.values))
        {
            return false;
        }

        u32_t listCount = 0;
        if (!stream.read(listCount)) return false;
        for (u32_t index = 0; index < listCount; index++)
        {
            RoseList &list = valueHeap.lists.emplace_back();
            if (!readValueList(stream, list.elements)) return false;
        }

        u32_t objectCount = 0;
        if (!stream.read(objectCount)) return false;
        for (u32_t index = 0; index < objectCount; index++)
        {
            RoseObject &obj = valueHeap.objects.emplace_back();
            if (!readValueMap(stream, obj.members)) return false;
        }

        u32_t stringCount = 0;
        if (!stream.read(stringCount)) return false;
        for (u32_t index = 0; index < stringCount; index++)
        {
            String &str = valueHeap.strings.emplace_back();
            if (!stream.read(str)) return false;
        }

        u32_t rootCount = 0;
        if (!stream.read(rootCount)) return false;
        for (u32_t index = 0; index < rootCount; index++)
        {
            String name;
            if (!stream.read(name)) return false;
            u32_t valueIndex = -1;
            if (!stream.read(valueIndex)) return false;
            root[name] = &valueHeap.values.at(valueIndex);
        }

        return true;
    }

    bool RoseBinaryGenerator::generate(const RoseLibrary& library, BinaryStream& stream)
    {
        static const String MAGIC_TOKEN = "ROSE";

        if (!stream.isOpen())
        {
            return false;
        }

        const RoseSchemaHeap& schemaHeap = library.mSchemaHeap;
        const RoseValueHeap& valueHeap = library.mValueHeap;
        const auto& root = library.mRoot;

        stream.write(MAGIC_TOKEN);
        stream.write(RoseLibrary::version);

        stream.write(schemaHeap.count());
        for (u32_t index = 0; index < schemaHeap.count(); index++)
        {
            RoseSchema *schema = schemaHeap.get(index);

            RoseSchemaKind type = schema->kind();
            stream.write(type);

            const String &name = schema->name();
            stream.write(name);

            if (type == RoseSchemaKind::List)
            {
                RoseSchema *elementSchema = schema->getElementSchema();
                stream.write(schemaHeap.indexOf(elementSchema->name()));
            } else if (type == RoseSchemaKind::Struct)
            {
                u32_t memberCount = schema->getMemberCount();
                stream.write(memberCount);
                for (u32_t memberIndex = 0; memberIndex < memberCount; memberIndex++)
                {
                    auto *member = schema->getMember(memberIndex);
                    stream.write(member->name);
                    stream.write(schemaHeap.indexOf(member->schema->name()));
                }
            }
            else if (type == RoseSchemaKind::Options)
            {
                u32_t optionCount = schema->getOptionCount();
                stream.write(optionCount);
                for (u32_t i = 0; i < optionCount; ++i)
                {
                    RoseSchema::Option* option = schema->getOption(i);
                    stream.write(option->name);
                    stream.write(option->color);
                }
            }
        }

        auto saveValueList = [&schemaHeap](BinaryStream &s, const auto &list)
        {
            s.write(u32_t(list.size()));
            for (const auto &value: list)
            {
                s.write(schemaHeap.indexOf(value.schema->name()));
                s.write(value.value.u64);
            }
        };
        auto saveValueMap = [&schemaHeap](BinaryStream &s, const std::map<String, RoseValue> &map)
        {
            s.write(u32_t(map.size()));
            for (auto &pair: map)
            {
                s.write(pair.first);
                s.write(schemaHeap.indexOf(pair.second.schema->name()));
                s.write(pair.second.value.u64);
            }
        };

        saveValueList(stream, valueHeap.values);

        stream.write(u32_t(valueHeap.lists.size()));
        for (const RoseList &list: valueHeap.lists)
        {
            saveValueList(stream, list.elements);
        }

        stream.write(u32_t(valueHeap.objects.size()));
        for (const RoseObject &obj: valueHeap.objects)
        {
            saveValueMap(stream, obj.members);
        }

        stream.write(u32_t(valueHeap.strings.size()));
        for (const String &str: valueHeap.strings)
        {
            stream.write(str);
        }

        stream.write(u32_t(root.size()));
        for (auto &pair: root)
        {
            stream.write(pair.first);
            stream.write(valueHeap.indexOf(pair.second));
        }

        return true;
    }
}