# checkmate — Design Document

## Overview

**checkmate** is a C++20 automated code-style fixer that takes a student homework
directory, runs the course's local linting tools (Checkstyle for Java, `cs/cs.sh`
for C), parses the reported violations, then uses Tree-sitter CSTs to apply
structural fixes directly to the source files.

---

## End-to-End Pipeline

```
CLI Flags → Discover Source Files → Run Linter → Parse Linter Output
    → Group Diagnostics by File → For Each File:
        Parse CST (Tree-sitter) → Match Diagnostics to Fixer Rules
        → Collect Text Edits → Sort Edits by Descending Byte Offset
        → Apply Edits to Source Buffer → Write Back to Disk
    → Print Summary (detected / resolved / remaining)
```

### Phase 1: CLI & Configuration
- Parse `--lang <java|c>`, `--path <project_dir>`, `--in-place` / `--out-dir <dir>`.
- Validate the project directory exists and contains the expected structure.
- Locate linter tools relative to the project directory.

### Phase 2: Linter Execution
- **Java**: Run `java -jar <checkstyle.jar> -c <config.xml> -f xml <src_dir>` and
  capture stdout. The XML output provides file, line, column, message, and source
  (rule class name).
- **C**: Run `<project>/cs/cs.sh <src_dir>` and capture stdout. The terse output
  format is: `<file>:<line>: <SEVERITY>:<RULE_ID> <message>`.

### Phase 3: Output Parsing
- **Java (XML)**: Parse `<error line="N" column="M" message="..." source="..."/>`
  elements. Extract the rule ID from the `source` attribute's class name suffix
  (e.g., `WhitespaceAroundCheck` → `WhitespaceAround`).
- **C (terse text)**: Parse each line with regex:
  `^(.+):(\d+):\s*(ERROR|WARNING|CHECK):(\w+)\s+(.+)$`

Both parsers produce `std::vector<Diagnostic>`.

### Phase 4: CST Parsing & Fixing
- For each unique file with diagnostics, read the source and parse with Tree-sitter
  (using the appropriate language grammar).
- Group diagnostics by `(rule_id)`. For each diagnostic, look up a registered
  `Fixer` in the fixer registry.
- Each `Fixer::fix()` receives the diagnostic, the CST root node, and the source
  text. It returns a `std::vector<TextEdit>` (byte range replacements).
- All edits for a file are collected, deduplicated, checked for overlap, then
  sorted by **descending start byte offset** and applied sequentially to the source
  buffer. This preserves earlier byte offsets when later text is modified.

### Phase 5: File Writeback
- If `--in-place`: overwrite original files.
- If `--out-dir <dir>`: mirror the directory structure under `<dir>` and write
  modified files there, leaving originals untouched.
- Default behavior (neither flag): prompt user or use `--out-dir ./checkmate_out`.

### Phase 6: Summary
Print a table to stdout:
```
File                          Detected  Fixed  Remaining
src/main/java/users/User.java      12      9          3
src/main/java/main/App.java         5      5          0
TOTAL                               17     14          3
```

---

## Module Structure

```
include/
  core/
    diagnostic.hpp       — Diagnostic struct (file, line, col, rule_id, message)
    text_edit.hpp        — TextEdit struct (start_byte, end_byte, replacement)
    fixer.hpp            — Fixer interface + FixerRegistry
    linter.hpp           — Linter abstract interface
    pipeline.hpp         — Orchestrator: wire linting → fixing → writeback
  linters/
    checkstyle_linter.hpp — Java Checkstyle XML runner + parser
    checkpatch_linter.hpp — C cs.sh terse runner + parser
  fixers/
    java/                — Java-specific fixer implementations
    c/                   — C-specific fixer implementations
  util/
    process.hpp          — Subprocess execution (popen wrapper)
    tree_sitter.hpp      — RAII wrappers for TSParser, TSTree, TSNode

src/
    main.cpp             — CLI argument parsing, dispatch
    pipeline.cpp         — Pipeline implementation
    process.cpp          — Subprocess impl
    tree_sitter.cpp      — Tree-sitter RAII impl
    checkstyle_linter.cpp
    checkpatch_linter.cpp
    fixers/
      java/*.cpp         — One file per Java fixer or grouped by category
      c/*.cpp            — One file per C fixer or grouped by category
```

---

## Key Data Structures

### Diagnostic
```cpp
struct Diagnostic {
    std::string file_path;
    size_t line{0};           // 1-based
    std::optional<size_t> column;  // 1-based, optional
    std::string rule_id;      // e.g. "WhitespaceAround", "SPACING"
    std::string severity;     // "error", "warning", "check"
    std::string message;
};
```

### TextEdit
```cpp
struct TextEdit {
    uint32_t start_byte;
    uint32_t end_byte;        // exclusive
    std::string replacement;
};
```

Edits are applied in reverse byte order. Overlapping edits for the same byte range
are deduplicated; truly conflicting overlaps are dropped with a warning.

### Fixer Interface
```cpp
class Fixer {
public:
    virtual ~Fixer() = default;
    virtual std::string rule_id() const = 0;
    virtual std::vector<TextEdit> fix(
        const Diagnostic& diag,
        TSNode root,
        std::string_view source
    ) = 0;
};
```

### FixerRegistry
A `std::unordered_map<std::string, std::unique_ptr<Fixer>>` mapping rule IDs to
fixer instances. During startup, all fixers self-register.

---

## Fixer Implementations

### Java Fixers (Checkstyle rules)

| Rule ID | Fix Strategy |
|---------|-------------|
| `WhitespaceAround` | Find the token at (line, col), insert space before/after as needed |
| `WhitespaceAfter` | Insert space after comma/semicolon/typecast at reported position |
| `NoWhitespaceBefore` | Remove whitespace before the token at column |
| `NoWhitespaceAfter` | Remove whitespace after the token at column |
| `ParenPad` | Remove space inside parentheses |
| `OperatorWrap` | Move operator to end of previous line or start of current |
| `NeedBraces` | Wrap single-statement if/else/for/while body in `{ }` |
| `LeftCurly` | Move `{` to end of previous line (K&R style) |
| `RightCurly` | Move `}` to align with its matching block opener |
| `FileTabCharacter` | Replace tabs with 4 spaces |
| `RegexpSingleline` (trailing ws) | Trim trailing whitespace |
| `FinalParameters` | Insert `final` before parameter type in method/constructor |
| `RedundantImport` | Remove the duplicate import line |
| `UnusedImports` | Remove the unused import line |
| `AvoidStarImport` | Flag only (cannot auto-resolve without classpath) |
| `ArrayTypeStyle` | Move `[]` from after variable name to after type |
| `UpperEll` | Replace lowercase `l` suffix with `L` on long literals |
| `EmptyStatement` | Remove bare `;` statements |
| `MissingJavadocMethod` | Insert stub `/** */` above method |
| `NewlineAtEndOfFile` | Append `\n` if missing |
| `LineLength` | Flag only (cannot auto-wrap without semantic knowledge) |
| `GenericWhitespace` | Fix spacing around `<` `>` in generics |
| `MethodParamPad` | Remove space between method name and `(` |
| `EmptyForIteratorPad` | Remove space in empty for-loop iterator `for (;;)` |
| `TypecastParenPad` | Remove space inside typecast parens |
| `ModifierOrder` | Reorder modifiers to canonical order |
| `RedundantModifier` | Remove redundant modifier keywords |

### C Fixers (checkpatch rules)

| Rule ID | Fix Strategy |
|---------|-------------|
| `SPACING` | Insert/remove spaces around operators, after `if`/`for`/`while`, inside parens |
| `OPEN_BRACE` | Move `{` to same line as control statement, or next line for functions |
| `LEADING_SPACE` | Convert leading spaces to tabs |
| `TRAILING_WHITESPACE` | Trim trailing whitespace |
| `CODE_INDENT` | Convert leading spaces to tabs |
| `FUNCTION_WITHOUT_ARGS` | Replace `main()` → `main(void)` |
| `LONG_LINE_STRING` | Flag only (cannot auto-wrap strings safely) |

---

## Tree-sitter Integration

### RAII Wrappers
```cpp
struct ParserDeleter { void operator()(TSParser* p) { ts_parser_delete(p); } };
struct TreeDeleter   { void operator()(TSTree* t)   { ts_tree_delete(t); } };

using UniqueParser = std::unique_ptr<TSParser, ParserDeleter>;
using UniqueTree   = std::unique_ptr<TSTree, TreeDeleter>;
```

### Node Navigation for Fixes
Many fixers need to locate the CST node at a given (line, column):
```cpp
TSNode node_at(TSNode root, uint32_t row, uint32_t col) {
    TSPoint point{row, col};
    return ts_node_descendant_for_point_range(root, point, point);
}
```

For structural fixes (NeedBraces, LeftCurly), we walk up from the target node to
find the enclosing statement/block, then compute insertion points from sibling
and child node byte ranges.

---

## Build System (CMake)

- C++20 with `-std=c++20`.
- `CMAKE_EXPORT_COMPILE_COMMANDS=ON` for IDE integration.
- System-installed `tree-sitter` and `tree-sitter-c` via `pkg-config` / `find_library`.
- `tree-sitter-java` via `FetchContent` (not available as a system package), compiling
  `src/parser.c` into a static library.
- Single executable target: `checkmate`.

---

## Error-to-Node Mapping Strategy

1. Convert diagnostic (line, column) from 1-based to 0-based for Tree-sitter.
2. Use `ts_node_descendant_for_point_range()` to find the most specific node.
3. For rules that report only a line (no column), scan all nodes on that line.
4. Validate the found node type matches expectations for the rule (e.g., `SPACING`
   near an operator expects a binary_expression or similar node type).
5. If validation fails, skip the fix and log a warning.

---

## Edit Application Order

1. Collect all `TextEdit`s for a single file.
2. Sort by `start_byte` descending.
3. Check for overlaps: if edit A's range intersects edit B's range and they have
   different replacement text, drop the later-priority edit with a warning.
4. Apply edits sequentially to a `std::string` buffer. Since we go from end to
   start, earlier byte offsets remain valid.
5. Write the final buffer to disk.
