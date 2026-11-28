#include "./RoseSchema.h"

#include <cstddef>

namespace eokas
{
    RoseSchemaKind RoseSchema::transferTokenToKind(const String& token)
    {
        if (token == "None") return RoseSchemaKind::None;
        if (token == "Int") return RoseSchemaKind::Int;
        if (token == "Float") return RoseSchemaKind::Float;
        if (token == "Bool") return RoseSchemaKind::Bool;
        if (token == "String") return RoseSchemaKind::String;
        if (token == "List") return RoseSchemaKind::List;
        if (token == "Struct") return RoseSchemaKind::Struct;
        if (token == "Options") return RoseSchemaKind::Options;
        return RoseSchemaKind::None;
    }

    String RoseSchema::transferKindToToken(RoseSchemaKind kind)
    {
        switch (kind)
        {
        case RoseSchemaKind::None: return "None";
        case RoseSchemaKind::Int: return "Int";
        case RoseSchemaKind::Float: return "Float";
        case RoseSchemaKind::Bool: return "Bool";
        case RoseSchemaKind::String: return "String";
        case RoseSchemaKind::List: return "List";
        case RoseSchemaKind::Struct: return "Struct";
        case RoseSchemaKind::Options: return "Options";
        default: return "";
        }
    }

    RoseSchema::RoseSchema(RoseSchemaKind kind, const String &name)
        : mKind(kind)
          , mName(name)
          , mBody{}
    {
        if (mKind == RoseSchemaKind::List)
        {
            mBody.listBody = new ListBody();
        } else if (mKind == RoseSchemaKind::Struct)
        {
            mBody.structBody = new StructBody();
        }
        else if (mKind == RoseSchemaKind::Options)
        {
            mBody.optionsBody = new OptionsBody();
        }
    }

    RoseSchema::~RoseSchema()
    {
        if (mKind == RoseSchemaKind::List)
        {
            _DeletePointer(mBody.listBody);
        }
        if (mKind == RoseSchemaKind::Struct)
        {
            _DeletePointer(mBody.structBody);
        }
        if (mKind == RoseSchemaKind::Options)
        {
            _DeletePointer(mBody.optionsBody);
        }
    }

    bool RoseSchema::operator==(const RoseSchema &other) const
    {
        return mKind == other.mKind && mName == other.mName;
    }

    bool RoseSchema::operator!=(const RoseSchema &other) const
    {
        return mKind != other.mKind || mName != other.mName;
    }

    void RoseSchema::setElementSchema(RoseSchema *schema)
    {
        if (schema == this)
            return;
        if (mKind == RoseSchemaKind::List)
        {
            mBody.listBody->element = schema;
        }
    }

    RoseSchema *RoseSchema::getElementSchema() const
    {
        if (mKind == RoseSchemaKind::List)
        {
            return mBody.listBody->element;
        }
        return nullptr;
    }

    bool RoseSchema::addMember(const String &name, RoseSchema *schema)
    {
        if (mKind != RoseSchemaKind::Struct)
            return false;
        if (name.isEmpty() || this->getMember(name) != nullptr)
            return false;

        Member &mem = mBody.structBody->members.emplace_back();
        mem.name = name;
        mem.schema = schema;
        return true;
    }

    bool RoseSchema::setMember(const String &name, RoseSchema *schema)
    {
        if (mKind != RoseSchemaKind::Struct)
            return false;
        if (name.isEmpty())
            return false;

        Member *exists = this->getMember(name);
        if (exists != nullptr)
        {
            exists->schema = schema;
            return true;
        }
        return this->addMember(name, schema);
    }

    void RoseSchema::delMember(const String &name)
    {
        if (mKind != RoseSchemaKind::Struct)
            return;

        auto iter = mBody.structBody->members.begin();
        while (iter != mBody.structBody->members.end())
        {
            if (iter->name == name)
            {
                iter = mBody.structBody->members.erase(iter);
                continue;
            }
            ++iter;
        }
    }

    RoseSchema::Member *RoseSchema::getMember(const String &name)
    {
        if (mKind != RoseSchemaKind::Struct)
            return nullptr;

        for (auto &mem: mBody.structBody->members)
        {
            if (mem.name == name)
                return &mem;
        }
        return nullptr;
    }

    RoseSchema::Member *RoseSchema::getMember(u32_t index)
    {
        if (mKind != RoseSchemaKind::Struct)
            return nullptr;
        if (mBody.structBody == nullptr || index >= mBody.structBody->members.size())
            return nullptr;
        return &mBody.structBody->members[index];
    }

    u32_t RoseSchema::getMemberCount()
    {
        if (mKind != RoseSchemaKind::Struct)
            return 0;
        return u32_t(mBody.structBody->members.size());
    }

    u32_t RoseSchema::getMemberIndex(const String &name)
    {
        if (mKind != RoseSchemaKind::Struct)
            return -1;
        const auto &members = mBody.structBody->members;
        for (u32_t i = 0; i < u32_t(members.size()); i++)
        {
            if (members[i].name == name)
            {
                return u32_t(i);
            }
        }
        return -1;
    }

    bool RoseSchema::addOption(const String &name, u32_t color)
    {
        if (mKind != RoseSchemaKind::Options)
            return false;
        if (name.isEmpty() || this->getOption(name) != nullptr)
            return false;

        Option &opt = mBody.optionsBody->options.emplace_back();
        opt.name = name;
        opt.color = color;
        return true;
    }

    bool RoseSchema::setOption(const String &name, u32_t color)
    {
        if (mKind != RoseSchemaKind::Options)
            return false;
        if (name.isEmpty())
            return false;

        Option *exists = this->getOption(name);
        if (exists != nullptr)
        {
            exists->color = color;
            return true;
        }
        return this->addOption(name, color);
    }

    void RoseSchema::delOption(const String &name)
    {
        if (mKind != RoseSchemaKind::Options)
            return;

        auto &options = mBody.optionsBody->options;
        auto iter = options.begin();
        while (iter != options.end())
        {
            if (iter->name == name)
            {
                iter = options.erase(iter);
                continue;
            }
            ++iter;
        }
    }

    RoseSchema::Option *RoseSchema::getOption(const String &name)
    {
        if (mKind != RoseSchemaKind::Options)
            return nullptr;

        for (auto &opt: mBody.optionsBody->options)
        {
            if (opt.name == name)
                return &opt;
        }
        return nullptr;
    }

    RoseSchema::Option *RoseSchema::getOption(u32_t index)
    {
        if (mKind != RoseSchemaKind::Options)
            return nullptr;
        if (mBody.optionsBody == nullptr || index >= mBody.optionsBody->options.size())
            return nullptr;
        return &mBody.optionsBody->options[index];
    }

    u32_t RoseSchema::getOptionCount()
    {
        if (mKind != RoseSchemaKind::Options)
            return 0;
        return u32_t(mBody.optionsBody->options.size());
    }

    u32_t RoseSchema::getOptionIndex(const String &name)
    {
        if (mKind != RoseSchemaKind::Options)
            return -1;
        const auto &options = mBody.optionsBody->options;
        for (u32_t i = 0; i < u32_t(options.size()); i++)
        {
            if (options[i].name == name)
            {
                return i;
            }
        }
        return -1;
    }

    RoseSchemaHeap::RoseSchemaHeap()
        : mSchemas()
    {
    }

    RoseSchemaHeap::~RoseSchemaHeap()
    {
        mSchemaMap.clear();
        _DeleteList(mSchemas);
    }

    RoseSchema *RoseSchemaHeap::add(RoseSchemaKind kind, const String &name)
    {
        auto iter = mSchemaMap.find(name);
        if (iter != mSchemaMap.end())
            return nullptr;

        u32_t index = u32_t(mSchemas.size());
        RoseSchema *&schema = mSchemas.emplace_back();
        schema = new RoseSchema(kind, name);

        mSchemaMap.insert(std::make_pair(name, index));

        return schema;
    }

    RoseSchema *RoseSchemaHeap::get(const String &name) const
    {
        auto iter = mSchemaMap.find(name);
        if (iter == mSchemaMap.end())
            return nullptr;
        u32_t index = iter->second;
        return mSchemas.at(index);
    }

    RoseSchema *RoseSchemaHeap::get(u32_t index) const
    {
        if (size_t(index) >= mSchemas.size())
            return nullptr;
        return mSchemas.at(index);
    }

    u32_t RoseSchemaHeap::count() const
    {
        return u32_t(mSchemas.size());
    }

    u32_t RoseSchemaHeap::indexOf(const String &name) const
    {
        auto iter = mSchemaMap.find(name);
        if (iter == mSchemaMap.end())
            return -1;
        return u32_t(iter->second);
    }

    bool RoseSchemaHeap::rename(const String &from, const String &to)
    {
        if (from == to)
        {
            return this->get(from) != nullptr;
        }
        if (to.isEmpty())
        {
            return false;
        }
        auto iter = mSchemaMap.find(from);
        if (iter == mSchemaMap.end())
        {
            return false;
        }
        if (mSchemaMap.find(to) != mSchemaMap.end())
        {
            return false;
        }
        u32_t index = iter->second;
        RoseSchema *schema = mSchemas.at(index);
        mSchemaMap.erase(iter);
        schema->setName(to);
        mSchemaMap.insert(std::make_pair(to, index));
        return true;
    }

    bool RoseSchemaHeap::remove(const String &name)
    {
        auto iter = mSchemaMap.find(name);
        if (iter == mSchemaMap.end())
        {
            return false;
        }
        u32_t index = iter->second;
        RoseSchema *schema = mSchemas.at(index);
        mSchemas.erase(mSchemas.begin() + static_cast<std::ptrdiff_t>(index));
        mSchemaMap.clear();
        for (u32_t i = 0; i < u32_t(mSchemas.size()); ++i)
        {
            mSchemaMap.insert(std::make_pair(mSchemas[i]->name(), i));
        }
        delete schema;
        return true;
    }
}
