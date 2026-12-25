# CDSA Course Toolkit

A compact C11 data structures and algorithms project with a full-screen
terminal application. It includes reusable C core modules, focused unit
tests, and a small event-driven TUI.

## Highlights

- Generic binary heap, dynamic vector, linked list, and bit utilities
- Huffman tree construction, encoding, decoding, and the `CDH1` file format
- Expression lexer, recursive-descent parser, postfix output, and solver
- Map model, `CDSA-MAP 1` text loader, and A* pathfinding
- Cross-platform terminal input, styled frame buffer, and three interactive
  workspaces

## Build

Requirements:

- CMake 4.0 or newer
- A C11 compiler

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

## Run

The application takes no command-line arguments and requires an interactive
terminal.

Linux/macOS:

```sh
./build/src/app/cdsa_course
```

Windows:

```powershell
.\build\src\app\Release\cdsa_course.exe
```

## Controls

| Input | Action |
| --- | --- |
| `1` / `2` / `3` | Open Expression, Huffman, or Map workspace |
| `Enter` | Submit the current input |
| `Left` / `Right` / `Home` / `End` | Move the input cursor |
| `Backspace` / `Delete` | Edit the current input |
| `Esc` | Clear input, or go back when input is empty |
| `q` | Quit from the main menu |
| `Ctrl+C` | Exit and restore the terminal |

The Huffman workspace compresses and decompresses files using the `CDH1`
container. The Map workspace loads a `CDSA-MAP 1` file and finds a path
between two place IDs. A sample map is available at
[`tests/data/sample.map`](tests/data/sample.map).

## Learning Map

The project is organized around small, explicit C modules. Good entry points:

| Topic | Where to read |
| --- | --- |
| Containers and utilities | [`heap.h`](src/core/include/heap.h), [`vector.h`](src/core/include/vector.h), [`list.h`](src/core/include/list.h), [`utils.h`](src/core/include/utils.h) |
| Huffman coding | [`huffman_tree.c`](src/core/huffman_tree.c), [`huffman_file.c`](src/core/huffman_file.c) |
| Expression pipeline | [`expr_lexer.c`](src/core/expr_lexer.c), [`expr_parser.c`](src/core/expr_parser.c), [`expr_solver.c`](src/core/expr_solver.c) |
| Maps and pathfinding | [`map_obj.c`](src/core/map_obj.c), [`map_file.c`](src/core/map_file.c), [`map_path.c`](src/core/map_path.c) |
| Terminal layer | [`term.h`](src/app/term.h), [`term.c`](src/app/term.c) |
| Application shell | [`app.c`](src/app/app.c), [`app_ui.c`](src/app/app_ui.c) |
| Workspace pages | [`app_expr.c`](src/app/app_expr.c), [`app_huffman.c`](src/app/app_huffman.c), [`app_map.c`](src/app/app_map.c) |
| Tests | [`tests/`](tests/) |

A practical reading order:

```text
heap / vector / list / utils
-> Huffman tree / Huffman file
-> expression lexer / parser / solver
-> map object / map file / A*
-> terminal layer / shared UI
-> workspace pages / application shell
```

## Scope

- The core modules prioritize clarity and explicit ownership over maximum
  throughput.
- The terminal input model is single-column ASCII oriented. Wide Unicode
  characters and complex grapheme editing are not handled yet.
- `reference-cpp/` contains ignored C++ reference material and is not part of
  the build.

## License

This project is released under the [MIT License](LICENSE).
