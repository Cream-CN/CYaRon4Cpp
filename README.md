# CYaRon4Cpp

[CYaRon](https://github.com/luogu-dev/cyaron) 的 C++20 重写：把 Python 版的 OI 测试数据生成器做成一个头文件库，类名、方法名、位置参数顺序、输出格式都尽量与上游一一对应，方便在同一套数据生成脚本里改用 C++ 以获得更快的生成速度和更少的运行时依赖。

- 版本：0.2.1
- 语言标准：C++20（用到指定初始化器、`std::variant`、`requires`）
- 形态：header-only，`#include <cyaron/cyaron.hpp>` 即可
- 许可证：LGPL-3.0-or-later（见下文“许可证”一节）
- 规模：`include/cyaron` 下 24 个头文件，约 4800 行；95 个单元测试，5954 条断言
- 平台：Linux（GCC 11.4）与 Windows（MinGW-w64 GCC 16.2.0）实测通过，MSVC 未验证

## 与上游的关系

本仓库是 [luogu-dev/cyaron](https://github.com/luogu-dev/cyaron) 的**派生作品**，对照的是 commit `f32ebadc72a9d70f52650e811a67b10919c84401`（2026-03-21，`cyaron 0.6.x` 时期）。上游使用 **LGPL-3.0**（不是 MIT），因此本仓库同样以 LGPL-3.0-or-later 发布，`LICENSE` 文件是上游原文，未作改动。分发本库（包括以静态库/可执行文件形式链接）时请遵守 LGPL-3.0 的相应条款。

从 0.2.0 起，随机数引擎与 CPython 3.12 的 MT19937 逐位对齐：同一个整数种子或字符串种子在 Python 版和 C++ 版里产生完全相同的随机流，图、向量、字符串、多边形、区间查询等随机生成器输出逐字节一致（`String.random_regular` 的生成文本除外，原因见“行为差异”）。

0.2.1 是 Windows 平台修复版：`<windows.h>` 带来的 GDI 声明 `Polygon` 会与 `cyaron::Polygon` 冲突，`process.hpp` 现在在包含前定义 `NOGDI` / `WIN32_LEAN_AND_MEAN` / `NOMINMAX`；测试与 `examples/compare.cpp` 不再依赖 `cat`、`awk`、`tr`、`sleep` 等 POSIX 工具，Windows 下改用系统自带的 `findstr`、`ping`、`cmd /c`。功能与 0.2.0 相同。

移植过程中逐文件对照了上游的 `io.py`、`graph.py`、`math.py`、`query.py`、`compare.py`、`vector.py`、`polygon.py`、`string.py`、`sequence.py`、`merger.py`、`log.py`、`utils.py`、`consts.py` 与 `graders/`，并用一套双语言差分程序（`tools/conformance/`）校验输出。上游的若干 bug 与 Python 特有的语义在移植时被保留或修正，逐条列在“行为差异”一节，不做隐式处理。

## 快速开始

```cpp
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);                 // 识别 --randseed=...

    IO io({.file_prefix = "data", .data_id = 1});
    io.input_writeln(5);

    Graph tree = Graph::tree(5, 0.3, 0.3);
    io.input_writeln(tree.to_str());

    io.output_gen("./std");                   // 以输入文件为 stdin 跑标程，收集 stdout
}
```

编译（只需要头文件路径）：

```sh
g++ -std=c++20 -O2 -I include main.cpp -o main
```

等价的 Python 写法：

```python
from cyaron import *

process_args()
test_data = IO(file_prefix="data", data_id=1)
test_data.input_writeln(5)
tree = Graph.tree(5, 0.3, 0.3)
test_data.input_writeln(tree.to_str())
test_data.output_gen("./std")
```

## 安装与集成

三种方式，任选其一：

1. 把 `include/` 加进编译器的头文件搜索路径（`-I include`）。
2. CMake 子目录：

   ```cmake
   add_subdirectory(third_party/CYaRon4Cpp)
   target_link_libraries(your_target PRIVATE cyaron::cyaron)
   ```

3. 安装后 `find_package`：

   ```sh
   cmake -S . -B build && cmake --build build && cmake --install build --prefix /usr/local
   ```

   ```cmake
   find_package(CYaRon4Cpp 0.2 REQUIRED)
   target_link_libraries(your_target PRIVATE cyaron::cyaron)
   ```

CMake 选项：`CYARON_BUILD_TESTS`（默认 ON）、`CYARON_BUILD_EXAMPLES`（默认 ON）、`CYARON_BUILD_CONFORMANCE`（默认 ON）。

### Windows

MinGW-w64 与 MSVC 都不需要额外链接设置，但还是直接用命令行最简单：

```powershell
g++ -std=c++20 -O2 -I include main.cpp -o main.exe
```

两点与平台相关的注意事项：

- `process.hpp` 在包含 `<windows.h>` 之前定义了 `WIN32_LEAN_AND_MEAN`、`NOMINMAX`、`NOGDI`。`NOGDI` 是必需的：`<wingdi.h>` 里声明了 GDI 函数 `Polygon`，在 `using namespace cyaron;` 下会与 `cyaron::Polygon` 撞名。如果先把 `<windows.h>` 包含进来，这三个宏就失效了，请保证 cyaron 的头文件在前。
- `IO.output_gen()` 在 Windows 上总是经由 `cmd.exe /C` 执行，字符串形式和 `argv` 形式都一样（`argv` 会被拼接成一条命令行）。因此 `cmd` 的内建命令、管道、重定向都能用，但也意味着参数里的 `"`、`&`、`|`、`%` 会被 `cmd` 解析，和 POSIX 下 `sh -c` 的行为不完全等价。传真实可执行文件路径最省心。

Windows 下跑测试（`tests/` 里的 POSIX 命令已换成 `findstr`、`ping`）：

```powershell
g++ -std=c++20 -O2 -I include tests/main.cpp tests/test_*.cpp -o cyaron_tests.exe
.\cyaron_tests.exe
```

## 关键字参数怎么写

Python 的关键字参数在 C++ 里用 C++20 的指定初始化器表达：

```python
IO(file_prefix="heat", data_id=i, disable_output=True)
```
```cpp
IO({.file_prefix = "heat", .data_id = i, .disable_output = true})
```

**限制**：C++ 规定指定初始化器的书写顺序必须与结构体成员的声明顺序一致，且不能跳过后再回头写前面的成员。`IOOptions` 的成员顺序因此被排成 `file_prefix, data_id, input_file, output_file, input_suffix, output_suffix, disable_output, make_dirs`，让最常见的 `IO({.file_prefix=..., .data_id=...})` 能直接写出来。位置参数形式的构造函数保持 Python 的参数顺序：`IO(input_file, output_file, data_id, make_dirs)`。

这一限制对每个 `*Options` 结构都成立，表格里给出的字段顺序就是可以书写的顺序。

## API 对照

### 模块与头文件

| Python | C++ |
| --- | --- |
| `from cyaron import *` | `#include <cyaron/cyaron.hpp>` |
| `cyaron.io` | `<cyaron/io.hpp>` |
| `cyaron.graph` | `<cyaron/graph.hpp>` |
| `cyaron.vector` | `<cyaron/vector.hpp>` |
| `cyaron.string` | `<cyaron/string.hpp>` |
| `cyaron.sequence` | `<cyaron/sequence.hpp>` |
| `cyaron.polygon` | `<cyaron/polygon.hpp>` |
| `cyaron.query` | `<cyaron/query.hpp>` |
| `cyaron.merger` | `<cyaron/merger.hpp>` |
| `cyaron.math` | `<cyaron/math.hpp>` |
| `cyaron.compare` | `<cyaron/compare.hpp>` |
| `cyaron.graders` | `<cyaron/graders.hpp>` |
| `cyaron.log` | `<cyaron/log.hpp>`（命名空间 `cyaron::log`） |
| `cyaron.utils` | `<cyaron/utils.hpp>` |
| `cyaron.consts` | `<cyaron/consts.hpp>` |

`consts` 里的名字原样保留：`PI`、`E`、`ALPHABET_SMALL`、`ALPHABET_CAPITAL`、`ALPHABET`、`NUMBERS`、`SENTENCE_SEPARATORS`、`SENTENCE_TERMINATORS`、`DEFAULT_GRADER`。

### IO

| Python | C++ |
| --- | --- |
| `IO()` | `IO()` |
| `IO("test.in")` | `IO({.input_file = "test.in"})` |
| `IO("test.in", "test.out")` | `IO("test.in", "test.out")` |
| `IO(file_prefix="heat", data_id=3)` | `IO({.file_prefix = "heat", .data_id = 3})` |
| `io.input_write(*args)` | `io.input_write(args...)` |
| `io.input_writeln(*args)` | `io.input_writeln(args...)` |
| `io.input_writeln(*args, separator=",")` | `io.input_writeln(args..., separator(","))` |
| `io.input_clear_content(pos)` | `io.input_clear_content(pos)` |
| `io.output_write/output_writeln/output_clear_content` | 同名 |
| `io.output_gen(cmd, time_limit=..., replace_EOL=...)` | `io.output_gen(cmd, {.time_limit = ..., .replace_EOL = ...})` |
| `io.output_gen(argv_list)` | `io.output_gen(std::vector<std::string>{...})` |
| 属性 `input_file`、`output_file`、`input_filename`、`output_filename` | 同名 |
| 上下文管理 `with IO(...) as io` | 析构函数关闭文件；也可显式 `io.close()` |

写文件的细节与上游一致：参数间默认用空格分隔，嵌套的 `std::vector`/`std::tuple`/`std::pair` 会被展平，字符串 `"\n"` 会换行并把分隔状态复位。C++ 里用 `nl` 表示一个显式换行标记，等价于写入字符串 `"\n"`。

### Graph / Edge / SwitchGraph / GraphMatrix

| Python | C++ |
| --- | --- |
| `Edge(u, v, w)` | `Edge(u, v, w)`，`w` 可以是 `int`、`double`、`std::string`、`std::vector<long long>` |
| `str(edge)` | `edge.to_str()` 或 `str(edge)` |
| `Edge.unweighted_edge(edge)` | `Edge::unweighted_edge(edge)` |
| `Graph(n, directed=False)` | `Graph(n, directed)`（构造函数是 `explicit`） |
| `graph.add_edge(u, v, weight=w)` | `graph.add_edge(u, v, w)` |
| `graph.iterate_edges()` | `graph.iterate_edges()`，返回 `std::vector<Edge>` |
| `graph.edge_count()` | `graph.edge_count()` |
| `graph.to_str(shuffle=False, output=str)` | `graph.to_str({.shuffle = true, .output = fn})` |
| `graph.to_matrix(default=-1, merge=...)` | `graph.to_matrix(default_value, merge)`，返回 `Graph::Matrix<T>` |
| `GraphMatrix(graph)[u][v]` | `matrix[u][v]` / `matrix(u, v)` |
| `Graph.chain(n, **kw)` | `Graph::chain(n, options)` |
| `Graph.flower(n, **kw)` | `Graph::flower(n, options)` |
| `Graph.tree(n, chain=0, flower=0, **kw)` | `Graph::tree(n, chain, flower, options)` |
| `Graph.binary_tree(n, left=0, right=0, **kw)` | `Graph::binary_tree(n, left, right, options)` |
| `Graph.graph(n, m, **kw)` | `Graph::graph(n, m, options)` |
| `Graph.DAG(n, m, **kw)` | `Graph::DAG(n, m, options)` |
| `Graph.UDAG(n, m, **kw)` | `Graph::UDAG(n, m, options)` |
| `Graph.connected(n, m, directed=False, **kw)` | `Graph::connected(n, m, directed, options)` |
| `Graph.hack_spfa(n, **kw)` | `Graph::hack_spfa(n, options)` |
| `Graph.from_degree_sequence(seq, n_iter=None, **kw)` | `Graph::from_degree_sequence(seq, n_iter, options)`，`seq` 为 `std::vector<int>`（无向）或 `std::vector<std::pair<int,int>>`（有向，元素是 `(入度, 出度)`） |
| `Graph.forest(n, tree_count, **kw)` | `Graph::forest(n, tree_count, options)` |
| `SwitchGraph(point_cnt, directed=True)` | `SwitchGraph()` / `SwitchGraph(edges, directed)` |
| `sg.insert(u, v)` / `sg.remove(u, v)` | 同名 |
| `sg.switch(**kw)` | `sg.switch_edges(self_loop, repeated_edges)`（`switch` 是 C++ 关键字） |
| `sg.get_edges()` / `sg.edge_count()` | 同名 |
| 把 `SwitchGraph` 手工转成 `Graph` 的循环 | `sg.to_graph(point_count)`（新增的便利函数，逻辑与上游循环一致） |

选项结构（字段顺序即书写顺序）：

- `TreeOptions`：`directed, weight_limit, weight_gen, father_gen`
- `BinaryTreeOptions`：`directed, weight_limit, weight_gen`
- `GraphOptions`：`directed, self_loop, repeated_edges, weight_limit, weight_gen, loop`
- `HackSpfaOptions`：`directed, extra_edge, weight_limit, weight_gen`
- `DegreeSequenceOptions`：`self_loop, repeated_edges, weight_limit, weight_gen, iter_limit`
- `ToStrOptions`：`shuffle, output`

`weight_limit` 可以是 `WeightLimit(5)`（等价 Python 的 `weight_limit=5`，即 `(1, 5)`）或 `WeightLimit(3, 8)`。`weight_gen` 的类型是 `std::function<Weight()>`。

### Vector / Range

| Python | C++ |
| --- | --- |
| `Vector.random(num=5, position_range=[(10,)], mode=0)` | `Vector::random(num, {Range(...)}, VectorRandomMode::unique)` |
| `Vector.random_unique_vector(...)` | `Vector::random_unique_vector(...)` |
| `Vector.random_repeatable_vector(...)` | `Vector::random_repeatable_vector(...)` |
| `Vector.random(..., mode=float)` | `Vector::random_float_vector(...)`（静态分派做不到，见“行为差异”） |
| `Vector.get_vector(dim, position_range, hashcode)` | `Vector::get_vector(dim, position_range, hashcode)` |
| `(10,)` / `10` 作为 range | `Range(10)` / `Range(3, 8)` |
| 返回 `List[List[int]]` | `std::vector<std::vector<long long>>`（`Vector::IntVector`） |
| 浮点模式返回 `List[List[float]]` | `std::vector<std::vector<double>>`（`Vector::FloatVector`） |

`Vector::random` 里一个裸整数 `x` 表示 `[0, x]`，与上游一致；`RangeQuery` 里则表示 `[1, x]`。

### String / Sequence / Polygon / RangeQuery / Merger

| Python | C++ |
| --- | --- |
| `String.random(length, charset=ALPHABET_SMALL)` | 同名 |
| `String.random((l, r), charset)` | `String::random({l, r}, charset)` |
| `String.random_sentence(word_count, **kw)` | `String::random_sentence(word_count, options)` |
| `String.random_paragraph(sentence_count, **kw)` | `String::random_paragraph(sentence_count, options)` |
| `String.random_regular(pattern, limit=10)` | 同名，接受 `std::string` 或 `std::vector<std::string>` |
| `Sequence(formula, initial_values=[...])` | `Sequence<T>(formula, {初始值})`，公式签名为 `T(int i, const Getter& f)` |
| `sequence.get(i)` / `get(l, r)` | 同名 |
| `Polygon(points)` | `Polygon(std::vector<Point>)` |
| `Polygon.convex_hull(n, fx=..., fy=...)` | `Polygon::convex_hull(n, options)` |
| `Polygon.simple_polygon(points)` | `Polygon::simple_polygon(points)` |
| `polygon.perimeter()` / `area()` / `to_str()` | 同名 |
| `RangeQuery.random(num=1, position_range=[(10,)], **kw)` | `RangeQuery::random(num, position_range, options)` |
| `query.result[i].l / .r / .w` | `item.l / item.r / item.w`（`std::vector<long long>`） |
| `query.to_str()` | 同名 |
| `Merger(*graphs)` | `Merger(graphs...)` 或 `Merger(std::vector<Graph>)` |
| `merger.add_edge((i, u), (j, v), weight=w)` | `merger.add_edge({i, u}, {j, v}, w)` |
| `merger.to_str(...)` / `merger.G` | 同名 |
| `Merger.component(point_count, edge_count, component_count=(2, 2))` | `Merger::component(point_count, edge_count, {.component_count = {1, 3}})` |

`SentenceOptions`：`word_length_range, first_letter_uppercase, charset, word_separators, sentence_terminators`
`ParagraphOptions`：`word_count_range, first_letter_uppercase, termination_percentage, sentence_joiners, sentence_separators, sentence_terminators, word_length_range, charset, word_separators`
`ConvexHullOptions`：`fx, fy, strict`（`fx`/`fy` 为 `std::function<double(double)>`）
`RangeQueryOptions`：`mode, weight_generator, big_query, index`
`MergerComponentOptions`：`component_count, directed, self_loop, repeated_edges, weight_limit, weight_gen`

`Merger.component(point_count, edge_count, ...)` 的 `point_count` 是**每个连通块**的点数，总点数是 `component_count * point_count`，与上游文档一致。

### 随机数、工具函数、日志

| Python | C++ |
| --- | --- |
| `randint(a, b)` / `randrange(...)` / `random()` / `uniform(a, b)` | 同名 |
| `choice(seq)` / `shuffle(list)` / `sample(pop, k)` | 同名（就地修改 `std::vector`） |
| `random.getrandbits(k)` | `getrandbits(k) -> std::uint64_t`（`0 <= k <= 64`） |
| `random.choices(population, weights=..., k=k)` | `choices(population, weights, k) -> std::vector<T>` |
| `ati([0, 7, 50, 1e4])` | `ati({0, 7, 50, 1e4})` |
| `strtolines(s)` | 同名 |
| `escape_path(p)` | 同名（POSIX 下与 `shlex.quote` 逐字节一致） |
| `process_args()` | `process_args(argc, argv)` 或 `process_args(std::vector<std::string>)` |
| `os.makedirs(...)` 的包装 | `make_dirs(path)`（创建 `path` 的父目录） |
| `log.debug/info/print/warn/error(*args)` | `log::debug/info/print/warn/error(args...)` |
| `log.set_quiet/set_normal/set_verbose()` | `log::set_quiet/set_normal/set_verbose()` |
| `log.register_logfunc(name, func)` | `log::register_logfunc(std::function<void(Level, const std::string&)>)` |

`log.register_logfunc` 在 Python 里按名字注册各自的处理函数；C++ 版本简化为注册一个统一处理器，回调里带 `Level` 参数，能区分日志级别。传 `nullptr` 恢复默认行为。

`seed_rng(uint64_t)` 与 `seed_rng("字符串")` 对应 CPython 3.12 的 `random.seed(int)` / `random.seed(str)`：

- 整数种子先按小端拆成 32 位字数组（位宽决定字数，`0` 也走这条路，得到 `key = [0]`），再经 `init_by_array` 展开——与 `Modules/_randommodule.c` 的 `random_seed` 一致；小整数不会直接调用 `init_genrand`。
- 字符串种子按 version 2 规则计算 `int.from_bytes(s.encode("utf-8") + sha512(s.encode("utf-8")))`，再按同一规则拆字；SHA-512 在 `sha512.hpp` 里自带实现。
- `randint`、`randrange`、`random`、`uniform`、`choice`、`shuffle`、`sample`、`choices`、`getrandbits` 逐句移植自 CPython 3.12 的 `Lib/random.py`：`_randbelow` 的拒绝采样（取 `n.bit_length()` 位）、`shuffle` 从尾部开始的 Fisher-Yates、`sample` 的 pool/set 阈值（`21 + 4 ** ceil(log(k * 3, 4))`）、`choices` 的前缀和加 `bisect_right`。
- 内部引擎 `cyaron::MT19937` 公开了 `next_u32()`（对应 `genrand_uint32`）、`random()`、`getrandbits(k)`（GCC/Clang 下 0–128 位）、`randbelow(n)`、`seed_u64`、`seed_string`，可直接用于需要独立随机源的场合。
- 无参构造的全局引擎用 `std::random_device` 取 624 个字做 `init_by_array`，对应 CPython `random.seed()` 的 urandom 路径；这 624 个字本身来自操作系统熵，当然不会与 Python 某一次运行相同。

整数种子的可移植范围是 `0 <= seed < 2^64`。Python 的任意精度整数种子、负整数种子（`abs`）没有对应的 C++ 接口；命令行 `--randseed=...` 传的是字符串，不受此限。另外 `seed_rng(0)` 会与 `seed_rng(const char*)` 重载产生歧义，请写 `seed_rng(std::uint64_t{0})` 或使用字符串种子。

### math

上游 `cyaron.math` 里的函数全部保留同名：

`is_perm`、`is_palindromic`（`long long` 与 `std::string` 两个重载）、`is_pandigital`、`d`、`pal_list`、`sof_digits`、`fibonacci`、`pow_digits`、`sos_digits`、`is_prime`、`miller_rabin`、`factor`、`perm`、`binomial`、`catalan_number`、`prime_sieve`、`exgcd`、`mod_inverse`、`phi`、`miu`、`dec2base`、`n2words`、`anti_primes_up_to`。

返回值与 Python 的对应关系：

| Python | C++ |
| --- | --- |
| `fibonacci(n) -> int`（任意精度） | `fibonacci(n) -> Int128`，`n <= 184`；任意精度用新增的 `fibonacci_decimal(n) -> std::string` |
| `factor(n) -> List[Tuple[int, int]]` | `std::vector<std::pair<long long, int>>` |
| `exgcd(a, b) -> (u, v, g)` | `std::tuple<long long, long long, long long>`，顺序相同 |
| `n2words(num, join=True) -> str` / `join=False -> list` | `n2words(num, join=true) -> std::string` / `n2words_list(num) -> std::vector<std::string>` |
| `perm(n, s) -> str` | 同名 |
| `prime_sieve(n)` | `std::vector<long long>` |

`pow_mod`/`mul_mod`/`random_below` 也导出，供 `miller_rabin` 使用。

### Compare 与 grader

| Python | C++ |
| --- | --- |
| `Compare.output(*files, std=..., grader=...)` | `Compare::output({files...}, {.std = ..., .grader = ...})` |
| `Compare.program(*programs, input=..., std=..., std_program=..., grader=...)` | `Compare::program({Compare::Program("prog")}, {.input = &io, .std_program = ...})` |
| `Compare.Program(name, timeout)` | `Compare::Program("prog", timeout)` |
| `graders.noipstyle(content, std)` | `noipstyle(content, std)`，返回 `GraderResult{ok, message}` |
| `graders.fulltext(content, std)` | `fulltext(content, std)` |
| `CYaRonGraders.check(name)` / `.invoke(...)` | 同名；`add` / `remove` 用来登记自定义 grader |
| 异常 `Mismatch` / `HashMismatch` / `TextMismatch` / `CompareMismatch` | 同名异常类，继承关系与上游一致 |

`file` 参数在 C++ 里既可以传文件名（`std::string`），也可以传 `IO*`。

## 行为差异

以下是无法做到"逐字节、逐行为完全一致"的地方，全部显式列出。

1. **随机数实现已与 CPython 3.12 对齐，剩余边界如上节所列**：整数种子限 `uint64_t`（不支持负数和超过 64 位的任意精度整数），`getrandbits` 只导出 64 位版本，默认无参种子的熵源是 `std::random_device`。除此之外，同一个种子产生的 `random()`、`randint`、`randrange`、`choice`、`shuffle`、`sample`、`choices` 序列与 CPython 3.12.11 逐值相同：差分探针在 11 组字符串种子（含空串、中文、多块 SHA-512 长串）的 40 个输出块上逐字节核对，整数种子 0、1、42、2^32+7、2^63+12345 由单元测试按 CPython 期望值核对。
2. **`String.random_regular` 的生成文本不保证与上游相同，但全局随机流一致**。上游每次调用都新建 `xeger.Xeger()`，它内部是一个**未播种的私有 `Random()`**，因此 Python 版对同一全局种子连续调用两次会得到不同文本（同一进程内也不受 `random.seed` 控制）。C++ 版把正则展开放在全局引擎的一份快照上运行：全局流不消耗额外随机数（单字符串重载仍复刻 Python 把参数收进 1 元组后调用 `random.choice()` 的那次 `_randbelow(1)` 抽取），同时相同种子下输出可复现。正则语法覆盖字面量、`.`、字符类及区间/取反、`\d \w \s \D \W \S`、分组、分支和 `* + ? {n} {n,} {n,m}`；不支持的写法抛 `std::invalid_argument`。
3. **`String.random_paragraph` 的 `word_count_range` 参数在 C++ 可用**。上游把 `word_count_range` 放进 `kwargs` 后，又把它作为位置参数传给 `random_sentence`，Python 3.12 会抛 `TypeError: got multiple values for argument 'word_count_range'`；C++ 版按文档语义接受该字段。
4. **`SwitchGraph.switch()` 改名为 `switch_edges()`**。`switch` 是 C++ 关键字，无法作为成员函数名。
5. **`VectorRandomMode.float` 改名为 `VectorRandomMode::float_`**，原因同上。同时 `Vector.random(..., mode=float)` 在 Python 里返回浮点向量、在 C++ 里无法对返回类型做静态分派，因此 `Vector::random()` 只接受整数模式，浮点请用 `Vector::random_float_vector()`；把 `float_` 传给 `Vector::random()` 会抛出 `std::invalid_argument` 并提示改用前者。
6. **关键字参数顺序受限**。见“关键字参数怎么写”一节。Python 可以任意顺序、任意省略；C++ 指定初始化器必须按声明顺序，且不能重复指定同一成员。
7. **`fibonacci(n)` 的返回类型是 `__int128`**（MSVC 上退化为 `long long`）。`n > 184` 会溢出；需要任意精度时用 `fibonacci_decimal(n)`，它返回十进制字符串，代价是 O(n²) 的加法。
8. **`Merger.component` 的上游 bug 已修正**。上游实现里用了 Python 2 的 `xrange()`，在 Python 3 下必然抛 `NameError`。C++ 版按文档语义生成 `component_count` 个连通块，并在源码注释里标注了这一点；`component_count` 为单值 `x` 时仍像上游一样消耗一次 `randint(x, x)`。
9. **`SwitchGraph.edge_count()` 对无向图的统计口径被保留**。上游只统计 `u <= v` 的边，有向图下会漏计；C++ 忠实复刻这一行为，以保证 `Graph::from_degree_sequence` 里用 `edge_count()` 估算迭代次数时与 Python 得到同一个数量级。
10. **`Graph::hack_spfa` 的 `point_to_skip`** 在 Python 3 里是真除法（浮点），C++ 用 `double` 复刻，没有写成整数除法。
11. **`Graph::from_degree_sequence` 在边数为 1 时不崩溃**。上游会执行 `estimate / math.log(1)` 抛 `ZeroDivisionError`；C++ 在 `edge_count <= 1` 时跳过迭代，直接返回图。
12. **`String.random(length, charset=list)` 的怪行为被保留**：传列表时返回列表里的**一个元素**，而不是 `length` 个字符。上游 `examples/test_str.py` 依赖的正是这个行为。
13. **`Compare` 是顺序执行的**。上游默认 `max_workers=-1`（实际也是顺序），C++ 接受 `max_workers` 参数但忽略它，不会并行跑程序。
14. **`log` 的注册接口简化**，见上一节。
15. **Windows 子进程分支已在 MinGW-w64 上实测，MSVC 仍未验证**。`output_gen` 在 Windows 上走 `CreateProcessA` + 匿名管道 + `TerminateProcess`，超时能杀掉进程（`tests/test_io.cpp`、`tests/test_compare.cpp` 用 `ping -n 6` 覆盖这条路径）；POSIX 分支（fork/exec、`setpgid`、超时后 `kill(-pid, SIGKILL)`）在 Linux 上通过测试。由于 Windows 上所有命令都经 `cmd.exe /C` 执行，`argv` 形式并不等价于 `execvp`：参数会被 `cmd` 重新解析，含双引号的参数另有转义风险，这一点与上游 `subprocess` 的 `shell=False` 不同。
16. **`n2words(num, join=False)` 的返回值**变为独立的 `n2words_list(num)`，因为 C++ 函数不能按参数值改变返回类型。
17. **`Graph(int)` 构造函数是 `explicit`**，避免 `Graph g = some_bool;` 这种隐式转换悄悄构造出一张单点图。
18. **`Polygon::to_str` 的整数判定是启发式的**：坐标是整数值时按整数打印（对应 Python 里传 `int` 的常见写法），否则用 `repr(float)` 的格式。若上游传入的是浮点 `1.0`，Python 会打印 `1.0`，这里是 `1`。
19. **`Weight` 是 `std::variant<long long, double, std::string, std::vector<long long>>`**，不再是任意 Python 对象；`Edge::to_str` 用 `%d` 语义截断浮点权重，与上游一致。

## 输出格式保真

生成的数据文件要能直接喂给评测机，格式必须与 Python 版一致。为此专门实现了 Python `repr(float)` 的规则（`detail::py_repr_double`）：

- 取最短往返表示；
- 十进制指数落在 `[-4, 16)` 时用定点，否则用科学计数法；
- 整数值补 `.0`（`3.0` 而不是 `3`）；
- 指数至少两位（`1e-05`、`1e+16`）。

已核对：`0.5`、`1.0`、`3.14`、`-2.5`、`0.1 + 0.2 → 0.30000000000000004`、`1e-4 → 0.0001`、`1e-5 → 1e-05`、`1e-7 → 1e-07`、`1e15 → 1000000000000000.0`、`1e16 → 1e+16`、`1e20 → 1e+20`。

`Polygon::convex_hull` 里的 `sin`/`cos` 通过 `volatile` 函数指针逐个调用 libm（`detail::trig_sin` / `trig_cos`）。GCC 从 `-O1` 起会把同一角度的 `sin(x)` 和 `cos(x)` 合并成一次 glibc `sincos()` 调用，而 glibc 的 `sincos()` 偶尔与独立的 `sin()`/`cos()` 差 1 ULP；CPython 的 `math.sin`/`math.cos` 始终调用独立函数，不阻止合并就会让个别坐标的 `repr` 末位与 Python 不同。

## 测试与验证

### 单元测试

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

或者手工编译：

```sh
g++ -std=c++20 -O2 -I include tests/main.cpp tests/test_*.cpp -o cyaron_tests && ./cyaron_tests
```

95 个测试、5954 条断言，覆盖字符串化与浮点格式、`Writer` 的分隔符/换行状态、`IO` 的文件命名与 `output_gen`（含超时）、`Graph` 各工厂的结构不变量（边数、连通性、无自环、DAG 定向、度序列还原）、`SwitchGraph`、矩阵、`Vector`/`String`/`Sequence`/`Polygon`/`RangeQuery`/`Merger`、`math` 全部函数、grader 与 `Compare`，以及一组带 CPython 3.12.11 期望值的随机兼容测试（整数/字符串种子、`getrandbits`、`randint`/`randrange`、`shuffle`/`sample`/`choices`、各生成器调用后的流位置、`SwitchGraph.switch` 序列、`random_regular` 的流消耗与可复现性）。断言数在 Linux 与 Windows 上相同，两个平台上都是 0 失败。

### 双语言差分

`tools/conformance/` 下是一对探针程序：`conformance.py` 跑上游源码（`PYTHONPATH` 指向 cyaron 的 git HEAD），`conformance.cpp` 跑本库，两者打印同一批定值结果，直接 `diff`。

```sh
# Python 侧
PYTHONPATH=/path/to/cyaron python3 tools/conformance/conformance.py > py.txt

# C++ 侧
g++ -std=c++20 -O2 -I include tools/conformance/conformance.cpp -o conf && ./conf > cpp.txt

diff -u py.txt cpp.txt    # 当前 110 行逐字节一致
```

覆盖范围：`str()` 与浮点格式、`IO` 的拼接/分隔符/换行语义（写入临时文件后读回，把换行与空格转义后比对）、`Edge`/`Graph`/`SwitchGraph` 的字符串化与矩阵、`Polygon` 的周长与面积、`RangeQuery.to_str`、`math` 的一批定值（`pal_list`、`factor`、`anti_primes_up_to`、`fibonacci`、`is_*` 系列）、grader 的通过/失败信息（含 SHA-256 哈希与行列定位）。

随机路径由另一组探针逐字节比对：`random_probe.py` 与 `random_probe.cpp` 用同一个**字符串种子**（模拟 `--randseed=...`）调用 `Vector`、`String`、`Graph` 各工厂、`SwitchGraph`、`Polygon`、`RangeQuery`、`miller_rabin` 等 40 个输出块，`random_check.py` 自动编译 C++ 探针并在多组种子上比对：

```sh
python3 tools/conformance/random_check.py --cyaron /path/to/cyaron
```

默认种子包含空串、纯数字串、中英文混合串、`"a" * 128`（多块 SHA-512）和 20 个中文（多字节 UTF-8）等 11 组，另外手工验证过 1–300 字节 ASCII 与多字节字符串在 SHA-512 块边界（55/56/64/111/112/113/127/128/129 字节）上的种子。除 `regex.regular`、`regex.regular_list` 两行生成文本（上游 xeger 使用未播种的私有 `Random()`，本身不可复现；探针照常核对这两次调用之后的全局随机流）外，全部 40 个输出块逐字节相同。

`math.hpp` 里的 SHA-256 是自带的实现，不依赖 OpenSSL，`fulltext` grader 用它计算哈希。

## 示例

`examples/` 下是上游 `examples/` 的 C++ 对应版本，可直接编译运行（会生成 `.in`/`.out` 文件）：

| 文件 | 对应上游 | 内容 |
| --- | --- | --- |
| `simple_graph.cpp` | `test_simple_graph.py` | 带权无向图，`Graph::graph` + `shuffle` |
| `tree_shuffle.cpp` | `test2.py` | 随机树，自定义边格式化函数，原序与打乱各输出一次 |
| `hack_spfa.cpp` | `test3.py` | `Graph::hack_spfa`，权重是二元组 |
| `sequence.cpp` | `test_sequence.py` | 三种 `Sequence` 构造方式 |
| `string_paragraph.cpp` | `test_str.py` | 限定字符集的随机段落 |
| `polygon.cpp` | `test_polygon.py` | 凸包与简单多边形，周长/面积 |
| `vector_unique.cpp` | `test_unique_seq.py` | n 个互不相同的整数 |
| `input_only.cpp` | `test_inputonly.py` | 自定义分隔符，只写输入 |
| `bzoj2120.cpp` | `test_bzoj2120.py` | 带修改的区间查询数据 |
| `compare.cpp` | `test_compare.py` | 对拍：`Compare::program` + `std_program` |

## 性能

同一台机器（Linux，GCC 11.4，`-O2`）、同一份上游 git HEAD 源码，对比两个典型负载：

| 负载 | CYaRon4Cpp | cyaron (Python 3.12) |
| --- | --- | --- |
| 生成并写出 10^6 个随机整数 | 0.12 s | 2.0 s（含解释器启动） |
| `Graph.graph(10^5, 2*10^5)` 生成并输出 | 0.48 s | 1.7 s（含解释器启动） |

整数写出快一个数量级，主要来自 `to_chars` 与缓冲写；图生成仍有 `std::map`/`std::set` 的去重开销，差距在 3–4 倍。数字只说明量级，不代表任意负载。

## 目录结构

```
include/cyaron/     头文件，按上游模块一一对应
tests/              单元测试（自带极简断言框架）
examples/           上游示例的 C++ 版本
tools/conformance/  双语言差分探针
cmake/              CMake 包配置模板
```

## 许可证

LGPL-3.0-or-later。本仓库是 luogu-dev/cyaron 的派生作品，`LICENSE` 为上游原文。修改、分发、静态链接时请遵守 LGPL-3.0 的条款；如果只在内部使用、不对外分发二进制，则无需公开你的业务代码。