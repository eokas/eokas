#include "Unit.h"
#include "Rose/RoseLibrary.h"
#include "RoseTestUtil.h"

#include <cstdio>

using namespace eokas;

static bool rose_save_load_memory(RoseLibrary& library, RoseLibrary& loaded) {
    MemoryStream memory;
    if (!memory.open())
        return false;
    BinaryStream stream(memory);
    if (!library.save(stream))
        return false;
    if (!stream.seek(0, 0))
        return false;
    return loaded.load(stream);
}

EOKAS_TEST_CASE(schema) {
    RoseSchemaHeap heap;
    EOKAS_EXPECT(heap.count() == 0);
    seedPrimitiveSchemas(heap);
    EOKAS_EXPECT(heap.count() == 4);
    RoseSchema* integer = heap.get("Int");
    RoseSchema* text = heap.get("String");
    EOKAS_EXPECT(integer != nullptr);
    EOKAS_EXPECT(text != nullptr);
    EOKAS_EXPECT(heap.add(RoseSchemaKind::Int, "Int") == nullptr);
    EOKAS_EXPECT(heap.get("Int") == integer);
    EOKAS_EXPECT(heap.indexOf("String") == 3);
    EOKAS_EXPECT(*integer == *heap.get(0));
    EOKAS_EXPECT(*integer != *text);

    RoseSchema* person = heap.add(RoseSchemaKind::Struct, "Person");
    EOKAS_EXPECT(person->addMember("name", text));
    EOKAS_EXPECT(person->addMember("age", integer));
    EOKAS_EXPECT(!person->addMember("name", text));
    EOKAS_EXPECT(person->getMemberCount() == 2);
    EOKAS_EXPECT(person->getMember("name")->schema == text);
    EOKAS_EXPECT(person->getMemberIndex("age") == 1);

    RoseSchema* people = heap.add(RoseSchemaKind::List, "People");
    people->setElementSchema(person);
    EOKAS_EXPECT(people->getElementSchema() == person);
    EOKAS_EXPECT(heap.count() == 6);

    EOKAS_EXPECT(heap.rename("Person", "Human"));
    EOKAS_EXPECT(heap.get("Person") == nullptr);
    EOKAS_EXPECT(heap.get("Human") == person);
    EOKAS_EXPECT(person->name() == "Human");
    EOKAS_EXPECT(heap.rename("Human", "Human"));
    EOKAS_EXPECT(!heap.rename("Human", "Int"));
    EOKAS_EXPECT(!heap.rename("Missing", "X"));
    EOKAS_EXPECT(!heap.rename("Human", String::empty));
    RoseSchema* extra = heap.add(RoseSchemaKind::Struct, "Extra");
    EOKAS_EXPECT(extra != nullptr);
    EOKAS_EXPECT(heap.remove("Extra"));
    EOKAS_EXPECT(heap.get("Extra") == nullptr);
    EOKAS_EXPECT(heap.get("Human") == person);
    EOKAS_EXPECT(people->getElementSchema() == person);
    EOKAS_EXPECT(!heap.remove("NoSuch"));
    EOKAS_EXPECT(heap.count() == 6);
    return 0;
}

EOKAS_TEST_CASE(schema_options) {
    RoseSchemaHeap heap;
    seedPrimitiveSchemas(heap);
    RoseSchema* color = heap.add(RoseSchemaKind::Options, "Color");
    EOKAS_EXPECT(color != nullptr);
    EOKAS_EXPECT(color->is(RoseSchemaKind::Options));
    EOKAS_EXPECT(color->addOption("red"));
    EOKAS_EXPECT(color->addOption("green"));
    EOKAS_EXPECT(color->addOption("blue"));
    EOKAS_EXPECT(!color->addOption("red"));
    EOKAS_EXPECT(color->getOptionCount() == 3);
    EOKAS_EXPECT(color->getOption(1)->name == "green");
    EOKAS_EXPECT(color->getOptionIndex("green") == 1);
    EOKAS_EXPECT(color->setOption("green", 0xff00ff00u));

    RoseSchema* integer = heap.get("Int");
    EOKAS_EXPECT(!integer->addOption("nope"));
    EOKAS_EXPECT(integer->getOptionCount() == 0);

    RoseLibrary library("options");
    seedPrimitiveSchemas(library);
    RoseSchema* status = library.addSchema(RoseSchemaKind::Options, "Status");
    static const u32_t kTodoColor = 0xFF0000FFu;
    static const u32_t kDoneColor = 0xff00ff00u;
    EOKAS_EXPECT(status->addOption("todo", kTodoColor));
    EOKAS_EXPECT(status->addOption("done", kDoneColor));
    RoseValue* picked = library.make(status);
    EOKAS_EXPECT(library.set(picked, String("done")));
    String got;
    EOKAS_EXPECT(library.get(picked, got));
    EOKAS_EXPECT(got == "done");

    library.set("picked", picked);
    MemoryStream memory;
    EOKAS_EXPECT(memory.open());
    BinaryStream stream(memory);
    EOKAS_EXPECT(library.save(stream));
    EOKAS_EXPECT(stream.seek(0, 0));
    RoseLibrary loaded("loaded-options");
    EOKAS_EXPECT(loaded.load(stream));
    RoseSchema* loadedStatus = loaded.getSchema("Status");
    EOKAS_EXPECT(loadedStatus != nullptr);
    EOKAS_EXPECT(loadedStatus->is(RoseSchemaKind::Options));
    EOKAS_EXPECT(loadedStatus->getOptionCount() == 2);
    EOKAS_EXPECT(loadedStatus->getOption(0)->name == "todo");
    EOKAS_EXPECT(loadedStatus->getOption(0)->color == kTodoColor);
    EOKAS_EXPECT(loadedStatus->getOption(1)->color == kDoneColor);
    String loadedPicked;
    EOKAS_EXPECT(loaded.get("picked", loadedPicked));
    EOKAS_EXPECT(loadedPicked == "done");
    return 0;
}

EOKAS_TEST_CASE(schema_load_rejects_reload_same_instance) {
    RoseLibrary library("reload");
    seedPrimitiveSchemas(library);
    RoseSchema* text = library.getSchema("String");
    RoseSchema* row = library.addSchema(RoseSchemaKind::Struct, "Row");
    EOKAS_EXPECT(row->addMember("id", text));
    MemoryStream memory;
    EOKAS_EXPECT(memory.open());
    BinaryStream stream(memory);
    EOKAS_EXPECT(library.save(stream));
    EOKAS_EXPECT(stream.seek(0, 0));
    RoseLibrary once("once");
    EOKAS_EXPECT(once.load(stream));
    EOKAS_EXPECT(stream.seek(0, 0));
    EOKAS_EXPECT(!once.load(stream));
    return 0;
}

EOKAS_TEST_CASE(schema_library_rename_remove) {
    RoseLibrary library("schema-rename");
    seedPrimitiveSchemas(library);
    RoseSchema* person = library.addSchema(RoseSchemaKind::Struct, "Person");
    EOKAS_EXPECT(person != nullptr);
    EOKAS_EXPECT(library.renameSchema("Person", "Human"));
    EOKAS_EXPECT(library.getSchema("Person") == nullptr);
    EOKAS_EXPECT(library.getSchema("Human") == person);
    EOKAS_EXPECT(!library.renameSchema("Human", "String"));
    EOKAS_EXPECT(library.removeSchema("Human"));
    EOKAS_EXPECT(library.getSchema("Human") == nullptr);
    EOKAS_EXPECT(!library.removeSchema("Human"));
    return 0;
}

EOKAS_TEST_CASE(library) {
    RoseSchemaHeap schemas;
    seedPrimitiveSchemas(schemas);
    RoseValueHeap values(schemas);
    RoseValue* made = values.make(42);
    i32_t stored = 0;
    EOKAS_EXPECT(values.get(made, stored));
    EOKAS_EXPECT(stored == 42);
    EOKAS_EXPECT(values.set(made, 7));
    EOKAS_EXPECT(values.get(made, stored));
    EOKAS_EXPECT(stored == 7);
    EOKAS_EXPECT(values.indexOf(made) == 0);

    RoseLibrary library("demo");
    seedPrimitiveSchemas(library);
    library.set("answer", 42);
    library.set("name", String("eokas"));
    library.set("ok", true);
    i32_t answer = 0;
    String name;
    bool ok = false;
    EOKAS_EXPECT(library.get("answer", answer));
    EOKAS_EXPECT(answer == 42);
    EOKAS_EXPECT(library.get("name", name));
    EOKAS_EXPECT(name == "eokas");
    EOKAS_EXPECT(library.get("ok", ok));
    EOKAS_EXPECT(ok);

    RoseSchema* listSchema = library.addSchema(RoseSchemaKind::List, "Ints");
    RoseSchema* intSchema = library.getSchema("Int");
    EOKAS_EXPECT(intSchema != nullptr);
    listSchema->setElementSchema(intSchema);
    RoseValue* list = library.make(listSchema);
    EOKAS_EXPECT(library.push(list, 3));
    EOKAS_EXPECT(library.push(list, 4));
    i32_t popped = 0;
    EOKAS_EXPECT(library.pop(list, popped));
    EOKAS_EXPECT(popped == 4);

    MemoryStream memory;
    EOKAS_EXPECT(memory.open());
    BinaryStream stream(memory);
    EOKAS_EXPECT(library.save(stream));
    EOKAS_EXPECT(stream.seek(0, 0));
    RoseLibrary loaded("loaded");
    EOKAS_EXPECT(loaded.load(stream));
    i32_t loadedAnswer = 0;
    EOKAS_EXPECT(loaded.get("answer", loadedAnswer));
    EOKAS_EXPECT(loadedAnswer == 42);
    return 0;
}

EOKAS_TEST_CASE(list_struct) {
    RoseLibrary library("list-struct");
    seedPrimitiveSchemas(library);
    RoseSchema* integer = library.getSchema("Int");
    RoseSchema* text = library.getSchema("String");
    RoseSchema* listSchema = library.addSchema(RoseSchemaKind::List, "Ints");
    listSchema->setElementSchema(integer);
    RoseValue* list = library.make(listSchema);
    EOKAS_EXPECT(library.push(list, 1));
    EOKAS_EXPECT(library.push(list, 2));
    RoseValue* first = library.get(list, 0);
    EOKAS_EXPECT(library.insert(list, 0, first));
    EOKAS_EXPECT(library.count(list) == 3);
    i32_t got = 0;
    EOKAS_EXPECT(library.get(list, 0, got));
    EOKAS_EXPECT(got == 1);
    EOKAS_EXPECT(library.get(list, 1, got));
    EOKAS_EXPECT(got == 1);
    EOKAS_EXPECT(library.get(list, 2, got));
    EOKAS_EXPECT(got == 2);

    RoseValue* extra = library.make(9);
    EOKAS_EXPECT(!library.insert(list, 4, extra));
    EOKAS_EXPECT(!library.remove(list, 3));
    EOKAS_EXPECT(library.clear(list));
    EOKAS_EXPECT(library.count(list) == 0);

    RoseSchema* row = library.addSchema(RoseSchemaKind::Struct, "Row");
    row->addMember("name", text);
    RoseValue* record = library.make(row);
    EOKAS_EXPECT(!library.clear(record));
    EOKAS_EXPECT(library.get(record, "name") != nullptr);
    EOKAS_EXPECT(!library.set(record, "missing", extra));
    EOKAS_EXPECT(library.get(record, "name") != nullptr);
    return 0;
}

EOKAS_TEST_CASE(row_string_list) {
    RoseLibrary library("row-string-list");
    seedPrimitiveSchemas(library);
    RoseSchema* text = library.getSchema("String");
    RoseSchema* tags = library.addSchema(RoseSchemaKind::List, "Tags");
    tags->setElementSchema(text);
    RoseSchema* row = library.addSchema(RoseSchemaKind::Struct, "Row");
    row->addMember("tags", tags);
    RoseValue* record = library.make(row);
    RoseValue* list = library.get(record, "tags");
    EOKAS_EXPECT(library.push(list, String("red")));
    EOKAS_EXPECT(library.push(list, String("blue")));
    EOKAS_EXPECT(library.count(list) == 2);

    library.set("row", record);
    MemoryStream memory;
    EOKAS_EXPECT(memory.open());
    BinaryStream stream(memory);
    EOKAS_EXPECT(library.save(stream));
    EOKAS_EXPECT(stream.seek(0, 0));
    RoseLibrary loaded("loaded-row-string-list");
    EOKAS_EXPECT(loaded.load(stream));
    RoseValue* loadedRow = loaded.get("row");
    RoseValue* loadedTags = loaded.get(loadedRow, "tags");
    EOKAS_EXPECT(loaded.count(loadedTags) == 2);
    String first;
    String second;
    EOKAS_EXPECT(loaded.get(loadedTags, 0, first));
    EOKAS_EXPECT(loaded.get(loadedTags, 1, second));
    EOKAS_EXPECT(first == "red");
    EOKAS_EXPECT(second == "blue");
    return 0;
}

EOKAS_TEST_CASE(struct_member_list_grows) {
    RoseLibrary library("struct-member-list-grows");
    seedPrimitiveSchemas(library);
    RoseSchema* text = library.getSchema("String");
    RoseSchema* option = library.addSchema(RoseSchemaKind::Struct, "Option");
    option->addMember("label", text);
    option->addMember("color", text);
    RoseSchema* options = library.addSchema(RoseSchemaKind::List, "Options");
    options->setElementSchema(option);
    RoseSchema* column = library.addSchema(RoseSchemaKind::Struct, "Column");
    column->addMember("options", options);
    RoseValue* record = library.make(column);
    RoseValue* list = library.get(record, "options");
    EOKAS_EXPECT(list != nullptr);
    for (int count = 1; count <= 32; ++count)
    {
        EOKAS_EXPECT(library.clear(list));
        for (int i = 0; i < count; ++i)
        {
            RoseValue* item = library.make(option);
            EOKAS_EXPECT(library.set(item, "label", String::format("选项%d", i + 1)));
            EOKAS_EXPECT(library.set(item, "color", String("#6366f1")));
            EOKAS_EXPECT(library.push(list, item));
        }
        EOKAS_EXPECT(library.count(list) == static_cast<u32_t>(count));
    }
    String last;
    EOKAS_EXPECT(library.get(library.get(list, 31), "label", last));
    EOKAS_EXPECT(last == "选项32");
    return 0;
}

EOKAS_TEST_CASE(library_schema_dependency_and_roots) {
    RoseLibrary library("dep-roots");
    seedPrimitiveSchemas(library);
    RoseSchema* orphan = library.addSchema(RoseSchemaKind::Struct, "Unused");
    EOKAS_EXPECT(orphan != nullptr);
    EOKAS_EXPECT(!library.hasValueDependOnSchema(orphan));

    RoseSchema* text = library.getSchema("String");
    RoseSchema* person = library.addSchema(RoseSchemaKind::Struct, "Person");
    person->addMember("name", text);
    RoseValue* who = library.make(person);
    EOKAS_EXPECT(library.set(who, "name", String("Ada")));
    library.set("who", who);
    EOKAS_EXPECT(library.hasValueDependOnSchema(person));
    EOKAS_EXPECT(library.hasValueDependOnSchema(text));

    std::vector<String> roots;
    library.getRootNames(roots);
    EOKAS_EXPECT(roots.size() == 1);
    bool foundWho = false;
    for (const String& n : roots) {
        if (n == "who")
            foundWho = true;
    }
    EOKAS_EXPECT(foundWho);
    return 0;
}

EOKAS_TEST_CASE(library_root_rename_remove) {
    RoseLibrary library("root-ops");
    seedPrimitiveSchemas(library);
    RoseValue* val = library.make(String("first"));
    library.set("alpha", val);
    EOKAS_EXPECT(library.get("alpha") == val);
    EOKAS_EXPECT(library.renameRoot("alpha", "beta"));
    EOKAS_EXPECT(library.get("alpha") == nullptr);
    EOKAS_EXPECT(library.get("beta") == val);
    EOKAS_EXPECT(!library.renameRoot("beta", "beta"));
    EOKAS_EXPECT(!library.renameRoot("missing", "gamma"));
    library.set("taken", library.make(String("x")));
    EOKAS_EXPECT(!library.renameRoot("beta", "taken"));
    EOKAS_EXPECT(library.removeRoot("beta"));
    EOKAS_EXPECT(library.get("beta") == nullptr);
    EOKAS_EXPECT(!library.removeRoot("beta"));
    return 0;
}

EOKAS_TEST_CASE(library_file_roundtrip) {
    RoseLibrary library("file-trip");
    seedPrimitiveSchemas(library);
    library.set("pi", 3.14159);
    library.set("big", i64_t(424242424242LL));
    library.set("label", String("rose-file"));

    const String path = String("eokas-unit-rose") + RoseLibrary::binaryFileExt;
    EOKAS_EXPECT(library.save(path));
    EOKAS_EXPECT(File::exists(path));

    RoseLibrary loaded("file-loaded");
    EOKAS_EXPECT(loaded.load(path));
    std::remove(path.cstr());
    EOKAS_EXPECT(!File::exists(path));

    f64_t pi = 0;
    i64_t big = 0;
    String label;
    EOKAS_EXPECT(loaded.get("pi", pi));
    EOKAS_EXPECT(pi == 3.14159);
    EOKAS_EXPECT(loaded.get("big", big));
    EOKAS_EXPECT(big == 424242424242LL);
    EOKAS_EXPECT(loaded.get("label", label));
    EOKAS_EXPECT(label == "rose-file");
    return 0;
}

EOKAS_TEST_CASE(rose_full_chain) {
    RoseLibrary library("rose-full-chain");
    seedPrimitiveSchemas(library);
    EOKAS_EXPECT(library.getSchemaCount() == 4);

    RoseSchema* text = library.getSchema("String");
    RoseSchema* integer = library.getSchema("Int");
    RoseSchema* flt = library.getSchema("Float");
    RoseSchema* boolean = library.getSchema("Bool");

    RoseSchema* priority = library.addSchema(RoseSchemaKind::Options, "Priority");
    static const u32_t kLowColor = 0xFF3366FFu;
    static const u32_t kHighColor = 0xFFFF6633u;
    EOKAS_EXPECT(priority->addOption("low", kLowColor));
    EOKAS_EXPECT(priority->addOption("high", kHighColor));

    RoseSchema* task = library.addSchema(RoseSchemaKind::Struct, "Task");
    task->addMember("title", text);
    task->addMember("done", boolean);
    task->addMember("score", flt);
    task->addMember("order", integer);
    task->addMember("priority", priority);

    RoseSchema* backlog = library.addSchema(RoseSchemaKind::List, "Backlog");
    backlog->setElementSchema(task);

    RoseValue* tasks = library.make(backlog);
    RoseValue* first = library.make(task);
    EOKAS_EXPECT(library.set(first, "title", String("Ship Rose tests")));
    EOKAS_EXPECT(library.set(first, "done", false));
    EOKAS_EXPECT(library.set(first, "score", 9.5));
    EOKAS_EXPECT(library.set(first, "order", 1));
    EOKAS_EXPECT(library.set(first, "priority", String("high")));
    EOKAS_EXPECT(library.push(tasks, first));

    RoseValue* second = library.make(task);
    EOKAS_EXPECT(library.set(second, "title", String("Review")));
    EOKAS_EXPECT(library.set(second, "priority", String("low")));
    EOKAS_EXPECT(library.push(tasks, second));

    library.set("backlog", tasks);
    library.set("version", 4);

    RoseLibrary memoryLoaded("rose-full-chain-mem");
    EOKAS_EXPECT(rose_save_load_memory(library, memoryLoaded));

    EOKAS_EXPECT(memoryLoaded.getSchemaCount() == library.getSchemaCount());
    RoseSchema* loadedPriority = memoryLoaded.getSchema("Priority");
    EOKAS_EXPECT(loadedPriority != nullptr);
    EOKAS_EXPECT(loadedPriority->getOptionCount() == 2);
    EOKAS_EXPECT(loadedPriority->getOption(1)->color == kHighColor);

    RoseValue* loadedBacklog = memoryLoaded.get("backlog");
    EOKAS_EXPECT(loadedBacklog != nullptr);
    EOKAS_EXPECT(memoryLoaded.count(loadedBacklog) == 2);

    String title;
    f64_t score = 0;
    String pri;
    EOKAS_EXPECT(memoryLoaded.get(memoryLoaded.get(loadedBacklog, 0), "title", title));
    EOKAS_EXPECT(title == "Ship Rose tests");
    EOKAS_EXPECT(memoryLoaded.get(memoryLoaded.get(loadedBacklog, 0), "score", score));
    EOKAS_EXPECT(score == 9.5);
    EOKAS_EXPECT(memoryLoaded.get(memoryLoaded.get(loadedBacklog, 1), "priority", pri));
    EOKAS_EXPECT(pri == "low");

    i32_t ver = 0;
    EOKAS_EXPECT(memoryLoaded.get("version", ver));
    EOKAS_EXPECT(ver == 4);

    EOKAS_EXPECT(memoryLoaded.set(memoryLoaded.get(loadedBacklog, 0), "order", 99));
    bool done = true;
    EOKAS_EXPECT(memoryLoaded.get(memoryLoaded.get(loadedBacklog, 0), "done", done));
    EOKAS_EXPECT(!done);
    i32_t order = 0;
    EOKAS_EXPECT(memoryLoaded.get(memoryLoaded.get(loadedBacklog, 0), "order", order));
    EOKAS_EXPECT(order == 99);

    const String path = String("eokas-unit-rose-full-chain") + RoseLibrary::binaryFileExt;
    EOKAS_EXPECT(library.save(path));
    RoseLibrary fileLoaded("rose-full-chain-file");
    EOKAS_EXPECT(fileLoaded.load(path));
    std::remove(path.cstr());

    EOKAS_EXPECT(fileLoaded.count(fileLoaded.get("backlog")) == 2);
    EOKAS_EXPECT(fileLoaded.hasValueDependOnSchema(fileLoaded.getSchema("Task")));
    RoseSchema* unused = fileLoaded.addSchema(RoseSchemaKind::Struct, "FreshUnused");
    EOKAS_EXPECT(unused != nullptr);
    EOKAS_EXPECT(!fileLoaded.hasValueDependOnSchema(unused));
    return 0;
}

EOKAS_TEST_CASE(library_schema_forward_reference) {
    RoseLibrary library("forward");
    seedPrimitiveSchemas(library);
    RoseSchema *tags = library.addSchema(RoseSchemaKind::List, "Tags");
    RoseSchema *item = library.addSchema(RoseSchemaKind::Struct, "Item");
    EOKAS_EXPECT(tags != nullptr && item != nullptr);
    tags->setElementSchema(library.getSchema("String"));
    EOKAS_EXPECT(item->addMember("tags", tags));
    library.set("row", library.make(item));

    RoseLibrary loaded("forward-loaded");
    EOKAS_EXPECT(rose_save_load_memory(library, loaded));
    RoseSchema *loadedItem = loaded.getSchema("Item");
    EOKAS_EXPECT(loadedItem != nullptr);
    EOKAS_EXPECT(loadedItem->getMember("tags") != nullptr);
    EOKAS_EXPECT(loadedItem->getMember("tags")->schema == loaded.getSchema("Tags"));
    return 0;
}
