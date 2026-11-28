#ifndef _EOKAS_ROSE_AXION_DOCUMENT_H_
#define _EOKAS_ROSE_AXION_DOCUMENT_H_

#include "./BuildinSchema.h"
#include "./SchemaOptions.h"
#include "./SchemaValue.h"

#include "Rose/RoseLibrary.h"

#include <memory>
#include <vector>

namespace eokas::RoseAxion {

    enum class DocStatus
    {
        Ready,
        Opened,
        Saved,
        OpenFailed,
        CannotOpenFile,
        InvalidLibrary,
        SaveFailed,
        CannotSaveFile,
        SchemaNameEmpty,
        SchemaNameTaken,
        CannotCreateSchema,
        CannotDeleteSchema,
        CannotAddMember,
        MemberNameEmpty,
        MemberNameTaken,
        OptionNameEmpty,
        OptionNameTaken,
        CannotUpdateOptions,
        InstanceNameEmpty,
        InstanceNameTaken,
        CannotCreateInstance,
        CannotDeleteInstance,
        TypeMismatchCleared,
    };

    const char* docStatusText(DocStatus status);
    bool docStatusFailed(DocStatus status);

    struct NestedHop
    {
        bool list = false;
        String member;
        u32_t index = 0;
        static NestedHop viaMember(const String& name)
        {
            NestedHop hop;
            hop.member = name;
            return hop;
        }
        static NestedHop at(u32_t index)
        {
            NestedHop hop;
            hop.list = true;
            hop.index = index;
            return hop;
        }
    };

    struct InstanceMember
    {
        String id;
        String name;
        String schemaName = "String";
        std::vector<SchemaOption> options;
        bool nestedStruct = false;
        bool nestedList = false;
        bool listItem = false;
        bool singleOption = false;
        bool multiOption = false;
    };

    class RoseDocument
    {
    public:
        bool isOpen() const { return mOpen; }
        bool dirty() const { return mDirty; }
        const String& path() const { return mPath; }
        DocStatus statusKind() const { return mStatus; }
        String status() const { return docStatusText(mStatus); }
        void setStatus(DocStatus status) { mStatus = status; }

        void createNew();
        bool load(const String& path);
        bool save(const String& path);

        size_t loadedLibraryBytes() const { return mLoadedLibraryBytes; }
        String libraryName() const;
        String librarySizeText() const;
        String instancePreviewText(u32_t index) const;
        String schemaDetailText(u32_t index) const;
        u32_t schemaMetricValue(u32_t index) const;

        u32_t userSchemaCount() const;
        bool hasActiveSchema() const;
        u32_t activeSchemaIndex() const { return mActiveSchema < 0 ? 0 : static_cast<u32_t>(mActiveSchema); }
        bool selectSchema(u32_t index);
        String schemaName(u32_t index) const;
        RoseSchemaKind schemaKind(u32_t index) const;
        bool addUserSchema(RoseSchemaKind kind);
        bool renameUserSchema(u32_t index, const String& name);
        bool deleteUserSchema(u32_t index);

        u32_t schemaMemberCount() const;
        String schemaMemberName(u32_t memberIndex) const;
        String schemaMemberTypeName(u32_t memberIndex) const;
        bool addSchemaMember();
        bool renameSchemaMember(u32_t memberIndex, const String& name);
        bool setSchemaMemberType(u32_t memberIndex, const String& typeName);
        bool moveSchemaMember(u32_t memberIndex, int delta);
        bool deleteSchemaMember(u32_t memberIndex);

        String schemaElementTypeName() const;
        bool setSchemaElementType(const String& typeName);
        std::vector<String> schemaAssignableKindNames() const;
        std::vector<String> librarySchemaNames() const;
        std::vector<String> userSchemaNames() const;
        std::vector<String> columnTypeNames() const;
        std::vector<SchemaOption> schemaOptions() const;
        bool setSchemaOptions(const std::vector<SchemaOption>& options);

        u32_t instanceCount() const;
        bool hasActiveInstance() const;
        u32_t activeInstanceIndex() const;
        bool selectInstance(u32_t index);
        String instanceName(u32_t index) const;
        String instanceSchemaName(u32_t index) const;
        RoseValue* instanceValue(u32_t index) const;
        RoseValue* activeInstanceValue() const;
        bool addInstance(const String& schemaName);
        bool renameInstance(u32_t index, const String& name);
        bool deleteInstance(u32_t index);

        InstanceMember instanceRootMember() const;
        String instanceText() const;
        bool setInstanceText(const String& text);
        std::vector<String> instanceLabels() const;
        bool setInstanceLabels(const std::vector<String>& labels);

        u32_t instanceListCount() const;
        bool instanceListInsert(u32_t index);
        bool instanceListRemove(u32_t index);
        u32_t instanceListColumnCount() const;
        InstanceMember instanceListColumn(u32_t col) const;
        String instanceListCellText(u32_t row, u32_t col) const;
        bool setInstanceListCellText(u32_t row, u32_t col, const String& text);
        std::vector<String> instanceListCellLabels(u32_t row, u32_t col) const;
        bool setInstanceListCellLabels(u32_t row, u32_t col, const std::vector<String>& labels);

        u32_t instanceStructMemberCount() const;
        InstanceMember instanceStructMember(u32_t memberIndex) const;
        u32_t instanceNestedMemberCount(const std::vector<NestedHop>& path) const;
        InstanceMember instanceNestedMember(const std::vector<NestedHop>& path, u32_t index) const;
        InstanceMember instanceNestedListElement(const std::vector<NestedHop>& path) const;
        u32_t instanceNestedListCount(const std::vector<NestedHop>& path) const;
        String instanceStructText(const std::vector<NestedHop>& path) const;
        bool setInstanceStructText(const std::vector<NestedHop>& path, const String& text);
        std::vector<String> instanceStructLabels(const std::vector<NestedHop>& path) const;
        bool setInstanceStructLabels(const std::vector<NestedHop>& path, const std::vector<String>& labels);
        bool instanceStructListInsert(const std::vector<NestedHop>& path, u32_t index);
        bool instanceStructListRemove(const std::vector<NestedHop>& path, u32_t index);

    private:
        bool bind();
        bool ensureSharedSchemas(bool install);
        void clearActive();
        RoseSchema* userSchemaAt(u32_t index) const;
        RoseSchema* activeSchema() const;
        String nextNewSchemaName() const;
        bool schemaNameTaken(const String& name, int skipIndex) const;
        bool schemaReaches(RoseSchema* start, RoseSchema* target) const;
        bool wouldCycle(RoseSchema* from, RoseSchema* to) const;
        bool schemaReferenced(RoseSchema* schema) const;
        String nextMemberName(RoseSchema* schema) const;
        RoseSchema* resolveAssignableType(const String& typeName, RoseSchema* current) const;
        RoseSchema* storageForType(const String& typeName) const;
        bool isNestedColumnType(const String& typeName) const;
        bool isListType(const String& typeName) const;
        InstanceMember memberFromStorage(RoseSchema* storage, const String& id, const String& name) const;
        void markDirty();
        String displayFromValue(RoseValue* value, const InstanceMember& info) const;
        String textFromValue(RoseValue* value, const InstanceMember& info) const;
        std::vector<String> labelsFromValue(RoseValue* value, const InstanceMember& info) const;
        RoseValue* makeStoredValue(RoseSchema* storage, const std::vector<SchemaOption>& options, const String& text, bool nested);
        bool writeMemberValue(RoseValue* parent, const NestedHop& hop, const InstanceMember& info, const String& text);
        void writeMemberLabels(RoseValue* parent, const NestedHop& hop, const InstanceMember& info, const std::vector<String>& labels);
        std::vector<String> filterLabels(const std::vector<String>& labels, const std::vector<SchemaOption>& options) const;
        RoseSchema* noneSchema();
        RoseValue* makeNone();
        RoseValue* memberValueAt(RoseValue* object, const String& memberName) const;
        bool isReservedSchemaName(const String& name) const;
        bool isScaffoldingSchemaName(const String& name) const;
        bool isUserSchemaName(const String& name) const;
        bool removeSchemaByName(const String& name);
        bool renameSchemaByName(const String& from, const String& to);

        bool ensureInstancesRegistry();
        bool isReservedRootName(const String& name) const;
        String nextNewInstanceName() const;
        bool instanceNameTaken(const String& name, int skipIndex) const;
        String instanceKeyAt(u32_t index) const;
        RoseSchema* instanceSchemaAtPath(const std::vector<NestedHop>& path) const;
        InstanceMember instanceLeafAtPath(const std::vector<NestedHop>& path) const;
        RoseValue* instanceValueAtPath(const std::vector<NestedHop>& path) const;
        RoseValue* instanceEnsureAtPath(const std::vector<NestedHop>& path);
        RoseValue* instanceEnsureParentAtPath(const std::vector<NestedHop>& path);

        std::unique_ptr<RoseLibrary> mLibrary;
        RoseSchema* mString = nullptr;
        RoseSchema* mInt = nullptr;
        RoseSchema* mFloat = nullptr;
        RoseSchema* mBool = nullptr;
        RoseValue* mInstances = nullptr;
        String mPath;
        DocStatus mStatus = DocStatus::Ready;
        int mActiveSchema = -1;
        int mActiveInstance = -1;
        bool mOpen = false;
        bool mDirty = false;
        size_t mLoadedLibraryBytes = 0;
    };

}

#endif