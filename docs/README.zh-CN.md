<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="images/logo-dark.svg">
    <img src="images/logo-light.svg" alt="cflag" width="340">
  </picture>
</p>

# cflag

[English](../README.md)

`cflag` 是一个基于 C++11 的 header-only 命令行参数库。它通过模板 API
原生支持所有能够保存值的 C++11 基础类型、固定宽度整数别名和字符串，也可以
通过 `flag_traits<T>` 扩展自定义参数类型。

## 特性

- 仅需包含 `cflag.h`，无需编译或链接二进制库。
- 使用 `var<T>` 和 `varp<T>` 进行类型安全的参数注册。
- 原生支持全部字符类型、有符号整数、无符号整数和浮点类型，以及 `bool`、
  `std::nullptr_t`、固定宽度整数别名和 `std::string`。
- 使用 C++20 或更高标准编译时，同时支持 C++20 的 `char8_t`。
- 支持长选项、短选项、布尔短选项组合及位置参数。
- 内置 `--flag-file` 选项，可从 JSON、YAML 或 gflags 风格的文件中读取参数，
  无需额外依赖。
- 严格校验参数值，拒绝非法值和仅部分转换成功的值。
- 通过 `flag_traits<T>` 扩展自定义类型。
- 兼容 C++11，并保证多个翻译单元共享同一份全局参数状态。
- 可选的 C++20 命名模块：`import cflag;`。

## 环境要求

- 支持 C++11 的编译器。
- 使用项目提供的 CMake target 时，需要 CMake 3.10 或更高版本。
- 构建测试需要 GoogleTest。
- 生成覆盖率报告需要 `lcov` 和 `genhtml`。

## 快速开始

```cpp
#include "cflag.h"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    bool daemon = false;
    int port = 0;
    float load_limit = 0.0f;
    std::string config;

    cflag::varp(&daemon, "daemon", "d", false, "以守护进程方式运行。");
    cflag::varp(&port, "port", "p", 8080, "服务端口。");
    cflag::var(&load_limit, "load-limit", 0.75f, "最大负载。");
    cflag::varp(
            &config,
            "config",
            "c",
            "./config.conf",
            "配置文件。");

    cflag::parse(argc, argv);

    std::cout << "daemon: " << std::boolalpha << daemon << '\n'
              << "port: " << port << '\n'
              << "load limit: " << load_limit << '\n'
              << "config: " << config << '\n';
}
```

直接编译时只需添加头文件目录：

```shell
c++ -std=c++11 -Iinclude example/example.cc -o example
```

调用示例：

```shell
./example --port=9000 --daemon
./example --port 9000 --config ./server.conf
./example -dp9000 -c./server.conf
./example --port=9000 -- input.txt --literal-argument
```

`--help` 和 `-h` 是内置选项：

```text
Usage: ./example [options]

 -c  --config[string]    配置文件。(./config.conf)
 -d  --daemon[bool]      以守护进程方式运行。(false)
     --load-limit[float] 最大负载。(0.750000)
 -p  --port[int]         服务端口。(8080)
```

## 参数语法

| 形式 | 示例 | 说明 |
| --- | --- | --- |
| 布尔长选项 | `--daemon` | 将值设置为 `true`。 |
| 长选项内联值 | `--port=9000` | 所有已注册类型均支持。 |
| 长选项分离值 | `--port 9000` | 用于非布尔选项。 |
| 布尔短选项 | `-d` | 将值设置为 `true`。 |
| 组合布尔短选项 | `-dv` | 等价于 `-d -v`。 |
| 短选项内联值 | `-p9000` | 剩余字符作为选项值。 |
| 短选项分离值 | `-p 9000` | 使用下一个参数作为选项值。 |
| 结束选项解析 | `--` | 后续参数全部作为位置参数。 |

显式设置布尔值时使用长选项内联形式。真值支持 `TRUE`、`True`、`T`、
`true`、`t` 和 `1`；假值支持 `FALSE`、`False`、`F`、`false`、`f`
和 `0`。

单独的 `-` 会被视为位置参数。解析得到的位置参数可通过
`cflag::args()` 获取。

短选项名称必须是单个字符。`help` 和 `h` 已被内置帮助选项保留，
`flag-file` 已被内置参数文件选项保留。出现重复名称、未知选项、缺少值或
非法值时，解析器会向标准错误输出信息，并以 `EXIT_FAILURE` 终止程序。

### 参数文件

`--flag-file=<路径>`（或 `--flag-file <路径>`）会从文件中读取参数。文件
在该选项出现的位置生效，因此命令行中位于其后的参数会覆盖文件中的值；
文件内也可以再写 `flag-file` 引入其他文件，最多嵌套 16 层。相对路径以
当前工作目录为基准。

格式根据扩展名判断（`.json`、`.yaml`、`.yml`）。其他扩展名按内容识别：
以 `{` 开头视为 JSON，以 `-` 开头视为 gflags 格式，其余视为 YAML。

gflags 格式：每行一个参数，语法与命令行一致。空行和以 `#` 开头的行会被
忽略，不允许出现位置参数。

```text
# server.flags
--port=9000
--daemon
-k0.5
```

JSON 格式：单个对象，键为长选项名，值为标量。支持字符串、数字和布尔值；
`null`、嵌套对象和数组会被拒绝。

```json
{
  "port": 9000,
  "daemon": true,
  "config": "/etc/example.conf"
}
```

YAML 格式：长选项名到标量值的扁平映射。支持注释、文档分隔符、普通标量、
单引号和双引号标量。普通标量按字面值处理，因此 `yes` 不会被当作布尔值。
嵌套映射、列表、块标量、锚点和标签会被拒绝。

```yaml
port: 9000        # 允许注释
daemon: true
config: "/etc/example.conf"
```

也可以在代码中直接加载参数文件：

```cpp
cflag::parse_file("server.yaml");
cflag::parse_file("server.conf", cflag::flag_file_format::gflags);
```

## 集成方式

### 直接复制头文件

将 [`include/cflag.h`](../include/cflag.h) 复制到项目的头文件搜索路径，
然后引用：

```cpp
#include "cflag.h"
```

### CMake

将仓库作为子目录使用：

```cmake
add_subdirectory(path/to/cflag)
target_link_libraries(your_target PRIVATE cflag::cflag)
```

`cflag::cflag` 是一个 `INTERFACE` target，只负责传递头文件目录和 C++11
编译要求，不会链接二进制库。作为子项目引入时，默认不会构建示例程序。

可用的 CMake 选项：

| 选项 | 默认值 | 用途 |
| --- | --- | --- |
| `CFLAG_BUILD_EXAMPLE` | 顶层构建时开启 | 构建示例程序。 |
| `CFLAG_BUILD_TESTS` | 关闭 | 构建 GoogleTest 测试。 |
| `CFLAG_ENABLE_COVERAGE` | 关闭 | 启用 GCC/Clang 覆盖率插桩。 |
| `CFLAG_BUILD_MODULE` | 关闭 | 构建 C++20 命名模块 target `cflag::module`。 |

### C++20 模块

[`modules/cflag.cppm`](../modules/cflag.cppm) 以命名模块 `cflag` 导出公共
API。它包装 `cflag.h` 而不是复制一份实现，因此模块和头文件指向同一组实体：
同一个程序里可以混用 `import cflag;` 和 `#include "cflag.h"`，二者共享同一个
全局 flag set。

构建模块需要 CMake 3.28 及以上、Ninja 或 Visual Studio 生成器，以及支持
C++20 模块的编译器（GCC 14+、Clang 17+、MSVC 19.34+）。

```cmake
set(CFLAG_BUILD_MODULE ON)
add_subdirectory(path/to/cflag)
target_link_libraries(your_target PRIVATE cflag::module)
```

```cpp
#include <iostream>
#include <string>

import cflag;

int main(int argc, char *argv[]) {
    int port = 0;
    cflag::varp(&port, "port", "p", 8080, "server port.");
    cflag::parse(argc, argv);
    std::cout << "port: " << port << '\n';
}
```

模块只导出 `cflag` 命名空间的 API，不导出标准库：用到的标准头文件需要自行
包含（或使用 `import std;`）。自定义类型的注册方式与头文件相同，即特化
`cflag::flag_traits<T>`。完整示例见
[`example/example_module.cc`](../example/example_module.cc)。

## API

### 注册参数

```cpp
template <typename T>
void cflag::var(
        T *target,
        const std::string &name,
        const T &default_value,
        const std::string &usage);

template <typename T>
void cflag::varp(
        T *target,
        const std::string &name,
        const std::string &short_name,
        const T &default_value,
        const std::string &usage);
```

`var` 注册长选项，`varp` 额外注册一个单字符短选项。注册时会将默认值写入
目标变量，调用 `parse` 后会写入解析得到的值。

目标指针必须保持有效，直到参数集合被重置或不再使用。

### 内置类型

| C++ 类型 | 帮助信息标签 | 可接受的值 |
| --- | --- | --- |
| `bool` | `bool` | 文档列出的布尔值写法 |
| `char`、`signed char`、`unsigned char` | 对应的类型名 | 目标类型范围内的数值代码单元 |
| `wchar_t`、`char16_t`、`char32_t` | 对应的类型名 | 目标类型范围内的数值代码单元 |
| `char8_t`（C++20） | `char8_t` | 目标类型范围内的数值代码单元 |
| `short`、`int`、`long`、`long long` | 对应的类型名 | 目标类型有符号范围内的十进制整数 |
| 上述类型的无符号版本 | 对应的类型名 | 从 `0` 到目标类型最大值的十进制整数 |
| `<cstdint>` 中的固定宽度整数别名 | 底层类型名或固定宽度类型名 | 精确目标范围内的十进制整数 |
| `float`、`double`、`long double` | 对应的类型名 | 可被 `std::stof`、`std::stod` 或 `std::stold` 完整解析的值 |
| `std::nullptr_t` | `nullptr` | 严格匹配的文本 `nullptr` |
| `std::string` | `string` | 任意字符串，包括显式传入的空字符串 |

字符类型使用数值代码单元，不会把参数文本解码成字符或 UTF 编码。例如，
`--letter=65` 会把代码单元值 65 保存到 `char` 变量。

声明固定宽度整数变量时需要包含 `<cstdint>`。固定宽度类型是基础整数类型的
别名，因此 C++ 不一定能保留注册时使用的类型拼写；帮助信息可能显示底层类型
名，也可能显示固定宽度名称。解析范围始终以目标类型的
`std::numeric_limits` 为准。

`void` 是唯一无法注册的 C++11 基础类型：C++ 不允许创建 `void` 类型的对象，
因此也无法提供对应的参数目标变量。

### 解析和读取位置参数

```cpp
enum class cflag::flag_file_format { automatic, json, yaml, gflags };

void cflag::parse(int argc, char *argv[]);
void cflag::parse(const std::vector<std::string> &arguments);
void cflag::parse_file(
        const std::string &path,
        cflag::flag_file_format format = cflag::flag_file_format::automatic);
std::vector<std::string> &cflag::args();
void cflag::usage();
void cflag::reset();
```

`parse` 会更新已注册的目标变量，并替换上一次保存的位置参数。`parse_file`
只应用文件中的参数，不会改动位置参数和程序名称；支持的格式见
[参数文件](#参数文件)。`reset` 会清除所有注册项、位置参数和程序名称；
调用后需要重新注册参数。

注册和解析操作会修改参数集合，建议在启动工作线程前完成这些操作。

### 自定义类型

通过特化 `cflag::flag_traits<T>` 定义类型显示名称、默认值格式化、字符串
解析方式，以及该类型是否支持隐式值：

```cpp
enum class mode {
    safe,
    fast,
};

namespace cflag {

template <>
struct flag_traits<mode> {
    static const std::string &type_name() {
        static const std::string name = "mode";
        return name;
    }

    static std::string format(mode value) {
        return value == mode::safe ? "safe" : "fast";
    }

    static bool parse(const std::string &text, mode &value) {
        if (text == "safe") {
            value = mode::safe;
            return true;
        }
        if (text == "fast") {
            value = mode::fast;
            return true;
        }
        return false;
    }

    static bool has_implicit_value() {
        return false;
    }
};

} // namespace cflag
```

随后可以像内置类型一样注册：

```cpp
mode execution_mode = mode::safe;
cflag::var(
        &execution_mode,
        "mode",
        mode::safe,
        "运行模式。");
```

`parse` 只应在转换成功时修改输出参数；无法转换时返回 `false`。

## Agent skill

[`skills/cflag`](../skills/cflag) 把集成步骤、API 参考、参数文件格式和起步
模板打包成了供 Claude Code 等编码 agent 使用的 skill。要在其他项目中启用，
把该目录复制或软链接到对应项目的 skill 目录即可：

```shell
cp -r path/to/cflag/skills/cflag <project>/.claude/skills/cflag
# 或对当前用户的所有项目生效：
cp -r path/to/cflag/skills/cflag ~/.claude/skills/cflag
```

之后 agent 在处理添加参数、通过 CMake 接入 cflag 或使用参数文件等任务时会
自动加载该 skill。入口是 `skills/cflag/SKILL.md`，`references/` 和
`templates/` 存放配套材料。

## 构建和测试

辅助脚本会配置并构建对应的 CMake target：

```shell
./build.sh             # Release 示例
./build.sh --debug     # Debug 示例
./build.sh --test      # 构建并运行测试
./build.sh --cov       # 运行测试并在 cov/ 生成 HTML 覆盖率报告
./build.sh --module    # 在 build-module/ 构建 C++20 模块及其示例
./build.sh --module-test # 在 build-module/ 构建并运行测试（含模块测试）
./build.sh --clean     # 删除 build/、build-module/ 和 cov/
```

不使用辅助脚本时：

```shell
cmake -S . -B build -DCFLAG_BUILD_EXAMPLE=ON
cmake --build build
./build/bin/example --help
```

## 许可证

本项目使用 [Apache License 2.0](../LICENSE)。
