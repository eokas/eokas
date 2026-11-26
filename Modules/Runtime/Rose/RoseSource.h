/*
Rose Text DSL v1 (rose 1 <-> ROSE binary v5)

Layout:
  rose VERSION libraryName
  ---
  schema*
  ---
  value*

Lexical:
  id        [A-Za-z_][A-Za-z0-9_]*
  quoted    "..."  escapes: \" \\ \n \t
  int       optional '-', decimal
  float     contains '.' or 'e'/'E'
  color     # + 8 hex (#RRGGBBAA)
  comment   # to end of line

EBNF:
  file          ::= header "---" newline schema_cmd* "---" newline value_cmd*
  header        ::= "rose" SP VERSION SP id newline
  schema_cmd    ::= "schema" SP ref ":" SP schema_type schema_suffix newline
  schema_suffix ::= e | "{" SP schema_body SP "}"
  schema_type   ::= "Int" | "Float" | "Bool" | "String" | "None"
                  | "List" | "Struct" | "Options"
  schema_body   ::= list_body | struct_body | options_body
  list_body     ::= ref
  struct_body   ::= member_list
  options_body  ::= option_list
  member_list   ::= member ( "," SP? member )*
  option_list   ::= option ( "," SP? option )*
  member        ::= id ":" SP ref
  option        ::= id ":" SP color
  ref           ::= id

  value_cmd     ::= "value" SP value_name ":" SP ref "=" SP value_literal newline
  value_name    ::= id
  value_literal ::= "null" | atom | struct_lit | list_lit
  atom          ::= int | float | "true" | "false" | quoted | id
  struct_lit    ::= "{" SP struct_val_fields SP "}"
  struct_val_fields ::= struct_val_field ( "," SP? struct_val_field )*
  struct_val_field  ::= id ":" SP value_literal
  list_lit      ::= "[" SP list_val_items? SP "]"
  list_val_items    ::= value_literal ( "," SP? value_literal )*

Schema rules:
  Int|Float|Bool|String|None  -> no { }
  List    -> { ElementRef }
  Struct  -> { member: Type, ... }
  Options -> { name: #color, ... }

Value typing (by bound schema):
  None -> null
  Int|Float|Bool -> literal|null
  String aliases -> quoted|null
  Options -> id|quoted|null (known option name)
  List -> [...] | null
  Struct -> { field: value, ... } | null

value name must be id (no quotes). Generator: schemas by kind (ascending)
then name; value roots by schema type (ascending) then name; struct fields in member order.

Full example:
rose 1 demo
---
schema Int: Int
schema Float: Float
schema Bool: Bool
schema String: String
schema Color: String
schema Status: Options { open: #6366f1ff, closed: #00000000 }
schema Task: Struct { title: String, state: Status }
schema InstanceNames: List { String }
schema TaskList: List { Task }
---
value instances: InstanceNames = ["Task_1", "Task_2"]
value Task_1: Task = { title: "Ship Rose Text", state: open }
value Task_2: Task = { title: "Review", state: closed }
value meta_notes: TaskList = [{ title: "nested", state: open }]
*/

#pragma once

#include "./Header.h"

namespace eokas
{
    class RoseLibrary;
    class TextStream;

    struct RoseSourceError
    {
        i32_t line = 0;
        i32_t column = 0;
        String message;
        String nearText;
    };

    class RoseSourceParser
    {
    public:
        const RoseSourceError& lastError() const { return mError; }

        bool parse(RoseLibrary& library, const String& text);
        bool parse(RoseLibrary& library, TextStream& stream);

    private:
        RoseSourceError mError;
        void setError(i32_t line, i32_t column, const String& message, const String& nearText);
    };

    class RoseSourceGenerator
    {
    public:
        bool generate(const RoseLibrary& library, String& out);
        bool generate(const RoseLibrary& library, TextStream& stream);
    };
}