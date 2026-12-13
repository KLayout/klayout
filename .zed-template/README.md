# Zed editor setup for KLayout (template)

This folder contains a starting point for working on KLayout with the
[Zed](https://zed.dev) editor. Zed only reads the `.zed` folder, so nothing in
here is active until you copy it. Your copy is ignored by git (see
`.gitignore`), so you can adjust it freely.

## Installation

From the source tree root (where `build.sh` is):

    cp -r .zed-template .zed
    mv .zed/compile_flags.txt .
    rm .zed/README.md

`compile_flags.txt` has to be in the source tree root, as clangd does not look
for it inside `.zed`.

Then restart the language server ("editor: restart language server" from the
command palette with a C++ file active), or reopen the project.

## What is included

| File | Purpose |
|---|---|
| `settings.json` | Formatting settings matching KLayout's hand-maintained style (2-space indent, no format-on-save, no trailing whitespace stripping) and exclusion of build output folders from the project panel and search |
| `tasks.json` | Build tasks (`build.sh` with different configurations), run tasks for `klayout` and unit test tasks (`ut_runner`) - use "task: spawn" (Alt+Shift+T) |
| `debug.json` | GDB debug configurations for `klayout` and `ut_runner` - use "debugger: start" (F4) |
| `compile_flags.txt` | Include paths for clangd (code completion, diagnostics, go-to-definition) |

### Build configurations

Each configuration builds into its own folder pair, so switching between
them does not trigger full rebuilds:

| Task | `build.sh` options | Build / install folder |
|---|---|---|
| `build: release` | `-release` | `build-zed-release` / `bin-zed-release` |
| `build: debug` | `-debug` | `build-zed-debug` / `bin-zed-debug` |
| `build: release (Qt6)` | `-release -qmake qmake6` | `build-zed-qt6-release` / `bin-zed-qt6-release` |
| `build: debug, no Qt` | `-debug -without-qt` | `build-zed-noqt-debug` / `bin-zed-noqt-debug` |
| `build: debug, 64-bit coordinates` | `-debug -with-64bit-coord` | `build-zed-64bit-debug` / `bin-zed-64bit-debug` |

All tasks use `-j$(nproc)`. Edit or add tasks as needed, e.g. with `-noruby`,
`-nopython` or `-cpp20` (see `./build.sh -h`).

Before calling `build.sh`, each build task writes `QMAKE_PROJECT_DEPTH=0` to
`<build folder>/.qmake.cache`. This makes qmake use absolute source paths -
otherwise, for build folders inside the source tree, compiler messages contain
paths like `../../../src/db/db/dbBox.cc` which Zed's terminal cannot resolve.
With absolute paths, `Ctrl+Click` on a compiler message opens the file at the
reported line.

### Unit tests

`ut_runner` and the `*.ut` test modules stay in the build folder. The test
tasks run `ut_runner` from there with:

- `TESTSRC` = source tree root
- `TESTTMP` = `<build folder>/testtmp`
- `LD_LIBRARY_PATH` = build folder

"test: current file" runs the tests of the open file (e.g. all tests from
`dbBoxTests.cc`), "test: selected pattern" uses the selected text as the test
pattern (e.g. `dbBoxTests.cc:3`).

## Adjusting `compile_flags.txt`

The template only contains KLayout's own include folders. This is sufficient
for the core libraries (`tl`, `gsi`, `db`, ...). For Qt-, Ruby- or
Python-dependent code, add the defines and system include paths of your
installation - one argument per line, no comments. For example, for Qt 5,
Ruby 3.3 and Python 3.12 on Debian/Ubuntu:

    -DHAVE_QT
    -DHAVE_QTBINDINGS
    -DHAVE_RUBY
    -DHAVE_PYTHON
    -I/usr/include/x86_64-linux-gnu/qt5
    -I/usr/include/x86_64-linux-gnu/qt5/QtCore
    -I/usr/include/x86_64-linux-gnu/qt5/QtGui
    -I/usr/include/x86_64-linux-gnu/qt5/QtWidgets
    -I/usr/include/x86_64-linux-gnu/qt5/QtNetwork
    -I/usr/include/x86_64-linux-gnu/qt5/QtXml
    -I/usr/include/x86_64-linux-gnu/qt5/QtSql
    -I/usr/include/x86_64-linux-gnu/qt5/QtSvg
    -I/usr/include/x86_64-linux-gnu/qt5/QtPrintSupport
    -I/usr/include/ruby-3.3.0
    -I/usr/include/x86_64-linux-gnu/ruby-3.3.0
    -I/usr/include/python3.12

To see the exact flags of your build configuration, look at a compiler call
in the build output or run `make -n` in a configured build folder.

Limitations: all files get the same flags, and headers generated during the
build (`ui_*.h` from Qt Designer forms) are not available, so files including
them will still show some errors.

## macOS notes

The template is written for Linux. On macOS:

- `nproc` is not available by default - replace `-j$(nproc)` by
  `-j$(sysctl -n hw.ncpu)` in `tasks.json`.
- Replace `LD_LIBRARY_PATH` by `DYLD_LIBRARY_PATH` in `tasks.json` and
  `debug.json`.
- Use `"adapter": "CodeLLDB"` instead of `"GDB"` in `debug.json`. The other
  fields stay the same.
- Set `-qmake` to the qmake of your Qt installation (e.g. from Homebrew or the
  Qt online installer) if `build.sh` does not find it.
- In `compile_flags.txt`, Qt is usually installed as frameworks - use
  `-F<Qt>/lib` instead of the per-module `-I` paths.
- `build4mac.py` is the dedicated macOS build script. The tasks use
  `build.sh`, which works on macOS too; adapt them if you prefer `build4mac.py`.
