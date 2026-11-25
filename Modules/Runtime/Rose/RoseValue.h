#pragma once
#include "./Header.h"

#include <deque>

namespace eokas {
    struct RoseValue
    {
        RoseSchema* schema;
        union
        {
            i64_t i64;
            u64_t u64;
            f64_t f64;
        } value;
        
        void set(RoseSchema* schema, i32_t val)
        {
            this->schema = schema;
            this->value.i64 = val;
        }
        
        void set(RoseSchema* schema, u32_t val)
        {
            this->schema = schema;
            this->value.u64 = val;
        }
        
        void set(RoseSchema* schema, i64_t val)
        {
            this->schema = schema;
            this->value.i64 = val;
        }
        
        void set(RoseSchema* schema, u64_t val)
        {
            this->schema = schema;
            this->value.u64 = val;
        }

        void set(RoseSchema* schema, f64_t val)
        {
            this->schema = schema;
            this->value.f64 = val;
        }
    };
    
    struct RoseList
    {
        std::vector<RoseValue> elements;

        u32_t count() const
        {
            return u32_t(elements.size());
        }

        RoseValue& get(u32_t index)
        {
            return elements.at(index);
        }

        void set(u32_t index, const RoseValue& value)
        {
            elements.at(index) = value;
        }

        bool insert(u32_t index, const RoseValue& value)
        {
            if(index > elements.size())
                return false;
            elements.insert(elements.begin() + index, value);
            return true;
        }

        bool remove(u32_t index)
        {
            if(index >= elements.size())
                return false;
            elements.erase(elements.begin() + index);
            return true;
        }

        void push(const RoseValue& value)
        {
            elements.push_back(value);
        }

        bool pop(RoseValue& value)
        {
            if(elements.empty())
            {
                return false;
            }
            value = elements.back();
            elements.pop_back();
            return true;
        }

        void clear()
        {
            elements.clear();
        }
    };
    
    struct RoseObject
    {
        std::map<String, RoseValue> members;

        RoseValue& get(const String& name)
        {
            return members.at(name);
        }

        bool set(const String& name, const RoseValue& value)
        {
            auto found = members.find(name);
            if (found == members.end())
            {
                members.emplace(name, value);
                return true;
            }
            found->second = value;
            return true;
        }
    };
    
    class RoseValueHeap
    {
    public:
        RoseValueHeap(RoseSchemaHeap& schemaHeap);
        virtual ~RoseValueHeap();

        std::deque<RoseValue> values;
        
        std::deque<RoseList> lists;
        std::deque<RoseObject> objects;
        
        std::vector<String> strings;
        
        u32_t indexOf(RoseValue* val) const;
        
        RoseValue* make(i32_t val);
        RoseValue* make(i64_t val);
        RoseValue* make(f64_t val);
        RoseValue* make(bool val);
        RoseValue* make(const String& val);
        RoseValue* make(RoseSchema* schema);

        u32_t count(RoseValue* list);
        RoseValue* get(RoseValue* list, u32_t index);
        bool set(RoseValue* list, u32_t index, RoseValue* val);
        bool insert(RoseValue* list, u32_t index, RoseValue* val);
        bool remove(RoseValue* list, u32_t index);
        bool push(RoseValue* list, RoseValue* val);
        bool pop(RoseValue* list, RoseValue* val);

        RoseValue* get(RoseValue* object, const String& field);
        bool set(RoseValue* object, const String& field, RoseValue* val);

        bool get(RoseValue* ptr, i32_t& val);
        bool get(RoseValue* ptr, i64_t& val);
        bool get(RoseValue* ptr, f64_t& val);
        bool get(RoseValue* ptr, bool& val);
        bool get(RoseValue* ptr, String& val);

        bool set(RoseValue* ptr, i32_t val);
        bool set(RoseValue* ptr, i64_t val);
        bool set(RoseValue* ptr, f64_t val);
        bool set(RoseValue* ptr, bool val);
        bool set(RoseValue* ptr, const String& val);

        bool clear(RoseValue* value);
        void clear();

        bool doesValueDependOnSchema(const RoseValue* value, const RoseSchema* schema) const;

    private:
        RoseSchemaHeap& mSchemaHeap;
    };
}
