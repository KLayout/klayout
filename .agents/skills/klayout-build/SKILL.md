---
name: klayout-build
description: How to build KLayout from source on Linux and run its unit tests (ut_runner, C++/Ruby/Python tests, test data). Use when compiling KLayout, running or adding tests.
---

# Building and testing KLayout (Linux)

All paths below are relative to the source root (the directory containing
`build.sh`). Build and bin directories are examples - ask the user which
ones to use if there is more than one.

## Full build

```sh
./build.sh -j8                      # release build -> build-release, bin-release
./build.sh -debug -j8               # debug build   -> build-debug,   bin-debug
./build.sh -build <dir> -bin <dir>  # explicit build and install directories
./build.sh -h                       # all options
```

Useful options: `-without-qt` (Qt-less core and Python module), `-noruby`,
`-nopython`, `-without-qtbinding`, `-dry-run` (run qmake only).
`QMAKE_CCACHE=1` in the environment enables ccache.

`build.sh` runs qmake, `make` and `make install`. Executables and shared
libraries are installed into the bin directory, and the binaries use it as
their RPATH - so an incremental build must be installed too.

## Incremental build

After a full build, rebuild and install from the build directory:

```sh
make -C <build-dir> -j8 && make -C <build-dir> install
```

Changes to `.pro` files (e.g. new source files) re-run qmake automatically.

New library sources go into `src/<module>/<module>/<module>.pro`
(`SOURCES`/`HEADERS`), new tests into `src/<module>/unit_tests/unit_tests.pro`.
When a source file is removed from a `.pro` file, its old `.o` file stays
in the build directory but is no longer linked.

## Running unit tests

`ut_runner` and the test modules (`*_tests.ut`) live in the build directory.
Run from there:

```sh
cd <build-dir>
QT_QPA_PLATFORM=offscreen \
LD_LIBRARY_PATH=.:db_plugins:lay_plugins \
TESTSRC=<source-root> \
TESTTMP=<some-temp-dir> \
./ut_runner [options] [pattern ...]
```

- `TESTSRC`: source root - test data is taken from `$TESTSRC/testdata`.
- `TESTTMP`: scratch directory for test output (required).
- `QT_QPA_PLATFORM=offscreen`: needed when there is no display.
- `LD_LIBRARY_PATH`: test support libraries are not installed and are only
  found in the build directory.

Test names are `<source file basename>:<test name>`, e.g. `dbBoxTests:2`.
Patterns are case-insensitive globs matching the beginning of the name:

```sh
./ut_runner dbBoxTests        # all tests from dbBoxTests.cc
./ut_runner dbBoxTests:2      # a single test
./ut_runner rbaTests:dbBoxTest  # a Ruby test
./ut_runner -l                # list all tests
```

Options:

- `-ne` / `-e`: non-editable / editable mode only (default: both, so each
  test runs twice). Use `-ne` for tests that do not depend on the mode.
- `-c`: continue after errors.
- `-s`: include slow tests.
- `-x <pattern>`: exclude tests.
- `-v`: verbose output.
- `-a -o <file>`: JUnit XML output into a file.

## Test layout

- C++ tests: `src/<module>/unit_tests/*Tests.cc`, registered in
  `src/<module>/unit_tests/unit_tests.pro` (`SOURCES`). Plugin tests are
  in `src/plugins/<kind>/<plugin>/unit_tests/`.
- Test framework: `tlUnitTest.h` - `TEST(name) { ... }`, `EXPECT_EQ`,
  `EXPECT_NE`, `EXPECT`, etc.
- Layout results are usually compared against golden ("au") files with
  `db::compare_layouts` (`dbTestSupport.h`). Golden files live in
  `testdata/<area>/`.
- Ruby tests: `testdata/ruby/*.rb`, registered with `RUBYTEST` in
  `src/rba/unit_tests/rbaTests.cc` (run as `rbaTests:<name>`).
- Python tests: `testdata/python/*.py`, registered with `PYTHONTEST` in
  `src/pya/unit_tests/pyaTests.cc` (run as `pyaTests:<name>`).
- Some tests use `private/testdata`. Without it, these tests are skipped
  with a warning - that is not a failure.
- When an image comparison fails, look at the actual image
  (`$TESTTMP/<test file>_<test name>/`) and the reference image in
  `testdata/` side by side.
