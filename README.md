# clang-type-extractor

This project provides a LibTooling-based utility that extracts a fully qualified
type declaration from a translation unit together with every user-defined type
that appears within the original declaration (recursively). The resulting set of
definitions is rendered into a standalone header file so the selected type can
be shared without copying an entire source file.

The copies of the LLVM/Clang 18 documentation and headers included in this
workspace (`clang-18-docs` and `llvm-18-headers`) are only for quick reference.
The tool links against the toolchain headers that are already installed on your
system.

## Build

```bash
cmake -S . -B build
cmake --build build
```

`CMAKE_EXPORT_COMPILE_COMMANDS` is enabled automatically so the build directory
contains a `compile_commands.json`.

## Usage

The tool relies on the compile commands for the *target* source file (the file
that defines the type you want to extract). Create or reuse a
`compile_commands.json` for that translation unit (e.g., via CMake, Bear, or
your build system), then pass the source path(s) after `--`:

```bash
./build/clang-type-extractor \
  --type my::namespace::Widget \
  --output exported_widget.h \
  path/to/widget_impl.cpp --
```

- `--type` points to the fully qualified name of the type you need to export.
- `--output` is the header to write (`-` prints to stdout).
- `--strip-arg` removes matching compiler arguments from the compile commands
  before running the tool (specify multiple times for several tokens).
- `--list-types` switches the tool into discovery mode, printing every
  user-defined type declared in the provided source file(s) and any headers
  they include. In this mode `--type`/`--output` are not required.
- `--main-file-only` restricts both extraction and listing to declarations that
  originate in the main source file(s) (default: disabled).
- Any additional Clang arguments (defines, include paths, etc.) go after `--`,
  just like any other LibTooling based binary.
- `--verbose` prints detailed logs, including how the tool infers (or fails to
  infer) the target triple and how argument adjustments are applied.

The tool reads `compile_commands.json` to infer the target architecture (just
like `clangd`) and injects the discovered `-target` flag automatically when it
is missing. This keeps the generated header consistent with the target that was
used to compile the source file.

The generated header contains a `#pragma once` guard, metadata comments, the
selected declaration, and every dependent type that was defined inside the same
main source file. Types declared in headers or the standard library are not
duplicated; they remain as normal dependencies that the consumer has to provide.

Verbose diagnostics (`--verbose`) will tell you which declarations were skipped
because they do not originate in the main file.
