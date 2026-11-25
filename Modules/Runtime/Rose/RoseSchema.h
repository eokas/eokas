#pragma once
#include "./Header.h"
#include "./RoseValue.h"

namespace eokas
{
    enum class RoseSchemaKind
    {
        None,
        Int,
        Float,
        Bool,
        String,
        List,
        Struct,
        Options,
    };

    class RoseSchema
    {
    public:
        struct Member
        {
            String name;
            RoseSchema* schema = nullptr;
        };

        struct Option
        {
            String name;
            u32_t color = 0; // R8G8B8A8: R|G<<8|B<<16|A<<24 (little-endian byte order)
        };

        struct ListBody
        {
            RoseSchema* element = nullptr;
        };

        struct StructBody
        {
            std::vector<Member> members = {};
        };

        struct OptionsBody
        {
            std::vector<Option> options = {};
        };
        
        RoseSchema(RoseSchemaKind kind, const String& name);
        virtual ~RoseSchema();
        
        bool operator==(const RoseSchema& other) const;
        bool operator!=(const RoseSchema& other) const;

        RoseSchemaKind kind() const { return mKind; }
        String name() const { return mName; }
        void setName(const String& name) { mName = name; }
        bool is(RoseSchemaKind kind) const { return mKind == kind; }

        static RoseSchemaKind transferTokenToKind(const String& token);
        static String transferKindToToken(RoseSchemaKind kind);

        void setElementSchema(RoseSchema* schema);
        RoseSchema* getElementSchema() const;

        bool addMember(const String& name, RoseSchema* schema);
        bool setMember(const String& name, RoseSchema* schema);
        void delMember(const String& name);
        Member* getMember(const String& name);
        Member* getMember(u32_t index);
        u32_t getMemberCount();
        u32_t getMemberIndex(const String& name);

        bool addOption(const String& name, u32_t color = 0);
        bool setOption(const String& name, u32_t color = 0);
        void delOption(const String& name);
        Option* getOption(const String& name);
        Option* getOption(u32_t index);
        u32_t getOptionCount();
        u32_t getOptionIndex(const String& name);

    private:
        RoseSchemaKind mKind;
        String mName;
        union
        {
            ListBody* listBody;
            StructBody* structBody;
            OptionsBody* optionsBody;
        } mBody;
    };

    class RoseSchemaHeap
    {
    public:
        RoseSchemaHeap();
        virtual ~RoseSchemaHeap();
        
        RoseSchema* add(RoseSchemaKind kind, const String& name);
        RoseSchema* get(const String& name) const;
        RoseSchema* get(u32_t index) const;
        u32_t count() const;
        u32_t indexOf(const String& name) const;
        bool rename(const String& from, const String& to);
        bool remove(const String& name);

    private:
        std::map<String, u32_t> mSchemaMap;
        std::vector<RoseSchema*> mSchemas;
    };
}
