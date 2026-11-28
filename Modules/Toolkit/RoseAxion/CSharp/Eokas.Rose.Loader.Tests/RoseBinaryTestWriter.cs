using System;
using System.Collections.Generic;
using System.IO;

namespace Eokas
{
    /// <summary>Test-only binary writer matching C++ RoseBinaryGenerator layout.</summary>
    internal static class RoseBinaryTestWriter
    {
        public static byte[] WriteMinimalPrimitivesWithRoots()
        {
            using var ms = new MemoryStream();
            void W16(ushort v) => ms.Write(BitConverter.GetBytes(v), 0, 2);
            void W32(uint v) => ms.Write(BitConverter.GetBytes(v), 0, 4);
            void W64(ulong v) => ms.Write(BitConverter.GetBytes(v), 0, 8);
            void W32i(int v) => ms.Write(BitConverter.GetBytes(v), 0, 4);
            void WStr(string s)
            {
                var bytes = System.Text.Encoding.UTF8.GetBytes(s);
                W16((ushort)bytes.Length);
                ms.Write(bytes, 0, bytes.Length);
            }

            WStr("ROSE");
            W32i(RoseLibrary.Version);

            // 4 primitive schemas: Int, Float, Bool, String (indices 0..3)
            W32(4);
            void Schema(RoseSchemaKind k, string name)
            {
                W32i((int)k);
                WStr(name);
            }
            Schema(RoseSchemaKind.Int, "Int");
            Schema(RoseSchemaKind.Float, "Float");
            Schema(RoseSchemaKind.Bool, "Bool");
            Schema(RoseSchemaKind.String, "String");

            // values: answer=42, pi=3.14159, ok=true, label index 0
            W32(4);
            void Val(uint schemaIndex, ulong payload)
            {
                W32(schemaIndex);
                W64(payload);
            }
            Val(0, 42);
            Val(1, unchecked((ulong)BitConverter.DoubleToInt64Bits(3.14159)));
            Val(2, 1);
            Val(3, 0);

            W32(0); // lists
            W32(0); // objects
            W32(1); // strings
            WStr("eokas");

            W32(4); // roots
            WStr("answer"); W32(0);
            WStr("pi"); W32(1);
            WStr("ok"); W32(2);
            WStr("label"); W32(3);

            return ms.ToArray();
        }
    }
}