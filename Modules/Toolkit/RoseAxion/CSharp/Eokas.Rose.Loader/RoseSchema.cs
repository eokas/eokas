using System;
using System.Collections.Generic;

namespace Eokas
{
    public sealed class RoseSchema
    {
        public sealed class Member
        {
            public string Name { get; internal set; } = "";
            public RoseSchema? Schema { get; internal set; }
        }

        public sealed class Option
        {
            public string Name { get; internal set; } = "";
            public uint Color { get; internal set; }
        }

        private RoseSchemaKind _kind;
        private string _name = "";
        private RoseSchema? _listElement;
        private readonly List<Member> _members = new List<Member>();
        private readonly List<Option> _options = new List<Option>();

        internal RoseSchema(RoseSchemaKind kind, string name)
        {
            _kind = kind;
            _name = name;
        }

        public RoseSchemaKind Kind() => _kind;

        public string Name() => _name;

        internal void SetName(string name) => _name = name;

        public bool Is(RoseSchemaKind kind) => _kind == kind;

        public static RoseSchemaKind TransferTokenToKind(string token)
        {
            return token switch
            {
                "None" => RoseSchemaKind.None,
                "Int" => RoseSchemaKind.Int,
                "Float" => RoseSchemaKind.Float,
                "Bool" => RoseSchemaKind.Bool,
                "String" => RoseSchemaKind.String,
                "List" => RoseSchemaKind.List,
                "Struct" => RoseSchemaKind.Struct,
                "Options" => RoseSchemaKind.Options,
                _ => RoseSchemaKind.None,
            };
        }

        public static string TransferKindToToken(RoseSchemaKind kind)
        {
            return kind switch
            {
                RoseSchemaKind.None => "None",
                RoseSchemaKind.Int => "Int",
                RoseSchemaKind.Float => "Float",
                RoseSchemaKind.Bool => "Bool",
                RoseSchemaKind.String => "String",
                RoseSchemaKind.List => "List",
                RoseSchemaKind.Struct => "Struct",
                RoseSchemaKind.Options => "Options",
                _ => "",
            };
        }

        public RoseSchema? GetElementSchema()
        {
            return _kind == RoseSchemaKind.List ? _listElement : null;
        }

        internal void SetElementSchema(RoseSchema schema)
        {
            if (_kind == RoseSchemaKind.List && schema != this)
                _listElement = schema;
        }

        public Member? GetMember(string name)
        {
            if (_kind != RoseSchemaKind.Struct)
                return null;
            foreach (var mem in _members)
            {
                if (mem.Name == name)
                    return mem;
            }
            return null;
        }

        public Member? GetMember(uint index)
        {
            if (_kind != RoseSchemaKind.Struct || index >= _members.Count)
                return null;
            return _members[(int)index];
        }

        public uint GetMemberCount()
        {
            return _kind == RoseSchemaKind.Struct ? (uint)_members.Count : 0;
        }

        public uint GetMemberIndex(string name)
        {
            if (_kind != RoseSchemaKind.Struct)
                return unchecked((uint)-1);
            for (uint i = 0; i < (uint)_members.Count; i++)
            {
                if (_members[(int)i].Name == name)
                    return i;
            }
            return unchecked((uint)-1);
        }

        public Option? GetOption(string name)
        {
            if (_kind != RoseSchemaKind.Options)
                return null;
            foreach (var opt in _options)
            {
                if (opt.Name == name)
                    return opt;
            }
            return null;
        }

        public Option? GetOption(uint index)
        {
            if (_kind != RoseSchemaKind.Options || index >= _options.Count)
                return null;
            return _options[(int)index];
        }

        public uint GetOptionCount()
        {
            return _kind == RoseSchemaKind.Options ? (uint)_options.Count : 0;
        }

        public uint GetOptionIndex(string name)
        {
            if (_kind != RoseSchemaKind.Options)
                return unchecked((uint)-1);
            for (uint i = 0; i < (uint)_options.Count; i++)
            {
                if (_options[(int)i].Name == name)
                    return i;
            }
            return unchecked((uint)-1);
        }

        internal bool AddMember(string name, RoseSchema schema)
        {
            if (_kind != RoseSchemaKind.Struct || string.IsNullOrEmpty(name) || GetMember(name) != null)
                return false;
            _members.Add(new Member { Name = name, Schema = schema });
            return true;
        }

        internal bool SetMember(string name, RoseSchema schema)
        {
            if (_kind != RoseSchemaKind.Struct || string.IsNullOrEmpty(name))
                return false;
            var exists = GetMember(name);
            if (exists != null)
            {
                exists.Schema = schema;
                return true;
            }
            return AddMember(name, schema);
        }

        internal bool AddOption(string name, uint color = 0)
        {
            if (_kind != RoseSchemaKind.Options || string.IsNullOrEmpty(name) || GetOption(name) != null)
                return false;
            _options.Add(new Option { Name = name, Color = color });
            return true;
        }

        internal bool SetOption(string name, uint color = 0)
        {
            if (_kind != RoseSchemaKind.Options || string.IsNullOrEmpty(name))
                return false;
            var exists = GetOption(name);
            if (exists != null)
            {
                exists.Color = color;
                return true;
            }
            return AddOption(name, color);
        }
    }

    internal sealed class RoseSchemaHeap
    {
        private readonly Dictionary<string, uint> _map = new Dictionary<string, uint>();
        private readonly List<RoseSchema> _schemas = new List<RoseSchema>();

        internal RoseSchema? Add(RoseSchemaKind kind, string name)
        {
            if (_map.ContainsKey(name))
                return null;
            var schema = new RoseSchema(kind, name);
            uint index = (uint)_schemas.Count;
            _schemas.Add(schema);
            _map[name] = index;
            return schema;
        }

        internal RoseSchema? Get(string name)
        {
            if (!_map.TryGetValue(name, out var index))
                return null;
            return _schemas[(int)index];
        }

        internal RoseSchema? Get(uint index)
        {
            if (index >= _schemas.Count)
                return null;
            return _schemas[(int)index];
        }

        internal uint Count() => (uint)_schemas.Count;

        internal uint IndexOf(string name)
        {
            if (!_map.TryGetValue(name, out var index))
                return unchecked((uint)-1);
            return index;
        }

        internal void Clear()
        {
            _map.Clear();
            _schemas.Clear();
        }

        internal bool Remove(string name)
        {
            if (!_map.TryGetValue(name, out var index))
                return false;
            _schemas.RemoveAt((int)index);
            _map.Clear();
            for (uint i = 0; i < _schemas.Count; i++)
                _map[_schemas[(int)i].Name()] = i;
            return true;
        }
    }
}