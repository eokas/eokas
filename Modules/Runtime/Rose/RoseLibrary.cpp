#include "./RoseLibrary.h"
#include "./RoseSchema.h"
#include "./RoseValue.h"

#include <vector>

namespace eokas
{
    RoseLibrary::RoseLibrary(const String &name)
        : mName(name)
          , mSchemaHeap()
          , mValueHeap(mSchemaHeap)
          , mRoot() {}

    RoseLibrary::~RoseLibrary()
    {
        mRoot.clear();
    }

    bool RoseLibrary::load(const String &filePath)
    {
        FileStream file = File::open(filePath, "rb");
        if (!file.isOpen())
        {
            return false;
        }

        BinaryStream stream(file);
        return this->load(stream);
    }

    bool RoseLibrary::save(const String &filePath)
    {
        FileStream file = File::open(filePath, "wb");
        if (!file.isOpen())
        {
            return false;
        }

        BinaryStream stream(file);
        return this->save(stream);
    }

    bool RoseLibrary::load(BinaryStream &stream)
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

        for (u32_t schemaIndex = 0; schemaIndex < schemaCount; schemaIndex++)
        {
            RoseSchemaType type;
            if (!stream.read(type)) return false;
            String name;
            if (!stream.read(name)) return false;

            RoseSchema *schema = mSchemaHeap.add(type, name);
            if (schema == nullptr)
            {
                schema = mSchemaHeap.get(name);
            }
            if (schema == nullptr)
            {
                return false;
            }

            if (type == RoseSchemaType::List)
            {
                u32_t elementSchemaIndex = -1;
                if (!stream.read(elementSchemaIndex)) return false;
                pendingLists.push_back({schema, elementSchemaIndex});
            } 
            else if (type == RoseSchemaType::Struct)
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
            else if (type == RoseSchemaType::Options)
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
            RoseSchema *elementSchema = mSchemaHeap.get(entry.elementSchemaIndex);
            if (elementSchema == nullptr)
            {
                return false;
            }
            entry.schema->setElementSchema(elementSchema);
        }
        for (const PendingStructMember &member : pendingMembers)
        {
            RoseSchema *memberSchema = mSchemaHeap.get(member.schemaIndex);
            if (memberSchema == nullptr)
            {
                return false;
            }
            if (!member.owner->addMember(member.name, memberSchema))
            {
                return false;
            }
        }

        auto readValue = [this](BinaryStream &stream, RoseValue &value)-> bool
        {
            u32_t schemaIndex = -1;
            u64_t valueU64 = 0;
            if (!stream.read(schemaIndex)) return false;
            if (!stream.read(valueU64)) return false;
            value.schema = mSchemaHeap.get(schemaIndex);
            value.value.u64 = valueU64;
            return true;
        };

        auto readValueList = [this, &readValue](BinaryStream &stream, auto &list)-> bool
        {
            u32_t count = -1;
            if (!stream.read(count)) return false;
            for (u32_t index = 0; index < count; index++)
            {
                RoseValue &value = list.emplace_back();
                if (!readValue(stream, value))
                    return false;
            }
            return true;
        };

        auto readValueMap = [this, &readValue](BinaryStream &stream, std::map<String, RoseValue> &map)-> bool
        {
            u32_t count = -1;
            if (!stream.read(count)) return false;
            for (u32_t index = 0; index < count; index++)
            {
                String name;
                if (!stream.read(name)) return false;
                RoseValue &value = map[name];
                if (!readValue(stream, value)) return false;
            }
            return true;
        };

        if (!readValueList(stream, mValueHeap.values))
        {
            return false;
        }

        u32_t listCount = 0;
        if (!stream.read(listCount)) return false;
        for (u32_t index = 0; index < listCount; index++)
        {
            RoseList &list = mValueHeap.lists.emplace_back();
            if (!readValueList(stream, list.elements)) return false;
        }

        u32_t objectCount = 0;
        if (!stream.read(objectCount)) return false;
        for (u32_t index = 0; index < objectCount; index++)
        {
            RoseObject &obj = mValueHeap.objects.emplace_back();
            if (!readValueMap(stream, obj.members)) return false;
        }

        u32_t stringCount = 0;
        if (!stream.read(stringCount)) return false;
        for (u32_t index = 0; index < stringCount; index++)
        {
            String &str = mValueHeap.strings.emplace_back();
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
            mRoot[name] = &mValueHeap.values.at(valueIndex);
        }

        return true;
    }

    bool RoseLibrary::save(BinaryStream &stream)
    {
        static const String MAGIC_TOKEN = "ROSE";

        if (!stream.isOpen())
        {
            return false;
        }

        stream.write(MAGIC_TOKEN);
        stream.write(RoseLibrary::version);

        stream.write(mSchemaHeap.count());
        for (u32_t index = 0; index < mSchemaHeap.count(); index++)
        {
            RoseSchema *schema = mSchemaHeap.get(index);

            RoseSchemaType type = schema->type();
            stream.write(type);

            const String &name = schema->name();
            stream.write(name);

            if (type == RoseSchemaType::List)
            {
                RoseSchema *elementSchema = schema->getElementSchema();
                stream.write(mSchemaHeap.indexOf(elementSchema->name()));
            } else if (type == RoseSchemaType::Struct)
            {
                u32_t memberCount = schema->getMemberCount();
                stream.write(memberCount);
                for (u32_t memberIndex = 0; memberIndex < memberCount; memberIndex++)
                {
                    auto *member = schema->getMember(memberIndex);
                    stream.write(member->name);
                    stream.write(mSchemaHeap.indexOf(member->schema->name()));
                }
            }
            else if (type == RoseSchemaType::Options)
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

        auto saveValueList = [this](BinaryStream &stream, const auto &list)
        {
            stream.write(u32_t(list.size()));
            for (const auto &value: list)
            {
                stream.write(mSchemaHeap.indexOf(value.schema->name()));
                stream.write(value.value.u64);
            }
        };
        auto saveValueMap = [this](BinaryStream &stream, const std::map<String, RoseValue> &map)
        {
            stream.write(u32_t(map.size()));
            for (auto &pair: map)
            {
                stream.write(pair.first);
                stream.write(mSchemaHeap.indexOf(pair.second.schema->name()));
                stream.write(pair.second.value.u64);
            }
        };

        saveValueList(stream, mValueHeap.values);

        stream.write(u32_t(mValueHeap.lists.size()));
        for (RoseList &list: mValueHeap.lists)
        {
            saveValueList(stream, list.elements);
        }

        stream.write(u32_t(mValueHeap.objects.size()));
        for (RoseObject &obj: mValueHeap.objects)
        {
            saveValueMap(stream, obj.members);
        }

        stream.write(u32_t(mValueHeap.strings.size()));
        for (const String &str: mValueHeap.strings)
        {
            stream.write(str);
        }

        stream.write(u32_t(mRoot.size()));
        for (auto &pair: mRoot)
        {
            stream.write(pair.first);
            stream.write(mValueHeap.indexOf(pair.second));
        }

        return true;
    }

    RoseSchema *RoseLibrary::addSchema(RoseSchemaType type, const String &name)
    {
        return mSchemaHeap.add(type, name);
    }

    RoseSchema *RoseLibrary::getSchema(const String &name) const
    {
        return mSchemaHeap.get(name);
    }

    RoseSchema *RoseLibrary::getSchema(u32_t index) const
    {
        return mSchemaHeap.get(index);
    }

    u32_t RoseLibrary::getSchemaCount() const
    {
        return mSchemaHeap.count();
    }

    u32_t RoseLibrary::getSchemaIndex(const String &name) const
    {
        return mSchemaHeap.indexOf(name);
    }

    bool RoseLibrary::renameSchema(const String &from, const String &to)
    {
        return mSchemaHeap.rename(from, to);
    }

    bool RoseLibrary::removeSchema(const String &name)
    {
        return mSchemaHeap.remove(name);
    }

    bool RoseLibrary::hasValueDependOnSchema(const RoseSchema *schema) const
    {
        if (schema == nullptr)
        {
            return false;
        }
        for (const RoseValue &value : mValueHeap.values)
        {
            if (mValueHeap.doesValueDependOnSchema(&value, schema))
            {
                return true;
            }
        }
        return false;
    }

    void RoseLibrary::getRootNames(std::vector<String> &names) const
    {
        for (auto &pair: mRoot)
        {
            names.push_back(pair.first);
        }
    }

    bool RoseLibrary::removeRoot(const String& name)
    {
        return mRoot.erase(name) > 0;
    }

    bool RoseLibrary::renameRoot(const String& from, const String& to)
    {
        if (from == to || to.isEmpty())
        {
            return false;
        }
        auto iter = mRoot.find(from);
        if (iter == mRoot.end() || mRoot.find(to) != mRoot.end())
        {
            return false;
        }
        RoseValue* val = iter->second;
        mRoot.erase(iter);
        mRoot[to] = val;
        return true;
    }

    RoseValue *RoseLibrary::make(RoseSchema *schema)
    {
        return mValueHeap.make(schema);
    }

    RoseValue *RoseLibrary::make(i32_t val)
    {
        return mValueHeap.make(val);
    }

    RoseValue *RoseLibrary::make(i64_t val)
    {
        return mValueHeap.make(val);
    }

    RoseValue *RoseLibrary::make(f64_t val)
    {
        return mValueHeap.make(val);
    }

    RoseValue *RoseLibrary::make(bool val)
    {
        return mValueHeap.make(val);
    }

    RoseValue *RoseLibrary::make(const String &val)
    {
        return mValueHeap.make(val);
    }

    bool RoseLibrary::get(RoseValue *ptr, i32_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *ptr, i64_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *ptr, f64_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *ptr, bool &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *ptr, String &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *ptr, i32_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *ptr, i64_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *ptr, f64_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *ptr, bool val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *ptr, const String &val)
    {
        return mValueHeap.set(ptr, val);
    }

    RoseValue *RoseLibrary::get(const String &name)
    {
        auto iter = mRoot.find(name);
        if (iter == mRoot.end())
            return nullptr;
        return iter->second;
    }

    bool RoseLibrary::get(const String &name, i32_t &val)
    {
        RoseValue *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(const String &name, i64_t &val)
    {
        RoseValue *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(const String &name, f64_t &val)
    {
        RoseValue *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(const String &name, bool &val)
    {
        RoseValue *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(const String &name, String &val)
    {
        RoseValue *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    void RoseLibrary::set(const String &name, RoseValue *val)
    {
        mRoot[name] = val;
    }

    void RoseLibrary::set(const String &name, i32_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void RoseLibrary::set(const String &name, i64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void RoseLibrary::set(const String &name, f64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void RoseLibrary::set(const String &name, bool val)
    {
        RoseValue *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void RoseLibrary::set(const String &name, const String &val)
    {
        RoseValue *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    u32_t RoseLibrary::count(RoseValue *list)
    {
        return mValueHeap.count(list);
    }

    RoseValue *RoseLibrary::get(RoseValue *list, u32_t index)
    {
        return mValueHeap.get(list, index);
    }

    bool RoseLibrary::get(RoseValue *list, u32_t index, i32_t &val)
    {
        RoseValue *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *list, u32_t index, i64_t &val)
    {
        RoseValue *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *list, u32_t index, f64_t &val)
    {
        RoseValue *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *list, u32_t index, bool &val)
    {
        RoseValue *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *list, u32_t index, String &val)
    {
        RoseValue *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, RoseValue *val)
    {
        return mValueHeap.set(list, index, val);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, i32_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, i64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, f64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, bool val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool RoseLibrary::set(RoseValue *list, u32_t index, const String &val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool RoseLibrary::insert(RoseValue *list, u32_t index, RoseValue *val)
    {
        return mValueHeap.insert(list, index, val);
    }

    bool RoseLibrary::remove(RoseValue *list, u32_t index)
    {
        return mValueHeap.remove(list, index);
    }

    bool RoseLibrary::push(RoseValue *list, RoseValue *val)
    {
        return mValueHeap.push(list, val);
    }

    bool RoseLibrary::push(RoseValue *list, i32_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool RoseLibrary::push(RoseValue *list, i64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool RoseLibrary::push(RoseValue *list, f64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool RoseLibrary::push(RoseValue *list, bool val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool RoseLibrary::push(RoseValue *list, const String &val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool RoseLibrary::pop(RoseValue *list, RoseValue *val)
    {
        return mValueHeap.pop(list, val);
    }

    bool RoseLibrary::pop(RoseValue *list, i32_t &val)
    {
        RoseValue ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool RoseLibrary::pop(RoseValue *list, i64_t &val)
    {
        RoseValue ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool RoseLibrary::pop(RoseValue *list, f64_t &val)
    {
        RoseValue ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool RoseLibrary::pop(RoseValue *list, bool &val)
    {
        RoseValue ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool RoseLibrary::pop(RoseValue *list, String &val)
    {
        RoseValue ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool RoseLibrary::clear(RoseValue *list)
    {
        return mValueHeap.clear(list);
    }

    RoseValue *RoseLibrary::get(RoseValue *object, const String &field)
    {
        return mValueHeap.get(object, field);
    }

    bool RoseLibrary::get(RoseValue *object, const String &field, i32_t &val)
    {
        RoseValue *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *object, const String &field, i64_t &val)
    {
        RoseValue *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *object, const String &field, f64_t &val)
    {
        RoseValue *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *object, const String &field, bool &val)
    {
        RoseValue *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::get(RoseValue *object, const String &field, String &val)
    {
        RoseValue *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, RoseValue *val)
    {
        return mValueHeap.set(object, field, val);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, i32_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, i64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, f64_t val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, bool val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool RoseLibrary::set(RoseValue *object, const String &field, const String &val)
    {
        RoseValue *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }
}
