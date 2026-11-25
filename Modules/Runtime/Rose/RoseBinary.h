#pragma once

#include "./Header.h"

namespace eokas
{
    class RoseLibrary;
    class BinaryStream;

    class RoseBinaryParser
    {
    public:
        bool parse(RoseLibrary& library, BinaryStream& stream);
    };

    class RoseBinaryGenerator
    {
    public:
        bool generate(const RoseLibrary& library, BinaryStream& stream);
    };
}