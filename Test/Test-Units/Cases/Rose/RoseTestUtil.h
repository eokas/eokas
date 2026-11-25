#pragma once

#include "Rose/RoseSchema.h"
#include "Rose/RoseLibrary.h"

namespace eokas {

    inline void seedPrimitiveSchemas(RoseSchemaHeap& heap)
    {
        heap.add(RoseSchemaKind::Int, "Int");
        heap.add(RoseSchemaKind::Float, "Float");
        heap.add(RoseSchemaKind::Bool, "Bool");
        heap.add(RoseSchemaKind::String, "String");
    }

    inline void seedPrimitiveSchemas(RoseLibrary& library)
    {
        library.addSchema(RoseSchemaKind::Int, "Int");
        library.addSchema(RoseSchemaKind::Float, "Float");
        library.addSchema(RoseSchemaKind::Bool, "Bool");
        library.addSchema(RoseSchemaKind::String, "String");
    }

}