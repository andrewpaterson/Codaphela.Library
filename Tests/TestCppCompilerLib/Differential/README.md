# Differential testing against g++

Random programs from Csmith, built and run by g++ natively and by this compiler on the W65C816 and the 65C64; a
checksum that differs, a valid program refused, a crash, a hang or a bad store is a finding.  The plan, and why each
choice was made, is `Libraries/CppCompilerLib/DifferentialTestingPlan.txt`; findings are numbered in
`Libraries/CppCompilerLib/DifferentialFindings.txt`.

| Files | Are | From |
| --- | --- | --- |
| `difftest.py` | Source | The driver: generates, filters, runs and compares; one folder per run. |
| `reduce.py` | Source | The reducer: a kept failure shrunk by cvise while it fails the same way. |
| `platform_generic.h` | Source | Ours, in place of Csmith's: prints the checksum the same way under g++, avr-gcc and Libc65. |

## What it needs

- `csmith` and `libcsmith-dev` (Csmith 2.3.0, Ubuntu's packages): the generator and its runtime headers.  The headers
  (`csmith.h`, `random_inc.h`, `safe_math.h`) aren't in the repository: each run copies them from
  `/usr/include/csmith` and changes `char* vname` to `const char*` (a string literal isn't a `char*` in C++11).
- `gcc` and `g++` with `-m32` (`gcc-multilib`, `g++-multilib`).
- For `reduce.py`: `cvise` (2.10.0), `clang-18`, and the 32 bit sanitizers' runtimes (`lib32ubsan1`, `lib32asan8`).
- A TestCppCompilerLib binary, Release x64, built in a private build folder from the commit to be tested.

## Running it

```sh
python3 Tests/TestCppCompilerLib/Differential/difftest.py -exe <build>/TestCppCompilerLib -seeds 1-300
```

| Option | Default | Is |
| --- | --- | --- |
| `-exe` | | The TestCppCompilerLib binary. |
| `-root` | this checkout's parent | The folder holding `CommonLibraries` and `HCP65` the binary was built from. |
| `-runs` | `~/CodaphelaDiff/runs` | Where each run's folder is made. |
| `-seeds` | `1-100` | Csmith's seeds, first-last. |
| `-sets` | `a,b` | Option sets: `a` is everything Csmith writes, generated for a 16 bit int; `b` leaves out bit-fields, unions, volatiles and packed structs. |
| `-langs` | `c,cpp` | Each seed as C (`gcc -std=c99`) and as C++ (`--lang-cpp --cpp11`, `g++ -std=c++14`). |
| `-jobs` | 12 | Programs in flight at once. |
| `-steps` | 20 | Millions of steps a program may run on a target. |
| `-slow` | 0.1 | Seconds a program may run natively at `-O0`; a slower one is dropped. |
| `-min-free` | 50 | GB that must be free where the run goes, or it doesn't start. |
| `-commit` | `git rev-parse` | The commit the binary was built from, where `-root` has no git. |

Each program is generated, then checked with `-pedantic-errors` (most of Csmith's output fails and is dropped as not
valid), built `-m32` at `-O0` and `-O2` and run (both must print the same checksum), then built and run on both
targets by one TestCppCompilerLib process, so a compiler crash costs only that program.  The run works in its own copy
of the test's folder, never in the shared one.

## What a run leaves

`~/CodaphelaDiff/runs/<date>-<n>/`:

- `summary.csv`: a row per program: its seed, set and language, its outcome (`agrees`, `failed`, `not valid`,
  `native failed`, `native slow`, `native O0 != O2`, `not generated`), whether it was kept, and per target the
  outcome (`agrees`, `differs`, `refused`, `unfinished`, `stopped`, `bad stores`, `no checksum`, `crashed`, `timeout`),
  checksum, steps, compile time and first error.
- `report.txt`: the programs by outcome, the failures, the refusals counted by first error, where the time went and
  the disk used.  `run.json`: the options, the commit and Csmith's version.
- `failures/<set>-<lang>-<seed>/`: the program and `outcome.json` (both targets' consoles, errors and counts, and the
  commit).  Every failure but a refusal keeps one; a refusal keeps one only for the first program of each first error
  in the run.  A program that agrees keeps nothing: its seed, set and language make it again.

## Reducing a failure

```sh
python3 Tests/TestCppCompilerLib/Differential/reduce.py ~/CodaphelaDiff/runs/<run>/failures/<set>-<lang>-<seed> -exe <build>/TestCppCompilerLib
```

The program has the run's copy of Csmith's runtime put into it first, so cvise shrinks the runtime too and the result
stands alone.  The failure kept is the first target's that failed (`-target` to choose).  A smaller program is kept
only if it fails the same way on that target:

- refused: `-pedantic-errors` accepts it, clang's warnings below find nothing, and this compiler's first error is the
  same (in `difftest.py`'s `Message` form);
- any other failure: it is valid as above; gcc at `-O0` and `-O2` and clang build it without the warnings that hide
  undefined behaviour (uninitialised, unsequenced, bounds, shifts, division by zero, falling off a function, printf's
  arguments) and run it to the same checksum; this compiler does the same as it did (for `differs`, prints another
  checksum); and built with UBSan and ASan it runs clean.  Reducers make undefined behaviour from defined programs, so
  every test asks all of these.

Options: `-jobs` (12, cvise's `--n`), `-hours` (1: then the smallest program so far is kept), `-steps` (20 million),
`-root` and `-runtime` (the run's `runtime/csmith`).  It leaves `reduced.c` or `reduced.cpp` and `reduce.json` (the
target, the kind, sizes before and after, the time, and cvise's last lines) in the failure's folder, and deletes its
work folder.  If the program as it is fails the test, nothing is reduced and `reduce.json` says which check failed.

## The runner

`difftest.py` drives TestCppCompilerLib's `TEST_CPP_DIFFERENTIAL` switch (`TestCPPConformance.cpp`), which can also be
run alone, from a copy of `Tests/TestCppCompilerLib/TestCppCompilerLib`:

| Variable | Is |
| --- | --- |
| `TEST_CPP_DIFFERENTIAL` | The program; a `.c` file is built with C's conversions (`CCPPCompileOptions::mbCConversions`). |
| `TEST_CPP_DIFFERENTIAL_TARGETS` | `W65C816`, `65C64` or both (the default). |
| `TEST_CPP_DIFFERENTIAL_INCLUDE` | A directory for the program's includes (the run's copy of Csmith's runtime). |
| `TEST_CPP_DIFFERENTIAL_STEPS` | Millions of steps on a target; 20 if not given. |
| `TEST_CPP_DIFFERENTIAL_NO_OPTIMISE`, `_NO_INLINE` | Triage: the optimiser's passes, or inlining, off. |
| `TEST_PROJECT65_STACK_ARGUMENTS`, `TEST_PROJECT65_NO_TAIL_CALLS` | Triage: as the 65 suites' switches. |

It prints a line of JSON per target: `how` (`refused`, `ended`, `stopped` or `unfinished`), `compile_s`, `bytes` (the
output's segments; the W65C816's include about 300 KB of Garth Wilson's maths tables, `MathMult.asm` and
`MathInvert.asm`, when linked), `steps`, `status` (what main returned), `bad_accesses`, `frame_writes` (the W65C816's
stores into a caller's frame), `console` and `errors`.  Libc65's `stdio.cpp`, `host.cpp` and `math.cpp` and its library
units are linked only if the program uses them.
