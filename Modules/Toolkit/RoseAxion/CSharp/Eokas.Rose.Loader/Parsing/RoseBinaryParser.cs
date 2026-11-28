using System.Collections.Generic;

namespace Eokas
{
    public sealed class RoseBinaryParser
    {
        private const string Magic = "ROSE";

        public bool Parse(RoseLibrary library, RoseBinaryStream stream)
        {
            if (!stream.IsOpen)
                return false;

            if (!stream.ReadString(out var magic))
                return false;
            if (!stream.ReadInt32(out var fileVersion))
                return false;
            if (magic != Magic || fileVersion != RoseLibrary.Version)
                return false;

            if (!stream.ReadUInt32(out var schemaCount))
                return false;

            var pendingLists = new List<(RoseSchema schema, uint elementIndex)>();
            var pendingMembers = new List<(RoseSchema owner, string name, uint schemaIndex)>();

            var schemaHeap = library.SchemaHeap;
            var valueHeap = library.ValueHeap;

            for (uint si = 0; si < schemaCount; si++)
            {
                if (!stream.ReadEnum32(out RoseSchemaKind type))
                    return false;
                if (!stream.ReadString(out var name))
                    return false;

                var schema = schemaHeap.Add(type, name) ?? schemaHeap.Get(name);
                if (schema == null)
                    return false;

                if (type == RoseSchemaKind.List)
                {
                    if (!stream.ReadUInt32(out var elementSchemaIndex))
                        return false;
                    pendingLists.Add((schema, elementSchemaIndex));
                }
                else if (type == RoseSchemaKind.Struct)
                {
                    if (!stream.ReadUInt32(out var memberCount))
                        return false;
                    for (uint mi = 0; mi < memberCount; mi++)
                    {
                        if (!stream.ReadString(out var memberName))
                            return false;
                        if (!stream.ReadUInt32(out var memberSchemaIndex))
                            return false;
                        pendingMembers.Add((schema, memberName, memberSchemaIndex));
                    }
                }
                else if (type == RoseSchemaKind.Options)
                {
                    if (!stream.ReadUInt32(out var optionCount))
                        return false;
                    for (uint oi = 0; oi < optionCount; oi++)
                    {
                        if (!stream.ReadString(out var optionName))
                            return false;
                        if (!stream.ReadUInt32(out var color))
                            return false;
                        if (!schema.AddOption(optionName, color))
                            return false;
                    }
                }
            }

            foreach (var entry in pendingLists)
            {
                var elementSchema = schemaHeap.Get(entry.elementIndex);
                if (elementSchema == null)
                    return false;
                entry.schema.SetElementSchema(elementSchema);
            }

            foreach (var member in pendingMembers)
            {
                var memberSchema = schemaHeap.Get(member.schemaIndex);
                if (memberSchema == null)
                    return false;
                if (!member.owner.AddMember(member.name, memberSchema))
                    return false;
            }

            bool ReadValue(RoseBinaryStream s, RoseValue value)
            {
                if (!s.ReadUInt32(out var schemaIndex))
                    return false;
                if (!s.ReadUInt64(out var payload))
                    return false;
                value.Schema = schemaHeap.Get(schemaIndex);
                value.ValueU64 = payload;
                return value.Schema != null;
            }

            bool ReadValueList(RoseBinaryStream s, IList<RoseValue> list)
            {
                if (!s.ReadUInt32(out var count))
                    return false;
                for (uint i = 0; i < count; i++)
                {
                    var value = new RoseValue();
                    if (!ReadValue(s, value))
                        return false;
                    list.Add(value);
                }
                return true;
            }

            bool ReadValueMap(RoseBinaryStream s, IDictionary<string, RoseValue> map)
            {
                if (!s.ReadUInt32(out var count))
                    return false;
                for (uint i = 0; i < count; i++)
                {
                    if (!s.ReadString(out var n))
                        return false;
                    var value = new RoseValue();
                    if (!ReadValue(s, value))
                        return false;
                    map[n] = value;
                }
                return true;
            }

            if (!ReadValueList(stream, valueHeap.Values))
                return false;

            if (!stream.ReadUInt32(out var listCount))
                return false;
            for (uint i = 0; i < listCount; i++)
            {
                var list = new RoseList();
                if (!ReadValueList(stream, list.Elements))
                    return false;
                valueHeap.Lists.Add(list);
            }

            if (!stream.ReadUInt32(out var objectCount))
                return false;
            for (uint i = 0; i < objectCount; i++)
            {
                var obj = new RoseObject();
                if (!ReadValueMap(stream, obj.Members))
                    return false;
                valueHeap.Objects.Add(obj);
            }

            if (!stream.ReadUInt32(out var stringCount))
                return false;
            for (uint i = 0; i < stringCount; i++)
            {
                if (!stream.ReadString(out var str))
                    return false;
                valueHeap.Strings.Add(str);
            }

            if (!stream.ReadUInt32(out var rootCount))
                return false;
            for (uint i = 0; i < rootCount; i++)
            {
                if (!stream.ReadString(out var rootName))
                    return false;
                if (!stream.ReadUInt32(out var valueIndex))
                    return false;
                if (valueIndex >= valueHeap.Values.Count)
                    return false;
                library.Root[rootName] = valueHeap.Values[(int)valueIndex];
            }

            return true;
        }
    }
}