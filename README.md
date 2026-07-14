# DepScan

DepScan scans source trees for import/include dependencies, resolves them to files on disk, and reports the result as a **D2** dependency diagram or **JSON** data.

It is built for enforcing architectural boundaries: you declare which modules may depend on which others, and DepScan classifies every import as **allowed**, **forbidden**, or **unresolved**.

## Features

- **Multi-language** — C/C++ (`#include`) and TypeScript/JavaScript (`import` / `require`), with automatic project detection (`--lang auto`)
- **Glob-based scanning** — scan files, directories, or patterns (`*`, `**`, `?`); exclude paths and force-include exceptions
- **Import resolution** — `-I` include paths for C/C++; `tsconfig.json` path aliases and `package.json` exports for TS/JS
- **Allowed-import rules** — `-A from:to_1,to_2` marks imports outside the allowed targets as forbidden
- **Output transforms** — group files by path (`-g`), merge source/header pairs (`--group-source-header`), same-folder links (`--brother-links`)
- **D2 diagrams** — colored edges for allowed, forbidden, and unresolved dependencies; layout via `dagre`, `elk`, or `tala`

## Requirements

- **CMake** 3.14 or newer
- A **C++20** compiler (GCC, Clang, or MSVC)
- **g++** on `PATH` when scanning C/C++ projects (used to discover standard-library include paths)
- **[D2](https://d2lang.com/)** (optional) — to render `.d2` output to PNG/SVG

## Build

Configure once, then build:

```bash
cmake -S . -B build
cmake --build build
```

On Windows, `build.bat` rebuilds and copies `DepScan.exe` to the repo root:

```bat
build.bat
```

On Unix, use `build.sh` (copies `DepScan` to the repo root).

## Quick start

Scan the included sample project and write a dependency graph:

```bash
DepScan sample/src -I sample/include -o result/import.d2
```

Render the diagram (requires D2):

```bash
d2 result/import.d2 result/import.png
```

Run all sample variants and render every diagram:

```bat
exec_sample.bat
```

See [`sample/README.md`](sample/README.md) for a walkthrough of every option against the sample tree.

## Usage

```
DepScan [options] <scan_glob> [scan_glob ...]
```

Positional **scan globs** are files, directories, or glob patterns. Quote patterns so the shell does not expand them.

### Scan filters

| Option | Description |
| --- | --- |
| `-e <glob>`, `--exclude` | Exclude from scanning (repeatable) |
| `-e !<glob>` | Force-include even when under an exclude |

### Resolution

| Option | Description |
| --- | --- |
| `-i <path>`, `--include` | Add include path for resolution, like `-I` (repeatable) |
| `-a <from>:<to_1>,<to_2>`, `--allowed` | Declare that files matching `<from>` may only import files matching the `<to>` globs (repeatable) |

### Output

| Option | Description |
| --- | --- |
| `-o <file>`, `--output` | Write output to file; `.json` → JSON, anything else → D2 (repeatable) |
| `--json` | Use JSON on stdout (default stdout format is D2) |
| `--std` | Include standard-library / built-in module imports in output |
| `--d2-algo <algo>` | D2 layout engine: `dagre` (default), `elk`, or `tala` |
| `--exclude-unresolved` | Omit unresolved dependencies from output |

### Transforms

| Option | Description |
| --- | --- |
| `-g <glob>`, `--group` | Group files in output by glob (repeatable) |
| `--group-source-header` | Merge a source file with its companion header (e.g. `.cpp` + `.hpp`, `.tsx` + `.module.css`) |
| `--brother-links` | Draw links only between files in the same directory |

### Language

| Option | Description |
| --- | --- |
| `--lang <lang>` | `auto` (default), `cpp` / `c++`, or `ts` / `js` / `tsx` / `jsx` / `react` |

### Glob syntax

| Pattern | Matches |
| --- | --- |
| `?` | Any single character |
| `*` | Any characters within one path segment |
| `**` | Any characters across path segments |

### Help

```bash
DepScan -h
DepScan --help
```

## Examples

**Basic scan** — resolve headers via `-I`, exclude vendored folders:

```bash
DepScan sample -I sample/include -E sample/build -E sample/external -o graph.d2
```

**Allowed-import rules** — only `sample/src/app` and `sample/include` may be imported from `sample/src/main.cpp`:

```bash
DepScan sample/src -I sample/include \
  -A sample/src/main.cpp:sample/src/app,sample/include \
  -o allowed.d2
```

**Glob scan**:

```bash
DepScan 'sample/src/**/*.hpp' -I sample/include -o headers.d2
```

**JSON output**:

```bash
DepScan sample/src -I sample/include -o result/import.json
```

**Group by module, include std headers**:

```bash
DepScan sample/src sample/external -I sample/include -g sample/src -g sample/external --std -o std.d2
```

## Output

### D2 (default on stdout)

Dependency edges are rendered with a legend:

- **Allowed** — normal edges between resolved, permitted imports
- **Forbidden** — red edges; imports that violate an `-A` rule
- **Unresolved** — gray edges; imports that could not be resolved to a file

Forbidden nodes show a tooltip with the allowed target list for that source.

### JSON

Structured scan result with fields such as `detectedLanguage`, `groupPathList`, `referenceAllowedImportPathListList`, `forbiddenImportPathListList`, and `unresolvedImportPathListList`. Useful for CI checks or further processing.

## Language support

### C/C++ (`cpp`, `c++`)

- Scans `.c`, `.cpp`, `.h`, `.hpp`, `.cc`, `.cxx`, `.inl`, and related extensions
- Parses `#include "..."` and `#include <...>` (comments stripped)
- Resolves quoted includes relative to the importing file; angle-bracket includes against g++ system paths and `-i` paths
- Auto-detected when `CMakeLists.txt`, `main.cpp`, or a high ratio of C++ extensions is found

### TypeScript / JavaScript (`ts`, `js`, `tsx`, `jsx`, `react`)

- Scans `.ts`, `.tsx`, `.js`, `.jsx`, `.mts`, `.cts`, `.mjs`, `.cjs`
- Parses `import` and `require()` specifiers
- Resolves relative paths, `tsconfig.json` path aliases, `package.json` `exports`/`main`, and `node_modules`
- Treats Node built-ins (`fs`, `path`, `node:…`) and packages under `node_modules` as standard imports
- Auto-detected when `package.json`, `tsconfig.json`, or `node_modules` is present

## Project layout

```
src/                  Application source
  main.cpp            CLI entry point
  mainPipeline.cpp    Scan pipeline
  Config.cpp          Argument parsing
  languages/          Language plugins (C++, TypeScript)
  data/               Output model and serialization
  d2.mustache         D2 diagram template
sample/               Demo project exercising every option
result/               Example output from exec_sample.bat
include/              Third-party headers (Lyra, mstch, ctre, yyjson, …)
```

## License

MIT — see [LICENSE](LICENSE).
