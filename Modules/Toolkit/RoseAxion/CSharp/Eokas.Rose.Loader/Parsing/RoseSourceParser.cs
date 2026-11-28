using System;
using System.Collections.Generic;
using System.Globalization;

namespace Eokas
{
    public sealed class RoseSourceParser
    {
        public RoseSourceError LastError { get; private set; } = new RoseSourceError();

        public bool Parse(RoseLibrary library, string text)
        {
            LastError = new RoseSourceError();
            library.Clear();

            var rawLines = text.Split('\n');
            var lines = new List<string>();
            foreach (var raw in rawLines)
            {
                var line = RoseSourceLexer.StripComment(raw).Trim();
                if (line.Length > 0)
                    lines.Add(line);
            }

            if (lines.Count == 0)
            {
                SetError(1, 1, "empty document", "");
                return false;
            }

            var header = lines[0];
            if (!header.StartsWith("rose ", StringComparison.Ordinal))
            {
                SetError(1, 1, "expected header", header);
                return false;
            }

            var hdrRest = header.Substring(5).Trim();
            var hdrParts = hdrRest.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries);
            if (hdrParts.Length < 2)
            {
                SetError(1, 1, "invalid header", header);
                return false;
            }

            if (hdrParts[0] != "1")
            {
                SetError(1, 1, "unsupported rose text version", hdrParts[0]);
                return false;
            }

            var libName = hdrParts[1];
            for (int i = 2; i < hdrParts.Length; i++)
                libName = libName + " " + hdrParts[i];
            library.SetName(libName);

            int idx = 1;
            if (idx >= lines.Count || lines[idx] != "---")
            {
                SetError(idx + 1, 1, "expected ---", idx < lines.Count ? lines[idx] : "");
                return false;
            }
            idx++;

            var schemaLines = new List<string>();
            while (idx < lines.Count && lines[idx] != "---")
            {
                schemaLines.Add(lines[idx]);
                idx++;
            }
            if (idx >= lines.Count || lines[idx] != "---")
            {
                SetError(idx + 1, 1, "expected ---", "");
                return false;
            }
            idx++;

            for (int i = 0; i < schemaLines.Count; i++)
            {
                if (!ParseSchemaLine(library, schemaLines[i], i + 2))
                    return false;
            }

            for (int i = idx; i < lines.Count; i++)
            {
                if (!ParseValueLine(library, lines[i], i + 1))
                    return false;
            }

            return true;
        }

        public bool Parse(RoseLibrary library, RoseTextStream stream)
        {
            var sb = new System.Text.StringBuilder();
            while (stream.ReadLine(out var line))
            {
                sb.Append(line);
                sb.Append('\n');
            }
            return Parse(library, sb.ToString());
        }

        private void SetError(int line, int column, string message, string nearText)
        {
            LastError.Line = line;
            LastError.Column = column;
            LastError.Message = message;
            LastError.NearText = nearText;
        }

        private bool ParseSchemaLine(RoseLibrary lib, string line, int lineNo)
        {
            var trimmed = line.Trim();
            if (!trimmed.StartsWith("schema ", StringComparison.Ordinal))
            {
                SetError(lineNo, 1, "expected schema line", trimmed);
                return false;
            }

            var rest = trimmed.Substring(7).Trim();
            var colon = rest.IndexOf(':');
            if (colon < 0)
            {
                SetError(lineNo, 1, "expected ':' in schema", rest);
                return false;
            }

            var schemaName = rest.Substring(0, colon).Trim();
            var after = rest.Substring(colon + 1).Trim();
            if (!RoseSourceLexer.IsValidId(schemaName))
            {
                SetError(lineNo, 1, "invalid schema name", schemaName);
                return false;
            }

            string typeToken;
            string body;
            var brace = after.IndexOf('{');
            if (brace < 0)
            {
                typeToken = after.Trim();
                body = "";
            }
            else
            {
                typeToken = after.Substring(0, brace).Trim();
                body = after.Substring(brace).Trim();
            }

            var roseKind = RoseSchema.TransferTokenToKind(typeToken);
            if (typeToken != RoseSchema.TransferKindToToken(roseKind) && roseKind == RoseSchemaKind.None)
            {
                SetError(lineNo, 1, "unknown schema type", typeToken);
                return false;
            }

            if (roseKind is RoseSchemaKind.List or RoseSchemaKind.Struct or RoseSchemaKind.Options)
            {
                if (string.IsNullOrEmpty(body))
                {
                    SetError(lineNo, 1, "composite schema requires body", schemaName);
                    return false;
                }
            }
            else if (!string.IsNullOrEmpty(body))
            {
                SetError(lineNo, 1, "scalar schema must not have body", schemaName);
                return false;
            }

            return EnsureSchemaDecl(lib, schemaName, roseKind, body, lineNo);
        }

        private bool EnsureSchemaDecl(RoseLibrary lib, string name, RoseSchemaKind roseKind, string body, int line)
        {
            var existing = lib.GetSchema(name);
            if (existing != null)
            {
                if (existing.Kind() == roseKind)
                {
                    if (roseKind is RoseSchemaKind.Int or RoseSchemaKind.Float or RoseSchemaKind.Bool
                        or RoseSchemaKind.String or RoseSchemaKind.None)
                        return true;
                }
                else if (name == RoseSchema.TransferKindToToken(existing.Kind()) && existing.Kind() == roseKind)
                {
                    return true;
                }
            }

            if (roseKind is RoseSchemaKind.Int or RoseSchemaKind.Float or RoseSchemaKind.Bool
                or RoseSchemaKind.String or RoseSchemaKind.None)
            {
                if (existing != null && existing.Kind() == roseKind)
                    return true;
                if (existing == null)
                    return lib.AddSchema(roseKind, name) != null;
                SetError(line, 1, "schema name already used with different type", name);
                return false;
            }

            if (existing == null)
                existing = lib.AddSchema(roseKind, name);
            if (existing == null)
            {
                SetError(line, 1, "cannot create schema", name);
                return false;
            }

            if (roseKind == RoseSchemaKind.List)
            {
                var inner = RoseSourceLexer.StripWrappingBraces(body);
                if (!RoseSourceLexer.IsValidId(inner))
                {
                    SetError(line, 1, "list element schema expected", inner);
                    return false;
                }
                var element = lib.GetSchema(inner);
                if (element == null)
                {
                    SetError(line, 1, "unknown list element schema", inner);
                    return false;
                }
                existing.SetElementSchema(element);
                return true;
            }

            if (roseKind == RoseSchemaKind.Struct)
            {
                var inner = RoseSourceLexer.StripWrappingBraces(body);
                var parts = RoseSourceLexer.SplitCommaSegments(inner);
                foreach (var seg in parts)
                {
                    if (!RoseSourceLexer.ParseNameColonRef(seg, out var memberName, out var memberType))
                    {
                        SetError(line, 1, "invalid struct member", seg);
                        return false;
                    }
                    var memberSchema = lib.GetSchema(memberType);
                    if (memberSchema == null)
                    {
                        SetError(line, 1, "unknown member schema", memberType);
                        return false;
                    }
                    if (existing.GetMember(memberName) == null)
                        existing.AddMember(memberName, memberSchema);
                    else
                        existing.SetMember(memberName, memberSchema);
                }
                return true;
            }

            if (roseKind == RoseSchemaKind.Options)
            {
                var inner = RoseSourceLexer.StripWrappingBraces(body);
                var parts = RoseSourceLexer.SplitCommaSegments(inner);
                foreach (var seg in parts)
                {
                    if (!RoseSourceLexer.ParseNameColonColor(seg, out var optName, out var colorHex))
                    {
                        SetError(line, 1, "invalid option", seg);
                        return false;
                    }
                    var color = RoseSourceLexer.ColorFromHex(colorHex);
                    if (existing.GetOption(optName) == null)
                        existing.AddOption(optName, color);
                    else
                        existing.SetOption(optName, color);
                }
                return true;
            }

            return false;
        }

        private bool ParseValueLine(RoseLibrary lib, string line, int lineNo)
        {
            var trimmed = line.Trim();
            if (!trimmed.StartsWith("value ", StringComparison.Ordinal))
            {
                SetError(lineNo, 1, "expected value line", trimmed);
                return false;
            }

            var rest = trimmed.Substring(6).Trim();
            var nameCur = new RoseSourceCursor(rest);
            if (!nameCur.ReadAtom(out var rootName) || string.IsNullOrEmpty(rootName))
            {
                SetError(lineNo, 1, "expected value root name", rest);
                return false;
            }

            if (!RoseSourceLexer.IsValidId(rootName))
            {
                if (rest.Length == 0 || rest[0] != '"')
                {
                    SetError(lineNo, 1, "value name must be id", rootName);
                    return false;
                }
            }

            nameCur.SkipWs();
            if (!nameCur.Match(":"))
            {
                SetError(lineNo, 1, "expected ':' in value", rest);
                return false;
            }

            var after = nameCur.Remaining.Trim();
            var eq = after.IndexOf('=');
            if (eq < 0)
            {
                SetError(lineNo, 1, "expected '=' in value", after);
                return false;
            }

            var schemaName = after.Substring(0, eq).Trim();
            var tail = after.Substring(eq + 1).Trim();
            var schema = lib.GetSchema(schemaName);
            if (schema == null)
            {
                SetError(lineNo, 1, "unknown schema in value", schemaName);
                return false;
            }

            var cur = new RoseSourceCursor(tail);
            if (!ParseValueLiteral(lib, schema, cur, out var value, lineNo))
                return false;
            cur.SkipWs();
            if (!cur.AtEnd)
            {
                SetError(lineNo, 1, "trailing data in value", tail);
                return false;
            }

            lib.SetRoot(rootName, value);
            return true;
        }

        private bool ParseValueLiteral(RoseLibrary lib, RoseSchema schema, RoseSourceCursor cur, out RoseValue? outVal, int line)
        {
            outVal = null;
            cur.SkipWs();
            if (cur.Match("null"))
            {
                outVal = lib.MakeNone();
                return outVal != null;
            }

            var type = schema.Kind();
            if (type == RoseSchemaKind.Int)
            {
                if (!cur.ReadInt(out var v))
                {
                    SetError(line, 1, "expected int", "");
                    return false;
                }
                outVal = lib.Make(v);
                return outVal != null;
            }

            if (type == RoseSchemaKind.Float)
            {
                if (!cur.ReadFloat(out var v))
                {
                    SetError(line, 1, "expected float", "");
                    return false;
                }
                outVal = lib.Make(v);
                return outVal != null;
            }

            if (type == RoseSchemaKind.Bool)
            {
                if (cur.Match("true"))
                {
                    outVal = lib.Make(true);
                    return true;
                }
                if (cur.Match("false"))
                {
                    outVal = lib.Make(false);
                    return true;
                }
                SetError(line, 1, "expected bool", "");
                return false;
            }

            if (type == RoseSchemaKind.String)
            {
                if (!cur.ReadQuoted(out var v))
                {
                    SetError(line, 1, "expected quoted string", "");
                    return false;
                }
                outVal = lib.Make(v);
                return outVal != null;
            }

            if (type == RoseSchemaKind.Options)
            {
                if (!cur.ReadAtom(out var v))
                {
                    SetError(line, 1, "expected option name", "");
                    return false;
                }
                if (schema.GetOption(v) == null)
                {
                    SetError(line, 1, "unknown option name", v);
                    return false;
                }
                outVal = lib.Make(schema);
                return outVal != null && lib.Set(outVal, v);
            }

            if (type == RoseSchemaKind.List)
            {
                var element = schema.GetElementSchema();
                if (element == null)
                {
                    SetError(line, 1, "list has no element schema", "");
                    return false;
                }
                outVal = lib.Make(schema);
                return outVal != null && ParseListItems(lib, element, cur, outVal, line);
            }

            if (type == RoseSchemaKind.Struct)
            {
                outVal = lib.Make(schema);
                return outVal != null && ParseStructFields(lib, schema, cur, outVal, line);
            }

            if (type == RoseSchemaKind.None)
            {
                outVal = lib.MakeNone();
                return outVal != null;
            }

            SetError(line, 1, "unsupported schema type for value", schema.Name());
            return false;
        }

        private bool ParseStructFields(RoseLibrary lib, RoseSchema schema, RoseSourceCursor cur, RoseValue structVal, int line)
        {
            cur.SkipWs();
            if (!cur.Match("{"))
            {
                SetError(line, 1, "expected '{' for struct", cur.Remaining);
                return false;
            }

            while (true)
            {
                cur.SkipWs();
                if (cur.Match("}"))
                    return true;

                if (!cur.ReadId(out var field))
                {
                    SetError(line, 1, "expected struct field name", "");
                    return false;
                }
                cur.SkipWs();
                if (!cur.Match(":"))
                {
                    SetError(line, 1, "expected ':' after struct field", field);
                    return false;
                }

                var member = schema.GetMember(field);
                if (member?.Schema == null)
                {
                    SetError(line, 1, "unknown struct field", field);
                    return false;
                }

                if (!ParseValueLiteral(lib, member.Schema, cur, out var fieldVal, line))
                    return false;
                if (!lib.Set(structVal, field, fieldVal))
                {
                    SetError(line, 1, "cannot set struct field", field);
                    return false;
                }

                cur.SkipWs();
                if (cur.Match("}"))
                    return true;
                if (!cur.Match(","))
                {
                    SetError(line, 1, "expected ',' or '}' in struct", "");
                    return false;
                }
            }
        }

        private bool ParseListItems(RoseLibrary lib, RoseSchema element, RoseSourceCursor cur, RoseValue listVal, int line)
        {
            cur.SkipWs();
            if (!cur.Match("["))
            {
                SetError(line, 1, "expected '[' for list", "");
                return false;
            }
            cur.SkipWs();
            if (cur.Match("]"))
                return true;

            while (true)
            {
                if (!ParseValueLiteral(lib, element, cur, out var item, line))
                    return false;
                if (!lib.Push(listVal, item))
                {
                    SetError(line, 1, "cannot push list item", "");
                    return false;
                }
                cur.SkipWs();
                if (cur.Match("]"))
                    return true;
                if (!cur.Match(","))
                {
                    SetError(line, 1, "expected ',' or ']'", "");
                    return false;
                }
            }
        }
    }

    internal static class RoseSourceLexer
    {
        internal static uint ColorFromHex(string hex)
        {
            if (hex.Length < 9 || hex[0] != '#')
                return 0;
            uint Nib(char c) => c switch
            {
                >= '0' and <= '9' => (uint)(c - '0'),
                >= 'a' and <= 'f' => (uint)(c - 'a' + 10),
                >= 'A' and <= 'F' => (uint)(c - 'A' + 10),
                _ => 0
            };
            var r = Nib(hex[1]) * 16 + Nib(hex[2]);
            var g = Nib(hex[3]) * 16 + Nib(hex[4]);
            var b = Nib(hex[5]) * 16 + Nib(hex[6]);
            var a = Nib(hex[7]) * 16 + Nib(hex[8]);
            return r | (g << 8) | (b << 16) | (a << 24);
        }

        internal static bool IsValidId(string id)
        {
            if (string.IsNullOrEmpty(id))
                return false;
            char c = id[0];
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
                return false;
            for (int i = 1; i < id.Length; i++)
            {
                c = id[i];
                if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
                    return false;
            }
            return true;
        }

        internal static string StripWrappingBraces(string text)
        {
            text = text.Trim();
            if (text.Length >= 2 && text[0] == '{' && text[text.Length - 1] == '}')
                return text.Substring(1, text.Length - 2).Trim();
            return text;
        }

        private static bool LooksLikeRoseColor(string line, int hashPos)
        {
            if (hashPos + 8 >= line.Length)
                return false;
            for (int i = 1; i <= 8; i++)
            {
                char c = line[hashPos + i];
                if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
                    return false;
            }
            return true;
        }

        internal static string StripComment(string line)
        {
            bool inQuote = false;
            for (int i = 0; i < line.Length; i++)
            {
                char c = line[i];
                if (c == '"' && (i == 0 || line[i - 1] != '\\'))
                    inQuote = !inQuote;
                else if (c == '#' && !inQuote)
                {
                    if (LooksLikeRoseColor(line, i))
                    {
                        i += 8;
                        continue;
                    }
                    return line.Substring(0, i).Trim();
                }
            }
            return line.Trim();
        }

        internal static List<string> SplitCommaSegments(string body)
        {
            var parts = new List<string>();
            var cur = new RoseSourceCursor(body);
            while (true)
            {
                cur.SkipWs();
                if (cur.AtEnd)
                    break;
                int segStart = cur.Pos;
                while (!cur.AtEnd && cur.Peek != ',')
                    cur.Pos++;
                var seg = body.Substring(segStart, cur.Pos - segStart).Trim();
                if (seg.Length > 0)
                    parts.Add(seg);
                if (cur.AtEnd)
                    break;
                if (cur.Peek == ',')
                    cur.Pos++;
            }
            return parts;
        }

        internal static bool ParseNameColonRef(string seg, out string name, out string type)
        {
            name = "";
            type = "";
            var colon = seg.IndexOf(':');
            if (colon < 0)
                return false;
            name = seg.Substring(0, colon).Trim();
            type = seg.Substring(colon + 1).Trim();
            return IsValidId(name) && IsValidId(type);
        }

        internal static bool ParseNameColonColor(string seg, out string name, out string color)
        {
            name = "";
            color = "";
            var colon = seg.IndexOf(':');
            if (colon < 0)
                return false;
            name = seg.Substring(0, colon).Trim();
            color = seg.Substring(colon + 1).Trim();
            return IsValidId(name) && color.StartsWith("#", StringComparison.Ordinal);
        }
    }

    internal sealed class RoseSourceCursor
    {
        private readonly string _data;
        public int Pos { get; set; }

        public RoseSourceCursor(string data)
        {
            _data = data;
            Pos = 0;
        }

        public bool AtEnd => Pos >= _data.Length;

        public char Peek => Pos < _data.Length ? _data[Pos] : '\0';

        public string Remaining => Pos < _data.Length ? _data.Substring(Pos) : "";

        public void SkipWs()
        {
            while (Pos < _data.Length)
            {
                char c = _data[Pos];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                {
                    Pos++;
                    continue;
                }
                break;
            }
        }

        public bool Match(string lit)
        {
            if (Pos + lit.Length > _data.Length)
                return false;
            for (int i = 0; i < lit.Length; i++)
            {
                if (_data[Pos + i] != lit[i])
                    return false;
            }
            Pos += lit.Length;
            return true;
        }

        public bool ReadId(out string id)
        {
            id = "";
            SkipWs();
            if (Pos >= _data.Length)
                return false;
            char c = _data[Pos];
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
                return false;
            int start = Pos++;
            while (Pos < _data.Length)
            {
                c = _data[Pos];
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')
                {
                    Pos++;
                    continue;
                }
                break;
            }
            id = _data.Substring(start, Pos - start);
            return true;
        }

        public bool ReadQuoted(out string text)
        {
            text = "";
            SkipWs();
            if (Pos >= _data.Length || _data[Pos] != '"')
                return false;
            Pos++;
            var buf = new System.Text.StringBuilder();
            while (Pos < _data.Length)
            {
                char c = _data[Pos++];
                if (c == '"')
                {
                    text = buf.ToString();
                    return true;
                }
                if (c == '\\' && Pos < _data.Length)
                {
                    char e = _data[Pos++];
                    if (e == 'n') buf.Append('\n');
                    else if (e == 't') buf.Append('\t');
                    else if (e == 'r') buf.Append('\r');
                    else buf.Append(e);
                    continue;
                }
                buf.Append(c);
            }
            return false;
        }

        public bool ReadAtom(out string atom)
        {
            SkipWs();
            if (Pos >= _data.Length)
            {
                atom = "";
                return false;
            }
            if (_data[Pos] == '"')
                return ReadQuoted(out atom);
            return ReadId(out atom);
        }

        public bool ReadInt(out long value)
        {
            value = 0;
            SkipWs();
            int start = Pos;
            if (Pos < _data.Length && _data[Pos] == '-')
                Pos++;
            bool any = false;
            while (Pos < _data.Length && _data[Pos] >= '0' && _data[Pos] <= '9')
            {
                any = true;
                Pos++;
            }
            if (!any)
            {
                Pos = start;
                return false;
            }
            var token = _data.Substring(start, Pos - start);
            return long.TryParse(token, NumberStyles.Integer, CultureInfo.InvariantCulture, out value);
        }

        public bool ReadFloat(out double value)
        {
            value = 0;
            SkipWs();
            int start = Pos;
            if (Pos < _data.Length && _data[Pos] == '-')
                Pos++;
            bool any = false;
            while (Pos < _data.Length)
            {
                char c = _data[Pos];
                if ((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E')
                {
                    any = true;
                    Pos++;
                    continue;
                }
                break;
            }
            if (!any)
            {
                Pos = start;
                return false;
            }
            var token = _data.Substring(start, Pos - start);
            if (!token.Contains('.') && token.IndexOf('e') < 0 && token.IndexOf('E') < 0)
            {
                Pos = start;
                return false;
            }
            return double.TryParse(token, NumberStyles.Float, CultureInfo.InvariantCulture, out value);
        }
    }
}