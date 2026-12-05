# DepScan

## Description

DepScan scans a source tree for imports (`#include`, `import`, `require`), resolves them to files on disk, and writes a **[D2](https://d2lang.com/)** dependency diagram and/or **JSON**.

You can declare which modules may depend on which others. Every import is then classified as **allowed**, **forbidden**, or **unresolved**.

## Features

- **C/C++** and **TypeScript/JavaScript** — language is auto-detected (`--lang auto`)
- Scan files, directories, or globs (`*`, `**`, `?`); exclude paths and force-include exceptions (`-E !<glob>`)
- Resolve includes via `-I` (C/C++) and, for C++, per-file `-I` from a discovered `compile_commands.json`; resolve TS/JS via `tsconfig.json` aliases and `package.json` exports
- Allowed-import rules (`-A from:to_1,to_2`) mark everything else as forbidden
- Group files (`-g`), merge source/header pairs (`--group-source-header`), same-folder links (`--brother-links`)
- Colored D2 edges for allowed, forbidden, and unresolved dependencies

Planned work: [FEATURE_PLANNED.md](FEATURE_PLANNED.md).

## Examples

All examples use the `sample/` tree and write under `result/`. Flags are case-insensitive (`-E` is the same as `-e`). On Windows use `DepScan.exe`.

Render a `.d2` file with [D2](https://d2lang.com/):

```bash
d2 result/basic.d2 result/basic.png
```

Run every sample command and render every diagram:

```bat
exec_sample.bat
```

### Basic scan (D2 to file)

```bash
DepScan sample -o result/basic.d2
```

<details>
<summary>D2 output</summary>

```d2
classes: {
  forbidden: {
    style: {
      stroke: "red"
    }
  }
  unspecified: {
    style: {
      stroke: "orange"
      fill: "orange"
    }
  }
  unresolved: {
    style: {
      stroke: "gray"
      fill: "gray"
    }
  }
}
vars: {
  d2-legend: {
    a: { label: Specified }
    b: Unspecified { label: Unspecified; class: unspecified }
    c: Unresolved { label: Unresolved; class: unresolved }
    a -> b: Allowed
    a -> b: Forbidden { class: forbidden }
    a -> b: Unresolved { class: unresolved }
  }
  d2-config: {
    layout-engine: dagre
  }
}

# specified importer list:

# files:
sample.build."junk.cpp"
sample.external.keep."keep.cpp"
sample.external.keep."keep.hpp"
sample.external."skip.cpp"
sample.include."extra.hpp"
sample.src.app."app.cpp"
sample.src.app."app.hpp"
sample.src."legacy.c"
sample.src.lib."private.hpp"
sample.src.lib."public.hpp"
sample.src."main.cpp"

# allowed:
sample.external.keep."keep.cpp" -> sample.external.keep."keep.hpp"
sample.src.app."app.cpp" -> sample.src.app."app.hpp"
sample.src."legacy.c" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.lib."private.hpp"
sample.src."main.cpp" -> sample.src.lib."public.hpp"

# forbidden:

# unresolved:
sample.build."nothing.hpp".class: unresolved
sample.src."extra.hpp".class: unresolved
sample.src."nonexistent.h".class: unresolved
sample.build."junk.cpp" -> sample.build."nothing.hpp": {class: unresolved}
sample.src."main.cpp" -> sample.src."extra.hpp": {class: unresolved}
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details open>
<summary>Rendered image</summary>

![basic](result/basic.png)

</details>

### Exclude globs (`-E`)

```bash
DepScan sample -E sample/build -E sample/external -o result/exclude_build_external.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.include."extra.hpp"
sample.src.app."app.cpp"
sample.src.app."app.hpp"
sample.src."legacy.c"
sample.src.lib."private.hpp"
sample.src.lib."public.hpp"
sample.src."main.cpp"

# allowed:
sample.src.app."app.cpp" -> sample.src.app."app.hpp"
sample.src."legacy.c" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.lib."private.hpp"
sample.src."main.cpp" -> sample.src.lib."public.hpp"

# forbidden:

# unresolved:
sample.src."extra.hpp".class: unresolved
sample.src."nonexistent.h".class: unresolved
sample.src."main.cpp" -> sample.src."extra.hpp": {class: unresolved}
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details>
<summary>Rendered image</summary>

![exclude build and external](result/exclude_build_external.png)

</details>

### Exclude with keep (`-E !<glob>`)

```bash
DepScan sample -E sample/build -E sample/external -E !sample/external/keep -o result/exclude_build_external_keep.d2
```

<details>
<summary>Rendered image</summary>

![exclude with keep](result/exclude_build_external_keep.png)

</details>

### Include paths (`-I`)

`main.cpp` includes `"extra.hpp"`. With `-I sample/include` that resolves to `sample/include/extra.hpp` instead of staying unresolved.

```bash
DepScan sample/src -I sample/include -o result/import.d2
```

<details>
<summary>Rendered image</summary>

![include paths](result/import.png)

</details>

### Scan glob (`*`)

```bash
DepScan 'sample/src/*.cpp' -I sample/include -o result/import_glob_scan.d2
```

<details>
<summary>Rendered image</summary>

![import glob scan](result/import_glob_scan.png)

</details>

### Scan glob with recursion (`**`)

```bash
DepScan 'sample/src/**/*.hpp' -I sample/include -o result/import_glob_recursive_scan.d2
```

<details>
<summary>Rendered image</summary>

![import glob recursive scan](result/import_glob_recursive_scan.png)

</details>

### Allowed imports (`-A`, `--allowed`)

`main.cpp` may only import `sample/src/app` and `sample/include`. Includes of `sample/src/lib` become **forbidden**.

```bash
DepScan sample/src -I sample/include -A sample/src/main.cpp:sample/src/app,sample/include -A sample/src/legacy.c:sample/src/app -o result/allowed.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.src."legacy.c"
sample.src."main.cpp": main.cpp {tooltip: part of "sample/src/main.cpp", can include: "sample/src/app", "sample/include"}

# allowed:
sample.src."legacy.c" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.include."extra.hpp"
sample.src."main.cpp" -> sample.src.app."app.hpp"

# forbidden:
sample.src."main.cpp" -> sample.src.lib."private.hpp": {class: forbidden}
sample.src."main.cpp" -> sample.src.lib."public.hpp": {class: forbidden}

# unresolved:
sample.src."nonexistent.h".class: unresolved
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}

# unspecified importer list:

# files:
sample.src.app."app.cpp".class: unspecified
sample.src.app."app.hpp".class: unspecified
sample.src.lib."private.hpp".class: unspecified
sample.src.lib."public.hpp".class: unspecified

# resolved:
sample.src.app."app.cpp" -> sample.src.app."app.hpp"
```

</details>

<details open>
<summary>Rendered image</summary>

![allowed](result/allowed.png)

</details>

When at least one `-A` rule is set, files that are not a `<from>` in any rule are **unspecified**. To forbid all imports from a file, give it an empty target list (e.g. `-A sample/src/legacy.c:`).

Allowed rules can also be globs:

```bash
DepScan sample/src -A 'sample/src/*:sample/src/app' -I sample/include -o result/glob_allowed.d2
```

<details>
<summary>Rendered image</summary>

![glob allowed](result/glob_allowed.png)

</details>

### Grouping (`-g`, `--group`)

```bash
DepScan sample -E sample/build -E sample/src/nonexistent.h -I sample/include -g sample/include -g sample/external -g sample/src -o result/group.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.external
sample.include
sample.src

# allowed:
sample.src -> sample.include

# forbidden:

# unresolved:
```

</details>

<details>
<summary>Rendered image</summary>

![group](result/group.png)

</details>

Group by glob:

```bash
DepScan sample -E sample/build -E sample/src/nonexistent.h -I sample/include -g 'sample/**/*.hpp' -o result/glob_group.d2
```

<details>
<summary>Rendered image</summary>

![glob group](result/glob_group.png)

</details>

### Brother links (`--brother-links`)

Draw links only between files in the same directory.

```bash
DepScan sample/src -I sample/include --brother-links -o result/brother_links.d2
```

<details>
<summary>Rendered image</summary>

![brother links](result/brother_links.png)

</details>

### Group source with header (`--group-source-header`)

Merge a source file with its companion header (e.g. `app.cpp` + `app.hpp`).

```bash
DepScan sample/src -I sample/include --group-source-header -o result/group_source_header.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.src.app.app
sample.src.legacy
sample.src.lib.private
sample.src.lib.public
sample.src.main

# allowed:
sample.src.legacy -> sample.src.app.app
sample.src.main -> sample.src.app.app
sample.src.main -> sample.include.extra
sample.src.main -> sample.src.lib.private
sample.src.main -> sample.src.lib.public

# forbidden:

# unresolved:
sample.src."nonexistent.h".class: unresolved
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details>
<summary>Rendered image</summary>

![group source header](result/group_source_header.png)

</details>

Works well with `--brother-links`:

```bash
DepScan sample/src -I sample/include --group-source-header --brother-links -o result/group_source_header_brother_links.d2
```

<details>
<summary>Rendered image</summary>

![group source header with brother links](result/group_source_header_brother_links.png)

</details>

### Standard library in output (`--std`)

Without `--std`, resolved standard-library / built-in imports (`<iostream>`, `fs`, …) are omitted from the graph.

```bash
DepScan sample/src sample/external -I sample/include -g sample/src -g sample/external --std -o result/std.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.external
sample.src

# allowed:
sample.external -> cstdio
sample.src -> sample.include."extra.hpp"
sample.src -> iostream

# forbidden:

# unresolved:
sample.src."nonexistent.h".class: unresolved
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details>
<summary>Rendered image</summary>

![std](result/std.png)

</details>

### JSON output

A `.json` output path (or `--json` on stdout) writes structured data for CI or further processing.

```bash
DepScan sample/src -I sample/include -o result/import.json
```

<details>
<summary>JSON output</summary>

```json
{
  "detectedLanguage": "cpp",
  "algoD2": "dagre",
  "groupPathList": [
    "sample\\src\\app\\app.cpp",
    "sample\\src\\app\\app.hpp",
    "sample\\src\\legacy.c",
    "sample\\src\\lib\\private.hpp",
    "sample\\src\\lib\\public.hpp",
    "sample\\src\\main.cpp"
  ],
  "unspecifiedFileList": [],
  "unresolvedFileList": ["sample\\src\\nonexistent.h"],
  "referenceAllowedImportPathListList": [
    {
      "filePath": "sample\\src\\app\\app.cpp",
      "importPathList": ["sample\\src\\app\\app.hpp"]
    },
    {
      "filePath": "sample\\src\\legacy.c",
      "importPathList": ["sample\\src\\app\\app.hpp"]
    },
    {
      "filePath": "sample\\src\\main.cpp",
      "importPathList": [
        "sample\\src\\app\\app.hpp",
        "sample\\include\\extra.hpp",
        "sample\\src\\lib\\private.hpp",
        "sample\\src\\lib\\public.hpp"
      ]
    }
  ],
  "forbiddenImportPathListList": [],
  "unresolvedImportPathListList": [
    {
      "filePath": "sample\\src\\main.cpp",
      "importPathList": ["sample\\src\\nonexistent.h"]
    }
  ]
}
```

</details>

### Exclude unresolved path (bad practice)

Excluding a path that is only ever seen as unresolved hides the missing include from the graph.

```bash
DepScan sample -E sample/src/extra.hpp -o result/exclude_unresolved.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.build."junk.cpp"
sample.external.keep."keep.cpp"
sample.external.keep."keep.hpp"
sample.external."skip.cpp"
sample.include."extra.hpp"
sample.src.app."app.cpp"
sample.src.app."app.hpp"
sample.src."legacy.c"
sample.src.lib."private.hpp"
sample.src.lib."public.hpp"
sample.src."main.cpp"

# allowed:
sample.external.keep."keep.cpp" -> sample.external.keep."keep.hpp"
sample.src.app."app.cpp" -> sample.src.app."app.hpp"
sample.src."legacy.c" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.lib."private.hpp"
sample.src."main.cpp" -> sample.src.lib."public.hpp"

# forbidden:

# unresolved:
sample.build."nothing.hpp".class: unresolved
sample.src."nonexistent.h".class: unresolved
sample.build."junk.cpp" -> sample.build."nothing.hpp": {class: unresolved}
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details>
<summary>Rendered image</summary>

![exclude unresolved](result/exclude_unresolved.png)

</details>

### Exclude after resolve (good practice)

Resolve with `-I`, then exclude the resolved file so the edge is allowed and the file is hidden.

```bash
DepScan sample -I sample/include -E sample/include/extra.hpp -o result/exclude_import.d2
```

<details>
<summary>D2 output</summary>

```d2
# specified importer list:

# files:
sample.build."junk.cpp"
sample.external.keep."keep.cpp"
sample.external.keep."keep.hpp"
sample.external."skip.cpp"
sample.src.app."app.cpp"
sample.src.app."app.hpp"
sample.src."legacy.c"
sample.src.lib."private.hpp"
sample.src.lib."public.hpp"
sample.src."main.cpp"

# allowed:
sample.external.keep."keep.cpp" -> sample.external.keep."keep.hpp"
sample.src.app."app.cpp" -> sample.src.app."app.hpp"
sample.src."legacy.c" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.app."app.hpp"
sample.src."main.cpp" -> sample.src.lib."private.hpp"
sample.src."main.cpp" -> sample.src.lib."public.hpp"

# forbidden:

# unresolved:
sample.build."nothing.hpp".class: unresolved
sample.src."nonexistent.h".class: unresolved
sample.build."junk.cpp" -> sample.build."nothing.hpp": {class: unresolved}
sample.src."main.cpp" -> sample.src."nonexistent.h": {class: unresolved}
```

</details>

<details>
<summary>Rendered image</summary>

![exclude import](result/exclude_import.png)

</details>

### Group ignored for forbidden, unresolved, or unspecified

Forbidden, unresolved, and unspecified edges stay on the original file; they are not folded into a `-g` group node.

```bash
DepScan sample/src -g sample/src -I sample/include -A sample/src/main.cpp:sample/src -A sample/src/app:sample/src/app -A sample/src/lib:sample/src/lib -o result/ignored_group.d2
```

<details>
<summary>Rendered image</summary>

![ignored group](result/ignored_group.png)

</details>

### Omit unresolved from output (`--exclude-unresolved`)

```bash
DepScan sample/src -I sample/include --exclude-unresolved -o result/modules_exclude_unresolved.d2
```

<details>
<summary>Rendered image</summary>

![exclude unresolved from output](result/modules_exclude_unresolved.png)

</details>

## Usage

```
DepScan [options] <scan_glob> [scan_glob ...]
```

Quote glob patterns so the shell does not expand them (on Windows, always single-quote: `'sample/src/*'`).

**Scan globs**

| Option | Description |
| --- | --- |
| `-E <glob>`, `--exclude` | Skip this glob while scanning (repeatable) |
| `-E !<glob>` | Force-include even when under an exclude |

- **Scan globs** (positional): files, directories, or patterns to scan.
- **Exclude** (`-E`): paths under an excluded glob are not scanned. Use `-E !<glob>` to keep a nested path.

**Resolution**

| Option | Description |
| --- | --- |
| `-I <path>`, `--include` | Add an include / resolution path (repeatable) |
| `-A`, `--allowed <from>:<to_1>,<to_2>` | `<from>` may import the `<to>` globs (repeatable) |

- **Include paths** (`-I`): used to resolve `#include "..."` / `#include <...>` (and extra roots for other languages). Quoted C/C++ includes are also tried relative to the importing file.
- **compile_commands.json** (C++ only): searched beside the scan root, in `build/`, and in the parent. Each file uses the `-I` paths from its compile command before the global `-I` list. The output note is `<path> used` when that file is found.
- **Allowed** (`-A`): files matching `<from>` may only import files matching the `<to>` globs. Other resolved imports become forbidden.

**Output**

| Option | Description |
| --- | --- |
| `-o <file>`, `--output` | Write to file (repeatable). `.json` → JSON, anything else → D2 |
| `--json` | JSON on stdout (default stdout format is D2) |
| `--std` | Keep standard-library / built-in imports in the output |
| `--d2-algo <algo>` | D2 layout: `dagre` (default), `elk`, or `tala` |
| `--exclude-unresolved` | Omit unresolved dependencies from the output |

**Transforms**

| Option | Description |
| --- | --- |
| `-g`, `--group <glob>` | Fold matching files into one node (repeatable) |
| `--group-source-header` | Merge a source file with its companion header (e.g. `.cpp` + `.hpp`) |
| `--brother-links` | Draw links only between files in the same directory |

**Language**

| Option | Description |
| --- | --- |
| `--lang <lang>` | `auto` (default), `cpp` / `c++`, or `ts` / `js` / `tsx` / `jsx` / `react` |

**Glob syntax**

| Pattern | Matches |
| --- | --- |
| `?` | Any single character |
| `*` | Any characters within one path segment |
| `**` | Any characters across path segments |

**Help**

```bash
DepScan -h
DepScan --help
```

## Build

**Requirements**

- **CMake** 3.14 or newer
- A **C++26** compiler (GCC, Clang, or MSVC)
- **g++** on `PATH` when scanning C/C++ (used to discover standard-library include paths)
- **[D2](https://d2lang.com/)** (optional) — to render `.d2` to PNG/SVG

Configure once, then build:

```bash
cmake -S . -B build
cmake --build build
```

On Windows, `build.bat` rebuilds and copies `DepScan.exe` to the repo root:

```bat
build.bat
```

On Unix, `build.sh` does the same for `DepScan`.

## License

MIT License. See [LICENSE](LICENSE).
