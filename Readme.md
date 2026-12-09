# Toolbox

General-purpose repository, intended as a submodule for others.

## Usage

These instructions assume that this repo has been submoduled as
`external/toolbox` inside the parent project.

- Add the repository root to the include path: `-Iexternal/toolbox`
- Compile the library: `$(MAKE) -C external/toolbox` (uses C++20 by default)
- Link with `-Lexternal/toolbox/lib -ltoolbox`
- Include headers with the folder prefix, e.g. `#include "toolbox/JSON.h"`.
- Everything is in the `toolbox` namespace (e.g. `toolbox::Json`),
  except for everything in `General.cpp/h` and the Linux / macOS stand-ins for
  Windows API functions (`GetTickCount`, etc.).

## Unit Tests and Examples

- To see usage examples, look at the [tests](tests) folder.
- To run all the tests, run `make test` from this repository root.
- To run a single test, run `make testXXX` instead,
  where `XXX` is the component under test.

## Library Source

All library source is in the [toolbox](toolbox) folder.

- **Calculator.cpp**
    - The engine used in [EngCalc].
- **DataTree.h**
    - The data model shared by `Json` and `Yaml`: a tree of null, boolean,
      string, number, object and array values.  Trees of different types can
      be assigned to one another, which converts between formats
      (e.g. `yaml = json`).
- **FileWrapper.cpp**
    - Abstraction for reading and writing files, as well as obtaining and
      modifying the various time-stamps.
- **General.cpp**
    - Provides OS-independence and includes often-used standard headers.
    - Defines `kiB` (2<sup>10</sup>) and `MiB` (2<sup>20</sup>) constants.
    - Defines macros for standard ANSI escape sequences related to changing the
      console text colour.
    - Defines `debug`, `info`, `warning` and `error` macros.  These are
      syntactically identical to `printf`, but automatically add colours
      and more information relating to the current file, line number and
      function name.  `debug` only prints when `DEBUG` is defined.
    - Defines an `assert(condition, ...)` macro that prints the failed
      condition, file, line and function name, and then executes the
      optional trailing statement (e.g. `assert(x > 0, return false)`).
- **JSON.cpp**
    - Abstraction for reading, manipulating and generating JSON strings.
      It supports parsing of [JSON5] strings, but stringifies to normal JSON.
- **UTF\_Converter.cpp**
    - Utility used to convert between UTF-8 (std::string),
      UTF-16 (std::u16string) and UTF-32 (std::u32string).
- **XML.cpp**
    - Abstraction for reading and writing XML files.
- **YAML.cpp**
    - Abstraction for reading, manipulating and generating YAML strings.
      It supports a subset of [YAML v1.2].

[EngCalc]: https://sourceforge.net/p/alwaysontopcalc/wiki
[left-leaning red-black tree]: https://www.cs.princeton.edu/~rs/talks/LLRB/LLRB.pdf
[JSON5]: https://json5.org/
[YAML v1.2]: https://yaml.org/spec/1.2

