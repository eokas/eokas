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