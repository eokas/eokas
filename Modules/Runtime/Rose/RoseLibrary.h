#pragma once

#include "./Header.h"
#include "./RoseValue.h"
#include "./RoseSchema.h"

namespace eokas
{
    class TextStream;
    class RoseSourceParser;
    class RoseSourceGenerator;
    class RoseBinaryParser;
    class RoseBinaryGenerator;

    class RoseLibrary
    {
        friend class RoseBinaryParser;
        friend class RoseBinaryGenerator;

    public:
        static constexpr i32_t version = 5;
        static inline const String binaryFileExt{".rose"};
        static inline const String sourceFileExt{".roset"};

        RoseLibrary(const String& name);
        virtual ~RoseLibrary();
        
        void clear();

        const String& name() const { return mName; }
        void setName(const String& name) { mName = name; }

        bool load(const String& filePath);
        bool save(const String& filePath);
        
        bool load(BinaryStream& stream);
        bool save(BinaryStream& stream);

        bool load(TextStream& stream);
        bool save(TextStream& stream);
        
        RoseSchema* addSchema(RoseSchemaKind kind, const String& name);
        RoseSchema* getSchema(const String& name) const;
        RoseSchema* getSchema(u32_t index) const;
        u32_t getSchemaCount() const;
        u32_t getSchemaIndex(const String& name) const;
        bool renameSchema(const String& from, const String& to);
        bool removeSchema(const String& name);
        bool hasValueDependOnSchema(const RoseSchema* schema) const;

        void getRootNames(std::vector<String>& names) const;
        bool removeRoot(const String& name);
        bool renameRoot(const String& from, const String& to);

        RoseValue* make(RoseSchema* schema);
        RoseValue* make(i32_t val);
        RoseValue* make(i64_t val);
        RoseValue* make(f64_t val);
        RoseValue* make(bool val);
        RoseValue* make(const String& val);
        RoseValue* makeNone();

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

        RoseValue* get(const String& name);
        bool get(const String& name, i32_t& val);
        bool get(const String& name, i64_t& val);
        bool get(const String& name, f64_t& val);
        bool get(const String& name, bool& val);
        bool get(const String& name, String& val);

        void set(const String& name, RoseValue* val);
        void set(const String& name, i32_t val);
        void set(const String& name, i64_t val);
        void set(const String& name, f64_t val);
        void set(const String& name, bool val);
        void set(const String& name, const String& val);

        u32_t count(RoseValue* list);
        RoseValue* get(RoseValue* list, u32_t index);
        bool get(RoseValue* list, u32_t index, i32_t& val);
        bool get(RoseValue* list, u32_t index, i64_t& val);
        bool get(RoseValue* list, u32_t index, f64_t& val);
        bool get(RoseValue* list, u32_t index, bool& val);
        bool get(RoseValue* list, u32_t index, String& val);

        bool set(RoseValue* list, u32_t index, RoseValue* val);
        bool set(RoseValue* list, u32_t index, i32_t val);
        bool set(RoseValue* list, u32_t index, i64_t val);
        bool set(RoseValue* list, u32_t index, f64_t val);
        bool set(RoseValue* list, u32_t index, bool val);
        bool set(RoseValue* list, u32_t index, const String& val);

        bool insert(RoseValue* list, u32_t index, RoseValue* val);
        bool remove(RoseValue* list, u32_t index);

        bool push(RoseValue* list, RoseValue* val);
        bool push(RoseValue* list, i32_t val);
        bool push(RoseValue* list, i64_t val);
        bool push(RoseValue* list, f64_t val);
        bool push(RoseValue* list, bool val);
        bool push(RoseValue* list, const String& val);

        bool pop(RoseValue* list, RoseValue* val);
        bool pop(RoseValue* list, i32_t& val);
        bool pop(RoseValue* list, i64_t& val);
        bool pop(RoseValue* list, f64_t& val);
        bool pop(RoseValue* list, bool& val);
        bool pop(RoseValue* list, String& val);

        bool clear(RoseValue* list);

        RoseValue* get(RoseValue* object, const String& field);
        bool get(RoseValue* object, const String& field, i32_t& val);
        bool get(RoseValue* object, const String& field, i64_t& val);
        bool get(RoseValue* object, const String& field, f64_t& val);
        bool get(RoseValue* object, const String& field, bool& val);
        bool get(RoseValue* object, const String& field, String& val);

        bool set(RoseValue* object, const String& field, RoseValue* val);
        bool set(RoseValue* object, const String& field, i32_t val);
        bool set(RoseValue* object, const String& field, i64_t val);
        bool set(RoseValue* object, const String& field, f64_t val);
        bool set(RoseValue* object, const String& field, bool val);
        bool set(RoseValue* object, const String& field, const String& val);
        
    private:
        String mName;
        RoseSchemaHeap mSchemaHeap;
        RoseValueHeap mValueHeap;
        std::map<String, RoseValue*> mRoot;
    };
}
