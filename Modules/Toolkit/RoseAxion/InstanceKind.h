#ifndef _EOKAS_ROSE_AXION_INSTANCE_KIND_H_
#define _EOKAS_ROSE_AXION_INSTANCE_KIND_H_

#include "Rose/RoseSchema.h"

namespace eokas::RoseAxion {

    enum class RoseInstanceKind
    {
        Int,
        Float,
        Text,
        Url,
        Email,
        DateTime,
        Color,
        Options,
        Struct,
        ListOptions,
        ListElement,
        Boolean,
        FilePath,
        FolderPath,
        Json,
        Unsupported,
    };

    bool isOptionsSchemaKind(const RoseSchema* schema);
    bool isMultiOptionsListSchema(const RoseSchema* schema);
    RoseInstanceKind classifyInstanceKind(const RoseSchema* schema);

}

#endif