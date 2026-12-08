# Differential testing against g++

Random programs from Csmith, built and run by g++ natively and by this compiler on the W65C816 and the 65C64; a
checksum that differs, a valid program refused, a crash, a hang or a bad store is a finding.  The plan, and why each
choice was made, is `Libraries/CppCompilerLib/DifferentialTestingPlan.txt`; findings are numbered in
`Libraries/CppCompilerLib/DifferentialFindings.txt`.

| Files | Are | From |
| --- | --- | --- |
| `difftest.py` | Source | The driver: generates, filters, runs and compares; one folder per run. |
| `night.py` | Source | A night's run: a snapshot of what is committed, built, run for hours, triaged and reduced, then a report. |
| `reduce.py` | Source | The reducer: a kept failure shrunk by cvise while it fails the same way. |
| `triage.py` | Source | Triage: whose fault a kept failure is, in one of four piles. |
| `findings.py` | Source | From triaged failures to `DifferentialFindings.txt`'s entries and `Differential.txt`'s cases. |
| `known.txt` | Source | Refusals the compiler's pages already list as not supported, which triage counts against their item. |
| `patterns.txt` | Source | Refusals already a finding, by their first error, written by `findings.py mark -pattern`. |
| `platform_generic.h` | Source | Ours, in place of Csmith's: prints the checksum the same way under g++, avr-gcc and Libc65. |

## What it needs

- `csmith` and `libcsmith-dev` (Csmith 2.3.0, Ubuntu's packages): the generator and its runtime headers.  The headers
  (`csmith.h`, `random_inc.h`, `safe_math.h`) aren't in the repository: each run copies them from
  `/usr/include/csmith` and changes `char* vname` to `const char*` (a string literal isn't a `char*` in C++11).
- `gcc` and `g++` with `-m32` (`gcc-multilib`, `g++-multilib`).
- For `reduce.py`: `cvise` (2.10.0), `clang-18`, and the 32 bit sanitizers' runtimes (`lib32ubsan1`, `lib32asan8`).
- For `triage.py`: `clang-18` and the sanitizers as above, and `gcc-avr`, `avr-libc` and `simavr` (an int of 16 bits
  to compare the W65C816 with).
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
| `-hours` | | Start no program after this many hours.  With it, `-seeds` may be open, `10001-`: the seeds run until then. |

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

## A night's run

```sh
python3 Tests/TestCppCompilerLib/Differential/night.py
```

Run it when the day's work is committed: it tests what is committed (`git archive HEAD` of CommonLibraries, and of
HCP65's `Libraries`), never the checkouts' uncommitted changes, and touches nothing in the repositories.  In order:

1. It doesn't start with less than `-min-free` GB free in `~/CodaphelaDiff`, or while another night's run is going
   (`~/CodaphelaDiff/night/lock` names a live process).
2. The snapshot goes in `~/CodaphelaDiff/night/<date>-<time>/src`, and its TestCppCompilerLib is built Release x64
   beside it.
3. `difftest.py` runs for `-hours`, from the seed after the last night's (`~/CodaphelaDiff/night/next_seed`; 10001
   the first time), into `~/CodaphelaDiff/runs/<date>-<n>` as above.
4. `triage.py` on every kept failure, side by side.  Then each group of the compiler's failures (pile d) that is new,
   which no failure of any run is marked with a finding for (`findings.py mark`), no pattern of `patterns.txt` matches
   and `known.txt` doesn't list, has
   its first failure reduced by `reduce.py` (an hour at most each, `-reduce-hours` in all) and triaged again.
5. The morning's report, `night.txt` in the run's folder, also printed: the commit, what each phase took, the run's
   `report.txt`, the failures by pile, the fixed findings failing again (below), the new groups and how far each was
   reduced, the failures each pattern of
   `patterns.txt` counted against its finding (with their first errors, to see a pattern isn't too wide), and the
   disk used.
6. The snapshot and its build are deleted (`-keep` keeps them).  Logs: the run's `difftest.txt`, `triage.txt` and
   `reduce.txt`.

| Option | Default | Is |
| --- | --- | --- |
| `-hours` | 7 | Hours to start programs in. |
| `-reduce-hours` | 2 | Hours to reduce the new groups in. |
| `-jobs` | 12 | Programs, triages and cvise's jobs at once. |
| `-steps` | 20 | Millions of steps a program may run on a target. |
| `-min-free` | 50 | GB that must be free to start. |
| `-seed` | the next | The first seed, in place of `next_seed`'s. |
| `-work`, `-runs` | `~/CodaphelaDiff/night`, `~/CodaphelaDiff/runs` | Where the snapshot and the run go. |
| `-keep` | | Keep the snapshot and its build. |

Started from a terminal it ends with the terminal; to leave it running, start it with `nohup` (or in `tmux`):

```sh
nohup python3 Tests/TestCppCompilerLib/Differential/night.py > ~/CodaphelaDiff/night/last.txt 2>&1 &
```

In the morning, `cat ~/CodaphelaDiff/night/last.txt`, or the newest run's `night.txt`; then `findings.py list` on its
`failures` folder and `draft` for each new group.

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

## Triage

```sh
python3 Tests/TestCppCompilerLib/Differential/triage.py ~/CodaphelaDiff/runs/<run>/failures/<set>-<lang>-<seed> -exe <build>/TestCppCompilerLib
```

It takes the reduced program if `reduce.py` has made one, else the one kept, and each target that failed (`-target`
for one).  The target is run again with this build first: a failure that has gone is put in no pile ("no longer
fails"; a reduced refusal, which usually has no `main`, counts as gone when the missing `_main` is its only error).
The rest go in the first pile that fits:

| Pile | Is | How it is told |
| --- | --- | --- |
| a | Not the compiler's: undefined or implementation-defined behaviour Csmith let through. | gcc's UBSan or ASan stops the program; or only the W65C816 differs and the AVR (avr-gcc, an int of 16 bits, on simavr) prints the W65C816's checksum, the program as it was kept; or the W65C816 refuses it and so does avr-gcc. |
| b | Not the compiler's: g++'s or clang's, or behaviour the sanitizers can't see (the order of a call's arguments). | gcc and clang at `-O0` and `-O2` don't print one checksum. |
| c | Doesn't fit the target. | Refused as too big ("Code is bigger than a bank", "Sections end past the limit", "The frame is too big"; asked before a, as avr-gcc's own limits would make it a), or `unfinished` and ending as g++ does with ten times the steps. |
| d | The compiler's. | The rest.  Each of the runner's four switches below is tried alone and then all together, and those that cure it are named: the pass at fault.  A refusal whose first error `known.txt` lists is marked known, with the item it names. |

A difference that comes from converting to a signed type that can't hold the value isn't pile a: the compiler keeps
the low bits as g++ does (`Docs/compiler/reference/conversions.md`), so it is the compiler's.  Options: `-steps`
(20 million), `-root`, `-runtime` and `-commit`, as `reduce.py`'s.  It leaves `triage.json` in the failure's folder
(per target: what it did then and now, the pile and why, the switches' outcomes; the native references) and prints a
line per target.

## Findings and regression cases

```sh
python3 Tests/TestCppCompilerLib/Differential/findings.py list [<failure or folder> ...]
python3 Tests/TestCppCompilerLib/Differential/findings.py mark <failure> <N> [-pattern <re>]
python3 Tests/TestCppCompilerLib/Differential/findings.py draft <failure>
python3 Tests/TestCppCompilerLib/Differential/findings.py case <failure> -name DiffNNName -finding N
```

- `list`: every kept failure (in the folders named, or that hold them; `~/CodaphelaDiff/runs/*/failures` if none),
  the compiler's (pile d) and those not yet triaged first, grouped by target, outcome, pile and first error (or the
  switches that cure it), worst first: crashes, wrong code, valid code refused, hangs.  A group is "finding N" if one
  of its failures is marked so, else "new".  Then piles a to c, and the failures that have gone.
- A fixed finding is one whose entry in `DifferentialFindings.txt` has a "Since:" line (the last, unless a "Still
  open" line follows it).  A failure counted against it that still fails with a build that has that commit (triage's
  build, else the run's; `git merge-base --is-ancestor`) is "FIXED in <commit> but failing again", in `list`'s group
  and row and in the night's report; one whose build git doesn't know (a commit rewritten by a rebase) is "git can't
  tell".  A failure from a build older than the fix is just the finding's.
- `mark`: the failure is finding N's (`finding.json` in its folder), so `list` names it, and others like it.  One
  fault can refuse programs with messages whose argument lists differ, each its own group; `-pattern` takes a Python
  regular expression for them, checked against the failure's own first error and kept in `patterns.txt` with N and
  the failure's language.  A failure in that language whose first error matches is then finding N's in `list` (its
  row says "by its pattern") and to `night.py`, which neither reduces nor reports it as new.  `mark` lists what the
  pattern matches, to see it isn't too wide.
- `draft`: a finding's entry, laid out as `Libraries/CppCompilerLib/DifferentialFindings.txt`'s, from the failure's
  `outcome.json`, `reduce.json` and `triage.json`, with the title and the cause left to write.  Findings are written
  by hand and shown worst first; none is fixed unasked.
- `case`: a fixed finding's regression case, for `Conformance/Clauses/Differential.txt`: the program (the runtime put
  in, if it isn't reduced) with each `printf` made `CasePrint`, which folds the format's text and its arguments into a
  32 bit number, and a `main` that calls the program's and returns 7 bits of the fold.  It is the same natively and
  on both targets for a program that doesn't depend on the width of int, and `case` checks g++ `-std=c++14
  -pedantic-errors` returns it at `-m32` and `-m64`, as `clauses.py check` will.  A program that isn't C++ g++ takes,
  or that has no `main` (a reduced refusal), is made a case by hand.  It prints the `###` line and the source; run
  `clauses.py check` and `header` after adding it.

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
