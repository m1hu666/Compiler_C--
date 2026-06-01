# Compiler Workspace

## Repository Tree

```
.
|-- CMakeLists.txt
|-- my-main.cpp
|-- README.md
|-- build/
|   |-- CMakeCache.txt
|   |-- CMakeFiles/
|   `-- Makefile
|-- compiler_ir/
|   |-- CMakeLists.txt
|   |-- include/
|   |-- src/
|   `-- main.cpp
|-- irgen/
|   |-- include/
|   `-- src/
|-- lexer/
|   |-- include/
|   `-- src/
|-- parser/
|   |-- include/
|   `-- src/
|-- result/
|   `-- test/
|-- test/
|   `-- test.sy
`-- ui/
	|-- app.js
	|-- index.html
	`-- styles.css
```

## Parts Overview

- CMakeLists.txt: CMake build entry for the whole project.
- my-main.cpp: Application entry that wires student modules with the IR API.
- compiler_ir/: TA-provided IR API library (do not modify).
  - include/: Public IR headers used by student code.
  - src/: IR implementation.
- lexer/: Lexical analyzer module (student implementation).
- parser/: Syntax analyzer module (student implementation).
- irgen/: Semantic analysis and IR generation (student implementation).
- build/: CMake build output directory.
- test/: Input test cases (.sy).
- result/: Output directory for generated artifacts.
- ui/: Simple frontend for viewing results.

## Build & Run

Windows 环境首次或迁移路径后，先删除 build\CMakeFiles 和 build\CMakeCache.txt (现已删除)，避免路径问题。

From the compiler root directory:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

Run example:

```
.\build\compiler_app.exe test\test.sy result
```

输出文件生成在 result/<case_name>。
