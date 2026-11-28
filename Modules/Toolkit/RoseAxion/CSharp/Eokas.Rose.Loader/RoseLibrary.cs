using System;
using System.Collections.Generic;
using System.IO;

namespace Eokas
{
    public sealed class RoseLibrary
    {
        public const int Version = 5;
        public static readonly string BinaryFileExt = ".rose";
        public static readonly string SourceFileExt = ".roset";

        private string _name;
        internal readonly RoseSchemaHeap SchemaHeap = new RoseSchemaHeap();
        internal readonly RoseValueHeap ValueHeap;
        internal readonly Dictionary<string, RoseValue> Root = new Dictionary<string, RoseValue>();
        private bool _loaded;

        public RoseLibrary(string name)
        {
            _name = name ?? "";
            ValueHeap = new RoseValueHeap(SchemaHeap);
        }

        public string Name => _name;

        internal void SetName(string name) => _name = name;

        public void Clear()
        {
            Root.Clear();
            ValueHeap.Clear();
            while (SchemaHeap.Count() > 0)
            {
                var last = SchemaHeap.Count() - 1;
                var schema = SchemaHeap.Get(last);
                if (schema == null)
                    break;
                SchemaHeap.Remove(schema.Name());
            }
            _loaded = false;
        }

        public bool Load(string filePath)
        {
            if (string.IsNullOrEmpty(filePath))
                return false;
            var ext = Path.GetExtension(filePath);
            if (string.Equals(ext, SourceFileExt, StringComparison.OrdinalIgnoreCase))
            {
                using var fs = File.OpenRead(filePath);
                return Load(new RoseTextStream(fs));
            }
            if (string.Equals(ext, BinaryFileExt, StringComparison.OrdinalIgnoreCase))
            {
                using var fs = File.OpenRead(filePath);
                return Load(new RoseBinaryStream(fs));
            }
            return false;
        }

        public bool Load(RoseBinaryStream stream)
        {
            if (_loaded && SchemaHeap.Count() > 0)
                return false;
            var parser = new RoseBinaryParser();
            if (!parser.Parse(this, stream))
                return false;
            _loaded = true;
            return true;
        }

        public bool Load(RoseTextStream stream)
        {
            var sb = new System.Text.StringBuilder();
            while (stream.ReadLine(out var line))
            {
                sb.Append(line);
                sb.Append('\n');
            }
            var parser = new RoseSourceParser();
            if (!parser.Parse(this, sb.ToString()))
                return false;
            _loaded = true;
            return true;
        }

        public RoseSchema? GetSchema(string name) => SchemaHeap.Get(name);

        public RoseSchema? GetSchema(uint index) => SchemaHeap.Get(index);

        public uint GetSchemaCount() => SchemaHeap.Count();

        public uint GetSchemaIndex(string name) => SchemaHeap.IndexOf(name);

        public bool HasValueDependOnSchema(RoseSchema? schema)
        {
            if (schema == null)
                return false;
            foreach (var value in ValueHeap.Values)
            {
                if (ValueHeap.DoesValueDependOnSchema(value, schema))
                    return true;
            }
            return false;
        }

        public void GetRootNames(IList<string> names)
        {
            names.Clear();
            foreach (var key in Root.Keys)
                names.Add(key);
        }

        public IList<string> GetRootNames()
        {
            var list = new List<string>();
            GetRootNames(list);
            return list;
        }

        public RoseValue? Get(string name)
        {
            return Root.TryGetValue(name, out var v) ? v : null;
        }

        public bool Get(string name, out int val) => ValueHeap.Get(Get(name), out val);

        public bool Get(string name, out long val) => ValueHeap.Get(Get(name), out val);

        public bool Get(string name, out double val) => ValueHeap.Get(Get(name), out val);

        public bool Get(string name, out bool val) => ValueHeap.Get(Get(name), out val);

        public bool Get(string name, out string val) => ValueHeap.Get(Get(name), out val);

        public bool Get(RoseValue? ptr, out int val) => ValueHeap.Get(ptr, out val);

        public bool Get(RoseValue? ptr, out long val) => ValueHeap.Get(ptr, out val);

        public bool Get(RoseValue? ptr, out double val) => ValueHeap.Get(ptr, out val);

        public bool Get(RoseValue? ptr, out bool val) => ValueHeap.Get(ptr, out val);

        public bool Get(RoseValue? ptr, out string val) => ValueHeap.Get(ptr, out val);

        public uint Count(RoseValue? list) => ValueHeap.Count(list);

        public RoseValue? Get(RoseValue? list, uint index) => ValueHeap.Get(list, index);

        public bool Get(RoseValue? list, uint index, out int val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(list, index), out val);
        }

        public bool Get(RoseValue? list, uint index, out long val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(list, index), out val);
        }

        public bool Get(RoseValue? list, uint index, out double val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(list, index), out val);
        }

        public bool Get(RoseValue? list, uint index, out bool val)
        {
            val = false;
            return ValueHeap.Get(ValueHeap.Get(list, index), out val);
        }

        public bool Get(RoseValue? list, uint index, out string val)
        {
            val = "";
            return ValueHeap.Get(ValueHeap.Get(list, index), out val);
        }

        public RoseValue? Get(RoseValue? obj, string field) => ValueHeap.Get(obj, field);

        public bool Get(RoseValue? obj, string field, out int val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(obj, field), out val);
        }

        public bool Get(RoseValue? obj, string field, out long val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(obj, field), out val);
        }

        public bool Get(RoseValue? obj, string field, out double val)
        {
            val = 0;
            return ValueHeap.Get(ValueHeap.Get(obj, field), out val);
        }

        public bool Get(RoseValue? obj, string field, out bool val)
        {
            val = false;
            return ValueHeap.Get(ValueHeap.Get(obj, field), out val);
        }

        public bool Get(RoseValue? obj, string field, out string val)
        {
            val = "";
            return ValueHeap.Get(ValueHeap.Get(obj, field), out val);
        }

        internal RoseSchema? AddSchema(RoseSchemaKind kind, string name) => SchemaHeap.Add(kind, name);

        internal RoseValue? Make(RoseSchema? schema) => ValueHeap.Make(schema);

        internal RoseValue? Make(int val) => ValueHeap.Make(val);

        internal RoseValue? Make(long val) => ValueHeap.Make(val);

        internal RoseValue? Make(double val) => ValueHeap.Make(val);

        internal RoseValue? Make(bool val) => ValueHeap.Make(val);

        internal RoseValue? Make(string val) => ValueHeap.Make(val);

        internal RoseValue? MakeNone()
        {
            var none = GetSchema("None") ?? AddSchema(RoseSchemaKind.None, "None");
            if (none == null)
                return null;
            var value = new RoseValue { Schema = none, ValueU64 = 0 };
            ValueHeap.Values.Add(value);
            return value;
        }

        internal void SetRoot(string name, RoseValue? val)
        {
            if (val != null)
                Root[name] = val;
        }

        internal bool Push(RoseValue? list, RoseValue? val) => ValueHeap.Push(list, val);

        internal bool Set(RoseValue? obj, string field, RoseValue? val) => ValueHeap.Set(obj, field, val);

        internal bool Set(RoseValue? ptr, string val) => ValueHeap.Set(ptr, val);
    }
}