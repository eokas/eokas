# Eokas 用户编程指南

本文档面向**编写与维护 Eokas 程序**的开发者，侧重工程结构、日常用法与标准库导览。语法与语义的**权威定义**见同目录下的 [eokas-lang-spec.md](./eokas-lang-spec.md)；若与本指南表述不一致，**以语言规范为准**。

## 1. Eokas 是什么

Eokas 是一种更现代的 C 语言：保留 C 的核心习惯（显式类型、模块边界、可与 native 代码链接），同时提供：

- 更清晰的命名与模块（`module` / `import` / `export`）
- 内置 `String` 与引用 `Ref<T>`（含 `make` 定长区）
- **契约**（`schema`）描述可调用能力，而非完整类继承
- 与 Cargo 类似的**包**与工具链（`eokas.pkg`、`eokas build` / `run`）

示例与演练工程位于 `Modules/Runtime/Elang/Projects/eokas.samples`；标准库位于 `Modules/Runtime/Elang/Library/`。

## 2. 工程与目录

每个 **包**（Package）在包根目录含有 `eokas.pkg`（JSON）。与 **逻辑模块**（`ModulePath`，如 `app.main`）是两回事：模块由源码中的 `module` 声明标识，包只登记本包提供哪些模块。

| 路径 | 用途 |
| ---- | ---- |
| `Source/` | 全部 `.eokas` 源码 |
| `Native/` | C/C++ 头文件与实现（互操作或混合包） |
| `Binary/<profile>/` | 构建产物（默认 `debug`） |
| `Tests/` | 可选集成测试源码 |
| `eokas.pkg` | 包元数据、依赖、`eokas.modules` / `native.modules` |
| `eokas.lock` | 依赖锁定（可执行包建议纳入版本控制） |

**可执行包**须在本包 `Source/` 内定义**恰好一个**标准入口（签名必须与规范一致）：

```eokas
module app.main {
    func main(val args: Ref<String>) -> I32 {
        return 0;
    }
};
```

`args` 为运行时构造的 `Ref<String>` 定长区，**不要**在 `main` 内写 `drop args;`；返回后由运行时释放。`args` 仅包含传给程序的参数，不含 `eokas run` 的 flag，也不含可执行文件路径。

### 2.1 最小 `eokas.pkg`（可执行）

```json
{
  "name": "my-app",
  "version": "0.1.0",
  "eokas": {
    "engine": "eokas@01",
    "modules": ["app.main"]
  },
  "dependencies": {
    "eokas.io": "^1.0.0"
  },
  "target": { "kind": "executable" }
}
```

`eokas.modules` 中的模块列表必须与 `Source/` 下全部 `.eokas` 里 `module` 声明的 `ModulePath` **集合完全一致**（可多文件、多 `module` 块合并同一模块；源文件名见语言规范「源文件与 native 主头文件命名」）。

### 2.2 常用工具链命令

| 命令 | 说明 |
| ---- | ---- |
| `eokas new <name>` | 创建新包骨架 |
| `eokas init` | 在当前目录初始化包 |
| `eokas build` | 解析依赖并构建，输出到 `Binary/<profile>/` |
| `eokas run [--release] [--] [参数...]` | 构建并运行可执行包 |
| `eokas add <dep>` / `eokas remove <dep>` | 管理依赖与锁文件 |
| `eokas clean` | 清理 `Binary/` 产物 |

在包根目录执行 `build` / `run`；`--release` 选用 `release` profile。

## 3. 源文件结构

**所有**顶层声明必须写在某个 `module` 块内，块以分号结束：

```eokas
module my.demo {
    import eokas.io.console;

    func greet(val name: String) -> void {
        writeLine("Hello, ".concat(name));
    }

    func main(val args: Ref<String>) -> I32 {
        greet("Eokas");
        return 0;
    }
};
```

- **不允许**模块外顶层声明；**不允许**嵌套 `module`。
- 默认导入：`import eokas.io.console;` 后直接使用 `writeLine(...)`，**不能**写 `eokas.io.console.writeLine`。
- 别名导入：`import myIo = eokas.io.console;` 后使用 `myIo.writeLine(...)`。

对外暴露 API 使用 `export`（须写出完整定义，函数不能只有签名）。详见语言规范「模块」。

## 4. 从 C 迁移时必记的差异

以下是最容易踩坑的点；细节以规范为准。

| 主题 | Eokas | 常见 C 习惯 |
| ---- | ----- | ----------- |
| 条件 | `if` / `while` / `for` 的条件**必须是** `Bool` | 整数当真假 — **不支持** |
| 移位 | **`\|<`** 左移、**`|>`** 右移；优先级**高于** `+` `-` | `<<` `>>`，优先级通常低于加减 |
| 动态序列 | `eokas.base.collections` 的 `List<T>`：`push` / `get` / `set`，用完后 `drop()` | 栈数组、`malloc` + `[]` |
| 类构造 | `Point { x = 1, y = 2 }` | `class Point p = {1,2}` |
| 字符串拼接 | `a.concat(b)` | `+` — **不支持**对 `String` |
| 堆内存 | 关键字 `make Type { }` / `make Type[count] { }` / `drop x;` 与 `at` / `get` / `set` 管理定长 `Ref<T>` 区 | `malloc` / `free` 无直接对应 |
| `void` | 仅出现在函数返回类型 `-> void` | 不能用于变量类型 |

命名约定：**类型名**大驼峰（`MyStruct`），**变量与函数**小驼峰（`myFunc`）。

## 5. 类型、变量与字面量

### 5.1 内置标量与常用类型

整数：`I8` … `I64`、`U8` … `U64`；浮点：`F32`、`F64`；`Bool`、`Char`、`String`。长度与 `String` 的字节索引均为 **`U64`**：`String.count()` / `String.at(index)`、`Ref.count()` / `Ref.at(index)`、`make Type[count]` 的 `count`。

`var` 可重新赋值；`val` 初始化后不可再赋（初始化式可以是运行时表达式，例如 `val x = n`）。对 `class` 实例，`val` 字段与不可变绑定上的 `var` 字段均不可在构造后再赋值。

```eokas
var n: I32 = 0;
val msg = "hello";
var hex = 0xFF;
var pi: F64 = 3.14;
var coarse: F32 = 2.5e2f;
var ch: Char = '中';
```

整数字面量默认 `I32`；无后缀浮点为 `F64`，带 `f`/`F` 为 `F32`。

### 5.2 类型相容（实用摘要）

- 同族整数/浮点允许**窄→宽**隐式升格（如 `I8` → `I32`），**无**隐式窄化。
- 写入**槽位**（变量初始化与赋值、形参、返回值、`Ref` 所指对象等）时，可插入一次 `To*` 转换（如 `var x: I32 = someU8`）。
- 目标槽为 `Ref<T>` 时，可用类型恰好为 `T` 的具名位置初始化，例如 `val x = 0; val ref: Ref<I32> = x;`。
- **表达式**里算术等只按同族升格，不会自动 `To*`；需要时显式 `.toI32()` 等。
- 不能把整数字面量直接赋给浮点槽位，也不能把浮点字面量用于整数槽位。

`ToI8` … `ToString` 契约名在模块根作用域可见，**无需** `import eokas.kernel`。

`I8`…`U64`、`String`、`Bool`、`Char` 遵循 `Equals` 与 `Compare`；`F32`/`F64` 遵循 `Compare`。这些类型可作对应约束的类型实参，并可调用 `.equals()` / `.compare()`。细则以语言规范为准。

### 5.3 引用 `Ref<T>`

`Ref<T>` 指向一个 `T`，也可以指向 `make Type[count] { }` 一次分配的定长元素区。存活期内长度不变；make 区由 `drop` 语句释放，离开作用域**不会**自动释放。未初始化的 `Ref<T>` 值为 **None**。需要变长线性表时使用 `eokas.base.collections` 的 `List<T>`。

```eokas
module demo.ref {
    func useRef() -> void {
        val h = make I64[3] { };
        h.at(0).set(42);
        val r: Ref<I64> = h.at(0);
        r.set(r.get() + 1);
        val v: I64 = h.at(0).get();
        drop h;

        val x = 0;
        val local: Ref<I32> = x;
        local.set(1);
    }
};
```

要点：

- 定长区用 `make Type { init-list }`（单元素，等价 `[1]`）或 `make Type[count] { init-list }` 创建、`drop x;` 释放；用 `count` / `at` 访问，长度与索引均为 **`U64`**。`count` 亦为 **`U64`** 相容表达式。按下标读写写成 `at(i).get()` / `at(i).set(v)`。`get()` / `set(v)` 读写当前所指的那一个元素。**没有** `push` / `pop`。
- `drop` 语句必须对每个 make 区恰好使用一次（**进程 `main` 的 `args` 除外**，由运行时释放）。不要对 `at` 得到的元素引用、局部绑定引用或 C 指针写 `drop`。
- `Ref<T>` 的 `valid()` 表示当前值是否**非 None**。
- `drop` 之后，所有指向该区的 make 起源别名以及由该区 `at` 得到的元素 `Ref` 都变为 None，`valid()` 为 `false`。
- 由 `at` 得到的 `Ref` 指向固定下标处的元素；元素不搬移，该引用在所属 make 区被 `drop` 前一直有效。
- `make Ref<U>[n] { }` 合法，元素初始为 None。
- `val x = 0; val ref: Ref<I32> = x;` 使 `ref` 指向 `x`；`ref.set` 会写回 `x`。

## 6. 控制流

```eokas
if (ok) {
    // ...
} else if (retry) {
    // ...
} else {
    // ...
}

for (var i: I32 = 0; i < 10; i = i + 1) {
    if (i == 5) {
        continue;
    }
    if (i == 8) {
        break;
    }
}

while (running) {
    // running 必须是 Bool
}

switch (code) {
    case 1:
        // ...
        break;
    default:
        break;
}
```

`switch` 判别式可为整数族、`Char`、`String` 或用户 `enum`；**禁止** C 式 fall-through。

注释：`//` 行注释；`/* */` 块注释（不嵌套）。

## 7. 函数

### 7.1 顶层函数

```eokas
func add(val x: I32, val y: I32) -> I32 {
    return x + y;
}

func log(val msg: String) -> void {
    // ...
    return;
}
```

- 不支持重载：同一模块内函数名唯一。
- 形参 `val` / `var` 只表示函数体内能否对形参名再赋值；实参一律按形参类型的值语义传入。要对调用方写出，使用 `Ref<T>`，例如：

```eokas
var n: I32 = 0;
val out: Ref<I32> = n;
readInto(out);  // 签名示例：func readInto(val dst: Ref<I32>) -> Bool
```

### 7.2 函数类型 `proc` 与函数值

```eokas
proc Predicate(val x: I32) -> Bool;

val isPos = func(val x: I32) -> Bool {
    return x > 0;
};

func apply(val pred: Predicate, val v: I32) -> Bool {
    return pred(v);
}
```

匿名函数体内可用 `self(...)` 递归。实例方法体内用 `this` 指当前类，用 `self(...)` 指当前方法可调用体。

### 7.3 泛型（入门）

```eokas
func identity<T>(val x: T) -> T {
    return x;
}

var a = identity<I32>(1);
var b = identity(2);   // 若能从实参唯一推断 T
```

类型定义亦可带形参，如 `class Box<T> { var v: T; }`，使用处写闭合形式 `Box<I32>`。

## 8. 类与枚举

### 8.1 类

```eokas
class Point {
    var x: I32 = 0;
    var y: I32 = 0;

    func translate(val dx: I32, val dy: I32) -> void {
        this.x = this.x + dx;
        this.y = this.y + dy;
    }
}

var p = Point { x = 10, y = 20 };
p.translate(1, -1);
```

字段可含**函数值**（类型由 `proc` 引入），调用时不注入 `this`。

### 8.2 枚举

```eokas
enum Status { Ok, Err, Pending }

var s: Status = Status.Ok;

switch (s) {
    case Status.Ok:
        break;
    case Status.Err:
        break;
    case Status.Pending:
        break;
}
```

## 9. 契约（`schema`）简介

契约声明**一组方法签名**，由 `class` 通过实例方法**遵循**（Satisfies）。契约类型可作为变量类型，运行时承载遵循该契约的某个 `class` 实例，静态类型仍是契约名。

```eokas
schema Drawable {
    func draw() -> void;
}

class Circle : Drawable {
    var r: F32 = 1.0f;
    func draw() -> void {
        // ...
    }
}

var d: Drawable = Circle { r = 2.0f };
d.draw();
// d.r   // 编译错误：经契约类型不能访问具体字段
```

实现契约方法时，签名必须与契约**完全一致**（不能用 `Circle` 替换契约参数里的 `Drawable`）。子契约 `schema C : B` 可扩展方法集，但**禁止精化**基契约已有方法。

泛型约束示例：`class Holder<T: Number>` 要求类型实参 `T` 为对 `Number` 成立 Satisfies 的**类**。多个契约以 `+` 连接，例如 `class OrderedBox<T: Equals<T> + Compare<T>>`；`class` / `schema` 的契约遵循子句同样写 `class Color : Add<Color> + Equals<Color>`。更多示例见 `eokas.samples.satisfies`。

## 10. 标准库导览

通过 `dependencies` 引用 Library 包后，在源码中 `import` 对应模块。以下为仓库内主要包（版本以各包 `eokas.pkg` 为准）。

### 10.1 `eokas.io`

| 模块 | 用途 |
| ---- | ---- |
| `eokas.io.console` | `write`、`writeLine`、`readLine`、`readKey` |
| `eokas.io.streams` | 契约 `Stream`、`SeekOrigin`、`streamReadFrom` 等 |
| `eokas.io.files` | `FileStream` 及文件读写 |
| `eokas.io.process` | 进程相关 API |

控制台示例：

```eokas
module app.hello {
    import eokas.io.console;

    func main(val args: Ref<String>) -> I32 {
        writeLine("Hello, Eokas");
        return 0;
    }
};
```

流契约使多种后端（文件、内存绑定等）共享同一套 `open` / `read` / `write` 表面；`FileStream` 实现 `Stream`。`size()` 与 `pos()` 为 **`U64`**；`read` 的字节数与 `write` 的返回值为 **`U64`**。`seek` 的 offset 为有符号 **`I64`**，以便 `SeekOrigin.Cur` / `End` 回退。

### 10.2 `eokas.math`

| 模块 | 用途 |
| ---- | ---- |
| `eokas.math` | 标量 `sin`/`cos`/`sqrt`、`lerp`、`clamp`、`PI` 等常量 |
| `eokas.math.vector` | `Vector2`、`Vector3`、`Vector4` |
| `eokas.math.matrix` | 矩阵类型与运算 |
| `eokas.math.quat` | 四元数 |
| `eokas.math.geometry` | 几何工具 |

默认导入 `eokas.math` 后可直接调用 `sqrt`、`min` 等；向量类型在 `eokas.math.vector` 中 `export`。

### 10.3 `eokas.base`

| 模块 | 用途 |
| ---- | ---- |
| `eokas.base.time` | 时间点、时间戳、格式化字符串 |
| `eokas.base.timer` | 高精度间隔计时（微秒）：`class Timer`（`open` 取得 native `TimerState*`、`close` 释放、`reset`、`elapse(resetAfterRead)`） |
| `eokas.base.color` | 颜色表示与转换 |
| `eokas.base.json` | JSON 相关 |
| `eokas.base.os` | 操作系统接口封装 |
| `eokas.base.collections` | 变长线性表 `List<T>`（含 `set` / `resize`）与键值表 `Map<K, V>`，内部用 `Ref` 定长区。`List` 与 `Map` 的 **`count()` / `capacity()`** 及 **`List` 的 `get` / `set` / `insert` / `remove` 下标** 均为 **`U64`**，与 `Ref` / `String` 长度与下标一致 |
| `eokas.base.hom` | HOM 相关数据结构。`jsonParse` / `homArray` / `homObject` 得到的根节点用完后调用 `drop()`；`get` / `getAt` 返回别名，不要单独 `drop` |

### 10.4 `eokas.crypto`

纯 Eokas 实现的摘要算法（与运行时 C++ `Base/Hash` 行为对齐）：

| 模块 | 用途 |
| ---- | ---- |
| `eokas.crypto.hash` | `MD5`、`SHA256` 及便捷函数 `md5`、`sha256`（小写十六进制字符串） |

```eokas
module app {
    import eokas.crypto.hash;
    import eokas.base.collections;

    func digestFileName(val name: String) -> String {
        return sha256(name);
    }

    func incrementalSha(val partA: List<U8>, val partB: List<U8>) -> String {
        var h = SHA256 { };
        h.reset();
        h.update(partA, 0, partA.count());
        h.update(partB, 0, partB.count());
        return h.finish();
    }
};
```

一次性计算可用 `SHA256 { }.compute(text)` 或 `computeBytes(bytes, offset, length)`；`length` 为 **`U64`**，`offset` 仍为 `I32`。与 C++ `eokas::SHA256` 相同，支持 `reset` / `update` / `finish` 流式输入。`MD5` / `SHA256` 用完后调用 `drop()` 释放内部缓冲。`md5()` / `sha256()` 已在内部释放。

### 10.5 `eokas.kernel`

- 使用关键字 `make Type[count] { init-list }` / `drop x;` 管理 make 起源的 `Ref<T>` 定长区（**无需** `import eokas.kernel`）。
- 运算符与转换契约（`Add`、`ToString` 等）由内核注入，见语言规范「标准库模块 `eokas.kernel`」。

### 10.6 `eokas.test`

单元测试（非 `eokas test` CLI 扫描；由你的 `main` 或测试可执行体调用）。`suite` 接收 `List<String>`（来自 `eokas.base.collections`）；`main` 的 `args` 是 `Ref<String>`，须先拷入 `List` 再调用，并在返回后 `drop()`：

```eokas
module my.tests {
    import eokas.kernel;
    import eokas.base.collections;
    import eokas.test;

    func main(val args: Ref<String>) -> I32 {
        var argv = List<String> { };
        var i: U64 = 0;
        while (i < args.count()) {
            argv.push(args.at(i).get());
            i = i + 1;
        }
        val rc = suite(argv, func() -> void {
            test("time.epoch", func() -> void {
                expect(1 + 1).toBe(2);
                assert(true, "must hold");
            });
            bench("time.spin", func(val n: U64) -> void {
                var i: U64 = 0;
                while (i < n) {
                    i = i + 1;
                }
            });
        });
        argv.drop();
        return rc;
    }
};
```

- `suite` 返回进程退出码：全部通过 `0`，有失败 `1`，过滤无匹配 `2`。
- `expect` / `assert` 失败时**不抛异常**；若须中止当前 `test`，使用 `if (!assert(cond, "msg")) { return; }`。
- 用例名写作点分全名（如 `lang.variables.varCanBeReassigned`）；`expect` / `assert` / `fail` / `skip` 仅在 `test(..., func() { ... })` 回调体内使用。
- `bench(name, func(n) { while (i < n) { … } })` 与 `test` 同 suite、同过滤；准备数据写在 `bench` 调用之前；`bench` 不影响退出码。

完整样例：`eokas.samples.test`。

**仓库内两层测试（`Test-Units` 与 `eokas.utests`）**

| 层 | 位置 | 作用 |
|----|------|------|
| 原生快测 | 仓库 `Test/Test-Units/`（C++） | 编译器白盒（`parse`/`sema` 失败、`codegen` 子串、`Scanner`、`Analyze` 等）、全仓库 native 子系统；Elang 片段目录 `Cases/Elang/Fixtures/eokas.utests/` 含 **compile-negative** 与 **codegen** 正向 manifest，由 `TestUtestsCatalog` 驱动，**不属于** `eokas.utests` 包源码。 |
| Eokas 集成测 | `Modules/Runtime/Elang/Projects/eokas.utests/` | 可执行体 `eokas.utests`，通过 `eokas.test` 做端到端 `test`/`expect`；`eokas.utests.lang.*` 覆盖语言正向语义（含 `lang.generics` 中与 Fixtures **sema** 正向片段对应的运行期回归）。 |

约定：**负例与 codegen 专用 snippet 仅保留在 Test-Units**；与 Fixtures `compile-positive/generics`（`phase: sema`）等价的用户可见语义，在 `eokas.utests` 中**双轨**维护（拷贝改写为 `test`，不删除 Test-Units 侧 snippet）。

### 10.7 `eokas.lang`

编译器前端相关（词法、语法、语义、C++ 代码生成）的 Eokas 实现，面向工具与编译器开发，一般应用可忽略。

## 11. C / C++ 互操作入门

在 `eokas.pkg` 中声明 `native.modules` 将头文件绑定到 `ModulePath`，即可在 Eokas 中 `import`：

```eokas
module eokas.samples.demo_c {
    import stdio;

    export func runDemoC() -> I32 {
        printf("Hello, Eokas C interop.\n");
        return 0;
    }
};
```

（`stdio` 模块由 `eokas.samples` 包的 `native.modules` 登记。）

要点：

- 互操作方向为 **Eokas 调用 native**；公开 API 应使用 `stdint` 定宽类型与 `extern "C"`（若需 C ABI）。
- `const char*` / `std::string` 等映射为 Eokas `String`；指针映射为 `Ref<T>`。
- 类型布局与 C 导入的 `class` 一致；不要假设 Eokas 用户 `class` 与 C 自动互通。

混合包可同时含 `eokas` 与 `native` 段，见 `eokas.samples` 的 `eokas.pkg`。

## 12. 元数据与注解（可选）

用 `meta` 定义注解字段，用 `@MetaName(...)` 标注 `class`、字段或实例方法（支持范围以语言规范为准）：

```eokas
meta VersionInfo {
    var major: I32 = 0;
    var minor: I32 = 0;
}

@VersionInfo(major=1, minor=0)
class ApiPoint {
    var x: I32 = 0;
}
```

运行期反射通过 `eokas.reflect`（须显式 `import`）查询已链接模块的反射数据。

## 13. 推荐学习路径

1. 阅读本指南第 2–4 节，在本地对 `eokas.samples` 执行 `eokas build` / `eokas run`。
2. 对照 [eokas-lang-spec.md](./eokas-lang-spec.md) 查阅不熟悉的语法。
3. 编写自己的小模块：先 `console` 输出，再接入 `eokas.math` 或 `eokas.io.files`。
4. 需要共享可调用能力时，用 `schema` + `class` 遵循，参考 `eokas.samples.satisfies`。
5. 需要链接既有 C/C++ 库时，为依赖包配置 `native.modules`，参考 `eokas.samples` 的 `demo_c` / `demo_cpp`。

## 14. 故障排查简表

| 现象 | 常见原因 |
| ---- | -------- |
| `if (n)` 编译失败 | 条件不是 `Bool`；改为 `if (n != 0)` 或对可转换类型使用比较 |
| 模块未找到 | `import` 的 `ModulePath` 不在依赖包的 `eokas.modules` / `native.modules` 中 |
| `eokas.modules` 校验失败 | 清单登记的模块与 `Source` 中 `module` 声明不一致 |
| 多个 `main` | 可执行包只能有一个标准签名 `func main(val args: Ref<String>) -> I32` |
| `Ref` / `make` 相关错误 | 未 `drop` make 区（`main` 的 `args` 除外）、对 None 调用 `count` / `get` / `set` / `at` / `drop`，使用了已删除的 `Heap` / `push` / `pop` / `[]` / `Array`，或把临时值写入 `Ref<T>` 槽；变长列表用 `eokas.base.collections` 的 `List<T>` |
| 契约方法不匹配 | 实例方法签名必须与 `schema` 声明**逐字相同**（参数类型为契约名本身） |

---

**文档版本**：与仓库内 `eokas@01` 工具链及 `eokas-lang-spec.md` 同步维护。提交语言或标准库变更时，请同时更新本指南相应章节。