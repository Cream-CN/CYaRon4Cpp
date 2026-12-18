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

已验证：MinGW-w64 GCC 16.2.0 与 Clang 23.1.8（UCRT64/Windows）都能编译并运行只写 `import cyaron;` 的消费者程序，两边输出一致，随机序列与 CPython 3.13 对齐（seed 12345：`randint(1, 100)` 为 54、`random()` 为 0.732685、`randrange(0, 1000)` 为 839）。MSVC 未验证，手上没有 MSVC。头文件路径的单元测试在 Windows / Linux 上分别为 5954 / 5953 checks，全部通过。
