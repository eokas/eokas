#include "./RoseValue.h"
#include "./RoseSchema.h"

namespace eokas
{
    RoseValueHeap::RoseValueHeap(RoseSchemaHeap &schemaHeap)
        : mSchemaHeap(schemaHeap) {}

    RoseValueHeap::~RoseValueHeap()
    {
        this->clear();
    }

    u32_t RoseValueHeap::indexOf(RoseValue *val) const
    {
        for (size_t index = 0; index < values.size(); index++)
        {
            if (val == &values.at(index))
            {
                return u32_t(index);
            }
        }
        return -1;
    }

    RoseValue *RoseValueHeap::make(i32_t val)
    {
        RoseSchema *schema = mSchemaHeap.get("Int");
        RoseValue &value = this->values.emplace_back();
        value.set(schema, val);
        return &value;
    }

    RoseValue *RoseValueHeap::make(i64_t val)
    {
        RoseSchema *schema = mSchemaHeap.get("Int");
        RoseValue &value = this->values.emplace_back();
        value.set(schema, val);
        return &value;
    }

    RoseValue *RoseValueHeap::make(f64_t val)
    {
        RoseSchema *schema = mSchemaHeap.get("Float");
        RoseValue &value = this->values.emplace_back();
        value.set(schema, val);
        return &value;
    }

    RoseValue *RoseValueHeap::make(bool val)
    {
        RoseSchema *schema = mSchemaHeap.get("Bool");
        RoseValue &value = this->values.emplace_back();
        value.set(schema, val ? 1 : 0);
        return &value;
    }

    RoseValue *RoseValueHeap::make(const String &val)
    {
        RoseSchema *schema = mSchemaHeap.get("String");

        size_t index = this->strings.size();
        String &str = this->strings.emplace_back(val);

        RoseValue &value = this->values.emplace_back();
        value.set(schema, u32_t(index));

        return &value;
    }

    RoseValue *RoseValueHeap::make(RoseSchema *schema)
    {
        if (schema == nullptr)
            return nullptr;

        if (schema->kind() == RoseSchemaKind::Int)
        {
            RoseValue &value = this->values.emplace_back();
            value.set(schema, 0);
            return &value;
        }

        if (schema->kind() == RoseSchemaKind::Float)
        {
            RoseValue &value = this->values.emplace_back();
            value.set(schema, 0.0);
            return &value;
        }

        if (schema->kind() == RoseSchemaKind::Bool)
        {
            RoseValue &value = this->values.emplace_back();
            value.set(schema, 0);
            return &value;
        }

        if (schema->is(RoseSchemaKind::String) || schema->is(RoseSchemaKind::Options))
        {
            size_t index = this->strings.size();
            String &str = this->strings.emplace_back("");

            RoseValue &value = this->values.emplace_back();
            value.set(schema, u32_t(index));

            return &value;
        }

        if (schema->kind() == RoseSchemaKind::List)
        {
            size_t index = this->lists.size();
            RoseList &list = this->lists.emplace_back();

            RoseValue &value = this->values.emplace_back();
            value.set(schema, u32_t(index));

            return &value;
        }

        if (schema->kind() == RoseSchemaKind::Struct)
        {
            size_t index = this->objects.size();
            this->objects.emplace_back();

            RoseValue &value = this->values.emplace_back();
            value.set(schema, u32_t(index));

            for (size_t i = 0; i < schema->getMemberCount(); i++)
            {
                auto *member = schema->getMember(i);
                RoseValue *v = this->make(member->schema);
                this->objects[index].members.emplace(member->name, *v);
            }

            return &value;
        }

        return nullptr;
    }

    u32_t RoseValueHeap::count(RoseValue *list)
    {
        if (list == nullptr)
            return 0;
        if (!list->schema->is(RoseSchemaKind::List))
            return 0;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return 0;
        RoseList &ref = this->lists.at(list->value.i64);
        return ref.count();
    }

    // Returned element pointers are invalidated by insert, remove, and a growing push.
    RoseValue *RoseValueHeap::get(RoseValue *list, u32_t index)
    {
        if (list == nullptr)
            return nullptr;
        if (!list->schema->is(RoseSchemaKind::List))
            return nullptr;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return nullptr;
        RoseList &ref = this->lists.at(list->value.i64);
        return &ref.get(index);
    }

    bool RoseValueHeap::set(RoseValue *list, u32_t index, RoseValue *val)
    {
        if (list == nullptr)
            return false;
        if (!list->schema->is(RoseSchemaKind::List))
            return false;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(list->value.i64);
        ref.set(index, *val);
        return true;
    }

    bool RoseValueHeap::insert(RoseValue *list, u32_t index, RoseValue *val)
    {
        if (list == nullptr || val == nullptr)
            return false;
        if (!list->schema->is(RoseSchemaKind::List))
            return false;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(list->value.i64);
        RoseValue copy = *val;
        return ref.insert(index, copy);
    }

    bool RoseValueHeap::remove(RoseValue *list, u32_t index)
    {
        if (list == nullptr)
            return false;
        if (!list->schema->is(RoseSchemaKind::List))
            return false;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(list->value.i64);
        return ref.remove(index);
    }

    bool RoseValueHeap::push(RoseValue *list, RoseValue *val)
    {
        if (list == nullptr || val == nullptr)
            return false;
        if (!list->schema->is(RoseSchemaKind::List))
            return false;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(list->value.i64);
        RoseValue copy = *val;
        ref.push(copy);
        return true;
    }

    bool RoseValueHeap::pop(RoseValue *list, RoseValue *val)
    {
        if (list == nullptr)
            return false;
        if (!list->schema->is(RoseSchemaKind::List))
            return false;
        if (list->value.i64 < 0 || list->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(list->value.i64);
        return ref.pop(*val);
    }

    RoseValue *RoseValueHeap::get(RoseValue *object, const String &field)
    {
        if (object == nullptr)
            return nullptr;
        if (!object->schema->is(RoseSchemaKind::Struct))
            return nullptr;
        if (object->value.i64 < 0 || object->value.i64 >= this->objects.size())
            return nullptr;
        RoseObject &ref = this->objects.at(object->value.i64);
        auto found = ref.members.find(field);
        if (found == ref.members.end())
        {
            return nullptr;
        }
        return &found->second;
    }

    bool RoseValueHeap::set(RoseValue *object, const String &field, RoseValue *val)
    {
        if (object == nullptr || val == nullptr)
            return false;
        if (!object->schema->is(RoseSchemaKind::Struct))
            return false;
        if (object->value.i64 < 0 || object->value.i64 >= this->objects.size())
            return false;
        RoseObject &ref = this->objects.at(object->value.i64);
        return ref.set(field, *val);
    }

    bool RoseValueHeap::get(RoseValue *ptr, i32_t &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Int))
            return false;
        val = (i32_t) ptr->value.i64;
        return true;
    }

    bool RoseValueHeap::get(RoseValue *ptr, i64_t &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Int))
            return false;
        val = ptr->value.i64;
        return true;
    }

    bool RoseValueHeap::get(RoseValue *ptr, f64_t &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Float))
            return false;
        val = ptr->value.f64;
        return true;
    }

    bool RoseValueHeap::get(RoseValue *ptr, bool &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Bool))
            return false;
        val = ptr->value.i64 != 0;
        return true;
    }

    bool RoseValueHeap::get(RoseValue *ptr, String &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::String) && !ptr->schema->is(RoseSchemaKind::Options))
            return false;
        i64_t index = ptr->value.i64;
        if (index < 0 || index >= this->strings.size())
            return false;
        val = this->strings.at(index);
        return true;
    }

    bool RoseValueHeap::set(RoseValue *ptr, i32_t val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Int))
            return false;
        ptr->value.i64 = val;
        return true;
    }

    bool RoseValueHeap::set(RoseValue *ptr, i64_t val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Int))
            return false;
        ptr->value.i64 = val;
        return true;
    }

    bool RoseValueHeap::set(RoseValue *ptr, f64_t val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Float))
            return false;
        ptr->value.f64 = val;
        return true;
    }

    bool RoseValueHeap::set(RoseValue *ptr, bool val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::Bool))
            return false;
        ptr->value.i64 = val ? 1 : 0;
        return true;
    }

    bool RoseValueHeap::set(RoseValue *ptr, const String &val)
    {
        if (ptr == nullptr)
            return false;
        if (!ptr->schema->is(RoseSchemaKind::String) && !ptr->schema->is(RoseSchemaKind::Options))
            return false;

        size_t index = this->strings.size();
        for (size_t i = 0; i < this->strings.size(); i++)
        {
            if (val == this->strings.at(i))
            {
                index = i;
                break;
            }
        }
        if (index == this->strings.size())
        {
            this->strings.push_back(val);
        }

        ptr->value.u64 = u32_t(index);

        return true;
    }

    bool RoseValueHeap::clear(RoseValue *value)
    {
        if (value == nullptr)
            return false;

        if (!value->schema->is(RoseSchemaKind::List))
            return false;
        if (value->value.i64 < 0 || value->value.i64 >= this->lists.size())
            return false;
        RoseList &ref = this->lists.at(value->value.i64);
        ref.clear();
        return true;
    }

    void RoseValueHeap::clear()
    {
        this->values.clear();
        this->lists.clear();
        this->objects.clear();
        this->strings.clear();
    }

    bool RoseValueHeap::doesValueDependOnSchema(const RoseValue *value, const RoseSchema *schema) const
    {
        if (value == nullptr || schema == nullptr || value->schema == nullptr)
        {
            return false;
        }
        if (value->schema == schema)
        {
            return true;
        }

        const RoseSchemaKind type = value->schema->kind();
        if (type == RoseSchemaKind::List)
        {
            const i64_t index = value->value.i64;
            if (index < 0 || static_cast<size_t>(index) >= this->lists.size())
            {
                return false;
            }
            const RoseList &list = this->lists.at(static_cast<size_t>(index));
            for (const RoseValue &element : list.elements)
            {
                if (this->doesValueDependOnSchema(&element, schema))
                {
                    return true;
                }
            }
            return false;
        }

        if (type == RoseSchemaKind::Struct)
        {
            const i64_t index = value->value.i64;
            if (index < 0 || static_cast<size_t>(index) >= this->objects.size())
            {
                return false;
            }
            const RoseObject &object = this->objects.at(static_cast<size_t>(index));
            for (const auto &pair : object.members)
            {
                if (this->doesValueDependOnSchema(&pair.second, schema))
                {
                    return true;
                }
            }
            return false;
        }

        return false;
    }
}
