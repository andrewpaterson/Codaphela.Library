# Listings, Profiling and Testing

## Listings

A listing is a unit's assembly with each C++ line as a comment above its code.  `hcp65build` writes
one for each unit into the listing directory (`-listings`, or `Listing/<platform>/<configuration>`
beside a solution), in a folder with the name of the unit's project: `Listing/Sum/Sum.lst` below.
From C++ it is [`CCPP65Builder::SetListingDirectory`].  Compiling without linking is the quickest way
to see what the compiler does with a piece of C++, here the Quick Start's
[`Sum.cpp`](quick-start.md#6-see-what-the-compiler-writes):

```text
hcp65build -program Sum Sum.cpp -listings Listing
hcp65build -program Sum Sum.cpp -listings Listing -target 65C64
```

```asm
		.section text._Sum__FPii
		.global _Sum__FPii
_Sum__FPii:
		...
L2:
		; Sum.cpp(9): iTotal += pai[i];
		lda [[D + 23]:24]
		clc
		adc [D + 29]
		sta [D + 29]
		...
		.fingerprint "_Sum__FPii", 1310876837, 1798299930
```

The code is the same with or without listings; `.line` and `.fingerprint` are for the
[line table](reference/debug.md#line-table).  [W65C816 Code](w65c816.md#an-example) and
[65C64 Code](65c64.md#an-example) walk through one.

## Profiling

[`CAsm65ProfiledCore::Run`] runs a program on either processor's emulator (the W65C816 or the 65C64)
and counts into a [`CAsmProfile`] the cycles in each function and each source line, through the line
table; its report also gives each line's *call sites*, the cycles inside the calls made from that
line with everything they called.  The same profile, saved, guides a W65C816 build: which calls are
inlined first, which byte divisions read a table, and which frames are
[aligned](reference/calling.md#aligned-frames)
([Profile-guided optimisation](optimiser.md#profile-guided-optimisation)).

`HCP65/Tests/CompilerMeasure.py` collects the suites' cycles, sizes and compile statistics
into tables, including each optimiser pass's runs and changes.

!!! note
    A test's cycle count depends a little on the length of the path it was built in, because
    `__FILE__` strings are part of the program.  Compare cycle counts from folders whose paths are
    the same length.

## Test suites

<!-- tests TestCPP65GeneratorLockstep -->

| Suite | Tests |
|---|---|
| `CommonLibraries/Tests/TestCppCompilerLib` | The preprocessor, tokeniser, parser, highlighter, index, classes' layout and the IR: its parser, printer, verifier, interpreter and optimiser. |
| `HCP65/Tests/TestCppCompiler65Lib` | The generator and both back ends: IR programs run on both processors, C++ programs run on the emulators, exact assembly where it matters, the conformance cases, the debug records. |
| `HCP65/Tests/TestAssembler65Lib` | Both assemblers (every instruction and mode, checked against the simulators' tables), the linker, libraries, executables, images and modules.  It also assembles every `asm` example on this site's 65C64 pages. |
| `HCP65/Tests/TestLibc65` | Libc65 on both processors. |
| `HCP65/Tests/TestBaseLib65`, `TestStandardLib65`, `TestSupportLib65`, `TestWindowLib65` | All of BaseLib, StandardLib, SupportLib or WindowLib and their own test suites, compiled for each processor and run on the emulators: one program per test.  These four are the *Lib65 suites*. |
| `HCP65/HCP65-Emulator/TestHCP65Lib` | The kernal, drivers and programs, built with the compiler and run on the HCP65 emulator. |

The Lib65 suites are the widest check that compiled code does what the C++ says, since the same
tests pass natively.  They are slow, so they are built in Release only.  Compiled programs can run
in *lockstep* on the instruction level emulator and the cycle level simulator together, so a
difference between the two shows the moment it happens: BaseLib's projects, one with soft float,
run so (`#!case TestCPP65GeneratorLockstep`).

Random programs check the compiler too: a night's run, started by hand, builds thousands of them
(Csmith's, and C++ from a generator of the project's own) natively with gcc and for both
processors, and runs them; a checksum that differs, or a valid program refused, is a finding
([Differential Testing](design/differential.md)).

## Running the Lib65 suites

The Lib65 suites share a runner, `TestProject65` ([`TestBaseLib65/TestProject65.cpp`]), which reads
these environment variables (TestLibc65 has its own, sharing only the choice of processor;
[65 Test Suites](design/test-suites.md) has how both are designed):

| Variable | Does |
|---|---|
| `TEST_PROJECT65_ONLY=<tests>` | Run only these tests' programs. |
| `TEST_PROJECT65_LISTINGS=<dir>` | Write each unit's listing. |
| `TEST_PROJECT65_LAYOUTS=<file>` | Write each class's layout, a line a class (see [Class layouts](building.md#class-layouts)). |
| `TEST_PROJECT65_DUMPS=<dir>`, `TEST_PROJECT65_DUMPS_FULL=1` | Write each unit's preprocessed tokens and syntax tree as hashes, or in full. |
| `TEST_PROJECT65_CYCLES=1` | Print each program's cycles and size. |
| `TEST_PROJECT65_COUNTS=1` | Print each program's count of asserts, to compare runs. |
| `TEST_PROJECT65_RUN_TIME=1` | Print how long each program took to run, by the host's clock. |
| `TEST_PROJECT65_COMPILE_STATS=1` | Time the compile by phase and print its counts. |
| `TEST_PROJECT65_PROFILE=<file>` | Build with a line table, profile the programs and write their profile to the file (`TEST_PROJECT65_MEASURE_FRAMES` is the same). |
| `TEST_PROJECT65_PROFILE_REPORT=<file>` | With a profile, also write a report: the cycles in each function and line, and in the calls made from each line. |
| `TEST_PROJECT65_FRAME_PROFILE=<file>` | Build the W65C816 code guided by a profile written before ([Profile-guided optimisation](optimiser.md#profile-guided-optimisation)). |
| `TEST_PROJECT65_PREFER_SIZE=1` | Prefer size to speed. |
| `TEST_PROJECT65_DEBUG=1`, `TEST_PROJECT65_DEBUG=unoptimised` | Build the programs for the debugger, optimised or not: they must run as they do built for speed. |
| `TEST_PROJECT65_EXCEPTIONS=1` | Build the programs with exceptions, which none of them uses: they must run as they do without. |
| `TEST_PROJECT65_WARN_NARROWING=1` | Warn of each implicit conversion to a narrower integer. |
| `TEST_PROJECT65_STACK_ARGUMENTS=1` | Push every W65C816 argument, with no register arguments, to compare. |
| `TEST_PROJECT65_NO_TAIL_CALLS=1` | Keep calls in tail position as calls, and don't make a function that calls itself last a loop, to compare. |
| `TEST_PROJECT65_W65C816_TAIL_CALLS=1` | Make the W65C816's calls in tail position jumps too (off by default), to measure. |
| `TEST_PROJECT65_FRAME_V=1`, `TEST_PROJECT65_ZERO_W=1` | Keep the 65C64's V for the frame alone, or W always 0, to compare ([65C64's V, W and B](reference/options.md#65c64s-v-w-and-b)). |
| `TEST_PROJECT65_CPP=1` | Compile the C++ of units that have hand written W65C816 assembly, not the assembly. |
| `TEST_PROJECT65_STEPS=<millions>` | Give a slow program longer. |
| `TEST_PROJECT65_TRACE=1` | Run one instruction at a time, and print where the program was when it went wrong. |
| `TEST_PROJECT65_THREADS=<n>`, `TEST_PROJECT65_SERIAL=1` | Compile on n threads, or on one. |
| `TEST_PROJECT65_RUNS=<n>` | Run the programs on n workers side by side (4 unless given; one with a profile, `TEST_PROJECT65_CYCLES` or `TEST_PROJECT65_TRACE`). |
| `TEST_PROJECT65_NO_HEADER_CACHE=1` | Preprocess every header in every unit (it builds the same). |
| `TEST_PROJECT65_FORCE_MISSES=1` | Compile every unit a second time in its turn, as if it had missed a function to inline (it builds the same). |
| `TEST_PROJECT65_CHECK=1` | Also check each unit as the IDE checks it ([`CCPPSemanticPass`]) and print what that finds as warnings that start `Checked: `: the IDE's false errors in code that compiles (it builds the same). |
