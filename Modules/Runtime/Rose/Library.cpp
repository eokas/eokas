#include "./Library.h"
#include "./Schema.h"
#include "./Value.h"

#include <vector>

namespace eokas::rose
{
    Library::Library(const String &name)
        : mName(name)
          , mSchemaHeap()
          , mValueHeap(mSchemaHeap)
          , mRoot() {}

    Library::~Library()
    {
        mRoot.clear();
    }

    bool Library::load(const String &filePath)
    {
        FileStream file = File::open(filePath, "rb");
        if (!file.isOpen())
        {
            return false;
        }

        BinaryStream stream(file);
        return this->load(stream);
    }

    bool Library::save(const String &filePath)
    {
        FileStream file = File::open(filePath, "wb");
        if (!file.isOpen())
        {
            return false;
        }

        BinaryStream stream(file);
        return this->save(stream);
    }

    bool Library::load(BinaryStream &stream)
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
        if (magic != MAGIC || fileVersion != Library::version)
            return false;

        u32_t schemaCount = 0;
        if (!stream.read(schemaCount)) return false;

        struct PendingListElement
        {
            Schema *schema;
            u32_t elementSchemaIndex;
        };
        struct PendingStructMember
        {
            Schema *owner;
            String name;
            u32_t schemaIndex;
        };
        std::vector<PendingListElement> pendingLists;
        std::vector<PendingStructMember> pendingMembers;
        pendingLists.reserve(schemaCount);
        pendingMembers.reserve(schemaCount * 2);

        for (u32_t schemaIndex = 0; schemaIndex < schemaCount; schemaIndex++)
        {
            SchemaType type;
            if (!stream.read(type)) return false;
            String name;
            if (!stream.read(name)) return false;

            Schema *schema = mSchemaHeap.add(type, name);
            if (schema == nullptr)
            {
                schema = mSchemaHeap.get(name);
            }
            if (schema == nullptr)
            {
                return false;
            }

            if (type == SchemaType::List)
            {
                u32_t elementSchemaIndex = -1;
                if (!stream.read(elementSchemaIndex)) return false;
                pendingLists.push_back({schema, elementSchemaIndex});
            } 
            else if (type == SchemaType::Struct)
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
            else if (type == SchemaType::Options)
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
            Schema *elementSchema = mSchemaHeap.get(entry.elementSchemaIndex);
            if (elementSchema == nullptr)
            {
                return false;
            }
            entry.schema->setElementSchema(elementSchema);
        }
        for (const PendingStructMember &member : pendingMembers)
        {
            Schema *memberSchema = mSchemaHeap.get(member.schemaIndex);
            if (memberSchema == nullptr)
            {
                return false;
            }
            if (!member.owner->addMember(member.name, memberSchema))
            {
                return false;
            }
        }

        auto readValue = [this](BinaryStream &stream, Value &value)-> bool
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
                Value &value = list.emplace_back();
                if (!readValue(stream, value))
                    return false;
            }
            return true;
        };

        auto readValueMap = [this, &readValue](BinaryStream &stream, std::map<String, Value> &map)-> bool
        {
            u32_t count = -1;
            if (!stream.read(count)) return false;
            for (u32_t index = 0; index < count; index++)
            {
                String name;
                if (!stream.read(name)) return false;
                Value &value = map[name];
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
            List &list = mValueHeap.lists.emplace_back();
            if (!readValueList(stream, list.elements)) return false;
        }

        u32_t objectCount = 0;
        if (!stream.read(objectCount)) return false;
        for (u32_t index = 0; index < objectCount; index++)
        {
            Object &obj = mValueHeap.objects.emplace_back();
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

    bool Library::save(BinaryStream &stream)
    {
        static const String MAGIC_TOKEN = "ROSE";

        if (!stream.isOpen())
        {
            return false;
        }

        stream.write(MAGIC_TOKEN);
        stream.write(Library::version);

        stream.write(mSchemaHeap.count());
        for (u32_t index = 0; index < mSchemaHeap.count(); index++)
        {
            Schema *schema = mSchemaHeap.get(index);

            SchemaType type = schema->type();
            stream.write(type);

            const String &name = schema->name();
            stream.write(name);

            if (type == SchemaType::List)
            {
                Schema *elementSchema = schema->getElementSchema();
                stream.write(mSchemaHeap.indexOf(elementSchema->name()));
            } else if (type == SchemaType::Struct)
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
            else if (type == SchemaType::Options)
            {
                u32_t optionCount = schema->getOptionCount();
                stream.write(optionCount);
                for (u32_t i = 0; i < optionCount; ++i)
                {
                    Schema::Option* option = schema->getOption(i);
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
        auto saveValueMap = [this](BinaryStream &stream, const std::map<String, Value> &map)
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
        for (List &list: mValueHeap.lists)
        {
            saveValueList(stream, list.elements);
        }

        stream.write(u32_t(mValueHeap.objects.size()));
        for (Object &obj: mValueHeap.objects)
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

    Schema *Library::addSchema(SchemaType type, const String &name)
    {
        return mSchemaHeap.add(type, name);
    }

    Schema *Library::getSchema(const String &name) const
    {
        return mSchemaHeap.get(name);
    }

    Schema *Library::getSchema(u32_t index) const
    {
        return mSchemaHeap.get(index);
    }

    u32_t Library::getSchemaCount() const
    {
        return mSchemaHeap.count();
    }

    u32_t Library::getSchemaIndex(const String &name) const
    {
        return mSchemaHeap.indexOf(name);
    }

    bool Library::renameSchema(const String &from, const String &to)
    {
        return mSchemaHeap.rename(from, to);
    }

    bool Library::removeSchema(const String &name)
    {
        return mSchemaHeap.remove(name);
    }

    bool Library::hasValueDependOnSchema(const Schema *schema) const
    {
        if (schema == nullptr)
        {
            return false;
        }
        for (const Value &value : mValueHeap.values)
        {
            if (mValueHeap.doesValueDependOnSchema(&value, schema))
            {
                return true;
            }
        }
        return false;
    }

    void Library::getRootNames(std::vector<String> &names) const
    {
        for (auto &pair: mRoot)
        {
            names.push_back(pair.first);
        }
    }

    bool Library::removeRoot(const String& name)
    {
        return mRoot.erase(name) > 0;
    }

    bool Library::renameRoot(const String& from, const String& to)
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
        Value* val = iter->second;
        mRoot.erase(iter);
        mRoot[to] = val;
        return true;
    }

    Value *Library::make(Schema *schema)
    {
        return mValueHeap.make(schema);
    }

    Value *Library::make(i32_t val)
    {
        return mValueHeap.make(val);
    }

    Value *Library::make(i64_t val)
    {
        return mValueHeap.make(val);
    }

    Value *Library::make(f64_t val)
    {
        return mValueHeap.make(val);
    }

    Value *Library::make(bool val)
    {
        return mValueHeap.make(val);
    }

    Value *Library::make(const String &val)
    {
        return mValueHeap.make(val);
    }

    bool Library::get(Value *ptr, i32_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *ptr, i64_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *ptr, f64_t &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *ptr, bool &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *ptr, String &val)
    {
        return mValueHeap.get(ptr, val);
    }

    bool Library::set(Value *ptr, i32_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool Library::set(Value *ptr, i64_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool Library::set(Value *ptr, f64_t val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool Library::set(Value *ptr, bool val)
    {
        return mValueHeap.set(ptr, val);
    }

    bool Library::set(Value *ptr, const String &val)
    {
        return mValueHeap.set(ptr, val);
    }

    Value *Library::get(const String &name)
    {
        auto iter = mRoot.find(name);
        if (iter == mRoot.end())
            return nullptr;
        return iter->second;
    }

    bool Library::get(const String &name, i32_t &val)
    {
        Value *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(const String &name, i64_t &val)
    {
        Value *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(const String &name, f64_t &val)
    {
        Value *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(const String &name, bool &val)
    {
        Value *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(const String &name, String &val)
    {
        Value *ptr = this->get(name);
        return mValueHeap.get(ptr, val);
    }

    void Library::set(const String &name, Value *val)
    {
        mRoot[name] = val;
    }

    void Library::set(const String &name, i32_t val)
    {
        Value *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void Library::set(const String &name, i64_t val)
    {
        Value *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void Library::set(const String &name, f64_t val)
    {
        Value *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void Library::set(const String &name, bool val)
    {
        Value *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    void Library::set(const String &name, const String &val)
    {
        Value *value = mValueHeap.make(val);
        mRoot[name] = value;
    }

    u32_t Library::count(Value *list)
    {
        return mValueHeap.count(list);
    }

    Value *Library::get(Value *list, u32_t index)
    {
        return mValueHeap.get(list, index);
    }

    bool Library::get(Value *list, u32_t index, i32_t &val)
    {
        Value *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *list, u32_t index, i64_t &val)
    {
        Value *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *list, u32_t index, f64_t &val)
    {
        Value *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *list, u32_t index, bool &val)
    {
        Value *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *list, u32_t index, String &val)
    {
        Value *ptr = mValueHeap.get(list, index);
        return mValueHeap.get(ptr, val);
    }

    bool Library::set(Value *list, u32_t index, Value *val)
    {
        return mValueHeap.set(list, index, val);
    }

    bool Library::set(Value *list, u32_t index, i32_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool Library::set(Value *list, u32_t index, i64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool Library::set(Value *list, u32_t index, f64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool Library::set(Value *list, u32_t index, bool val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool Library::set(Value *list, u32_t index, const String &val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(list, index, value);
    }

    bool Library::insert(Value *list, u32_t index, Value *val)
    {
        return mValueHeap.insert(list, index, val);
    }

    bool Library::remove(Value *list, u32_t index)
    {
        return mValueHeap.remove(list, index);
    }

    bool Library::push(Value *list, Value *val)
    {
        return mValueHeap.push(list, val);
    }

    bool Library::push(Value *list, i32_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool Library::push(Value *list, i64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool Library::push(Value *list, f64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool Library::push(Value *list, bool val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool Library::push(Value *list, const String &val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.push(list, value);
    }

    bool Library::pop(Value *list, Value *val)
    {
        return mValueHeap.pop(list, val);
    }

    bool Library::pop(Value *list, i32_t &val)
    {
        Value ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool Library::pop(Value *list, i64_t &val)
    {
        Value ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool Library::pop(Value *list, f64_t &val)
    {
        Value ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool Library::pop(Value *list, bool &val)
    {
        Value ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool Library::pop(Value *list, String &val)
    {
        Value ptr{};
        if (!mValueHeap.pop(list, &ptr))
            return false;
        return mValueHeap.get(&ptr, val);
    }

    bool Library::clear(Value *list)
    {
        return mValueHeap.clear(list);
    }

    Value *Library::get(Value *object, const String &field)
    {
        return mValueHeap.get(object, field);
    }

    bool Library::get(Value *object, const String &field, i32_t &val)
    {
        Value *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *object, const String &field, i64_t &val)
    {
        Value *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *object, const String &field, f64_t &val)
    {
        Value *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *object, const String &field, bool &val)
    {
        Value *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool Library::get(Value *object, const String &field, String &val)
    {
        Value *ptr = mValueHeap.get(object, field);
        return mValueHeap.get(ptr, val);
    }

    bool Library::set(Value *object, const String &field, Value *val)
    {
        return mValueHeap.set(object, field, val);
    }

    bool Library::set(Value *object, const String &field, i32_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool Library::set(Value *object, const String &field, i64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool Library::set(Value *object, const String &field, f64_t val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool Library::set(Value *object, const String &field, bool val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }

    bool Library::set(Value *object, const String &field, const String &val)
    {
        Value *value = mValueHeap.make(val);
        return mValueHeap.set(object, field, value);
    }
}
