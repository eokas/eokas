using System;
using System.Collections.Generic;

namespace Eokas
{
    public sealed class RoseValue
    {
        internal RoseSchema? Schema;
        internal ulong ValueU64;

        internal double ValueF64
        {
            get => BitConverter.Int64BitsToDouble((long)ValueU64);
            set => ValueU64 = unchecked((ulong)BitConverter.DoubleToInt64Bits(value));
        }

        internal long ValueI64
        {
            get => (long)ValueU64;
            set => ValueU64 = unchecked((ulong)value);
        }
    }

    internal sealed class RoseList
    {
        internal readonly List<RoseValue> Elements = new List<RoseValue>();

        internal uint Count() => (uint)Elements.Count;

        internal RoseValue Get(uint index) => Elements[(int)index];
    }

    internal sealed class RoseObject
    {
        internal readonly Dictionary<string, RoseValue> Members = new Dictionary<string, RoseValue>();

        internal bool Set(string name, RoseValue val)
        {
            Members[name] = val;
            return true;
        }
    }

    internal sealed class RoseValueHeap
    {
        private readonly RoseSchemaHeap _schemaHeap;

        internal readonly List<RoseValue> Values = new List<RoseValue>();
        internal readonly List<RoseList> Lists = new List<RoseList>();
        internal readonly List<RoseObject> Objects = new List<RoseObject>();
        internal readonly List<string> Strings = new List<string>();

        internal RoseValueHeap(RoseSchemaHeap schemaHeap)
        {
            _schemaHeap = schemaHeap;
        }

        internal uint IndexOf(RoseValue? val)
        {
            if (val == null)
                return unchecked((uint)-1);
            for (uint i = 0; i < Values.Count; i++)
            {
                if (ReferenceEquals(Values[(int)i], val))
                    return i;
            }
            return unchecked((uint)-1);
        }

        internal RoseValue? Make(int val) => Make((long)val);

        internal RoseValue? Make(long val)
        {
            var schema = _schemaHeap.Get("Int");
            if (schema == null)
                return null;
            var value = new RoseValue { Schema = schema, ValueI64 = val };
            Values.Add(value);
            return value;
        }

        internal RoseValue? Make(double val)
        {
            var schema = _schemaHeap.Get("Float");
            if (schema == null)
                return null;
            var value = new RoseValue { Schema = schema };
            value.ValueF64 = val;
            Values.Add(value);
            return value;
        }

        internal RoseValue? Make(bool val)
        {
            var schema = _schemaHeap.Get("Bool");
            if (schema == null)
                return null;
            var value = new RoseValue { Schema = schema, ValueI64 = val ? 1 : 0 };
            Values.Add(value);
            return value;
        }

        internal RoseValue? Make(string val)
        {
            var schema = _schemaHeap.Get("String");
            if (schema == null)
                return null;
            int index = Strings.Count;
            Strings.Add(val);
            var value = new RoseValue { Schema = schema, ValueU64 = (ulong)index };
            Values.Add(value);
            return value;
        }

        internal RoseValue? Make(RoseSchema? schema)
        {
            if (schema == null)
                return null;

            if (schema.Kind() == RoseSchemaKind.Int)
            {
                var value = new RoseValue { Schema = schema, ValueI64 = 0 };
                Values.Add(value);
                return value;
            }

            if (schema.Kind() == RoseSchemaKind.Float)
            {
                var value = new RoseValue { Schema = schema };
                value.ValueF64 = 0;
                Values.Add(value);
                return value;
            }

            if (schema.Kind() == RoseSchemaKind.Bool)
            {
                var value = new RoseValue { Schema = schema, ValueI64 = 0 };
                Values.Add(value);
                return value;
            }

            if (schema.Is(RoseSchemaKind.String) || schema.Is(RoseSchemaKind.Options))
            {
                int index = Strings.Count;
                Strings.Add("");
                var value = new RoseValue { Schema = schema, ValueU64 = (ulong)index };
                Values.Add(value);
                return value;
            }

            if (schema.Kind() == RoseSchemaKind.List)
            {
                int index = Lists.Count;
                Lists.Add(new RoseList());
                var value = new RoseValue { Schema = schema, ValueU64 = (ulong)index };
                Values.Add(value);
                return value;
            }

            if (schema.Kind() == RoseSchemaKind.Struct)
            {
                int index = Objects.Count;
                var obj = new RoseObject();
                Objects.Add(obj);
                var value = new RoseValue { Schema = schema, ValueU64 = (ulong)index };
                Values.Add(value);
                for (uint i = 0; i < schema.GetMemberCount(); i++)
                {
                    var member = schema.GetMember(i);
                    if (member?.Schema != null)
                    {
                        var v = Make(member.Schema);
                        if (v != null)
                            obj.Set(member.Name, v);
                    }
                }
                return value;
            }

            return null;
        }

        internal RoseValue AddValue(RoseSchema? schema, ulong payload)
        {
            var value = new RoseValue { Schema = schema, ValueU64 = payload };
            Values.Add(value);
            return value;
        }

        internal RoseValue AddListElementValue(RoseSchema? schema, ulong payload)
        {
            return new RoseValue { Schema = schema, ValueU64 = payload };
        }

        internal uint Count(RoseValue? list)
        {
            if (list?.Schema?.Is(RoseSchemaKind.List) != true)
                return 0;
            long index = list.ValueI64;
            if (index < 0 || index >= Lists.Count)
                return 0;
            return Lists[(int)index].Count();
        }

        internal RoseValue? Get(RoseValue? list, uint index)
        {
            if (list?.Schema?.Is(RoseSchemaKind.List) != true)
                return null;
            long li = list.ValueI64;
            if (li < 0 || li >= Lists.Count)
                return null;
            var elements = Lists[(int)li].Elements;
            if (index >= elements.Count)
                return null;
            return elements[(int)index];
        }

        internal bool Push(RoseValue? list, RoseValue? val)
        {
            if (list == null || val == null || list.Schema?.Is(RoseSchemaKind.List) != true)
                return false;
            long li = list.ValueI64;
            if (li < 0 || li >= Lists.Count)
                return false;
            Lists[(int)li].Elements.Add(val);
            return true;
        }

        internal RoseValue? Get(RoseValue? obj, string field)
        {
            if (obj?.Schema?.Is(RoseSchemaKind.Struct) != true)
                return null;
            long oi = obj.ValueI64;
            if (oi < 0 || oi >= Objects.Count)
                return null;
            return Objects[(int)oi].Members.TryGetValue(field, out var v) ? v : null;
        }

        internal bool Set(RoseValue? obj, string field, RoseValue? val)
        {
            if (obj == null || val == null || obj.Schema?.Is(RoseSchemaKind.Struct) != true)
                return false;
            long oi = obj.ValueI64;
            if (oi < 0 || oi >= Objects.Count)
                return false;
            return Objects[(int)oi].Set(field, val);
        }

        internal bool Get(RoseValue? ptr, out int val)
        {
            val = 0;
            if (ptr?.Schema?.Is(RoseSchemaKind.Int) != true)
                return false;
            val = (int)ptr.ValueI64;
            return true;
        }

        internal bool Get(RoseValue? ptr, out long val)
        {
            val = 0;
            if (ptr?.Schema?.Is(RoseSchemaKind.Int) != true)
                return false;
            val = ptr.ValueI64;
            return true;
        }

        internal bool Get(RoseValue? ptr, out double val)
        {
            val = 0;
            if (ptr?.Schema?.Is(RoseSchemaKind.Float) != true)
                return false;
            val = ptr.ValueF64;
            return true;
        }

        internal bool Get(RoseValue? ptr, out bool val)
        {
            val = false;
            if (ptr?.Schema?.Is(RoseSchemaKind.Bool) != true)
                return false;
            val = ptr.ValueI64 != 0;
            return true;
        }

        internal bool Get(RoseValue? ptr, out string val)
        {
            val = "";
            if (ptr?.Schema == null)
                return false;
            if (!ptr.Schema.Is(RoseSchemaKind.String) && !ptr.Schema.Is(RoseSchemaKind.Options))
                return false;
            long index = ptr.ValueI64;
            if (index < 0 || index >= Strings.Count)
                return false;
            val = Strings[(int)index];
            return true;
        }

        internal bool Set(RoseValue? ptr, string val)
        {
            if (ptr?.Schema == null)
                return false;
            if (!ptr.Schema.Is(RoseSchemaKind.String) && !ptr.Schema.Is(RoseSchemaKind.Options))
                return false;

            int index = Strings.Count;
            for (int i = 0; i < Strings.Count; i++)
            {
                if (Strings[i] == val)
                {
                    index = i;
                    break;
                }
            }
            if (index == Strings.Count)
                Strings.Add(val);
            ptr.ValueU64 = (ulong)index;
            return true;
        }

        internal void Clear()
        {
            Values.Clear();
            Lists.Clear();
            Objects.Clear();
            Strings.Clear();
        }

        internal bool DoesValueDependOnSchema(RoseValue? value, RoseSchema? schema)
        {
            if (value?.Schema == null || schema == null)
                return false;
            if (ReferenceEquals(value.Schema, schema))
                return true;

            var type = value.Schema.Kind();
            if (type == RoseSchemaKind.List)
            {
                long index = value.ValueI64;
                if (index < 0 || index >= Lists.Count)
                    return false;
                foreach (var element in Lists[(int)index].Elements)
                {
                    if (DoesValueDependOnSchema(element, schema))
                        return true;
                }
                return false;
            }

            if (type == RoseSchemaKind.Struct)
            {
                long index = value.ValueI64;
                if (index < 0 || index >= Objects.Count)
                    return false;
                foreach (var pair in Objects[(int)index].Members)
                {
                    if (DoesValueDependOnSchema(pair.Value, schema))
                        return true;
                }
                return false;
            }

            return false;
        }
    }
}