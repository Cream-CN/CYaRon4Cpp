# CYaRon4Cpp

C++改版的CYaRon，由Deepseek生成。

为了让随机数对其Python，随机数使用了Python的Mt19937

**CYaRon** **Y**et **A**nother **R**andom **O**lympic-i**N**formatics test data generator

上游项目地址: [https://github.com/luogu-dev/cyaron](https://github.com/luogu-dev/cyaron)


[![](https://travis-ci.org/luogu-dev/cyaron.svg?branch=master)](https://travis-ci.org/luogu-dev/cyaron)

[上游仓库光荣榜](https://github.com/luogu-dev/cyaron/wiki/光荣榜)

## C++20 module

`include/cyaron.cppm` 是模块接口单元，模块名 `cyaron`：

```cpp
import cyaron;
```

模块只是 umbrella 头文件的封装：`cyaron/cyaron.hpp` 作为 legacy header unit 被导入并重新导出，命名空间、名字和签名与 `#include <cyaron/cyaron.hpp>` 一致。不支持模块的工具链仍按原来的头文件方式使用。

注意：

- 一个编译单元里二选一：`import cyaron;` 或 umbrella `#include`，不要混用。
- header unit 不导出预处理宏，`CYARON_VERSION*` 只能通过头文件得到。
- 各编译器对标准模块和 header unit 的支持程度还不一致；本文件只使用标准 C++20 模块语法和 `export import "header-name"` 这种被 MSVC `std.compat` 采用的头单元重导出写法，具体驱动参数以所用编译器文档为准。

构建时 header unit 必须先编出来，不能省：

```sh
# GCC 16.2：先把 umbrella 头编成 header unit，再编模块接口
g++ -std=c++20 -fmodules -Iinclude -x c++-header include/cyaron/cyaron.hpp -o cyaron_hu.o
g++ -std=c++20 -fmodules -Iinclude -x c++ -c include/cyaron.cppm -o cyaron.o

# Clang 23：header unit 用 -fmodule-header=user，会报 -Wexperimental-header-units
clang++ -std=c++20 -Iinclude -fmodule-header=user -x c++-header include/cyaron/cyaron.hpp -o cyaron.hpp.pcm
clang++ -std=c++20 -Iinclude --precompile include/cyaron.cppm -fmodule-file=cyaron.hpp.pcm -o cyaron.pcm
clang++ -std=c++20 -Iinclude -c cyaron.pcm -fmodule-file=cyaron.hpp.pcm -o cyaron.o
```

Clang 链接时要把模块对象一起链进去，否则报 `undefined reference to 'initializer for module cyaron'`。

已验证：MinGW-w64 GCC 16.2.0、Clang 23.1.8（UCRT64/Windows）、MSVC 19.52.37032（VS 2026 x64）都能编译并运行只写 `import cyaron;` 的消费者程序，三者输出逐字节相同，随机序列与 CPython 3.13 对齐（seed 12345：`randint(1, 100)` 为 54、`random()` 为 0.732685、`randrange(0, 1000)` 为 839）。头文件路径的单元测试：MinGW 为 5957 checks、MSVC 为 5956 checks，均 0 failures（差的一条是 128 位分支特有的断言）。

## MSVC

MSVC 的用法和另两家不一样，`/headerUnit` 的左侧必须是**编译器解析后的头文件绝对路径**，写 `import` 里那个相对路径会报 `C5058`+`C7612`：

```bat
:: 1. 先给 umbrella 头生成标头单元，产出 cyaron.hpp.ifc
cl /nologo /std:c++20 /EHsc /Iinclude /exportHeader /headerName:quote cyaron/cyaron.hpp

:: 2. 编模块接口，产出 cyaron.ifc 与 cyaron.obj
cl /nologo /std:c++20 /EHsc /Iinclude /interface /c /TP include\cyaron.cppm ^
   /headerUnit "%CD%\include\cyaron\cyaron.hpp=cyaron.hpp.ifc" /Fo:cyaron.obj

:: 3. 用模块：模块和它重导出的标头单元都要引用，最后链接 cyaron.obj
cl /nologo /std:c++20 /EHsc /Iinclude /Tp app.cpp /c ^
   /reference cyaron=cyaron.ifc ^
   /headerUnit "%CD%\include\cyaron\cyaron.hpp=cyaron.hpp.ifc" /Fo:app.obj
link /nologo app.obj cyaron.obj /OUT:app.exe
```

要点：

- `/TP` 必须加，否则 cl 不认识 `.cppm` 扩展名，会把它当目标文件直接忽略（`D9024`/`D9027`）。
- `/TP` 会把命令行上**所有**文件都按 C++ 源文件处理，所以 `.obj` 不能和 `/TP` 出现在同一条命令里；用 `/Tp <file>` 指定单个文件，或者像上面那样分编译、链接两步。
- 消费者也得再给一次 `/headerUnit`。MSVC 的模块 IFC 不内嵌被重导出的标头单元，只写 `/reference cyaron=cyaron.ifc` 会在 `import cyaron;` 处报 `C7612` 找不到 `"cyaron/cyaron.hpp"` 的标头单元。
- MSVC 没有 `__int128`：`Int128` 退化为 `long long`，`fibonacci()` 只在 F(92) 以内精确（无 `__int128` 时内部改用无符号 64 位中间量，F(92) 的倍增公式会经过 F(93)=12200160415121876738，无符号能放下，不会触发有符号溢出；F(93) 起回绕，实测为 -6246583658587674878），要精确值请用 `fibonacci_decimal()`；`str(__int128)` 重载在这种情况下不参与编译。库内其它 128 位用法（`random.hpp` 的 `RandomUInt`、`str.hpp` 的重载）都有 `__SIZEOF_INT128__` 守卫或 64 位等价写法。
- `/W4` 下会有一批 `C4996`（`fopen`/`fileno`/`tmpfile` 未加 `_CRT_SECURE_NO_WARNINGS`）的噪音，不是错误。

MSVC 侧同样验证过：整套单元测试、10 个示例、差分工具（110 行输出）全部编译运行通过。用 CMake 走这条路也可以，`cmake -G "Visual Studio 18 2026" -A x64` 配置后 12 个可执行目标（单元测试 + 10 个示例 + 差分工具）全部构建成功，`ctest -C Release` 1/1 通过（CMake 4.3.1）。

