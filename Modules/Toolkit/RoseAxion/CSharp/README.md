# Eokas Rose Loader (C#)

Read-only Rose library loader for `.rose` (binary v5) and `.roset` (text DSL v1). Public API aligns with the C++ `RoseLibrary` read surface (PascalCase).

## Build

```bash
cd Modules/Toolkit/RoseAxion/CSharp
dotnet test
```

## Usage

```csharp
var lib = new RoseLibrary("demo");
if (!lib.Load("project.roset"))
    return;

if (lib.Get("Task_1") is { } task &&
    lib.Get(task, "title", out string title))
{
    // ...
}
```