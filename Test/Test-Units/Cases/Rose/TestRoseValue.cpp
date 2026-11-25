#include "Unit.h"
#include "Rose/RoseSchema.h"
#include "Rose/RoseValue.h"
#include "RoseTestUtil.h"

using namespace eokas;

EOKAS_TEST_CASE(value_heap_primitives) {
    RoseSchemaHeap schemas;
    seedPrimitiveSchemas(schemas);
    RoseValueHeap values(schemas);

    RoseValue* flt = values.make(3.5);
    f64_t f = 0;
    EOKAS_EXPECT(values.get(flt, f));
    EOKAS_EXPECT(f == 3.5);
    EOKAS_EXPECT(values.set(flt, -1.25));
    EOKAS_EXPECT(values.get(flt, f));
    EOKAS_EXPECT(f == -1.25);

    RoseValue* big = values.make(i64_t(9000000000000LL));
    i64_t i64 = 0;
    EOKAS_EXPECT(values.get(big, i64));
    EOKAS_EXPECT(i64 == 9000000000000LL);

    RoseValue* flag = values.make(true);
    bool b = false;
    EOKAS_EXPECT(values.get(flag, b));
    EOKAS_EXPECT(b);
    EOKAS_EXPECT(values.set(flag, false));
    EOKAS_EXPECT(values.get(flag, b));
    EOKAS_EXPECT(!b);

    RoseValue* str = values.make(String("alpha"));
    String got;
    EOKAS_EXPECT(values.get(str, got));
    EOKAS_EXPECT(got == "alpha");
    EOKAS_EXPECT(values.set(str, String("alpha")));
    EOKAS_EXPECT(values.get(str, got));
    EOKAS_EXPECT(got == "alpha");
    u32_t idxBefore = str->value.u64;
    EOKAS_EXPECT(values.set(str, String("beta")));
    EOKAS_EXPECT(values.get(str, got));
    EOKAS_EXPECT(got == "beta");
    EOKAS_EXPECT(str->value.u64 != idxBefore);
    return 0;
}

EOKAS_TEST_CASE(value_heap_schema_dependency) {
    RoseSchemaHeap schemas;
    seedPrimitiveSchemas(schemas);
    RoseValueHeap values(schemas);
    RoseSchema* text = schemas.get("String");
    RoseSchema* integer = schemas.get("Int");
    RoseSchema* orphan = schemas.add(RoseSchemaKind::Struct, "Orphan");

    RoseSchema* row = schemas.add(RoseSchemaKind::Struct, "Row");
    row->addMember("name", text);
    row->addMember("age", integer);

    RoseValue* record = values.make(row);
    EOKAS_EXPECT(values.doesValueDependOnSchema(record, row));
    EOKAS_EXPECT(values.doesValueDependOnSchema(record, text));
    EOKAS_EXPECT(values.doesValueDependOnSchema(record, integer));
    EOKAS_EXPECT(!values.doesValueDependOnSchema(record, orphan));
    EOKAS_EXPECT(!values.doesValueDependOnSchema(record, nullptr));

    RoseSchema* nums = schemas.add(RoseSchemaKind::List, "Nums");
    nums->setElementSchema(integer);
    RoseValue* list = values.make(nums);
    RoseValue* n = values.make(1);
    values.push(list, n);
    EOKAS_EXPECT(values.doesValueDependOnSchema(list, nums));
    EOKAS_EXPECT(values.doesValueDependOnSchema(list, integer));
    return 0;
}
