#include "./RoseLibrary.h"
#include "./RoseSchema.h"
#include "./RoseValue.h"
#include "./RoseSource.h"
#include "./RoseBinary.h"
#include "Base/Stream.h"
#include "Base/IO.h"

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

    void RoseLibrary::clear()
    {
        mRoot.clear();
        mValueHeap.clear();
        while (mSchemaHeap.count() > 0)
        {
            RoseSchema* schema = mSchemaHeap.get(mSchemaHeap.count() - 1);
            if (schema == nullptr)
            {
                break;
            }
            mSchemaHeap.remove(schema->name());
        }
    }

    bool RoseLibrary::load(const String &filePath)
    {
        const String ext = File::fileExtension(filePath);
        if (ext == sourceFileExt)
        {
            FileStream file = File::open(filePath, "rb");
            if (!file.isOpen())
            {
                return false;
            }
            TextStream stream(file);
            return this->load(stream);
        }
        if (ext == binaryFileExt)
        {
            FileStream file = File::open(filePath, "rb");
            if (!file.isOpen())
            {
                return false;
            }
            BinaryStream stream(file);
            return this->load(stream);
        }
        return false;
    }

    bool RoseLibrary::save(const String &filePath)
    {
        const String ext = File::fileExtension(filePath);
        if (ext == sourceFileExt)
        {
            FileStream file = File::open(filePath, "wb");
            if (!file.isOpen())
            {
                return false;
            }
            TextStream stream(file);
            return this->save(stream);
        }
        if (ext == binaryFileExt)
        {
            FileStream file = File::open(filePath, "wb");
            if (!file.isOpen())
            {
                return false;
            }
            BinaryStream stream(file);
            return this->save(stream);
        }
        return false;
    }

    bool RoseLibrary::load(BinaryStream &stream)
    {
        RoseBinaryParser parser;
        return parser.parse(*this, stream);
    }

    bool RoseLibrary::save(BinaryStream &stream)
    {
        RoseBinaryGenerator generator;
        return generator.generate(*this, stream);
    }

    bool RoseLibrary::load(TextStream& stream)
    {
        String text;
        char c = '\0';
        while (stream.read(c))
        {
            text.append(c);
        }
        RoseSourceParser parser;
        return parser.parse(*this, text);
    }

    bool RoseLibrary::save(TextStream& stream)
    {
        RoseSourceGenerator generator;
        return generator.generate(*this, stream);
    }

    RoseSchema *RoseLibrary::addSchema(RoseSchemaKind kind, const String &name)
    {
        return mSchemaHeap.add(kind, name);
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

    RoseValue* RoseLibrary::makeNone()
    {
        RoseSchema* none = getSchema("None");
        if (none == nullptr)
        {
            none = addSchema(RoseSchemaKind::None, "None");
        }
        if (none == nullptr)
        {
            return nullptr;
        }
        RoseValue& slot = mValueHeap.values.emplace_back();
        slot.schema = none;
        slot.value.u64 = 0;
        return &slot;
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
