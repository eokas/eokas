#include "./Document.h"
#include "./BuildinSchema.h"
#include "./InstanceKind.h"
#include "./SchemaValue.h"

#include "Base/IO.h"

#include <functional>
#include <set>
#include <stdexcept>
#include <utility>

namespace eokas::RoseAxion {
    namespace {

        u32_t schemaColorFromHex(const String& hex, u32_t fallback = 0xff6366f1u)
        {
            Color color;
            if (hex.isEmpty() || !parseColor(hex, color))
            {
                return fallback;
            }
            u32_t r = static_cast<u32_t>(color.r * 255.0f + 0.5f);
            u32_t g = static_cast<u32_t>(color.g * 255.0f + 0.5f);
            u32_t b = static_cast<u32_t>(color.b * 255.0f + 0.5f);
            u32_t a = static_cast<u32_t>(color.a * 255.0f + 0.5f);
            return r | (g << 8) | (b << 16) | (a << 24);
        }

        String hexFromSchemaColor(u32_t value)
        {
            Color color(
                static_cast<float>(value & 0xff) / 255.0f,
                static_cast<float>((value >> 8) & 0xff) / 255.0f,
                static_cast<float>((value >> 16) & 0xff) / 255.0f,
                static_cast<float>((value >> 24) & 0xff) / 255.0f);
            return formatColor(color);
        }

        bool optionNameTaken(const std::vector<String>& taken, const String& name)
        {
            for (const String& existing : taken)
            {
                if (existing == name)
                {
                    return true;
                }
            }
            return false;
        }

        String uniquePreparedOptionName(const std::vector<String>& taken, const char* prefix)
        {
            u32_t number = static_cast<u32_t>(taken.size()) + 1;
            for (;;)
            {
                String name = String::format("%s%u", prefix, number);
                if (!optionNameTaken(taken, name))
                {
                    return name;
                }
                ++number;
            }
        }

        bool optionNameConflict(const std::vector<SchemaOption>& options)
        {
            std::vector<String> seen;
            for (const SchemaOption& option : options)
            {
                String name = option.name.trim();
                if (name.isEmpty())
                {
                    continue;
                }
                if (optionNameTaken(seen, name))
                {
                    return true;
                }
                seen.push_back(name);
            }
            return false;
        }

        bool prepareSchemaOptions(const std::vector<SchemaOption>& options, std::vector<SchemaOption>& prepared)
        {
            prepared.clear();
            std::vector<String> taken;
            for (const SchemaOption& option : options)
            {
                String name = option.name.trim();
                String label = option.label;
                if (name.isEmpty() && label.trim().isEmpty())
                {
                    continue;
                }
                if (name.isEmpty())
                {
                    name = uniquePreparedOptionName(taken, "opt_");
                }
                else if (optionNameTaken(taken, name))
                {
                    return false;
                }
                SchemaOption item;
                item.name = name;
                item.label = label;
                item.color = option.color;
                taken.push_back(name);
                prepared.push_back(item);
            }
            return true;
        }

        String optionStorageName(const SchemaOption& option)
        {
            if (!option.name.isEmpty())
            {
                return option.name;
            }
            return option.label;
        }

        String optionDisplayLabel(const std::vector<SchemaOption>& options, const String& stored)
        {
            for (const SchemaOption& option : options)
            {
                if (option.name == stored)
                {
                    return option.label.isEmpty() ? option.name : option.label;
                }
            }
            return stored;
        }

        String optionStorageNameFromLabel(const std::vector<SchemaOption>& options, const String& labelOrName)
        {
            for (const SchemaOption& option : options)
            {
                if (option.name == labelOrName
                    || (!option.label.isEmpty() && option.label == labelOrName))
                {
                    return optionStorageName(option);
                }
            }
            return String::empty;
        }

        bool replaceSchemaOptions(RoseSchema* schema, const std::vector<SchemaOption>& options)
        {
            if (!isOptionsSchemaKind(schema))
            {
                return false;
            }
            std::vector<SchemaOption> prepared;
            if (!prepareSchemaOptions(options, prepared))
            {
                return false;
            }
            while (schema->getOptionCount() > 0)
            {
                RoseSchema::Option* existing = schema->getOption(0);
                if (existing == nullptr)
                {
                    break;
                }
                schema->delOption(existing->name);
            }
            for (const SchemaOption& option : prepared)
            {
                if (!schema->addOption(option.name, schemaColorFromHex(option.color)))
                {
                    return false;
                }
            }
            return true;
        }

    }

    const char* docStatusText(DocStatus status)
    {
        switch (status)
        {
        case DocStatus::Opened: return "Opened";
        case DocStatus::Saved: return "Saved";
        case DocStatus::OpenFailed: return "Failed to open";
        case DocStatus::CannotOpenFile: return "Cannot open file";
        case DocStatus::InvalidLibrary: return "Unrecognized Rose Library";
        case DocStatus::SaveFailed: return "Failed to save";
        case DocStatus::CannotSaveFile: return "Cannot save file";
        case DocStatus::SchemaNameEmpty: return "Schema name cannot be empty";
        case DocStatus::SchemaNameTaken: return "Schema name already exists";
        case DocStatus::CannotCreateSchema: return "Cannot create schema";
        case DocStatus::CannotDeleteSchema: return "Cannot delete schema";
        case DocStatus::CannotAddMember: return "Cannot add member";
        case DocStatus::MemberNameEmpty: return "Member name cannot be empty";
        case DocStatus::MemberNameTaken: return "Member name already exists";
        case DocStatus::OptionNameEmpty: return "Option name cannot be empty";
        case DocStatus::OptionNameTaken: return "Option name already exists";
        case DocStatus::CannotUpdateOptions: return "Cannot update options";
        case DocStatus::InstanceNameEmpty: return "Instance name cannot be empty";
        case DocStatus::InstanceNameTaken: return "Instance name already exists";
        case DocStatus::CannotCreateInstance: return "Cannot create instance";
        case DocStatus::CannotDeleteInstance: return "Cannot delete instance";
        case DocStatus::TypeMismatchCleared: return "Content did not match schema type; cleared";
        case DocStatus::Ready:
        default:
            return "";
        }
    }

    bool docStatusFailed(DocStatus status)
    {
        switch (status)
        {
        case DocStatus::Ready:
        case DocStatus::Opened:
        case DocStatus::Saved:
            return false;
        default:
            return true;
        }
    }

    void RoseDocument::markDirty()
    {
        mDirty = true;
    }

    void RoseDocument::createNew()
    {
        mLibrary = std::make_unique<RoseLibrary>("table");
        this->clearActive();
        mInstances = nullptr;
        if (!ensureBuildinSchemas(*mLibrary) || !this->ensureSharedSchemas(true))
        {
            mLibrary.reset();
            mOpen = false;
            this->setStatus(DocStatus::CannotCreateInstance);
            return;
        }
        if (!this->ensureInstancesRegistry())
        {
            mLibrary.reset();
            mOpen = false;
            this->setStatus(DocStatus::CannotCreateInstance);
            return;
        }
        mPath = String::empty;
        mOpen = true;
        mDirty = false;
        mLoadedLibraryBytes = 0;
        this->setStatus(DocStatus::Ready);
    }

    String RoseDocument::libraryName() const
    {
        if (mLibrary == nullptr)
        {
            return String::empty;
        }
        return mLibrary->name();
    }

    String RoseDocument::librarySizeText() const
    {
        return String::format("Size: %.3f KB", static_cast<double>(mLoadedLibraryBytes) / 1024.0);
    }

    String RoseDocument::instancePreviewText(u32_t index) const
    {
        if (!mOpen || index >= this->instanceCount())
        {
            return String::empty;
        }
        RoseValue* value = this->instanceValue(index);
        if (value == nullptr || value->schema == nullptr || value->schema->is(RoseSchemaKind::None))
        {
            return "Empty";
        }
        InstanceMember info = this->memberFromStorage(value->schema, String::empty, String::empty);
        String text = trimCopy(this->displayFromValue(value, info));
        if (text.isEmpty())
        {
            return "Empty";
        }
        constexpr size_t kMaxPreview = 120;
        if (text.length() > kMaxPreview)
        {
            return text.substr(0, kMaxPreview - 1) + String("…");
        }
        return text;
    }

    String RoseDocument::schemaDetailText(u32_t index) const
    {
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return String::empty;
        }
        if (schema->is(RoseSchemaKind::Struct))
        {
            return String::format("%u members", schema->getMemberCount());
        }
        if (schema->is(RoseSchemaKind::List))
        {
            RoseSchema* element = schema->getElementSchema();
            String typeName = element != nullptr ? schemaLabel(element->name()) : String("?");
            return String::format("List of %s", typeName.cstr());
        }
        if (schema->is(RoseSchemaKind::Options))
        {
            return String::format("%u options", schema->getOptionCount());
        }
        return String(schemaKindLabel(schema->kind()));
    }

    u32_t RoseDocument::schemaMetricValue(u32_t index) const
    {
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return 0;
        }
        if (schema->is(RoseSchemaKind::Struct))
        {
            return schema->getMemberCount();
        }
        if (schema->is(RoseSchemaKind::Options))
        {
            return schema->getOptionCount();
        }
        return 1;
    }

    bool RoseDocument::load(const String& path)
    {
        auto next = std::make_unique<RoseLibrary>("table");
        if (!next->load(path))
        {
            this->setStatus(DocStatus::OpenFailed);
            return false;
        }
        auto previous = std::move(mLibrary);
        mLibrary = std::move(next);
        if (!this->bind())
        {
            mLibrary = std::move(previous);
            if (mLibrary != nullptr)
            {
                this->bind();
            }
            else
            {
                this->clearActive();
                mInstances = nullptr;
                mOpen = false;
            }
            this->setStatus(DocStatus::InvalidLibrary);
            return false;
        }
        mPath = path;
        size_t bytes = 0;
        FileStream probe(path, "rb");
        if (probe.open())
        {
            bytes = probe.size();
            probe.close();
        }
        mLoadedLibraryBytes = bytes;
        this->setStatus(DocStatus::Opened);
        return true;
    }

    bool RoseDocument::save(const String& path)
    {
        if (!mOpen || mLibrary == nullptr)
        {
            return false;
        }
        if (!mLibrary->save(path))
        {
            this->setStatus(DocStatus::SaveFailed);
            return false;
        }
        mPath = path;
        mDirty = false;
        this->setStatus(DocStatus::Saved);
        return true;
    }

    bool RoseDocument::bind()
    {
        mOpen = false;
        this->clearActive();
        mInstances = nullptr;
        if (mLibrary == nullptr)
        {
            return false;
        }
        if (!ensureBuildinSchemas(*mLibrary))
        {
            return false;
        }
        if (!this->ensureSharedSchemas(false))
        {
            return false;
        }
        if (!this->ensureInstancesRegistry())
        {
            return false;
        }
        mOpen = true;
        mDirty = false;
        if (this->instanceCount() > 0 && mActiveInstance < 0)
        {
            mActiveInstance = 0;
        }
        return true;
    }

    bool RoseDocument::ensureSharedSchemas(bool install)
    {
        if (mLibrary == nullptr)
        {
            return false;
        }
        mString = mLibrary->getSchema("String");
        mInt = mLibrary->getSchema("Int");
        mFloat = mLibrary->getSchema("Float");
        mBool = mLibrary->getSchema("Bool");
        if (mString == nullptr || mInt == nullptr || mFloat == nullptr || mBool == nullptr)
        {
            return false;
        }
        if (install)
        {
            RoseSchema* instanceNames = mLibrary->getSchema("InstanceNames");
            if (instanceNames == nullptr)
            {
                instanceNames = mLibrary->addSchema(RoseSchemaKind::List, "InstanceNames");
                if (instanceNames == nullptr)
                {
                    return false;
                }
                instanceNames->setElementSchema(mString);
            }
        }
        return true;
    }

    void RoseDocument::clearActive()
    {
        mActiveSchema = -1;
        mActiveInstance = -1;
    }

    bool RoseDocument::isScaffoldingSchemaName(const String& name) const
    {
        if (name == "None" || name == "InstanceNames")
        {
            return true;
        }
        return name.startsWith("Row_") || name.startsWith("Rows_");
    }

    bool RoseDocument::isReservedSchemaName(const String& name) const
    {
        return isBuildinSchema(name) || this->isScaffoldingSchemaName(name);
    }

    bool RoseDocument::isUserSchemaName(const String& name) const
    {
        return !name.isEmpty() && !this->isReservedSchemaName(name);
    }

    bool RoseDocument::removeSchemaByName(const String& name)
    {
        if (mLibrary == nullptr)
        {
            return false;
        }
        if (isBuildinSchema(name))
        {
            return false;
        }
        return mLibrary->removeSchema(name);
    }

    bool RoseDocument::renameSchemaByName(const String& from, const String& to)
    {
        if (mLibrary == nullptr || from.isEmpty() || to.isEmpty())
        {
            return false;
        }
        if (isBuildinSchema(from))
        {
            return false;
        }
        if (this->isReservedSchemaName(to))
        {
            return false;
        }
        return mLibrary->renameSchema(from, to);
    }

    RoseSchema* RoseDocument::userSchemaAt(u32_t index) const
    {
        if (mLibrary == nullptr)
        {
            return nullptr;
        }
        u32_t seen = 0;
        u32_t count = mLibrary->getSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* schema = mLibrary->getSchema(i);
            if (schema == nullptr || !this->isUserSchemaName(schema->name()))
            {
                continue;
            }
            if (seen == index)
            {
                return schema;
            }
            ++seen;
        }
        return nullptr;
    }

    RoseSchema* RoseDocument::activeSchema() const
    {
        if (!this->hasActiveSchema())
        {
            return nullptr;
        }
        return this->userSchemaAt(this->activeSchemaIndex());
    }

    u32_t RoseDocument::userSchemaCount() const
    {
        if (mLibrary == nullptr)
        {
            return 0;
        }
        u32_t seen = 0;
        u32_t count = mLibrary->getSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* schema = mLibrary->getSchema(i);
            if (schema != nullptr && this->isUserSchemaName(schema->name()))
            {
                ++seen;
            }
        }
        return seen;
    }

    bool RoseDocument::hasActiveSchema() const
    {
        return mOpen && mLibrary != nullptr && mActiveSchema >= 0
            && static_cast<u32_t>(mActiveSchema) < this->userSchemaCount()
            && this->userSchemaAt(static_cast<u32_t>(mActiveSchema)) != nullptr;
    }

    bool RoseDocument::selectSchema(u32_t index)
    {
        if (!mOpen || index >= this->userSchemaCount())
        {
            return false;
        }
        mActiveSchema = static_cast<int>(index);
        return true;
    }

    String RoseDocument::schemaName(u32_t index) const
    {
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return String::empty;
        }
        return schema->name();
    }

    RoseSchemaKind RoseDocument::schemaKind(u32_t index) const
    {
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return RoseSchemaKind::None;
        }
        return schema->kind();
    }

    String RoseDocument::nextNewSchemaName() const
    {
        for (u32_t number = 1; ; ++number)
        {
            String name = String::format("Schema%u", number);
            if (!this->schemaNameTaken(name, -1) && mLibrary->getSchema(name) == nullptr)
            {
                return name;
            }
        }
    }

    bool RoseDocument::schemaNameTaken(const String& name, int skipIndex) const
    {
        u32_t count = this->userSchemaCount();
        for (u32_t index = 0; index < count; ++index)
        {
            if (skipIndex >= 0 && static_cast<int>(index) == skipIndex)
            {
                continue;
            }
            if (this->schemaName(index) == name)
            {
                return true;
            }
        }
        return false;
    }

    bool RoseDocument::schemaReaches(RoseSchema* start, RoseSchema* target) const
    {
        if (start == nullptr || target == nullptr)
        {
            return false;
        }
        std::set<RoseSchema*> seen;
        std::function<bool(RoseSchema*)> walk = [&](RoseSchema* node) -> bool
        {
            if (node == nullptr || seen.find(node) != seen.end())
            {
                return false;
            }
            if (node == target)
            {
                return true;
            }
            seen.insert(node);
            if (node->is(RoseSchemaKind::List))
            {
                return walk(node->getElementSchema());
            }
            if (node->is(RoseSchemaKind::Struct))
            {
                u32_t members = node->getMemberCount();
                for (u32_t i = 0; i < members; ++i)
                {
                    RoseSchema::Member* member = node->getMember(i);
                    if (member != nullptr && walk(member->schema))
                    {
                        return true;
                    }
                }
            }
            return false;
        };
        return walk(start);
    }

    bool RoseDocument::wouldCycle(RoseSchema* from, RoseSchema* to) const
    {
        if (from == nullptr || to == nullptr)
        {
            return false;
        }
        return this->schemaReaches(to, from);
    }

    bool RoseDocument::schemaReferenced(RoseSchema* schema) const
    {
        if (schema == nullptr || mLibrary == nullptr)
        {
            return false;
        }
        if (mLibrary->hasValueDependOnSchema(schema))
        {
            return true;
        }
        u32_t count = mLibrary->getSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* other = mLibrary->getSchema(i);
            if (other == nullptr || other == schema)
            {
                continue;
            }
            if (other->is(RoseSchemaKind::List) && other->getElementSchema() == schema)
            {
                return true;
            }
            if (other->is(RoseSchemaKind::Struct))
            {
                u32_t members = other->getMemberCount();
                for (u32_t m = 0; m < members; ++m)
                {
                    RoseSchema::Member* member = other->getMember(m);
                    if (member != nullptr && member->schema == schema)
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    String RoseDocument::nextMemberName(RoseSchema* schema) const
    {
        for (u32_t number = 1; ; ++number)
        {
            String name = String::format("field%u", number);
            if (schema == nullptr || schema->getMember(name) == nullptr)
            {
                return name;
            }
        }
    }

    RoseSchema* RoseDocument::resolveAssignableType(const String& typeName, RoseSchema* current) const
    {
        if (mLibrary == nullptr || typeName.isEmpty())
        {
            return nullptr;
        }
        RoseSchema* next = mLibrary->getSchema(typeName);
        if (next == nullptr)
        {
            return nullptr;
        }
        if (next == current || this->wouldCycle(current, next))
        {
            return nullptr;
        }
        if (isBuildinSchema(typeName) || this->isUserSchemaName(typeName))
        {
            return next;
        }
        return nullptr;
    }

    bool RoseDocument::addUserSchema(RoseSchemaKind kind)
    {
        if (!mOpen || mLibrary == nullptr)
        {
            this->setStatus(DocStatus::CannotCreateSchema);
            return false;
        }
        if (kind != RoseSchemaKind::Struct && kind != RoseSchemaKind::List
            && kind != RoseSchemaKind::Options)
        {
            this->setStatus(DocStatus::CannotCreateSchema);
            return false;
        }
        String name = this->nextNewSchemaName();
        RoseSchema* schema = mLibrary->addSchema(kind, name);
        if (schema == nullptr)
        {
            this->setStatus(DocStatus::CannotCreateSchema);
            return false;
        }
        if (kind == RoseSchemaKind::List)
        {
            schema->setElementSchema(mString);
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        u32_t count = this->userSchemaCount();
        if (count > 0)
        {
            mActiveSchema = static_cast<int>(count - 1);
        }
        return true;
    }

    bool RoseDocument::renameUserSchema(u32_t index, const String& name)
    {
        if (!mOpen || mLibrary == nullptr || index >= this->userSchemaCount())
        {
            return false;
        }
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return false;
        }
        String next = name.trim();
        if (next.isEmpty())
        {
            this->setStatus(DocStatus::SchemaNameEmpty);
            return false;
        }
        if (this->isReservedSchemaName(next))
        {
            this->setStatus(DocStatus::SchemaNameTaken);
            return false;
        }
        if (schema->name() == next)
        {
            return true;
        }
        if (mLibrary->getSchema(next) != nullptr)
        {
            this->setStatus(DocStatus::SchemaNameTaken);
            return false;
        }
        String from = schema->name();
        if (!this->renameSchemaByName(from, next))
        {
            this->setStatus(DocStatus::SchemaNameTaken);
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::deleteUserSchema(u32_t index)
    {
        if (!mOpen || mLibrary == nullptr || index >= this->userSchemaCount())
        {
            return false;
        }
        RoseSchema* schema = this->userSchemaAt(index);
        if (schema == nullptr)
        {
            return false;
        }
        if (this->isReservedSchemaName(schema->name()) || this->schemaReferenced(schema))
        {
            this->setStatus(DocStatus::CannotDeleteSchema);
            return false;
        }
        String name = schema->name();
        if (!this->removeSchemaByName(name))
        {
            this->setStatus(DocStatus::CannotDeleteSchema);
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        u32_t count = this->userSchemaCount();
        if (mActiveSchema == static_cast<int>(index))
        {
            if (count == 0)
            {
                mActiveSchema = -1;
            }
            else if (static_cast<u32_t>(mActiveSchema) >= count)
            {
                mActiveSchema = static_cast<int>(count - 1);
            }
        }
        else if (mActiveSchema > static_cast<int>(index))
        {
            --mActiveSchema;
        }
        return true;
    }

    u32_t RoseDocument::schemaMemberCount() const
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct))
        {
            return 0;
        }
        return schema->getMemberCount();
    }

    String RoseDocument::schemaMemberName(u32_t memberIndex) const
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || memberIndex >= schema->getMemberCount())
        {
            return String::empty;
        }
        RoseSchema::Member* member = schema->getMember(memberIndex);
        if (member == nullptr)
        {
            return String::empty;
        }
        return member->name;
    }

    String RoseDocument::schemaMemberTypeName(u32_t memberIndex) const
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || memberIndex >= schema->getMemberCount())
        {
            return String::empty;
        }
        RoseSchema::Member* member = schema->getMember(memberIndex);
        if (member == nullptr || member->schema == nullptr)
        {
            return String::empty;
        }
        return member->schema->name();
    }

    bool RoseDocument::addSchemaMember()
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || mString == nullptr)
        {
            return false;
        }
        if (!schema->addMember(this->nextMemberName(schema), mString))
        {
            this->setStatus(DocStatus::CannotAddMember);
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::renameSchemaMember(u32_t memberIndex, const String& name)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || memberIndex >= schema->getMemberCount())
        {
            return false;
        }
        RoseSchema::Member* member = schema->getMember(memberIndex);
        if (member == nullptr)
        {
            return false;
        }
        String next = name.trim();
        if (next.isEmpty())
        {
            this->setStatus(DocStatus::MemberNameEmpty);
            return false;
        }
        if (member->name == next)
        {
            return true;
        }
        if (schema->getMember(next) != nullptr)
        {
            this->setStatus(DocStatus::MemberNameTaken);
            return false;
        }
        member->name = next;
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::setSchemaMemberType(u32_t memberIndex, const String& typeName)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || memberIndex >= schema->getMemberCount())
        {
            return false;
        }
        RoseSchema::Member* member = schema->getMember(memberIndex);
        if (member == nullptr)
        {
            return false;
        }
        RoseSchema* next = this->resolveAssignableType(typeName, schema);
        if (next == nullptr)
        {
            return false;
        }
        if (!schema->setMember(member->name, next))
        {
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::moveSchemaMember(u32_t memberIndex, int delta)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || delta == 0)
        {
            return false;
        }
        u32_t count = schema->getMemberCount();
        if (memberIndex >= count)
        {
            return false;
        }
        int next = static_cast<int>(memberIndex) + delta;
        if (next < 0 || static_cast<u32_t>(next) >= count)
        {
            return false;
        }
        RoseSchema::Member* a = schema->getMember(memberIndex);
        RoseSchema::Member* b = schema->getMember(static_cast<u32_t>(next));
        if (a == nullptr || b == nullptr)
        {
            return false;
        }
        std::swap(*a, *b);
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::deleteSchemaMember(u32_t memberIndex)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || memberIndex >= schema->getMemberCount())
        {
            return false;
        }
        RoseSchema::Member* member = schema->getMember(memberIndex);
        if (member == nullptr)
        {
            return false;
        }
        schema->delMember(member->name);
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    String RoseDocument::schemaElementTypeName() const
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::List))
        {
            return String::empty;
        }
        RoseSchema* element = schema->getElementSchema();
        if (element == nullptr)
        {
            return String::empty;
        }
        return element->name();
    }

    bool RoseDocument::setSchemaElementType(const String& typeName)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::List))
        {
            return false;
        }
        RoseSchema* next = this->resolveAssignableType(typeName, schema);
        if (next == nullptr)
        {
            return false;
        }
        schema->setElementSchema(next);
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    std::vector<String> RoseDocument::schemaAssignableKindNames() const
    {
        std::vector<String> names;
        if (mLibrary == nullptr)
        {
            return names;
        }
        RoseSchema* current = this->activeSchema();
        for (u32_t i = 0; i < buildinSchemaCount(); ++i)
        {
            const char* builtin = buildinSchemaName(i);
            RoseSchema* candidate = mLibrary->getSchema(builtin);
            if (candidate == nullptr || this->wouldCycle(current, candidate))
            {
                continue;
            }
            names.push_back(String(builtin));
        }
        u32_t count = this->userSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* candidate = this->userSchemaAt(i);
            if (candidate == nullptr || candidate == current || this->wouldCycle(current, candidate))
            {
                continue;
            }
            names.push_back(candidate->name());
        }
        return names;
    }

    std::vector<String> RoseDocument::librarySchemaNames() const
    {
        std::vector<String> names;
        if (mLibrary == nullptr)
        {
            return names;
        }
        names.reserve(buildinSchemaCount() + this->userSchemaCount());
        for (u32_t i = 0; i < buildinSchemaCount(); ++i)
        {
            names.push_back(String(buildinSchemaName(i)));
        }
        u32_t count = this->userSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* schema = this->userSchemaAt(i);
            if (schema != nullptr)
            {
                names.push_back(schema->name());
            }
        }
        return names;
    }

    std::vector<String> RoseDocument::userSchemaNames() const
    {
        std::vector<String> names;
        if (mLibrary == nullptr)
        {
            return names;
        }
        u32_t count = this->userSchemaCount();
        names.reserve(count);
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* schema = this->userSchemaAt(i);
            if (schema != nullptr)
            {
                names.push_back(schema->name());
            }
        }
        return names;
    }

    std::vector<String> RoseDocument::columnTypeNames() const
    {
        std::vector<String> names;
        for (u32_t i = 0; i < buildinSchemaCount(); ++i)
        {
            names.push_back(String(buildinSchemaName(i)));
        }
        u32_t count = this->userSchemaCount();
        for (u32_t i = 0; i < count; ++i)
        {
            RoseSchema* schema = this->userSchemaAt(i);
            if (schema != nullptr)
            {
                names.push_back(schema->name());
            }
        }
        return names;
    }

    bool RoseDocument::isListType(const String& typeName) const
    {
        if (!this->isNestedColumnType(typeName))
        {
            return false;
        }
        RoseSchema* schema = this->storageForType(typeName);
        return schema != nullptr && schema->is(RoseSchemaKind::List);
    }

    InstanceMember RoseDocument::memberFromStorage(RoseSchema* storage, const String& id, const String& name) const
    {
        InstanceMember member;
        member.id = id;
        member.name = name;
        member.schemaName = storage != nullptr ? storage->name() : String("String");
        member.options = schemaOptionsFrom(optionsSchemaFor(storage));
        member.nestedStruct = storage != nullptr && storage->is(RoseSchemaKind::Struct);
        member.nestedList = this->isListType(member.schemaName);
        member.singleOption = isOptionsSchemaKind(storage);
        member.multiOption = isMultiOptionsListSchema(storage);
        return member;
    }

    String RoseDocument::displayFromValue(RoseValue* value, const InstanceMember& info) const
    {
        if (value == nullptr || value->schema == nullptr || value->schema->is(RoseSchemaKind::None))
        {
            return String::empty;
        }
        if (info.nestedStruct)
        {
            return String::format("{%u}", value->schema->getMemberCount());
        }
        if (info.nestedList)
        {
            return String::format("[%u]", mLibrary->count(value));
        }
        if (info.multiOption)
        {
            return joinSelected(this->labelsFromValue(value, info));
        }
        if (value->schema->is(RoseSchemaKind::Int))
        {
            i64_t number = 0;
            return mLibrary->get(value, number) ? String::format("%lld", static_cast<long long>(number)) : String::empty;
        }
        if (value->schema->is(RoseSchemaKind::Float))
        {
            f64_t number = 0;
            return mLibrary->get(value, number) ? String::format("%.15g", number) : String::empty;
        }
        if (value->schema->is(RoseSchemaKind::Bool))
        {
            bool flag = false;
            if (!mLibrary->get(value, flag))
            {
                return String::empty;
            }
            return flag ? "true" : "false";
        }
        String stored;
        if (!mLibrary->get(value, stored))
        {
            return String::empty;
        }
        if (isDateSchemaName(info.schemaName))
        {
            return displayDate(stored);
        }
        if (isTimeSchemaName(info.schemaName))
        {
            return displayTime(stored);
        }
        if (isDateTimeSchemaName(info.schemaName))
        {
            return displayDateTime(stored);
        }
        if (isColorSchemaName(info.schemaName))
        {
            Color color;
            if (parseColor(stored, color))
            {
                return formatColor(color);
            }
        }
        if (info.singleOption)
        {
            return optionDisplayLabel(info.options, stored);
        }
        return stored;
    }

    String RoseDocument::textFromValue(RoseValue* value, const InstanceMember& info) const
    {
        return this->displayFromValue(value, info);
    }

    std::vector<String> RoseDocument::labelsFromValue(RoseValue* value, const InstanceMember& info) const
    {
        std::vector<String> names;
        if (value == nullptr || value->schema == nullptr || value->schema->is(RoseSchemaKind::None))
        {
            return {};
        }
        if (value->schema->is(RoseSchemaKind::List))
        {
            u32_t count = mLibrary->count(value);
            for (u32_t index = 0; index < count; ++index)
            {
                String item;
                if (mLibrary->get(value, index, item) && !item.isEmpty())
                {
                    names.push_back(item);
                }
            }
        }
        else
        {
            String stored;
            if (mLibrary->get(value, stored) && !stored.isEmpty())
            {
                names.push_back(stored);
            }
        }
        std::vector<String> labels;
        for (const String& name : names)
        {
            labels.push_back(optionDisplayLabel(info.options, name));
        }
        return this->filterLabels(labels, info.options);
    }

    RoseValue* RoseDocument::makeStoredValue(RoseSchema* schema, const std::vector<SchemaOption>& options, const String& text, bool nested)
    {
        if (mLibrary == nullptr)
        {
            return nullptr;
        }
        if (nested)
        {
            if (trimCopy(text).isEmpty())
            {
                return this->makeNone();
            }
            return schema != nullptr ? mLibrary->make(schema) : nullptr;
        }
        String value = trimCopy(text);
        if (schema != nullptr && isOptionsSchemaKind(schema))
        {
            String name = optionStorageNameFromLabel(options, value);
            if (!name.isEmpty())
            {
                value = name;
            }
        }
        if (value.isEmpty() || !validateStoredText(schema, value))
        {
            return this->makeNone();
        }
        RoseValue* made = mLibrary->make(schema);
        if (made == nullptr)
        {
            return nullptr;
        }
        if (schema != nullptr && schema->is(RoseSchemaKind::Int))
        {
            i64_t number = 0;
            parseInteger(value, number);
            mLibrary->set(made, number);
        }
        else if (schema != nullptr && schema->is(RoseSchemaKind::Float))
        {
            f64_t number = 0;
            parseFloat(value, number);
            mLibrary->set(made, number);
        }
        else if (schema != nullptr && schema->is(RoseSchemaKind::Bool))
        {
            bool flag = false;
            parseBool(value, flag);
            mLibrary->set(made, flag);
        }
        else
        {
            mLibrary->set(made, canonicalStoredText(schema, value));
        }
        return made;
    }

    bool RoseDocument::writeMemberValue(RoseValue* parent, const NestedHop& hop, const InstanceMember& info, const String& text)
    {
        if (parent == nullptr || mLibrary == nullptr)
        {
            return false;
        }
        if (info.multiOption)
        {
            this->writeMemberLabels(parent, hop, info, splitSelected(text));
            return true;
        }
        String trimmed = trimCopy(text);
        if (!hop.list && parent->schema != nullptr && parent->schema->is(RoseSchemaKind::Struct))
        {
            RoseValue* slot = this->memberValueAt(parent, hop.member);
            if (slot != nullptr && slot->schema != nullptr && slot->schema->is(RoseSchemaKind::None))
            {
                RoseValue* made = this->makeStoredValue(slot->schema, info.options, text, false);
                if (made == nullptr)
                {
                    return false;
                }
                return mLibrary->set(parent, hop.member, made);
            }
            if (slot != nullptr && slot->schema != nullptr && !slot->schema->is(RoseSchemaKind::None))
            {
                if (trimmed.isEmpty())
                {
                    RoseValue* none = this->makeNone();
                    if (none == nullptr)
                    {
                        return false;
                    }
                    return mLibrary->set(parent, hop.member, none);
                }
                if (slot->schema->is(RoseSchemaKind::String))
                {
                    return mLibrary->set(slot, canonicalStoredText(slot->schema, trimmed));
                }
                if (slot->schema->is(RoseSchemaKind::Int))
                {
                    i64_t number = 0;
                    if (!parseInteger(trimmed, number))
                    {
                        return false;
                    }
                    return mLibrary->set(slot, number);
                }
                if (slot->schema->is(RoseSchemaKind::Float))
                {
                    f64_t number = 0;
                    if (!parseFloat(trimmed, number))
                    {
                        return false;
                    }
                    return mLibrary->set(slot, number);
                }
                if (slot->schema->is(RoseSchemaKind::Bool))
                {
                    bool flag = false;
                    if (!parseBool(trimmed, flag))
                    {
                        return false;
                    }
                    return mLibrary->set(slot, flag);
                }
            }
        }
        RoseSchema* storage = this->storageForType(info.schemaName);
        RoseValue* made = this->makeStoredValue(storage, info.options, text, info.nestedStruct || info.nestedList);
        if (made == nullptr)
        {
            return false;
        }
        if (hop.list)
        {
            return mLibrary->set(parent, hop.index, made);
        }
        return mLibrary->set(parent, hop.member, made);
    }

    void RoseDocument::writeMemberLabels(RoseValue* parent, const NestedHop& hop, const InstanceMember& info, const std::vector<String>& labels)
    {
        if (parent == nullptr || mLibrary == nullptr)
        {
            return;
        }
        std::vector<String> filtered = this->filterLabels(labels, info.options);
        RoseValue* made = nullptr;
        if (filtered.empty())
        {
            made = this->makeNone();
        }
        else
        {
            RoseSchema* storage = this->storageForType(info.schemaName);
            made = mLibrary->make(storage);
            if (made != nullptr)
            {
                RoseSchema* opts = optionsSchemaFor(storage);
                mLibrary->clear(made);
                for (const String& label : filtered)
                {
                    String name = optionStorageNameFromLabel(info.options, label);
                    if (name.isEmpty())
                    {
                        continue;
                    }
                    if (info.singleOption)
                    {
                        mLibrary->set(made, name);
                        break;
                    }
                    RoseValue* item = opts != nullptr ? mLibrary->make(opts) : mLibrary->make(mString);
                    if (item != nullptr)
                    {
                        mLibrary->set(item, name);
                        mLibrary->push(made, item);
                    }
                }
            }
        }
        if (made == nullptr)
        {
            return;
        }
        if (hop.list)
        {
            mLibrary->set(parent, hop.index, made);
        }
        else
        {
            mLibrary->set(parent, hop.member, made);
        }
    }

    std::vector<SchemaOption> RoseDocument::schemaOptions() const
    {
        return schemaOptionsFrom(this->activeSchema());
    }

    bool RoseDocument::setSchemaOptions(const std::vector<SchemaOption>& options)
    {
        RoseSchema* schema = this->activeSchema();
        if (schema == nullptr || !schema->is(RoseSchemaKind::Options))
        {
            return false;
        }
        if (optionNameConflict(options))
        {
            this->setStatus(DocStatus::OptionNameTaken);
            return false;
        }
        if (!replaceSchemaOptions(schema, options))
        {
            this->setStatus(DocStatus::CannotUpdateOptions);
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    RoseSchema* RoseDocument::storageForType(const String& typeName) const
    {
        String name = canonicalizeColumnType(typeName);
        if (mLibrary == nullptr)
        {
            return mString;
        }
        RoseSchema* schema = mLibrary->getSchema(name);
        return schema != nullptr ? schema : mString;
    }

    bool RoseDocument::isNestedColumnType(const String& typeName) const
    {
        String name = canonicalizeColumnType(typeName);
        if (isBuildinSchema(name))
        {
            return false;
        }
        RoseSchema* schema = mLibrary != nullptr ? mLibrary->getSchema(name) : nullptr;
        if (schema == nullptr)
        {
            return false;
        }
        if (isOptionsSchemaKind(schema) || isMultiOptionsListSchema(schema))
        {
            return false;
        }
        return schema->is(RoseSchemaKind::Struct) || schema->is(RoseSchemaKind::List);
    }

    RoseSchema* RoseDocument::noneSchema()
    {
        RoseSchema* schema = mLibrary->getSchema("None");
        if (schema == nullptr)
        {
            schema = mLibrary->addSchema(RoseSchemaKind::None, "None");
        }
        return schema;
    }

    RoseValue* RoseDocument::makeNone()
    {
        RoseSchema* none = this->noneSchema();
        RoseValue* made = mLibrary->make(mString);
        if (made == nullptr || none == nullptr)
        {
            return nullptr;
        }
        made->schema = none;
        return made;
    }

    RoseValue* RoseDocument::memberValueAt(RoseValue* object, const String& memberName) const
    {
        if (mLibrary == nullptr || object == nullptr || object->schema == nullptr)
        {
            return nullptr;
        }
        if (!object->schema->is(RoseSchemaKind::Struct))
        {
            return nullptr;
        }
        try
        {
            return mLibrary->get(object, memberName);
        }
        catch (const std::out_of_range&)
        {
            return nullptr;
        }
    }

    std::vector<String> RoseDocument::filterLabels(const std::vector<String>& labels, const std::vector<SchemaOption>& options) const
    {
        std::vector<String> out;
        for (const SchemaOption& option : options)
        {
            if (option.label.isEmpty())
            {
                continue;
            }
            if (selectedContains(labels, option.label) && !selectedContains(out, option.label))
            {
                out.push_back(option.label);
            }
        }
        return out;
    }

    bool RoseDocument::ensureInstancesRegistry()
    {
        if (mLibrary == nullptr || mString == nullptr)
        {
            return false;
        }
        mInstances = mLibrary->get("instances");
        if (mInstances != nullptr)
        {
            return true;
        }
        RoseSchema* listSchema = mLibrary->getSchema("InstanceNames");
        if (listSchema == nullptr)
        {
            listSchema = mLibrary->addSchema(RoseSchemaKind::List, "InstanceNames");
            if (listSchema == nullptr)
            {
                return false;
            }
            listSchema->setElementSchema(mString);
        }
        mInstances = mLibrary->make(listSchema);
        if (mInstances == nullptr)
        {
            return false;
        }
        mLibrary->set("instances", mInstances);
        return true;
    }

    bool RoseDocument::isReservedRootName(const String& name) const
    {
        return name == "tables" || name == "instances";
    }

    String RoseDocument::instanceKeyAt(u32_t index) const
    {
        if (mLibrary == nullptr || mInstances == nullptr || index >= mLibrary->count(mInstances))
        {
            return String::empty;
        }
        String key;
        if (!mLibrary->get(mInstances, index, key))
        {
            return String::empty;
        }
        return key;
    }

    u32_t RoseDocument::instanceCount() const
    {
        if (mLibrary == nullptr || mInstances == nullptr)
        {
            return 0;
        }
        return mLibrary->count(mInstances);
    }

    bool RoseDocument::hasActiveInstance() const
    {
        return mOpen && mLibrary != nullptr && mActiveInstance >= 0
            && static_cast<u32_t>(mActiveInstance) < this->instanceCount();
    }

    u32_t RoseDocument::activeInstanceIndex() const
    {
        return mActiveInstance < 0 ? 0 : static_cast<u32_t>(mActiveInstance);
    }

    bool RoseDocument::selectInstance(u32_t index)
    {
        if (!mOpen || index >= this->instanceCount())
        {
            return false;
        }
        mActiveInstance = static_cast<int>(index);
        return true;
    }

    String RoseDocument::instanceName(u32_t index) const
    {
        return this->instanceKeyAt(index);
    }

    RoseValue* RoseDocument::instanceValue(u32_t index) const
    {
        if (mLibrary == nullptr)
        {
            return nullptr;
        }
        String key = this->instanceKeyAt(index);
        if (key.isEmpty())
        {
            return nullptr;
        }
        return mLibrary->get(key);
    }

    RoseValue* RoseDocument::activeInstanceValue() const
    {
        if (!this->hasActiveInstance())
        {
            return nullptr;
        }
        return this->instanceValue(static_cast<u32_t>(mActiveInstance));
    }

    String RoseDocument::instanceSchemaName(u32_t index) const
    {
        RoseValue* value = this->instanceValue(index);
        if (value == nullptr || value->schema == nullptr)
        {
            return String::empty;
        }
        return value->schema->name();
    }

    bool RoseDocument::instanceNameTaken(const String& name, int skipIndex) const
    {
        String next = name.trim();
        if (next.isEmpty() || this->isReservedRootName(next))
        {
            return true;
        }
        u32_t count = this->instanceCount();
        for (u32_t i = 0; i < count; ++i)
        {
            if (skipIndex >= 0 && static_cast<int>(i) == skipIndex)
            {
                continue;
            }
            if (this->instanceKeyAt(i) == next)
            {
                return true;
            }
        }
        RoseValue* self = skipIndex >= 0 ? this->instanceValue(static_cast<u32_t>(skipIndex)) : nullptr;
        RoseValue* existing = mLibrary != nullptr ? mLibrary->get(next) : nullptr;
        return existing != nullptr && existing != self;
    }

    String RoseDocument::nextNewInstanceName() const
    {
        for (u32_t number = 1; number < 100000; ++number)
        {
            String name = String::format("Instance %u", number);
            if (!this->instanceNameTaken(name, -1))
            {
                return name;
            }
        }
        return String("Instance");
    }

    bool RoseDocument::addInstance(const String& schemaName)
    {
        if (!mOpen || mLibrary == nullptr || !this->ensureInstancesRegistry())
        {
            return false;
        }
        RoseSchema* schema = mLibrary->getSchema(schemaName);
        if (schema == nullptr)
        {
            this->setStatus(DocStatus::CannotCreateInstance);
            return false;
        }
        RoseValue* made = mLibrary->make(schema);
        if (made == nullptr)
        {
            this->setStatus(DocStatus::CannotCreateInstance);
            return false;
        }
        String name = this->nextNewInstanceName();
        mLibrary->set(name, made);
        if (!mLibrary->push(mInstances, name))
        {
            mLibrary->removeRoot(name);
            this->setStatus(DocStatus::CannotCreateInstance);
            return false;
        }
        mActiveInstance = static_cast<int>(this->instanceCount() - 1);
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::renameInstance(u32_t index, const String& name)
    {
        if (!mOpen || mLibrary == nullptr || index >= this->instanceCount())
        {
            return false;
        }
        String next = name.trim();
        if (next.isEmpty())
        {
            this->setStatus(DocStatus::InstanceNameEmpty);
            return false;
        }
        if (this->instanceNameTaken(next, static_cast<int>(index)))
        {
            this->setStatus(DocStatus::InstanceNameTaken);
            return false;
        }
        String from = this->instanceKeyAt(index);
        if (from.isEmpty() || from == next)
        {
            this->setStatus(DocStatus::Ready);
            return true;
        }
        if (!mLibrary->renameRoot(from, next))
        {
            this->setStatus(DocStatus::InstanceNameTaken);
            return false;
        }
        if (!mLibrary->set(mInstances, index, next))
        {
            mLibrary->renameRoot(next, from);
            this->setStatus(DocStatus::InstanceNameTaken);
            return false;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    bool RoseDocument::deleteInstance(u32_t index)
    {
        if (!mOpen || mLibrary == nullptr || index >= this->instanceCount())
        {
            return false;
        }
        String key = this->instanceKeyAt(index);
        mLibrary->remove(mInstances, index);
        mLibrary->removeRoot(key);
        u32_t count = this->instanceCount();
        if (count == 0)
        {
            mActiveInstance = -1;
        }
        else if (mActiveInstance == static_cast<int>(index))
        {
            if (static_cast<u32_t>(index) >= count)
            {
                mActiveInstance = static_cast<int>(count - 1);
            }
        }
        else if (mActiveInstance > static_cast<int>(index))
        {
            --mActiveInstance;
        }
        this->markDirty();
        this->setStatus(DocStatus::Ready);
        return true;
    }

    InstanceMember RoseDocument::instanceRootMember() const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr || value->schema == nullptr)
        {
            return InstanceMember();
        }
        return this->memberFromStorage(value->schema, String::empty, String::empty);
    }

    String RoseDocument::instanceText() const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr)
        {
            return String::empty;
        }
        InstanceMember info = this->instanceRootMember();
        return this->textFromValue(value, info);
    }

    bool RoseDocument::setInstanceText(const String& text)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || mLibrary == nullptr || root->schema == nullptr)
        {
            return false;
        }
        InstanceMember info = this->instanceRootMember();
        if (info.nestedStruct || info.nestedList)
        {
            return false;
        }
        if (info.multiOption)
        {
            return this->setInstanceLabels(splitSelected(text));
        }
        if (info.singleOption)
        {
            String name = optionStorageNameFromLabel(info.options, trimCopy(text));
            String before;
            mLibrary->get(root, before);
            if (name.isEmpty())
            {
                mLibrary->set(root, String::empty);
            }
            else
            {
                mLibrary->set(root, name);
            }
            String after;
            mLibrary->get(root, after);
            if (before != after)
            {
                this->markDirty();
            }
            return true;
        }
        String trimmed = trimCopy(text);
        RoseSchema* rootSchema = root->schema;
        if (!trimmed.isEmpty() && !validateStoredText(rootSchema, trimmed))
        {
            this->setStatus(DocStatus::TypeMismatchCleared);
        }
        String before = this->instanceText();
        if (trimmed.isEmpty())
        {
            if (root->schema->is(RoseSchemaKind::Int))
            {
                mLibrary->set(root, static_cast<i64_t>(0));
            }
            else if (root->schema->is(RoseSchemaKind::Float))
            {
                mLibrary->set(root, static_cast<f64_t>(0));
            }
            else if (root->schema->is(RoseSchemaKind::Bool))
            {
                mLibrary->set(root, false);
            }
            else
            {
                mLibrary->set(root, String::empty);
            }
        }
        else if (rootSchema != nullptr && rootSchema->is(RoseSchemaKind::Int))
        {
            i64_t number = 0;
            parseInteger(trimmed, number);
            mLibrary->set(root, number);
        }
        else if (rootSchema != nullptr && rootSchema->is(RoseSchemaKind::Float))
        {
            f64_t number = 0;
            parseFloat(trimmed, number);
            mLibrary->set(root, number);
        }
        else if (rootSchema != nullptr && rootSchema->is(RoseSchemaKind::Bool))
        {
            bool flag = false;
            parseBool(trimmed, flag);
            mLibrary->set(root, flag);
        }
        else
        {
            mLibrary->set(root, canonicalStoredText(rootSchema, trimmed));
        }
        if (before != this->instanceText())
        {
            this->markDirty();
        }
        return true;
    }

    std::vector<String> RoseDocument::instanceLabels() const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr)
        {
            return {};
        }
        return this->labelsFromValue(value, this->instanceRootMember());
    }

    bool RoseDocument::setInstanceLabels(const std::vector<String>& labels)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || mLibrary == nullptr)
        {
            return false;
        }
        InstanceMember info = this->instanceRootMember();
        std::vector<String> filtered = this->filterLabels(labels, info.options);
        if (info.singleOption)
        {
            String name = filtered.empty() ? String::empty : optionStorageNameFromLabel(info.options, filtered[0]);
            if (name.isEmpty())
            {
                mLibrary->set(root, String::empty);
            }
            else
            {
                mLibrary->set(root, name);
            }
            this->markDirty();
            return true;
        }
        if (!info.multiOption || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List))
        {
            return false;
        }
        RoseSchema* opts = optionsSchemaFor(root->schema);
        mLibrary->clear(root);
        for (const String& label : filtered)
        {
            String name = optionStorageNameFromLabel(info.options, label);
            if (name.isEmpty())
            {
                continue;
            }
            RoseValue* item = opts != nullptr ? mLibrary->make(opts) : mLibrary->make(mString);
            if (item == nullptr)
            {
                continue;
            }
            mLibrary->set(item, name);
            mLibrary->push(root, item);
        }
        this->markDirty();
        return true;
    }

    RoseSchema* RoseDocument::instanceSchemaAtPath(const std::vector<NestedHop>& path) const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr || value->schema == nullptr)
        {
            return nullptr;
        }
        RoseSchema* schema = value->schema;
        for (const NestedHop& hop : path)
        {
            if (schema == nullptr)
            {
                return nullptr;
            }
            if (hop.list)
            {
                if (!schema->is(RoseSchemaKind::List))
                {
                    return nullptr;
                }
                schema = schema->getElementSchema();
                continue;
            }
            if (!schema->is(RoseSchemaKind::Struct))
            {
                return nullptr;
            }
            RoseSchema::Member* member = schema->getMember(hop.member);
            if (member == nullptr)
            {
                return nullptr;
            }
            schema = member->schema;
        }
        return schema;
    }

    InstanceMember RoseDocument::instanceLeafAtPath(const std::vector<NestedHop>& path) const
    {
        if (path.empty())
        {
            return this->instanceRootMember();
        }
        std::vector<NestedHop> parent(path.begin(), path.end() - 1);
        RoseSchema* parentSchema = this->instanceSchemaAtPath(parent);
        if (parentSchema == nullptr)
        {
            return InstanceMember();
        }
        const NestedHop& hop = path.back();
        if (hop.list)
        {
            if (!parentSchema->is(RoseSchemaKind::List))
            {
                return InstanceMember();
            }
            InstanceMember member = this->memberFromStorage(parentSchema->getElementSchema(), String::empty,
                String::format("Item %u", hop.index + 1));
            member.listItem = true;
            return member;
        }
        if (!parentSchema->is(RoseSchemaKind::Struct))
        {
            return InstanceMember();
        }
        RoseSchema::Member* member = parentSchema->getMember(hop.member);
        if (member == nullptr)
        {
            return InstanceMember();
        }
        return this->memberFromStorage(member->schema, member->name, member->name);
    }

    RoseValue* RoseDocument::instanceValueAtPath(const std::vector<NestedHop>& path) const
    {
        RoseValue* current = this->activeInstanceValue();
        if (current == nullptr)
        {
            return nullptr;
        }
        for (const NestedHop& hop : path)
        {
            if (current == nullptr)
            {
                return nullptr;
            }
            if (hop.list)
            {
                if (current->schema == nullptr || !current->schema->is(RoseSchemaKind::List))
                {
                    return nullptr;
                }
                try
                {
                    current = mLibrary->get(current, hop.index);
                }
                catch (const std::out_of_range&)
                {
                    return nullptr;
                }
                continue;
            }
            current = this->memberValueAt(current, hop.member);
        }
        return current;
    }

    RoseValue* RoseDocument::instanceEnsureAtPath(const std::vector<NestedHop>& path)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || root->schema == nullptr || mLibrary == nullptr)
        {
            return nullptr;
        }
        auto ensureMember = [this](RoseValue* parent, const String& field, RoseSchema* want) -> RoseValue*
        {
            if (parent == nullptr || want == nullptr)
            {
                return nullptr;
            }
            RoseValue* slot = this->memberValueAt(parent, field);
            if (slot == nullptr || slot->schema == nullptr || slot->schema->is(RoseSchemaKind::None)
                || slot->schema != want)
            {
                RoseValue* made = mLibrary->make(want);
                if (made == nullptr)
                {
                    return nullptr;
                }
                mLibrary->set(parent, field, made);
                return this->memberValueAt(parent, field);
            }
            return slot;
        };
        RoseValue* current = root;
        RoseSchema* walk = root->schema;
        for (const NestedHop& hop : path)
        {
            if (current == nullptr || walk == nullptr)
            {
                return nullptr;
            }
            if (hop.list)
            {
                if (!walk->is(RoseSchemaKind::List))
                {
                    return nullptr;
                }
                RoseSchema* element = walk->getElementSchema();
                RoseValue* item = nullptr;
                try
                {
                    item = mLibrary->get(current, hop.index);
                }
                catch (const std::out_of_range&)
                {
                    item = nullptr;
                }
                if (item == nullptr || item->schema == nullptr || item->schema->is(RoseSchemaKind::None)
                    || item->schema != element)
                {
                    RoseValue* made = mLibrary->make(element);
                    if (made == nullptr)
                    {
                        return nullptr;
                    }
                    u32_t count = mLibrary->count(current);
                    if (hop.index >= count)
                    {
                        mLibrary->push(current, made);
                    }
                    else
                    {
                        mLibrary->set(current, hop.index, made);
                    }
                    try
                    {
                        item = mLibrary->get(current, hop.index);
                    }
                    catch (const std::out_of_range&)
                    {
                        return nullptr;
                    }
                }
                current = item;
                walk = element;
                continue;
            }
            if (!walk->is(RoseSchemaKind::Struct))
            {
                return nullptr;
            }
            RoseSchema::Member* member = walk->getMember(hop.member);
            if (member == nullptr)
            {
                return nullptr;
            }
            current = ensureMember(current, hop.member, member->schema);
            walk = member->schema;
        }
        return current;
    }

    RoseValue* RoseDocument::instanceEnsureParentAtPath(const std::vector<NestedHop>& path)
    {
        if (path.empty())
        {
            return this->activeInstanceValue();
        }
        std::vector<NestedHop> parent(path.begin(), path.end() - 1);
        return this->instanceEnsureAtPath(parent);
    }

    u32_t RoseDocument::instanceStructMemberCount() const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr || value->schema == nullptr || !value->schema->is(RoseSchemaKind::Struct))
        {
            return 0;
        }
        return value->schema->getMemberCount();
    }

    InstanceMember RoseDocument::instanceStructMember(u32_t memberIndex) const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr || value->schema == nullptr || !value->schema->is(RoseSchemaKind::Struct)
            || memberIndex >= value->schema->getMemberCount())
        {
            return InstanceMember();
        }
        RoseSchema::Member* member = value->schema->getMember(memberIndex);
        if (member == nullptr)
        {
            return InstanceMember();
        }
        return this->memberFromStorage(member->schema, member->name, member->name);
    }

    u32_t RoseDocument::instanceNestedMemberCount(const std::vector<NestedHop>& path) const
    {
        RoseSchema* schema = this->instanceSchemaAtPath(path);
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct))
        {
            return 0;
        }
        return schema->getMemberCount();
    }

    InstanceMember RoseDocument::instanceNestedMember(const std::vector<NestedHop>& path, u32_t index) const
    {
        RoseSchema* schema = this->instanceSchemaAtPath(path);
        if (schema == nullptr || !schema->is(RoseSchemaKind::Struct) || index >= schema->getMemberCount())
        {
            return InstanceMember();
        }
        RoseSchema::Member* member = schema->getMember(index);
        if (member == nullptr)
        {
            return InstanceMember();
        }
        return this->memberFromStorage(member->schema, member->name, member->name);
    }

    InstanceMember RoseDocument::instanceNestedListElement(const std::vector<NestedHop>& path) const
    {
        RoseSchema* schema = this->instanceSchemaAtPath(path);
        if (schema == nullptr || !schema->is(RoseSchemaKind::List))
        {
            return InstanceMember();
        }
        return this->memberFromStorage(schema->getElementSchema(), String::empty, String::empty);
    }

    u32_t RoseDocument::instanceNestedListCount(const std::vector<NestedHop>& path) const
    {
        RoseValue* list = this->instanceValueAtPath(path);
        if (list == nullptr || list->schema == nullptr || !list->schema->is(RoseSchemaKind::List))
        {
            return 0;
        }
        return mLibrary->count(list);
    }

    String RoseDocument::instanceStructText(const std::vector<NestedHop>& path) const
    {
        if (path.empty())
        {
            return this->instanceText();
        }
        return this->textFromValue(this->instanceValueAtPath(path), this->instanceLeafAtPath(path));
    }

    bool RoseDocument::setInstanceStructText(const std::vector<NestedHop>& path, const String& text)
    {
        if (!mOpen || path.empty())
        {
            return false;
        }
        InstanceMember leaf = this->instanceLeafAtPath(path);
        RoseValue* parent = this->instanceEnsureParentAtPath(path);
        if (parent == nullptr)
        {
            return false;
        }
        String before = this->instanceStructText(path);
        if (!this->writeMemberValue(parent, path.back(), leaf, trimCopy(text)))
        {
            return false;
        }
        if (before != this->instanceStructText(path))
        {
            this->markDirty();
        }
        return true;
    }

    std::vector<String> RoseDocument::instanceStructLabels(const std::vector<NestedHop>& path) const
    {
        if (path.empty())
        {
            return this->instanceLabels();
        }
        return this->labelsFromValue(this->instanceValueAtPath(path), this->instanceLeafAtPath(path));
    }

    bool RoseDocument::setInstanceStructLabels(const std::vector<NestedHop>& path, const std::vector<String>& labels)
    {
        if (!mOpen || path.empty())
        {
            return false;
        }
        InstanceMember leaf = this->instanceLeafAtPath(path);
        RoseValue* parent = this->instanceEnsureParentAtPath(path);
        if (parent == nullptr)
        {
            return false;
        }
        this->writeMemberLabels(parent, path.back(), leaf, labels);
        this->markDirty();
        return true;
    }

    bool RoseDocument::instanceStructListInsert(const std::vector<NestedHop>& path, u32_t index)
    {
        RoseSchema* schema = this->instanceSchemaAtPath(path);
        if (schema == nullptr || !schema->is(RoseSchemaKind::List))
        {
            return false;
        }
        RoseSchema* element = schema->getElementSchema();
        if (element == nullptr)
        {
            return false;
        }
        RoseValue* list = this->instanceEnsureAtPath(path);
        if (list == nullptr)
        {
            return false;
        }
        RoseValue* item = mLibrary->make(element);
        if (item == nullptr)
        {
            return false;
        }
        u32_t count = mLibrary->count(list);
        if (index >= count)
        {
            mLibrary->push(list, item);
        }
        else
        {
            mLibrary->insert(list, index, item);
        }
        this->markDirty();
        return true;
    }

    bool RoseDocument::instanceStructListRemove(const std::vector<NestedHop>& path, u32_t index)
    {
        RoseValue* list = this->instanceValueAtPath(path);
        if (list == nullptr || list->schema == nullptr || !list->schema->is(RoseSchemaKind::List))
        {
            return false;
        }
        if (index >= mLibrary->count(list))
        {
            return false;
        }
        mLibrary->remove(list, index);
        this->markDirty();
        return true;
    }

    u32_t RoseDocument::instanceListCount() const
    {
        RoseValue* value = this->activeInstanceValue();
        if (value == nullptr || value->schema == nullptr || !value->schema->is(RoseSchemaKind::List))
        {
            return 0;
        }
        return mLibrary->count(value);
    }

    bool RoseDocument::instanceListInsert(u32_t index)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List)
            || mLibrary == nullptr)
        {
            return false;
        }
        RoseSchema* element = root->schema->getElementSchema();
        if (element == nullptr)
        {
            return false;
        }
        RoseValue* item = mLibrary->make(element);
        if (item == nullptr)
        {
            return false;
        }
        u32_t count = mLibrary->count(root);
        if (index >= count)
        {
            mLibrary->push(root, item);
        }
        else
        {
            mLibrary->insert(root, index, item);
        }
        this->markDirty();
        return true;
    }

    bool RoseDocument::instanceListRemove(u32_t index)
    {
        RoseValue* root = this->activeInstanceValue();
        if (root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List))
        {
            return false;
        }
        if (index >= mLibrary->count(root))
        {
            return false;
        }
        mLibrary->remove(root, index);
        this->markDirty();
        return true;
    }

    u32_t RoseDocument::instanceListColumnCount() const
    {
        RoseValue* root = this->activeInstanceValue();
        if (root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List))
        {
            return 0;
        }
        RoseSchema* element = root->schema->getElementSchema();
        if (element == nullptr)
        {
            return 0;
        }
        if (element->is(RoseSchemaKind::Struct))
        {
            return element->getMemberCount();
        }
        return 1;
    }

    InstanceMember RoseDocument::instanceListColumn(u32_t col) const
    {
        RoseValue* root = this->activeInstanceValue();
        if (root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List))
        {
            return InstanceMember();
        }
        RoseSchema* element = root->schema->getElementSchema();
        if (element == nullptr)
        {
            return InstanceMember();
        }
        if (element->is(RoseSchemaKind::Struct))
        {
            if (col >= element->getMemberCount())
            {
                return InstanceMember();
            }
            RoseSchema::Member* member = element->getMember(col);
            if (member == nullptr)
            {
                return InstanceMember();
            }
            return this->memberFromStorage(member->schema, member->name, member->name);
        }
        if (col > 0)
        {
            return InstanceMember();
        }
        return this->memberFromStorage(element, String::empty, String("Value"));
    }

    String RoseDocument::instanceListCellText(u32_t row, u32_t col) const
    {
        RoseValue* root = this->activeInstanceValue();
        if (root == nullptr || row >= this->instanceListCount())
        {
            return String::empty;
        }
        RoseValue* item = nullptr;
        try
        {
            item = mLibrary->get(root, row);
        }
        catch (const std::out_of_range&)
        {
            return String::empty;
        }
        InstanceMember info = this->instanceListColumn(col);
        if (item == nullptr || item->schema == nullptr)
        {
            return String::empty;
        }
        RoseSchema* element = root->schema->getElementSchema();
        if (element != nullptr && element->is(RoseSchemaKind::Struct))
        {
            if (col >= element->getMemberCount())
            {
                return String::empty;
            }
            RoseSchema::Member* member = element->getMember(col);
            if (member == nullptr)
            {
                return String::empty;
            }
            item = this->memberValueAt(item, member->name);
            info = this->memberFromStorage(member->schema, member->name, member->name);
        }
        return this->textFromValue(item, info);
    }

    bool RoseDocument::setInstanceListCellText(u32_t row, u32_t col, const String& text)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List)
            || row >= this->instanceListCount())
        {
            return false;
        }
        RoseValue* item = nullptr;
        try
        {
            item = mLibrary->get(root, row);
        }
        catch (const std::out_of_range&)
        {
            return false;
        }
        if (item == nullptr)
        {
            return false;
        }
        RoseSchema* element = root->schema->getElementSchema();
        InstanceMember info = this->instanceListColumn(col);
        if (element != nullptr && element->is(RoseSchemaKind::Struct))
        {
            if (col >= element->getMemberCount())
            {
                return false;
            }
            RoseSchema::Member* member = element->getMember(col);
            if (member == nullptr)
            {
                return false;
            }
            if (item->schema == nullptr || item->schema->is(RoseSchemaKind::None) || item->schema != element)
            {
                RoseValue* made = mLibrary->make(element);
                if (made == nullptr)
                {
                    return false;
                }
                mLibrary->set(root, row, made);
                item = mLibrary->get(root, row);
            }
            info = this->memberFromStorage(member->schema, member->name, member->name);
            if (!this->writeMemberValue(item, NestedHop::viaMember(member->name), info, trimCopy(text)))
            {
                return false;
            }
        }
        else if (col == 0)
        {
            if (!this->writeMemberValue(root, NestedHop::at(row), info, trimCopy(text)))
            {
                return false;
            }
        }
        else
        {
            return false;
        }
        this->markDirty();
        return true;
    }

    std::vector<String> RoseDocument::instanceListCellLabels(u32_t row, u32_t col) const
    {
        RoseValue* root = this->activeInstanceValue();
        if (root == nullptr || row >= this->instanceListCount())
        {
            return {};
        }
        RoseValue* item = nullptr;
        try
        {
            item = mLibrary->get(root, row);
        }
        catch (const std::out_of_range&)
        {
            return {};
        }
        InstanceMember info = this->instanceListColumn(col);
        if (item == nullptr || item->schema == nullptr)
        {
            return {};
        }
        RoseSchema* element = root->schema->getElementSchema();
        if (element != nullptr && element->is(RoseSchemaKind::Struct))
        {
            if (col >= element->getMemberCount())
            {
                return {};
            }
            RoseSchema::Member* member = element->getMember(col);
            if (member == nullptr)
            {
                return {};
            }
            item = this->memberValueAt(item, member->name);
            info = this->memberFromStorage(member->schema, member->name, member->name);
        }
        return this->labelsFromValue(item, info);
    }

    bool RoseDocument::setInstanceListCellLabels(u32_t row, u32_t col, const std::vector<String>& labels)
    {
        RoseValue* root = this->activeInstanceValue();
        if (!mOpen || root == nullptr || root->schema == nullptr || !root->schema->is(RoseSchemaKind::List)
            || row >= this->instanceListCount())
        {
            return false;
        }
        RoseValue* item = nullptr;
        try
        {
            item = mLibrary->get(root, row);
        }
        catch (const std::out_of_range&)
        {
            return false;
        }
        if (item == nullptr)
        {
            return false;
        }
        RoseSchema* element = root->schema->getElementSchema();
        InstanceMember info = this->instanceListColumn(col);
        if (element != nullptr && element->is(RoseSchemaKind::Struct))
        {
            if (col >= element->getMemberCount())
            {
                return false;
            }
            RoseSchema::Member* member = element->getMember(col);
            if (member == nullptr)
            {
                return false;
            }
            if (item->schema == nullptr || item->schema->is(RoseSchemaKind::None) || item->schema != element)
            {
                RoseValue* made = mLibrary->make(element);
                if (made == nullptr)
                {
                    return false;
                }
                mLibrary->set(root, row, made);
                item = mLibrary->get(root, row);
            }
            info = this->memberFromStorage(member->schema, member->name, member->name);
            this->writeMemberLabels(item, NestedHop::viaMember(member->name), info, labels);
        }
        else if (col == 0)
        {
            this->writeMemberLabels(root, NestedHop::at(row), info, labels);
        }
        else
        {
            return false;
        }
        this->markDirty();
        return true;
    }

}
