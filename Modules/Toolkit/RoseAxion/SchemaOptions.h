#ifndef _EOKAS_ROSE_AXION_SCHEMA_OPTIONS_H_
#define _EOKAS_ROSE_AXION_SCHEMA_OPTIONS_H_

#include "./Header.h"

#include "Rose/RoseSchema.h"

#include <vector>

namespace eokas::RoseAxion {

    struct SchemaOption
    {
        String name;
        String label;
        String color;
    };

    String joinSelected(const std::vector<String>& labels);
    std::vector<String> splitSelected(const String& text);
    bool selectedContains(const std::vector<String>& labels, const String& label);

    RoseSchema* optionsSchemaFor(RoseSchema* storage);
    std::vector<SchemaOption> schemaOptionsFrom(RoseSchema* schema);

}

#endif