#include "Unit.h"
#include "Rose/RoseLibrary.h"
#include "Rose/RoseSource.h"
#include "Base/Memory.h"
#include "Base/Stream.h"

using namespace eokas;

static const char* kSample =
    "rose 1 demo\n"
    "---\n"
    "schema Int: Int\n"
    "schema String: String\n"
    "schema Status: Options { open: #ffffffff, closed: #00000000 }\n"
    "schema Task: Struct { title: String, state: Status }\n"
    "---\n"
    "value Task_1: Task = { title: \"hi\", state: open }\n";

EOKAS_TEST_CASE(rose_source_roundtrip)
{
    RoseLibrary lib("demo");
    RoseSourceParser parser;
    EOKAS_EXPECT(parser.parse(lib, String(kSample)));

    RoseSourceGenerator gen;
    String out;
    EOKAS_EXPECT(gen.generate(lib, out));

    RoseLibrary lib2("x");
    RoseSourceParser parser2;
    EOKAS_EXPECT(parser2.parse(lib2, out));
    EOKAS_EXPECT(lib2.get("Task_1") != nullptr);

    String title;
    RoseValue* task = lib2.get("Task_1");
    EOKAS_EXPECT(task != nullptr);
    EOKAS_EXPECT(lib2.get(task, "title", title));
    EOKAS_EXPECT(title == "hi");

    String state;
    EOKAS_EXPECT(lib2.get(task, "state", state));
    EOKAS_EXPECT(state == "open");
    return 0;
}

EOKAS_TEST_CASE(rose_library_text_stream)
{
    RoseLibrary lib("demo");
    RoseSourceParser parser;
    EOKAS_EXPECT(parser.parse(lib, String(kSample)));

    MemoryStream mem;
    EOKAS_EXPECT(mem.open());
    TextStream writeStream(mem);
    EOKAS_EXPECT(lib.save(writeStream));

    EOKAS_EXPECT(mem.seek(0, 0));

    RoseLibrary loaded("x");
    TextStream readStream(mem);
    EOKAS_EXPECT(loaded.load(readStream));
    EOKAS_EXPECT(loaded.get("Task_1") != nullptr);
    return 0;
}

EOKAS_TEST_CASE(rose_source_quoted_root_name)
{
    RoseLibrary lib("table");
    RoseSchema* text = lib.addSchema(RoseSchemaKind::String, "String");
    EOKAS_EXPECT(text != nullptr);
    RoseSchema* names = lib.addSchema(RoseSchemaKind::List, "InstanceNames");
    names->setElementSchema(text);
    lib.set("instances", lib.make(names));
    EOKAS_EXPECT(lib.push(lib.get("instances"), String("Instance 1")));
    RoseValue* leaf = lib.make(text);
    lib.set(leaf, String("hello"));
    lib.set("Instance 1", leaf);

    RoseSourceGenerator gen;
    String out;
    EOKAS_EXPECT(gen.generate(lib, out));
    EOKAS_EXPECT(out.contains(String("value \"Instance 1\"")));

    RoseLibrary lib2("x");
    RoseSourceParser parser;
    EOKAS_EXPECT(parser.parse(lib2, out));
    EOKAS_EXPECT(lib2.get("Instance 1") != nullptr);
    String value;
    EOKAS_EXPECT(lib2.get(lib2.get("Instance 1"), value));
    EOKAS_EXPECT(value == "hello");
    return 0;
}

EOKAS_TEST_CASE(rose_source_save_struct_missing_member)
{
    RoseLibrary lib("demo");
    RoseSchema* text = lib.addSchema(RoseSchemaKind::String, "String");
    RoseSchema* task = lib.addSchema(RoseSchemaKind::Struct, "Task");
    EOKAS_EXPECT(text != nullptr && task != nullptr);
    EOKAS_EXPECT(task->addMember("title", text));

    RoseValue* value = lib.make(task);
    EOKAS_EXPECT(value != nullptr);
    lib.set("Task_1", value);
    EOKAS_EXPECT(lib.set(lib.get(value, "title"), String("hello")));

    EOKAS_EXPECT(task->addMember("notes", text));

    RoseSourceGenerator gen;
    String out;
    EOKAS_EXPECT(gen.generate(lib, out));
    EOKAS_EXPECT(out.contains(String("notes: null")));

    RoseLibrary lib2("x");
    RoseSourceParser parser;
    EOKAS_EXPECT(parser.parse(lib2, out));
    RoseValue* loaded = lib2.get("Task_1");
    EOKAS_EXPECT(loaded != nullptr);
    String title;
    EOKAS_EXPECT(lib2.get(loaded, "title", title));
    EOKAS_EXPECT(title == "hello");
    String notes;
    EOKAS_EXPECT(lib2.get(loaded, "notes", notes));
    EOKAS_EXPECT(notes.isEmpty());
    return 0;
}

EOKAS_TEST_CASE(rose_source_schema_sort_order)
{
    RoseLibrary lib("sort");
    RoseSchema* zebra = lib.addSchema(RoseSchemaKind::Options, "Zebra");
    EOKAS_EXPECT(zebra != nullptr);
    EOKAS_EXPECT(zebra->addOption("on", 0xffffffff));
    EOKAS_EXPECT(lib.addSchema(RoseSchemaKind::Struct, "Beta") != nullptr);
    EOKAS_EXPECT(lib.addSchema(RoseSchemaKind::Struct, "Alpha") != nullptr);
    EOKAS_EXPECT(lib.addSchema(RoseSchemaKind::String, "Color") != nullptr);
    EOKAS_EXPECT(lib.addSchema(RoseSchemaKind::Int, "Int") != nullptr);

    RoseSourceGenerator gen;
    String out;
    EOKAS_EXPECT(gen.generate(lib, out));

    const size_t pInt = out.find("schema Int:");
    const size_t pColor = out.find("schema Color:");
    const size_t pAlpha = out.find("schema Alpha:");
    const size_t pBeta = out.find("schema Beta:");
    const size_t pZebra = out.find("schema Zebra:");
    EOKAS_EXPECT(pInt < pColor);
    EOKAS_EXPECT(pColor < pAlpha);
    EOKAS_EXPECT(pAlpha < pBeta);
    EOKAS_EXPECT(pBeta < pZebra);
    return 0;
}

EOKAS_TEST_CASE(rose_source_parse_error_line)
{
    const char* bad = "rose 1 x\n---\nvalue oops: Int = notint\n";
    RoseLibrary lib("x");
    RoseSourceParser parser;
    EOKAS_EXPECT(!parser.parse(lib, String(bad)));
    EOKAS_EXPECT(parser.lastError().line > 0);
    EOKAS_EXPECT(!parser.lastError().message.isEmpty());
    return 0;
}