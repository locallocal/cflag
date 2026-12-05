<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-dark.svg">
    <img src="docs/images/logo-light.svg" alt="cflag" width="340">
  </picture>
</p>

# cflag

[简体中文](docs/README.zh-CN.md)

`cflag` is a C++11 header-only library for defining and parsing command-line
flags. Its template API supports every value-bearing C++11 fundamental type,
fixed-width integer aliases, and strings out of the box, while
`flag_traits<T>` makes custom flag types possible.

## Features

- Header-only: include `cflag.h`; no compiled library is required.
- Type-safe registration through `var<T>` and `varp<T>`.
- Built-in support for all character, signed integer, unsigned integer, and
  floating-point types, plus `bool`, `std::nullptr_t`, fixed-width integer
  aliases, and `std::string`.
- Conditional support for the C++20 `char8_t` type when compiling as C++20 or
  newer.
- Long flags, short flags, combined Boolean short flags, and positional
  arguments.
- Built-in `--flag-file` option that loads flags from JSON, YAML, or
  gflags-style files without extra dependencies.
- Strict value validation: malformed or partially parsed values are rejected.
- Extensible conversion through `flag_traits<T>`.
- C++11-compatible global state shared safely across translation units.
- Optional C++20 named module: `import cflag;`.

## Requirements

- A C++11-compatible compiler.
- CMake 3.10 or newer when using the provided CMake target.
- GoogleTest to build the test suite.
- `lcov` and `genhtml` to generate a coverage report.

## Quick start

```cpp
#include "cflag.h"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    bool daemon = false;
    int port = 0;
    float load_limit = 0.0f;
    std::string config;

    cflag::varp(&daemon, "daemon", "d", false, "run as a daemon.");
    cflag::varp(&port, "port", "p", 8080, "server port.");
    cflag::var(&load_limit, "load-limit", 0.75f, "maximum load.");
    cflag::varp(
            &config,
            "config",
            "c",
            "./config.conf",
            "configuration file.");

    cflag::parse(argc, argv);

    std::cout << "daemon: " << std::boolalpha << daemon << '\n'
              << "port: " << port << '\n'
              << "load limit: " << load_limit << '\n'
              << "config: " << config << '\n';
}
```

Compile it directly; only the include directory is needed:

```shell
c++ -std=c++11 -Iinclude example/example.cc -o example
```

Example invocations:

```shell
./example --port=9000 --daemon
./example --port 9000 --config ./server.conf
./example -dp9000 -c./server.conf
./example --port=9000 -- input.txt --literal-argument
```

`--help` and `-h` are built in:

```text
Usage: ./example [options]

 -c  --config[string]    configuration file.(./config.conf)
 -d  --daemon[bool]      run as a daemon.(false)
     --load-limit[float] maximum load.(0.750000)
 -p  --port[int]         server port.(8080)
```

## Flag syntax

| Form | Example | Notes |
| --- | --- | --- |
| Long Boolean | `--daemon` | Sets the value to `true`. |
| Long inline value | `--port=9000` | Supported by every registered type. |
| Long separate value | `--port 9000` | Used by non-Boolean flags. |
| Short Boolean | `-d` | Sets the value to `true`. |
| Combined short Booleans | `-dv` | Equivalent to `-d -v`. |
| Short inline value | `-p9000` | The remainder is the value. |
| Short separate value | `-p 9000` | Consumes the next argument. |
| End of flags | `--` | Every following argument is positional. |

Explicit Boolean values use the long inline form. Accepted true values are
`TRUE`, `True`, `T`, `true`, `t`, and `1`; accepted false values are `FALSE`,
`False`, `F`, `false`, `f`, and `0`.

A single `-` is treated as a positional argument. Parsed positional arguments
are available from `cflag::args()`.

Short names must contain exactly one character. `help` and `h` are reserved
for the built-in help flags, and `flag-file` is reserved for the built-in flag
file option. Duplicate names, unknown flags, missing values, and invalid values
are reported to standard error and terminate parsing with `EXIT_FAILURE`.

### Flag files

`--flag-file=<path>` (or `--flag-file <path>`) reads flags from a file. The
file is applied at the position where the option appears, so later
command-line arguments override values from the file, and a file may itself
contain `flag-file` to include another file (up to 16 levels deep). Relative
paths are resolved against the current working directory.

The format is chosen from the extension (`.json`, `.yaml`, `.yml`). Any other
extension is sniffed from the content: `{` selects JSON, a leading `-` selects
the gflags format, and everything else is YAML.

gflags format: one argument per line, using the same syntax as the command
line. Blank lines and lines starting with `#` are ignored; positional
arguments are not allowed.

```text
# server.flags
--port=9000
--daemon
-k0.5
```

JSON format: a single object whose members map long flag names to scalar
values. Strings, numbers, and Booleans are accepted; `null`, nested objects,
and arrays are rejected.

```json
{
  "port": 9000,
  "daemon": true,
  "config": "/etc/example.conf"
}
```

YAML format: a flat mapping of long flag names to scalar values. Comments,
document markers, plain, single-quoted, and double-quoted scalars are
supported. Plain scalars are taken literally, so `yes` is not a Boolean.
Nested mappings, lists, block scalars, anchors, and tags are rejected.

```yaml
port: 9000        # comments are allowed
daemon: true
config: "/etc/example.conf"
```

Flag files can also be loaded programmatically:

```cpp
cflag::parse_file("server.yaml");
cflag::parse_file("server.conf", cflag::flag_file_format::gflags);
```

The `example` directory contains one program per format, each loading a
bundled file with `parse_file` and printing the resulting values:

| Program | Flag file | Make target |
| --- | --- | --- |
| `example/flag_file_json.cc` | `example/flags.json` | `make example-json` |
| `example/flag_file_yaml.cc` | `example/flags.yaml` | `make example-yaml` |
| `example/flag_file_gflags.cc` | `example/flags.gflags` | `make example-gflags` |

Pass a different file as the first positional argument, for example
`./build/bin/flag_file_json ./server.json`.

## Integration

### Copy the header

Copy [`include/cflag.h`](include/cflag.h) into your include path and include it:

```cpp
#include "cflag.h"
```

### CMake

When the repository is available as a subdirectory:

```cmake
add_subdirectory(path/to/cflag)
target_link_libraries(your_target PRIVATE cflag::cflag)
```

`cflag::cflag` is an `INTERFACE` target. It adds the include directory and the
C++11 compile requirement but does not link a binary library. When `cflag` is
included as a subproject, the example is disabled by default.

Available CMake options:

| Option | Default | Purpose |
| --- | --- | --- |
| `CFLAG_BUILD_EXAMPLE` | On for top-level builds | Build the example program. |
| `CFLAG_BUILD_TESTS` | Off | Build the GoogleTest test suite. |
| `CFLAG_ENABLE_COVERAGE` | Off | Enable GCC/Clang coverage instrumentation. |
| `CFLAG_BUILD_MODULE` | Off | Build the C++20 named module target `cflag::module`. |

### C++20 module

[`modules/cflag.cppm`](modules/cflag.cppm) exports the public API as the named
module `cflag`. It wraps `cflag.h` instead of copying it, so the module and the
header name the same entities: translation units that `import cflag;` and ones
that `#include "cflag.h"` can be mixed in one program and share the same global
flag set.

Building it requires CMake 3.28 or newer, the Ninja or Visual Studio generator,
and a compiler with C++20 module support (GCC 14+, Clang 17+, MSVC 19.34+).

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

The module exports only the `cflag` namespace API, not the standard library:
include the standard headers you use (or `import std;`). Custom types are
registered the same way as with the header, by specializing
`cflag::flag_traits<T>`. See [`example/example_module.cc`](example/example_module.cc).

## API

### Register flags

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

`var` registers a long flag. `varp` also assigns a one-character short name.
The target receives the default value during registration and the parsed value
during `parse`.

The target pointer must remain valid until the flag set is reset or is no
longer used.

### Built-in types

| C++ type | Help label | Accepted value |
| --- | --- | --- |
| `bool` | `bool` | Documented Boolean spellings |
| `char`, `signed char`, `unsigned char` | Corresponding type name | Numeric code-unit value within the target type's range |
| `wchar_t`, `char16_t`, `char32_t` | Corresponding type name | Numeric code-unit value within the target type's range |
| `char8_t` (C++20) | `char8_t` | Numeric code-unit value within the target type's range |
| `short`, `int`, `long`, `long long` | Corresponding type name | Decimal value within the target type's signed range |
| Their unsigned variants | Corresponding type name | Decimal value from `0` through the target type's maximum |
| Fixed-width integer aliases from `<cstdint>` | Underlying or fixed-width type name | Decimal value within the exact target range |
| `float`, `double`, `long double` | Corresponding type name | A value fully accepted by `std::stof`, `std::stod`, or `std::stold` |
| `std::nullptr_t` | `nullptr` | The exact text `nullptr` |
| `std::string` | `string` | Any string, including an explicit empty value |

Character flags use numeric code-unit values; they do not decode a textual
character or UTF encoding. For example, `--letter=65` stores the value
represented by code unit 65 in a `char`.

Include `<cstdint>` when declaring fixed-width variables. Fixed-width types are
aliases of fundamental integer types, so C++ cannot always preserve the
spelling used at registration. The help label may therefore show either the
underlying type or a fixed-width name. Parsing always uses the target type's
`std::numeric_limits` bounds.

`void` is the only C++11 fundamental type that cannot be registered: C++ does
not permit an object or flag target of type `void`.

### Parse and inspect arguments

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

`parse` updates registered targets and replaces the stored positional
arguments. `parse_file` applies the flags stored in a file without touching
the positional arguments or the program name; see [Flag files](#flag-files)
for the accepted formats. `reset` removes every registration, positional
argument, and stored program name. Register flags again after calling it.

Registration and parsing mutate the flag set; perform them before sharing
results with worker threads.

### Custom types

Specialize `cflag::flag_traits<T>` to define a display name, default-value
formatting, parsing, and whether a flag supports an implicit value:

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

The type can then be registered normally:

```cpp
mode execution_mode = mode::safe;
cflag::var(
        &execution_mode,
        "mode",
        mode::safe,
        "execution mode.");
```

`parse` should only update its output parameter when conversion succeeds.
Return `false` to reject a value.

## Agent skill

[`skills/cflag`](skills/cflag) packages the integration steps, API reference,
flag file formats, and starter templates as a skill for coding agents such as
Claude Code. To let an agent use it in another project, copy or symlink the
directory into that project's skill folder:

```shell
cp -r path/to/cflag/skills/cflag <project>/.claude/skills/cflag
# or, for every project of the current user:
cp -r path/to/cflag/skills/cflag ~/.claude/skills/cflag
```

The agent then loads the skill whenever a task involves adding flags, wiring
cflag into CMake, or using flag files. `skills/cflag/SKILL.md` is the entry
point; `references/` and `templates/` hold the supporting material.

## Build and test

The helper script configures and builds the appropriate CMake targets:

```shell
./build.sh             # Release example
./build.sh --debug     # Debug example
./build.sh --test      # Build and run tests
./build.sh --cov       # Tests and HTML coverage report in cov/
./build.sh --module    # C++20 module and its example in build-module/
./build.sh --module-test # Tests, including the module tests, in build-module/
./build.sh --clean     # Remove build/, build-module/ and cov/
```

Without the helper script:

```shell
cmake -S . -B build -DCFLAG_BUILD_EXAMPLE=ON
cmake --build build
./build/bin/example --help
```

## License

Licensed under the [Apache License 2.0](LICENSE).
