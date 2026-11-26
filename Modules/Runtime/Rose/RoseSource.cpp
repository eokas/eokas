#include "./RoseSource.h"
#include "./RoseLibrary.h"
#include "./RoseSchema.h"
#include "./RoseValue.h"
#include "Base/Stream.h"

#include <algorithm>
#include <cctype>
#include <vector>

namespace eokas
{
    namespace
    {
        u32_t colorFromHex(const String& hex)
        {
            if (hex.length() < 9 || hex.at(0) != '#')
            {
                return 0;
            }
            auto nib = [](char c) -> u32_t {
                if (c >= '0' && c <= '9') return u32_t(c - '0');
                if (c >= 'a' && c <= 'f') return u32_t(c - 'a' + 10);
                if (c >= 'A' && c <= 'F') return u32_t(c - 'A' + 10);
                return 0;
            };
            u32_t r = nib(hex.at(1)) * 16 + nib(hex.at(2));
            u32_t g = nib(hex.at(3)) * 16 + nib(hex.at(4));
            u32_t b = nib(hex.at(5)) * 16 + nib(hex.at(6));
            u32_t a = nib(hex.at(7)) * 16 + nib(hex.at(8));
            return r | (g << 8) | (b << 16) | (a << 24);
        }

        String hexFromColor(u32_t value)
        {
            return String::format("#%02x%02x%02x%02x",
                                  value & 0xff,
                                  (value >> 8) & 0xff,
                                  (value >> 16) & 0xff,
                                  (value >> 24) & 0xff);
        }

        bool isValidId(const String& id)
        {
            if (id.isEmpty())
            {
                return false;
            }
            char c = id.at(0);
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
            {
                return false;
            }
            for (size_t i = 1; i < id.length(); ++i)
            {
                c = id.at(i);
                if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
                {
                    return false;
                }
            }
            return true;
        }

        String stripWrappingBraces(String text)
        {
            text = text.trim();
            if (text.length() >= 2 && text.at(0) == '{' && text.at(text.length() - 1) == '}')
            {
                return text.substr(1, text.length() - 2).trim();
            }
            return text;
        }

        bool looksLikeRoseColor(const String& line, size_t hashPos)
        {
            if (hashPos + 8 >= line.length())
            {
                return false;
            }
            for (size_t i = 1; i <= 8; ++i)
            {
                char c = line.at(hashPos + i);
                const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
                if (!hex)
                {
                    return false;
                }
            }
            return true;
        }

        String stripComment(const String& line)
        {
            bool inQuote = false;
            for (size_t i = 0; i < line.length(); ++i)
            {
                char c = line.at(i);
                if (c == '"' && (i == 0 || line.at(i - 1) != '\\'))
                {
                    inQuote = !inQuote;
                }
                else if (c == '#' && !inQuote)
                {
                    if (looksLikeRoseColor(line, i))
                    {
                        i += 8;
                        continue;
                    }
                    return line.substr(0, i).trim();
                }
            }
            return line.trim();
        }

        struct Cursor
        {
            const char* data = nullptr;
            size_t length = 0;
            size_t pos = 0;

            void skipWs()
            {
                while (pos < length)
                {
                    char c = data[pos];
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                    {
                        ++pos;
                        continue;
                    }
                    break;
                }
            }

            bool match(const char* lit)
            {
                size_t n = 0;
                while (lit[n] != '\0')
                {
                    ++n;
                }
                if (pos + n > length)
                {
                    return false;
                }
                for (size_t i = 0; i < n; ++i)
                {
                    if (data[pos + i] != lit[i])
                    {
                        return false;
                    }
                }
                pos += n;
                return true;
            }

            bool readId(String& out)
            {
                skipWs();
                if (pos >= length)
                {
                    return false;
                }
                char c = data[pos];
                if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
                {
                    return false;
                }
                size_t start = pos;
                ++pos;
                while (pos < length)
                {
                    c = data[pos];
                    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')
                    {
                        ++pos;
                        continue;
                    }
                    break;
                }
                out = String(data + start, pos - start);
                return true;
            }

            bool readQuoted(String& out)
            {
                skipWs();
                if (pos >= length || data[pos] != '"')
                {
                    return false;
                }
                ++pos;
                String buf;
                while (pos < length)
                {
                    char c = data[pos++];
                    if (c == '"')
                    {
                        out = buf;
                        return true;
                    }
                    if (c == '\\' && pos < length)
                    {
                        char e = data[pos++];
                        if (e == 'n') buf.append('\n');
                        else if (e == 't') buf.append('\t');
                        else if (e == 'r') buf.append('\r');
                        else buf.append(e);
                        continue;
                    }
                    buf.append(c);
                }
                return false;
            }

            bool readAtom(String& out)
            {
                skipWs();
                if (pos >= length)
                {
                    return false;
                }
                if (data[pos] == '"')
                {
                    return readQuoted(out);
                }
                return readId(out);
            }

            bool readInt(i64_t& out)
            {
                skipWs();
                size_t start = pos;
                if (pos < length && data[pos] == '-')
                {
                    ++pos;
                }
                bool any = false;
                while (pos < length && data[pos] >= '0' && data[pos] <= '9')
                {
                    any = true;
                    ++pos;
                }
                if (!any)
                {
                    pos = start;
                    return false;
                }
                String token(data + start, pos - start);
                out = String::stringToValue<i64_t>(token);
                return true;
            }

            bool readFloat(f64_t& out)
            {
                skipWs();
                size_t start = pos;
                if (pos < length && data[pos] == '-')
                {
                    ++pos;
                }
                bool any = false;
                while (pos < length && ((data[pos] >= '0' && data[pos] <= '9') || data[pos] == '.' || data[pos] == 'e' || data[pos] == 'E'))
                {
                    any = true;
                    ++pos;
                }
                if (!any)
                {
                    pos = start;
                    return false;
                }
                String token(data + start, pos - start);
                if (token.find('.') == String::npos && token.toLower().find('e') == String::npos)
                {
                    pos = start;
                    return false;
                }
                out = String::stringToValue<f64_t>(token);
                return true;
            }

            bool readColor(String& out)
            {
                skipWs();
                if (pos >= length || data[pos] != '#')
                {
                    return false;
                }
                size_t start = pos;
                ++pos;
                while (pos < length)
                {
                    char c = data[pos];
                    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))
                    {
                        ++pos;
                        continue;
                    }
                    break;
                }
                out = String(data + start, pos - start);
                if (out.length() != 9)
                {
                    return false;
                }
                return true;
            }
        };

        void assignError(RoseSourceError& err, i32_t line, i32_t column, const String& message, const String& nearText)
        {
            err.line = line;
            err.column = column;
            err.message = message;
            err.nearText = nearText;
        }

        RoseValue* makeNoneValue(RoseLibrary& lib)
        {
            return lib.makeNone();
        }

            bool schemaMatchesKind(RoseSchema* schema, RoseSchemaKind type)
            {
                return schema != nullptr && schema->kind() == type;
            }

            bool isStringLikeSchema(RoseSchema* schema)
            {
                return schema != nullptr && schema->is(RoseSchemaKind::String);
            }

            bool parseValueLiteral(RoseLibrary& lib, RoseSchema* schema, Cursor& cur, RoseValue*& out,
                                   RoseSourceError& err, i32_t line);

            bool parseStructFields(RoseLibrary& lib, RoseSchema* schema, Cursor& cur, RoseValue* structVal,
                                   RoseSourceError& err, i32_t line)
            {
                cur.skipWs();
                if (!cur.match("{"))
                {
                    assignError(err, line, 1, "expected '{' for struct", String(cur.data + cur.pos, cur.length - cur.pos));
                    return false;
                }
                while (true)
                {
                    cur.skipWs();
                    if (cur.match("}"))
                    {
                        return true;
                    }
                    String field;
                    if (!cur.readId(field))
                    {
                        assignError(err, line, 1, "expected struct field name", "");
                        return false;
                    }
                    cur.skipWs();
                    if (!cur.match(":"))
                    {
                        assignError(err, line, 1, "expected ':' after struct field", field);
                        return false;
                    }
                    RoseSchema::Member* member = schema->getMember(field);
                    if (member == nullptr)
                    {
                        assignError(err, line, 1, "unknown struct field", field);
                        return false;
                    }
                    RoseValue* fieldVal = nullptr;
                    if (!parseValueLiteral(lib, member->schema, cur, fieldVal, err, line))
                    {
                        return false;
                    }
                    if (!lib.set(structVal, field, fieldVal))
                    {
                        assignError(err, line, 1, "cannot set struct field", field);
                        return false;
                    }
                    cur.skipWs();
                    if (cur.match("}"))
                    {
                        return true;
                    }
                    if (!cur.match(","))
                    {
                        assignError(err, line, 1, "expected ',' or '}' in struct", String::empty);
                        return false;
                    }
                }
            }

            bool parseListItems(RoseLibrary& lib, RoseSchema* element, Cursor& cur, RoseValue* listVal,
                                RoseSourceError& err, i32_t line)
            {
                cur.skipWs();
                if (!cur.match("["))
                {
                    assignError(err, line, 1, "expected '[' for list", "");
                    return false;
                }
                cur.skipWs();
                if (cur.match("]"))
                {
                    return true;
                }
                while (true)
                {
                    RoseValue* item = nullptr;
                    if (!parseValueLiteral(lib, element, cur, item, err, line))
                    {
                        return false;
                    }
                    if (!lib.push(listVal, item))
                    {
                        assignError(err, line, 1, "cannot push list item", "");
                        return false;
                    }
                    cur.skipWs();
                    if (cur.match("]"))
                    {
                        return true;
                    }
                    if (!cur.match(","))
                    {
                        assignError(err, line, 1, "expected ',' or ']'", "");
                        return false;
                    }
                }
            }

            bool parseValueLiteral(RoseLibrary& lib, RoseSchema* schema, Cursor& cur, RoseValue*& out,
                                   RoseSourceError& err, i32_t line)
            {
                cur.skipWs();
                if (cur.match("null"))
                {
                    out = makeNoneValue(lib);
                    return out != nullptr;
                }
                if (schema == nullptr)
                {
                    assignError(err, line, 1, "missing schema for value", "");
                    return false;
                }
                RoseSchemaKind type = schema->kind();
                if (type == RoseSchemaKind::Int)
                {
                    i64_t v = 0;
                    if (!cur.readInt(v))
                    {
                        assignError(err, line, 1, "expected int", "");
                        return false;
                    }
                    out = lib.make(v);
                    return out != nullptr;
                }
                if (type == RoseSchemaKind::Float)
                {
                    f64_t v = 0;
                    if (!cur.readFloat(v))
                    {
                        assignError(err, line, 1, "expected float", "");
                        return false;
                    }
                    out = lib.make(v);
                    return out != nullptr;
                }
                if (type == RoseSchemaKind::Bool)
                {
                    if (cur.match("true"))
                    {
                        out = lib.make(true);
                        return true;
                    }
                    if (cur.match("false"))
                    {
                        out = lib.make(false);
                        return true;
                    }
                    assignError(err, line, 1, "expected bool", "");
                    return false;
                }
                if (isStringLikeSchema(schema))
                {
                    String v;
                    if (!cur.readQuoted(v))
                    {
                        assignError(err, line, 1, "expected quoted string", "");
                        return false;
                    }
                    out = lib.make(v);
                    return out != nullptr;
                }
                if (type == RoseSchemaKind::Options)
                {
                    String v;
                    if (!cur.readAtom(v))
                    {
                        assignError(err, line, 1, "expected option name", "");
                        return false;
                    }
                    if (schema->getOption(v) == nullptr)
                    {
                        assignError(err, line, 1, "unknown option name", v);
                        return false;
                    }
                    out = lib.make(schema);
                    return lib.set(out, v);
                }
                if (type == RoseSchemaKind::List)
                {
                    RoseSchema* element = schema->getElementSchema();
                    if (element == nullptr)
                    {
                        assignError(err, line, 1, "list has no element schema", "");
                        return false;
                    }
                    out = lib.make(schema);
                    return parseListItems(lib, element, cur, out, err, line);
                }
                if (type == RoseSchemaKind::Struct)
                {
                    out = lib.make(schema);
                    return parseStructFields(lib, schema, cur, out, err, line);
                }
                if (type == RoseSchemaKind::None)
                {
                    out = makeNoneValue(lib);
                    return out != nullptr;
                }
                assignError(err, line, 1, "unsupported schema type for value", schema->name());
                return false;
            }

            bool splitMemberOrOption(const String& body, std::vector<String>& parts)
            {
                parts.clear();
                Cursor cur;
                cur.data = body.cstr();
                cur.length = body.length();
                while (true)
                {
                    cur.skipWs();
                    if (cur.pos >= cur.length)
                    {
                        break;
                    }
                    size_t segStart = cur.pos;
                    while (cur.pos < cur.length && cur.data[cur.pos] != ',')
                    {
                        ++cur.pos;
                    }
                    String seg(cur.data + segStart, cur.pos - segStart);
                    seg = seg.trim();
                    if (!seg.isEmpty())
                    {
                        parts.push_back(seg);
                    }
                    if (cur.pos >= cur.length)
                    {
                        break;
                    }
                    if (cur.data[cur.pos] == ',')
                    {
                        ++cur.pos;
                    }
                }
                return true;
            }

            bool parseNameColonRef(const String& seg, String& name, String& type)
            {
                size_t colon = seg.find(':');
                if (colon == String::npos)
                {
                    return false;
                }
                name = seg.substr(0, colon).trim();
                type = seg.substr(colon + 1).trim();
                return isValidId(name) && isValidId(type);
            }

            bool parseNameColonColor(const String& seg, String& name, String& color)
            {
                size_t colon = seg.find(':');
                if (colon == String::npos)
                {
                    return false;
                }
                name = seg.substr(0, colon).trim();
                color = seg.substr(colon + 1).trim();
                return isValidId(name) && color.startsWith("#");
            }

            bool ensureSchemaDecl(RoseLibrary& lib, const String& name, RoseSchemaKind roseKind,
                                  const String& body, RoseSourceError& err, i32_t line)
            {
                RoseSchema* existing = lib.getSchema(name);
                if (existing != nullptr)
                {
                    if (existing->kind() == roseKind)
                    {
                        if (roseKind == RoseSchemaKind::Int || roseKind == RoseSchemaKind::Float
                            || roseKind == RoseSchemaKind::Bool || roseKind == RoseSchemaKind::String
                            || roseKind == RoseSchemaKind::None)
                        {
                            return true;
                        }
                    }
                    else if (name == RoseSchema::transferKindToToken(existing->kind()) && existing->kind() == roseKind)
                    {
                        return true;
                    }
                }

                if (roseKind == RoseSchemaKind::Int || roseKind == RoseSchemaKind::Float
                    || roseKind == RoseSchemaKind::Bool || roseKind == RoseSchemaKind::String
                    || roseKind == RoseSchemaKind::None)
                {
                    if (existing != nullptr && existing->kind() == roseKind)
                    {
                        return true;
                    }
                    if (existing == nullptr)
                    {
                        RoseSchema* added = lib.addSchema(roseKind, name);
                        return added != nullptr;
                    }
                    assignError(err, line, 1, "schema name already used with different type", name);
                    return false;
                }

                if (existing == nullptr)
                {
                    existing = lib.addSchema(roseKind, name);
                }
                if (existing == nullptr)
                {
                    assignError(err, line, 1, "cannot create schema", name);
                    return false;
                }

                if (roseKind == RoseSchemaKind::List)
                {
                    String inner = stripWrappingBraces(body);
                    if (!isValidId(inner))
                    {
                        assignError(err, line, 1, "list element schema expected", inner);
                        return false;
                    }
                    RoseSchema* element = lib.getSchema(inner);
                    if (element == nullptr)
                    {
                        assignError(err, line, 1, "unknown list element schema", inner);
                        return false;
                    }
                    existing->setElementSchema(element);
                    return true;
                }

                if (roseKind == RoseSchemaKind::Struct)
                {
                    String inner = stripWrappingBraces(body);
                    std::vector<String> parts;
                    splitMemberOrOption(inner, parts);
                    for (const String& seg : parts)
                    {
                        String memberName;
                        String memberType;
                        if (!parseNameColonRef(seg, memberName, memberType))
                        {
                            assignError(err, line, 1, "invalid struct member", seg);
                            return false;
                        }
                        RoseSchema* memberSchema = lib.getSchema(memberType);
                        if (memberSchema == nullptr)
                        {
                            assignError(err, line, 1, "unknown member schema", memberType);
                            return false;
                        }
                        if (existing->getMember(memberName) == nullptr)
                        {
                            existing->addMember(memberName, memberSchema);
                        }
                        else
                        {
                            existing->setMember(memberName, memberSchema);
                        }
                    }
                    return true;
                }

                if (roseKind == RoseSchemaKind::Options)
                {
                    String inner = stripWrappingBraces(body);
                    std::vector<String> parts;
                    splitMemberOrOption(inner, parts);
                    for (const String& seg : parts)
                    {
                        String optName;
                        String colorHex;
                        if (!parseNameColonColor(seg, optName, colorHex))
                        {
                            assignError(err, line, 1, "invalid option", seg);
                            return false;
                        }
                        u32_t color = colorFromHex(colorHex);
                        if (existing->getOption(optName) == nullptr)
                        {
                            existing->addOption(optName, color);
                        }
                        else
                        {
                            existing->setOption(optName, color);
                        }
                    }
                    return true;
                }

                return false;
            }

            bool parseSchemaLine(RoseLibrary& lib, const String& line, RoseSourceError& err, i32_t lineNo)
            {
                String trimmed = line.trim();
                if (!trimmed.startsWith("schema "))
                {
                    assignError(err, lineNo, 1, "expected schema line", trimmed);
                    return false;
                }
                String rest = trimmed.substr(7).trim();
                size_t colon = rest.find(':');
                if (colon == String::npos)
                {
                    assignError(err, lineNo, 1, "expected ':' in schema", rest);
                    return false;
                }
                String schemaName = rest.substr(0, colon).trim();
                String after = rest.substr(colon + 1).trim();
                if (!isValidId(schemaName))
                {
                    assignError(err, lineNo, 1, "invalid schema name", schemaName);
                    return false;
                }
                String typeToken;
                String body;
                size_t brace = after.find('{');
                if (brace == String::npos)
                {
                    typeToken = after.trim();
                }
                else
                {
                    typeToken = after.substr(0, brace).trim();
                    body = after.substr(brace).trim();
                }
                RoseSchemaKind roseKind = RoseSchema::transferTokenToKind(typeToken);
                if (typeToken != RoseSchema::transferKindToToken(roseKind) && roseKind == RoseSchemaKind::None)
                {
                    assignError(err, lineNo, 1, "unknown schema type", typeToken);
                    return false;
                }
                if (roseKind == RoseSchemaKind::List || roseKind == RoseSchemaKind::Struct
                    || roseKind == RoseSchemaKind::Options)
                {
                    if (body.isEmpty())
                    {
                        assignError(err, lineNo, 1, "composite schema requires body", schemaName);
                        return false;
                    }
                }
                else if (!body.isEmpty())
                {
                    assignError(err, lineNo, 1, "scalar schema must not have body", schemaName);
                    return false;
                }
                return ensureSchemaDecl(lib, schemaName, roseKind, body, err, lineNo);
            }

            bool parseValueLine(RoseLibrary& lib, const String& line, RoseSourceError& err, i32_t lineNo)
            {
                String trimmed = line.trim();
                if (!trimmed.startsWith("value "))
                {
                    assignError(err, lineNo, 1, "expected value line", trimmed);
                    return false;
                }
                String rest = trimmed.substr(6).trim();
                Cursor nameCur;
                nameCur.data = rest.cstr();
                nameCur.length = rest.length();
                String rootName;
                if (!nameCur.readAtom(rootName) || rootName.isEmpty())
                {
                    assignError(err, lineNo, 1, "expected value root name", rest);
                    return false;
                }
                if (!isValidId(rootName))
                {
                    if (rest.at(0) != '"')
                    {
                        assignError(err, lineNo, 1, "value name must be id", rootName);
                        return false;
                    }
                }
                nameCur.skipWs();
                if (!nameCur.match(":"))
                {
                    assignError(err, lineNo, 1, "expected ':' in value", rest);
                    return false;
                }
                String after = String(nameCur.data + nameCur.pos, nameCur.length - nameCur.pos).trim();
                size_t eq = after.find('=');
                if (eq == String::npos)
                {
                    assignError(err, lineNo, 1, "expected '=' in value", after);
                    return false;
                }
                String schemaName = after.substr(0, eq).trim();
                String tail = after.substr(eq + 1).trim();
                RoseSchema* schema = lib.getSchema(schemaName);
                if (schema == nullptr)
                {
                    assignError(err, lineNo, 1, "unknown schema in value", schemaName);
                    return false;
                }
                Cursor cur;
                cur.data = tail.cstr();
                cur.length = tail.length();
                RoseValue* value = nullptr;
                if (!parseValueLiteral(lib, schema, cur, value, err, lineNo))
                {
                    return false;
                }
                cur.skipWs();
                if (cur.pos < cur.length)
                {
                    assignError(err, lineNo, 1, "trailing data in value", tail);
                    return false;
                }
                lib.set(rootName, value);
                return true;
            }

            bool formatValue(RoseLibrary& lib, RoseValue* value, String& out);

            bool formatStruct(RoseLibrary& lib, RoseValue* value, RoseSchema* schema, String& out)
            {
                out.append("{");
                u32_t count = schema->getMemberCount();
                for (u32_t i = 0; i < count; ++i)
                {
                    RoseSchema::Member* member = schema->getMember(i);
                    if (member == nullptr)
                    {
                        continue;
                    }
                    if (i > 0)
                    {
                        out.append(", ");
                    }
                    out.append(member->name);
                    out.append(": ");
                    const String& fieldName = member->name;
                    RoseValue* field = lib.get(value, fieldName);
                    String part;
                    if (!formatValue(lib, field, part))
                    {
                        return false;
                    }
                    out.append(part);
                }
                out.append("}");
                return true;
            }

            bool formatList(RoseLibrary& lib, RoseValue* value, RoseSchema* schema, String& out)
            {
                out.append("[");
                u32_t n = lib.count(value);
                RoseSchema* element = schema->getElementSchema();
                for (u32_t i = 0; i < n; ++i)
                {
                    if (i > 0)
                    {
                        out.append(", ");
                    }
                    RoseValue* item = lib.get(value, i);
                    String part;
                    if (!formatValue(lib, item, part))
                    {
                        return false;
                    }
                    out.append(part);
                }
                out.append("]");
                return true;
            }

            String escapeQuoted(const String& s)
            {
                String out = "\"";
                for (size_t i = 0; i < s.length(); ++i)
                {
                    char c = s.at(i);
                    if (c == '"') out.append("\\\"");
                    else if (c == '\\') out.append("\\\\");
                    else if (c == '\n') out.append("\\n");
                    else if (c == '\t') out.append("\\t");
                    else if (c == '\r') out.append("\\r");
                    else out.append(c);
                }
                out.append("\"");
                return out;
            }

            String formatRootName(const String& name)
            {
                if (isValidId(name))
                {
                    return name;
                }
                return escapeQuoted(name);
            }

            bool formatValue(RoseLibrary& lib, RoseValue* value, String& out)
            {
                if (value == nullptr || value->schema == nullptr)
                {
                    out = "null";
                    return true;
                }
                RoseSchema* schema = value->schema;
                if (schema->is(RoseSchemaKind::None))
                {
                    out = "null";
                    return true;
                }
                if (schema->is(RoseSchemaKind::Int))
                {
                    i64_t v = 0;
                    if (!lib.get(value, v))
                    {
                        return false;
                    }
                    out = String::valueToString(v);
                    return true;
                }
                if (schema->is(RoseSchemaKind::Float))
                {
                    f64_t v = 0;
                    if (!lib.get(value, v))
                    {
                        return false;
                    }
                    out = String::valueToString(v);
                    return true;
                }
                if (schema->is(RoseSchemaKind::Bool))
                {
                    bool v = false;
                    if (!lib.get(value, v))
                    {
                        return false;
                    }
                    out = v ? "true" : "false";
                    return true;
                }
                if (schema->is(RoseSchemaKind::String))
                {
                    String v;
                    if (!lib.get(value, v))
                    {
                        return false;
                    }
                    out = escapeQuoted(v);
                    return true;
                }
                if (schema->is(RoseSchemaKind::Options))
                {
                    String v;
                    if (!lib.get(value, v))
                    {
                        return false;
                    }
                    out = v;
                    return true;
                }
                if (schema->is(RoseSchemaKind::List))
                {
                    return formatList(lib, value, schema, out);
                }
                if (schema->is(RoseSchemaKind::Struct))
                {
                    return formatStruct(lib, value, schema, out);
                }
                return false;
            }

            bool formatSchemaLine(RoseLibrary& lib, u32_t index, String& line)
            {
                RoseSchema* schema = lib.getSchema(index);
                if (schema == nullptr)
                {
                    return false;
                }
                String name = schema->name();
                RoseSchemaKind type = schema->kind();
                line = String::format("schema %s: %s", *name, *RoseSchema::transferKindToToken(type));
                if (type == RoseSchemaKind::List)
                {
                    RoseSchema* el = schema->getElementSchema();
                    if (el == nullptr)
                    {
                        return false;
                    }
                    line.append(String::format(" { %s }", *el->name()));
                }
                else if (type == RoseSchemaKind::Struct)
                {
                    line.append(" {");
                    u32_t n = schema->getMemberCount();
                    for (u32_t i = 0; i < n; ++i)
                    {
                        RoseSchema::Member* m = schema->getMember(i);
                        if (m == nullptr)
                        {
                            continue;
                        }
                        if (i > 0)
                        {
                            line.append(", ");
                        }
                        line.append(String::format(" %s: %s", *m->name, *m->schema->name()));
                    }
                    line.append(" }");
                }
                else if (type == RoseSchemaKind::Options)
                {
                    line.append(" {");
                    u32_t n = schema->getOptionCount();
                    for (u32_t i = 0; i < n; ++i)
                    {
                        RoseSchema::Option* opt = schema->getOption(i);
                        if (opt == nullptr)
                        {
                            continue;
                        }
                        if (i > 0)
                        {
                            line.append(", ");
                        }
                        line.append(String::format(" %s: %s", *opt->name, *hexFromColor(opt->color)));
                    }
                    line.append(" }");
                }
                return true;
            }

            void sortSchemaIndices(RoseLibrary& lib, std::vector<u32_t>& indices)
            {
                indices.clear();
                u32_t count = lib.getSchemaCount();
                for (u32_t i = 0; i < count; ++i)
                {
                    indices.push_back(i);
                }
                std::sort(indices.begin(), indices.end(), [&lib](u32_t a, u32_t b) {
                    RoseSchema* sa = lib.getSchema(a);
                    RoseSchema* sb = lib.getSchema(b);
                    if (sa == nullptr || sb == nullptr)
                    {
                        return a < b;
                    }
                    const int kindA = static_cast<int>(sa->kind());
                    const int kindB = static_cast<int>(sb->kind());
                    if (kindA != kindB)
                    {
                        return kindA < kindB;
                    }
                    return sa->name() < sb->name();
                });
            }
        } // namespace

    void RoseSourceParser::setError(i32_t line, i32_t column, const String& message, const String& nearText)
    {
        mError.line = line;
        mError.column = column;
        mError.message = message;
        mError.nearText = nearText;
    }

    bool RoseSourceParser::parse(RoseLibrary& library, const String& text)
    {
        mError = RoseSourceError{};
        library.clear();

        StringVector rawLines = text.split("\n");
        std::vector<String> lines;
        for (size_t i = 0; i < rawLines.size(); ++i)
        {
            String line = stripComment(rawLines[i]).trim();
            if (!line.isEmpty())
            {
                lines.push_back(line);
            }
        }
        if (lines.empty())
        {
            setError(1, 1, "empty document", "");
            return false;
        }

        String header = lines[0];
        if (!header.startsWith("rose "))
        {
            setError(1, 1, "expected header", header);
            return false;
        }
        String hdrRest = header.substr(5).trim();
        StringVector hdrParts = hdrRest.split(" ");
        if (hdrParts.size() < 2)
        {
            setError(1, 1, "invalid header", header);
            return false;
        }
        String versionToken = hdrParts[0];
        if (versionToken != "1")
        {
            setError(1, 1, "unsupported rose text version", versionToken);
            return false;
        }
        String libName = hdrParts[1];
        for (size_t i = 2; i < hdrParts.size(); ++i)
        {
            libName = libName + " " + hdrParts[i];
        }
        library.setName(libName);

        size_t idx = 1;
        if (idx >= lines.size() || lines[idx] != "---")
        {
            setError((i32_t)idx + 1, 1, "expected ---", idx < lines.size() ? lines[idx] : String::empty);
            return false;
        }
        ++idx;

        std::vector<String> schemaLines;
        while (idx < lines.size() && lines[idx] != "---")
        {
            schemaLines.push_back(lines[idx]);
            ++idx;
        }
        if (idx >= lines.size() || lines[idx] != "---")
        {
            setError((i32_t)idx + 1, 1, "expected ---", String::empty);
            return false;
        }
        ++idx;

        for (size_t i = 0; i < schemaLines.size(); ++i)
        {
            if (!parseSchemaLine(library, schemaLines[i], mError, (i32_t)i + 2))
            {
                return false;
            }
        }

        for (size_t i = idx; i < lines.size(); ++i)
        {
            if (!parseValueLine(library, lines[i], mError, (i32_t)i + 1))
            {
                return false;
            }
        }
        return true;
    }

    bool RoseSourceParser::parse(RoseLibrary& library, TextStream& stream)
    {
        String text;
        String line;
        while (stream.readLine(line))
        {
            text.append(line);
            text.append('\n');
        }
        return parse(library, text);
    }

    bool RoseSourceGenerator::generate(const RoseLibrary& library, String& out)
    {
        out.clear();
        out.append(String::format("rose 1 %s\n", *library.name()));
        out.append("---\n");

        RoseLibrary& mutableLib = const_cast<RoseLibrary&>(library);
        std::vector<u32_t> schemaOrder;
        sortSchemaIndices(mutableLib, schemaOrder);
        for (u32_t index : schemaOrder)
        {
            String line;
            if (!formatSchemaLine(mutableLib, index, line))
            {
                return false;
            }
            out.append(line);
            out.append("\n");
        }
        out.append("---\n");

        std::vector<String> roots;
        library.getRootNames(roots);
        std::sort(roots.begin(), roots.end(), [&mutableLib](const String& a, const String& b) {
            auto typeRank = [&mutableLib](const String& name) {
                RoseValue* value = mutableLib.get(name);
                if (value == nullptr || value->schema == nullptr)
                {
                    return static_cast<int>(RoseSchemaKind::Options) + 1;
                }
                return static_cast<int>(value->schema->kind());
            };
            const int typeA = typeRank(a);
            const int typeB = typeRank(b);
            if (typeA != typeB)
            {
                return typeA < typeB;
            }
            return a < b;
        });

        RoseLibrary& lib = mutableLib;
        for (const String& rootName : roots)
        {
            RoseValue* value = lib.get(rootName);
            if (value == nullptr || value->schema == nullptr)
            {
                continue;
            }
            String literal;
            if (!formatValue(lib, value, literal))
            {
                return false;
            }
            out.append(String::format("value %s: %s = %s\n", *formatRootName(rootName), *value->schema->name(), *literal));
        }
        return true;
    }

    bool RoseSourceGenerator::generate(const RoseLibrary& library, TextStream& stream)
    {
        String out;
        if (!generate(library, out))
        {
            return false;
        }
        if (!stream.write(out))
        {
            return false;
        }
        return stream.write('\n');
    }
}