# Compile Options

A build is compiled with a set of options.  A few change the language the compiler accepts, a few
change the ABI (how compiled code calls and is called), and the rest change only the code written.
The pages linked below hold the detail.

## How options are given

The options are [`CCPPCompileOptions`]'s members, which [`CCPP65Builder::GetOptions`] gives a
program that drives the compiler from C++.  A few more are the builder's own
([`CCPP65Builder::SetNoFloats`], [`CCPP65Builder::SetMathTables`],
[`CCPP65Builder::SetStubMissing`]).  Those a program's author may want are also settings of a
project's `HCP65Compile` and options of `hcp65build`'s plain command line, as
[Building Programs](../building.md#projects-hcp65-settings) says; the IDE builds with the same
settings.  The rest are for the compiler's tests and tools.

| Option | Project setting | `hcp65build` | Default |
|---|---|---|---|
| [Exceptions](#exceptions) | `Exceptions` | `-exceptions` | Off |
| [No floating point](#no-floating-point) | `NoFloats` | `-nofloats` | Off |
| [Multi-word casts](#casts-and-cs-conversions) | `MultiWordCasts` | `-multi-word-casts` | Off |
| [C's conversions](#casts-and-cs-conversions) | `CConversions` | `-c-conversions` | Off |
| [Unused objects kept](#unused-objects) | `KeepUnusedObjects` | `-keep-unused-objects` | Off |
| [Missing override warning](#warnings) | `WarnMissingOverride` | `-no-override-warning` | On |
| [String literal warning](#warnings) | `WarnStringToPointer` | `-warn-string-to-pointer` | Off |
| [Narrowing warning](#warnings) | `WarnNarrowing` | `-warn-narrowing` | Off |
| [Constant limits](#constant-expressions) | None | None | 1,048,576 and 512 |
| [Template depth](templates-instantiation.md#limits) | None | None | 1024 |
| [Register arguments](#register-arguments) | None | None | On |
| [Assembly units](#assembly-units-and-the-soft-float) | None | None | On |
| [Speed or size](#speed-or-size) | `PreferSize` | `-prefer-size` | Speed |
| [For a debugger](#optimiser-and-debugger) | `Debug` | `-debug` | Off |
| [Unoptimised](#optimiser-and-debugger) | `Unoptimised` | `-unoptimised <project>` | Off |
| [Inlining](#optimiser-and-debugger) | None | None | On |
| [Program's profile](#programs-profile) | `UseProfile` | `-profile <file>` | On, when there is one |
| [Tail calls](#tail-calls) | None | None | On (the W65C816's off) |
| [Maths tables](#maths-tables) | `MathTables` | `-no-mathtables` | On |
| [65C64's V, W and B](#65c64s-v-w-and-b) | None | None | On |
| [Missing functions stubbed](#missing-functions) | `StubMissing` | `-stub-missing` | Off (on in [`CCPP65Builder`]) |
| [Printing the IR, and others](#for-work-on-the-compiler) | None | None | Off |

### Whole program's and a project's own

Most options are the whole program's: they are read from the program's own project (the
solution's startup project) and every library linked into it is compiled with them, Libc65 and
the runtime too.  So the options that change the ABI are always the same in every unit of a
program.

Seven are each project's own, for its own code: `Debug`, `Unoptimised`, `WarnMissingOverride`,
`WarnStringToPointer`, `WarnNarrowing`, `MultiWordCasts` and `CConversions` (`Unoptimised` is
[`CCPP65Builder::SetUnoptimised`]; [`CCPPCompileOptions::SetOwn`] takes the other six from a
project's options).  A project that says nothing of one has the program's;
`hcp65build -own <option>=true|false` gives one to a project on the plain command line.  A library
written in C can so have `CConversions` while the program's C++ doesn't, and a library being stepped
through can be `Unoptimised` while the rest is optimised.

## Options that change the language

### Exceptions

<!-- tests TestCPPOptionsExceptionsMacro -->

Without `Exceptions`, `throw` and `try` are errors
(`throw can't be used: the program is built without exceptions (the Exceptions option)`), a
function-try-block too (`#!case TestCPP65GeneratorErrors`), and no code pays for exceptions.  With
it, they are compiled as [Exception Handling](exceptions.md) says, and `__cpp_exceptions` is defined
as `199711`; without it `__cpp_exceptions` isn't defined (`#!case TestCPPOptionsExceptionsMacro`, on
both processors).

It changes the ABI on both processors: a function built with exceptions returns with the carry flag
clear, or set when an exception is leaving it, and its callers test the flag after a call that may
throw (`#!case TestCPPCallsCarryClearAtReturn`).  Assembly that C++ calls must keep the rule too:
[Calling Conventions](calling.md#carry-flag) says how, and
[Exception Unwinding](unwinding.md) has the detail.  It is the whole program's.

### No floating point

<!-- tests TestCPP816NoFloats -->

`NoFloats` builds a program with no floating point, as the HCP65's kernal is built
(`#!case TestCPP816NoFloats`):

- Floating point in the program's own code (a unit that isn't linked as a library) is an error at
  the statement that uses it: `Floating point is used here, and this build has none
  (CCPP65Builder::SetNoFloats: the kernal has no floats)`.
- A header's declarations that use `float` or `double` are not, if nothing uses them, so
  `<math.h>` can be included.
- A library's function that uses floating point inside (the soft float, or `math.h`'s functions)
  is not checked when it is compiled: if the program uses it, linking fails, naming the function
  (`Floating point is used, and this build has none (CCPPProgramLinker::SetNoFloats: the kernal
  has no floats)`).  A library function nothing uses costs nothing.

It is the whole program's, on both processors.

### Casts and C's conversions

`MultiWordCasts` accepts `unsigned int(3)`, a cast written as a type of more than one word followed
by brackets, as the Microsoft compiler does.  `CConversions` makes the conversions C has and C++
doesn't: a `void*` to any object's pointer; a number to an enum's value; `++` of an enum; and a
pointer compared with `0` by `<` and `>`.  Without them each is an error, as C++14 has it.  Both are
a project's own.  [Extensions](extensions.md) has them in full.

### Constant expressions

<!-- tests TestCPPOptionsConstantLimits -->

A constant expression is worked out by running it while the program is compiled.  One that takes
more than 1,048,576 full-expressions to work out, or whose `constexpr` calls go more than 512 deep,
is given up on, and where a constant is needed the program is refused:
`It takes too long to work out`, `Its calls go too deep to be worked out`
(`#!case TestCPP65GeneratorErrors`).  The two limits are [`CCPPCompileOptions::muiConstantSteps`]
and [`CCPPCompileOptions::muiConstantDepth`], which only a program driving the compiler sets:
`#!case TestCPPOptionsConstantLimits` checks the defaults, and that lower limits give up sooner.
Both are at least what C++14's annex B suggests ([implimits]).  [Constant Expressions](constants.md)
says how constants are worked out.

### Unused objects

A global with static storage whose making or destroying runs code (a constructor, a destructor, an
initialiser that isn't a constant) is dropped when the program is linked if nothing refers to it,
with its constructor and destructor (`#!case TestCPP816KeepUnusedObjects`).  C++14 requires such an
object be kept, even if it is unused ([basic.stc.static] p2): `KeepUnusedObjects` keeps it, so it is
made and destroyed as the standard says.  It is the whole program's.
[Start-up and Exit](startup.md) says when globals are made and destroyed.

### Warnings

`WarnMissingOverride` (on), `WarnStringToPointer` (off) and `WarnNarrowing` (off) turn their
warnings on or off for a project's own code.  `WarnNarrowing`
([`CCPPCompileOptions::mbWarnNarrowing`]) warns of an integer that isn't constant implicitly
converted to a narrower type.  The other warnings are always on.
[Diagnostics](diagnostics.md#warnings) lists every warning.

## Options that change the ABI

### Register arguments

With [`CCPPCompileOptions::mbRegisterArguments`] (on) a call's first arguments are passed in
registers: the W65C816's A, X and Y, the 65C64's A, B and Y.  Each function then has a second label,
its register entry, named for where its arguments are (`_Add__Fii.ax` on the W65C816), beside the
plain label that takes every argument pushed.  Off, every argument is pushed, and only the plain
labels are defined and called (`#!case TestCPP816RegisterArguments`).  Assembly that C++ calls, or
that calls C++, must be written for the one the program is built with.
[Calling Conventions](calling.md) has both.

### Assembly units and the soft float

On the W65C816 some units have hand-written assembly beside them, `XW65C816.asm` for `X.cpp`, that
replaces part of their C++.  With the assembly units (on, [`CCPPCompileOptions::SetAssemblyUnits`])
the builder adds the assembly beside each unit it is given, and `__W65C816_ASSEMBLY__` is defined,
so the C++ the assembly replaces is left out (`#!case TestCPP816AssemblyReplacesCPlusPlus`).  Off,
the C++ is compiled instead.

It changes how the soft float is called.  `softfloatW65C816.asm`'s routines take their operands in
the calling function's frame; `softfloat.cpp` compiled is called as a function, with its arguments
in registers and pushed (`#!case TestCPP816RegisterFloats`).  [Runtime Routines](runtime.md) says
how each is called.  The 65C64 has no assembly units, and the option changes nothing there.

## Options that change only the code

### Speed or size

<!-- tests TestCPPOptionsPreferSize -->

`PreferSize` asks for smaller code where faster code would be bigger.  On both processors smaller
functions are inlined, a [`memcpy`] (or `__builtin_memcpy`) of a constant count is copied in place
up to 8 bytes rather than 64, and loops aren't rotated or unswitched.  On the 65C64 divisions by a
constant aren't made multiplies, multiplies aren't narrowed, and a function's short return code is
jumped to rather than written at each return.  The program does the same either way.  It is the
whole program's.  `#!case TestCPPOptionsPreferSize` compiles one unit both ways on both processors:
a function inlined preferring speed is called preferring size, a 16 byte `__builtin_memcpy` becomes
a call of [`memcpy`] while an 8 byte one stays in place, and on the 65C64 `x / 10` of an
`unsigned short` is a multiply preferring speed and the runtime's division preferring size.

### Optimiser and debugger

`Debug` builds a project's code for the debugger: each named variable, parameters too, has a place
in its frame that always holds its value, nothing is inlined, every function keeps a frame of its
own, and there are no tail calls.  The rest is still optimised.  `Unoptimised` builds a project for
the debugger with no optimiser at all, so stepping follows every line as written.  Both are a
project's own, and give the same results as a build for speed (`#!case TestCPP65DebugModes`).
[Debug Records](debug.md) says what a debugger reads.

[`CCPPCompileOptions::mbInline`] (on) inlines small functions across a unit and across the
project's units; `Debug` turns it off.

### Program's profile

A W65C816 build of a solution is guided by the program's measured profile when there is one, the
file the IDE's Profile command writes beside the startup project: calls that ran often are inlined
first, byte divisions that ran often read a table, and frames are aligned where it saves cycles.
`UseProfile` `false` in the program's project, or `hcp65build -no-profile`, builds without it, and
`-profile <file>` on the plain command line names the file.  It is the whole program's, and
changes nothing on the 65C64.  [Building Programs](../building.md#programs-profile) has the
detail, and [Optimiser](../optimiser.md#profile-guided-optimisation) what it changes.

### Tail calls

With [`CCPPCompileOptions::mbTailCalls`] (on) a function that calls itself last is made a loop, and
on the 65C64 a call that is the last thing a function does, with its arguments in registers, is a
jump to the callee once the function's frame is gone.  The W65C816's jumps are turned on by
[`CCPPCompileOptions::mbW65C816TailCalls`], which is off: on the W65C816 only calls of a function
to itself are made loops.  Code for a debugger has neither.

### Maths tables

On the W65C816 the code's 8 and 16 bit multiplies, and the runtime's, read a table of products
(MathMult) in place.  The table must be in memory when the code runs: an HCP65 program finds the
kernal's.  `MathTables` `false` builds code that reads no table, for the kernal, its drivers and the
operating system, which run before the tables are loaded: the multiplies call the runtime's
table-free routines (`#!case TestIR816BackendMathSafe`).  It is the whole program's, and changes
nothing on the 65C64, which has a multiply instruction.

### 65C64's V, W and B

On the 65C64 [`CCPPCompileOptions::mbHomeV`], [`CCPPCompileOptions::mbHomeW`] and
[`CCPPCompileOptions::mbHomeB`] (all on) let a function keep values in V (when it needs no frame),
W and B, as more registers.  They change which registers hold a function's values; V is still kept
across a call.  They are there to compare the code with them and without.

### Missing functions

A function a program calls and no unit defines is a link error in `hcp65build`.  With `StubMissing`
(and in a program that drives [`CCPP65Builder`] itself, unless it calls
[`CCPP65Builder::SetStubMissing`] with `false`) the call is linked to a stub that stops the
processor, each one is a warning, and the program stops if it gets there
(`#!case TestCPP816SizeLsizeBugs`).  A module (a driver) is never checked: what it doesn't define it
imports from the kernal when it is loaded.

### For work on the compiler

<!-- tests TestCPPOptionsPrintIR TestCPPOptionsFunctionLimit -->

[`CCPPCompileOptions::mbPrintIR`] prints each function's IR to the standard error as it is compiled,
each after a line `#!text Function 1`, `#!text Function 2` and so on, and changes no code
(`#!case TestCPPOptionsPrintIR`).  [`CCPPCompileOptions::muiFunctionLimit`] writes only a unit's
first so many functions, to find one that is compiled wrongly: each function after them is refused
as C++ the compiler doesn't support (`#!case TestCPPOptionsFunctionLimit`).  Either compiles the
units one at a time.  [`CCPPCompileOptions::mbDebugMarkers`] (on) leaves markers in the IR that tell
a debugger where a variable's value is once it has left its frame slot; off, the code is the same
(`#!case TestCPP65DebugMarkersChangeNoCode`).

## Units, include directories and defines

<!-- tests TestIncludeDirectorySubDirectory TestMissingIncludeDirectory TestVisualStudioProjectCase TestVisualStudioProjectPlatform -->

Besides its options a build is given its units, the include directories they search and the
defines of each project (its own, or `-D` on the plain command line).  Each unit is
preprocessed on its own, with its project's defines and the target's predefined macros
([Lexical Conventions and the Preprocessor](lexical.md)).

An include directory finds a header in its sub directories when the `#include` names the path from
it (`#include "Sub/Deep.h"`), as a C++ compiler's `-I` does, and gives every unit the same header
(`#!case TestIncludeDirectorySubDirectory`).  A name that isn't there, or that leaves the directory
(`<Sub/../../Outside.h>`), isn't found in it.  A quoted name is looked for from the unit's own
directory first, as the Microsoft compiler looks, so `"Sub/../../Outside.h"` is found beside the
unit.  `hcp65build -I+` also lists every header below the directory when the build starts.

An include directory that doesn't exist holds nothing: adding it says so, and the units are compiled
as before (`#!case TestMissingIncludeDirectory`).

A Visual Studio project's sources are named as the files are on the disk, whatever case the project
writes them in, a directory at a time: `sub\unit.cpp` is `Sub/Unit.cpp`
(`#!case TestVisualStudioProjectCase`).  A source the project lists and the disk doesn't have is
still listed, under the name the project gives it.  A source with an `ExcludedFromBuild` of true,
for every platform or under a condition naming the platform the project is read for, is left out.
By default that platform is Win32, the one a host project's tests are read for when they are
compiled for the 65s, so their HCP65 units, which Win32 leaves out, stay out.  An HCP65 program's
own project is read as HCP65C816 ([`CCPP65Builder::SetProjectPlatform`], as `hcp65build` reads it),
so units left out only of the host builds stay in (`#!case TestVisualStudioProjectPlatform`).

### Include logs and preprocessed text

<!-- tests TestNoInclude TestOneInclude TestReinclude TestIncludeOutsideSeparators TestWritePostFile TestNoPostFile -->

A program that drives the preprocessor through [`CProject`] can ask for two records of each unit,
which `hcp65build` doesn't write:

- **The include log**: the unit, then every file an `#include` opened, indented by how deep it is.
  A header included three times is listed three times, though its include guard leaves the second
  and third empty and they include nothing more (`#!case TestReinclude`).  A unit with no `#include`
  lists itself alone (`#!case TestNoInclude`); one with one lists the header under it
  (`#!case TestOneInclude`).  A file an `#include` finds by its full path is one file, whichever
  separators its path is spelt with (`#!case TestIncludeOutsideSeparators`).
- **The preprocessed text**: with [`CProject::Init`]'s `bWritePostFile`, each unit's text after
  preprocessing, comments gone and headers in place, is written to `Post/<unit>` as it is processed
  (`#!case TestWritePostFile`).  Processed again it replaces the file whole.  Nothing reads it back;
  without the option no file is written (`#!case TestNoPostFile`).
