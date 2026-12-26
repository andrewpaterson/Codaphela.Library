# Debug Records

What a compiled unit tells a debugger about itself, and what is in the file a link writes for the
debugger: the directives the compiler writes into a unit's assembly, what each one means, how the
linker gathers them, and the `.debug` file's format.  This is enough to write a debugger, or a
profiler, that reads them, and to describe hand-written assembly so a debugger can follow it.  How
the HCP65 IDE's debugger uses them is on [Debugging](../../ide/debugging.md) and in its design,
[Debugger](../../ide/design/debugger.md).

A program's debug information has two parts:

- **The line table**: for each address, the source file and line its code is for, and a
  fingerprint of each function.  The `.line` and `.fingerprint` directives make it.
- **The debug records**: each function's name, entry and frame, the registers it saves, its
  variables and where each one is, the calls inlined into it, the globals and static locals, and
  every type they have.  The directives whose names start `.d` make them.

The assembler keeps both in the unit's object; the linker puts every object's at the addresses
where it placed that object, and writes them beside the program, `hello.exe.debug` for `hello.exe`.
The records are the same on both processors but for the registers they name and the bytes a call
pushes.

## Compiling with debug information

<!-- tests TestCPP65DebugMarkersChangeNoCode TestCPPDebugLineTableChangesNoCode TestCPP65DebugNoLineTable -->

A unit is compiled with its debug information when the build has a line table
([`CCPP65Builder::SetLineTable`]).  `hcp65build`, and so the IDE, always sets it, for every
configuration, Release too: every program it builds has its `.debug` file.  Without it the unit's
assembly has none of the directives on this page.

Debug information never changes the code.  The directives sit between the instructions and assemble
to no bytes.  To write them, the back ends put source and place markers among the instructions
(below).  The markers stay in a function's code until it is finished, and where the back end reads
the code's text before then, it skips them.

This is checked.  [`CCPPBuild::SetCheckDebugCode`] turns the check on; a TestCppCompiler65Lib run
turns it on when `TEST_CPP65_SAME_CODE` is set.  Then [`CCPPBuild::Generate`] compiles every unit
that has the line table a second time, with [`CCPPCompileOptions::mbDebugMarkers`] off, so that no
variable's place is followed.  It compares the two units line by line.  It leaves out only the lines
the markers make: `.dvariable`, `.drange`, `.dinline`, `.dinspan`, `.dtype`, `.dmember`,
`.fingerprint`, the `__dbg` labels and comments.  A line that differs is an error.

Release programs whose variables are promoted out of memory give the same code, on both processors
(`#!case TestCPP65DebugMarkersChangeNoCode`).  A unit compiled with the line table and without has
the same code too, once the lines the line table adds are left out (`.line` as well as those above)
(`#!case TestCPPDebugLineTableChangesNoCode`).

How a project is optimised for the debugger is a separate choice, the `Debug` and `Unoptimised`
options ([Compile Options](options.md#optimiser-and-debugger), [Building Programs](../building.md)).
They change the code, and what the records can say about it
([What an optimised build keeps](#what-an-optimised-build-keeps)).  They don't need the line table:
compiled for the debugger without one, a unit keeps its variables' slots as it would with one, a
member function's `this` among them, and has no records (`#!case TestCPP65DebugNoLineTable`).

## Line table

`.line "file", line` says that the code from here on is for that line (counted from 1) of that
file, until the next `.line` or the end of the section.  The compiler writes one before the code of
each statement whose line differs from the last one written, with the file's full name; a backslash
or a quote in the name is escaped with a backslash.  The code of a call inlined from the same unit
is at the inlined function's own lines; a function inlined from another unit's code has no lines in
this unit, so its code counts as the line of the call.  An assembly unit (`.asm`) needs no `.line`:
each of its own lines that writes bytes is a line of the table
([`CAsm65BaseAssembler::SetSourceFile`]), so assembly can be stepped as C++ can.

`.fingerprint "label", hash, time` follows each function's code.  The hash is a 32 bit FNV-1a hash
of the function's IR as the front end finished it, before it is optimised, and the time is when the
unit was compiled (seconds since 1970).  The same code gives the same hash in every build.  The
profiler uses it to tell whether a function's profile is still of the same code
([Listings and Profiles](listings.md)); the debugger doesn't read it.

## Directives

Each directive is allowed only when assembling an object.  A name or a file is a string in quotes;
a type is its index among the unit's `.dtype`s, -1 for none; a label is one in the unit's sections;
a line is counted from 1.

| Directive | Means |
|---|---|
| `.line "file", line` | The code from here is for this line of this file. |
| `.fingerprint "label", hash, time` | The function at the label, its hash and compile time. |
| `.dfunction "name"[, entry[, type]]` | A function starts here: its name, how it is entered, and what it returns. |
| `.dframe none` | Its prologue ends here, and its frame address is found by following its instructions. |
| `.dframe R, offset` | Its prologue ends here, and its frame address is register `R` plus `offset`. |
| `.dframe [R + offset], adjust` | Its prologue ends here, and its frame address is the address held at `R` + `offset`, plus `adjust`. |
| `.dsaved R, offset` | It saved register `R` for its caller at its frame address plus `offset`. |
| `.dsaved [address], bytes, offset` | It saved `bytes` of memory at `address` (a pseudo register it keeps) at its frame address plus `offset`. |
| `.dbase R` or `.dbase frame` | Its variables' offsets are from register `R`, or from its frame address (when left out). |
| `.dend` | The function ends here, before code with no records. |
| `.dvariable local\|parameter, "name", type, where, offset, first, last[, inline]` | A variable of the function (or of one of its inlines), where it is, and the lines it is in scope. |
| `.drange from, to, place...` | Where the last variable is from label `from` up to label `to`. |
| `.dinline parent, "name", "file", line` | A call inlined into the function. |
| `.dinspan from, to` | The last inline's code, from label `from` up to label `to`. |
| `.dglobal "name", type, label` | A global, or a class's static data member, at the label. |
| `.dstatic "name", type, label[, inline]` | A static local of the function (or of one of its inlines) at the label. |
| `.dtype index, "key", "name", kind, flags, bytes, target, count` | The unit's `index`'th type. |
| `.dmember kind, "name", type, value, bit offset, bits` | A member of the last type. |

The registers are named as each processor names them: `S`, `D`, `C`, `X`, `Y` and `P` on the
W65C816; `S`, `V`, `W`, `A`, `B`, `X`, `Y` and `P` on the 65C64.  The assembler reads the
directives in [`CAsm65BaseAssembler`] and keeps them as [`CAsmDebugRecords`]; the compiler writes
the types, variables and globals with [`CCPP65DebugWriter`], and each back end writes its frames.

In a unit's assembly a function's `.dfunction` follows its label, and its `.dframe`, `.dsaved` and
`.dbase` the last instruction of its prologue.  After its code come its `.dvariable` lines (each
followed by its `.drange` lines), its `.dstatic` lines, its `.dinline` lines (each followed by its
`.dinspan` lines) and its `.fingerprint`.  A global's `.dglobal` follows its label.  The unit's
`.dtype` lines, each followed by its `.dmember` lines, come after the last function's code.

### Functions

<!-- tests TestCPP65DebugFrames -->

`.dfunction` names a function as C++ writes it, qualified and without its parameters: `Sum`,
`NS::Twice`, `CShape::CShape`, `CShape::~CShape`, `CShape::operator +`, and a template's instance
with its arguments (`CArrayTemplateBase<long long, CArrayBlock>::Get`).  Overloads share a name.
The function starts at the directive and ends at the next `.dfunction`, at a `.dend`, or at the end
of its section, so a section may hold several (`#!case TestCPP65DebugFrames`).

The entry says what the call pushed just below the function's frame address, so a debugger can
find its caller:

| Entry | Called by | W65C816 | 65C64 |
|---|---|---|---|
| `long` (when left out) | `jsl`, or `jsr` on the 65C64 | 3 bytes of return address | 4 bytes |
| `short` | `jsr` | 2 bytes, in the function's own bank | 4 bytes |
| `interrupt` | an interrupt, `cop` or `brk` | 3 bytes of return address, then P | 4 bytes, then P (2 bytes) |
| `userinterrupt` | a kernel's interrupt from user mode | as `interrupt`, its caller in user mode's memory | as `interrupt` |

The compiler writes only `long`: it gives the entry when the function returns something, followed by
the type it returns, so a debugger can show what it returned (`.dfunction "Triple", long, 0`), and
leaves both out for a function that returns `void`.  The other entries, and `.dend`, are for
hand-written assembly: the HCP65 kernal's interrupt and kernal call stubs, and its routines called
by `jsr`, describe themselves with them.  Libc65's system call stubs are entered by `jsl`, and have
a `.dfunction` with the entry left out.

### Frames

<!-- tests TestCPP65C64DebugFrames TestCPP65DebugFramelessParameters
TestCPP65DebugEpilogueVariables TestIR65BackendDescribeFrame -->

A call's **frame address** is S as its caller had it just before the call: the return address is
just below it.  It doesn't move while the call runs, so whatever a function keeps in memory is at
a fixed distance from it.  A function's records say how to find it while the function's body runs,
from the end of its prologue (the `.dframe`) to its end; in the prologue, and once an epilogue has
begun, a debugger follows the instructions instead ([the frame
model](../../ide/design/debugger.md#frame-model)).  A function with no `.dframe` is followed
from its start.

| Kind | W65C816 | 65C64 |
|---|---|---|
| A frame of its own | `.dframe D, n`, `.dsaved D, -4`, `.dbase D` | `.dsaved V, -7`, `.dframe V, n`, `.dbase V` |
| An aligned frame, S kept in it | `.dframe [D + k], 5`, `.dsaved D, -4`, `.dbase D` | None |
| No frame, V kept as a home | None | `.dsaved V, -7`, `.dframe none` |
| No frame | `.dframe none`, `.dbase D` | `.dframe none` |
| A prologue the passes changed | As no frame | `.dframe none` |
| Pseudo registers kept for the caller | None | `.dsaved [address], 4, offset` for each |

On the W65C816 `n` is what the prologue took from S plus 5, the 3 bytes of `jsl`'s return and the 2
of the caller's D, which is saved just below the return address.  An aligned frame keeps S, as it
was after `phd`, at `D + k`.  The variables are always from D.  On the 65C64 `n` is the frame's
bytes plus 8, the 4 bytes of `jsr`'s return and the 4 of the caller's V, saved just below it.  A
65C64 function with a frame has its variables from V; one without has them from its frame address,
so a parameter it was passed on the stack is read where its caller pushed it
(`#!case TestCPP65DebugFramelessParameters`).  Each 4 byte unit of the pseudo registers from `$80`
that a 65C64 function pushes for its caller is a `.dsaved` of memory, below the caller's V.

In a Debug build every function with variables has a frame; `Twice` in a Debug 65C64 build is
described so (its frame address V + 12, its variables from V, its caller's V at -7):

```text
		.dsaved V, -7
		.dframe V, 12
		.dbase V
```

A Release build keeps a frame only where one is needed: a function with no frame is followed, and
one that keeps a value in V across its calls saves the caller's V and is followed
(`#!case TestCPP65C64DebugFrames`).  The W65C816's frames are told apart in the same way
(`#!case TestCPP65DebugFrames`).  A variable is read from its function's frame however far its
epilogue has gone: once the caller's D or V is back in the register, the debugger works out where
the base was from the frame address (`#!case TestCPP65DebugEpilogueVariables`).

A function whose arguments come in registers has a stub at its label that takes arguments pushed on
the stack into the registers.  On the W65C816 the stub runs on into the function's body, and the two
are one function.  On the 65C64 the stub calls the body when the function also takes arguments on
the stack, and otherwise runs on into it, so the body, at the label with its register suffix (`.a`,
`.ab` or `.aby`), always has a `.dfunction` of its own, with the same name, and the variables are
the body's (`#!case TestCPP65C64DebugFrames`).

### Variables

<!-- tests TestCPP65DebugVariables -->

`.dvariable` describes one of the function's parameters (`parameter`) or locals (`local`), in this
order: `this` first, then the parameters, then the locals as their declarations are compiled.  Its
lines are where it is in scope, in its function's file: a parameter (and `this`) from the function's
first line to its last; a local from the line of its declaration to the last line of the block, or
the statement (a `for`, a range `for`, an `if`, a `switch`, a `while` or a handler), that it is
declared in (`#!case TestCPP65DebugVariables`).  A debugger shows the variables in scope at a line,
an inner one hiding an outer one of the same name.  The members of an anonymous union are variables
of their own, at its place and their offsets in it.

Where the variable is:

| Where | Means |
|---|---|
| `frame` | At the function's base (`.dbase`) plus `offset`, for the whole function. |
| `indirect` | At the address held at the base plus `offset`: a parameter left where it was passed, its address kept in the frame. |
| `ranges` | Where the `.drange` lines after it say, and nowhere else ([Where a value is](#where-a-value-is)). |
| `none` | Nowhere a debugger can read. |

In a Debug build each named variable and parameter has a place in the frame of its own that
always holds its value: a parameter is copied there from where it was passed.  An object passed as
a parameter, by its address or in the bytes its caller pushed, and the parameters of a variadic
function, stay where they were passed, and the frame keeps their address: they are `indirect`.  A
local whose `alignas` asks more than the frame's alignment is `none`, as where it is in its slot is
only known when the code runs.

### Where a value is

<!-- tests TestCPP65DebugRegisterVariables TestCPP65DebugReleaseThis -->

A variable whose place moves (`ranges`) has one `.drange` for each stretch of code in which its
value is in one place, from the label `from` up to, not including, the label `to`.  The labels are
`__dbg` and a number the unit counts up, put in for the debugger only: nothing jumps to them.
Outside its ranges a variable isn't kept anywhere, and a debugger shows it `(optimised away)`.

| Place | The variable is | Written by |
|---|---|---|
| `frame, offset` | At the function's base plus `offset` | Both |
| `register, R` | In register `R` | The W65C816 (`X`); the 65C64 (`X`, `Y`, `V`, `W`, `B`) |
| `address, n` | At address `n`: one of the 65C64's pseudo registers, `$00` to `$FF` | The 65C64 |
| `value, n` | Nowhere: its value is the constant `n` (its bits) | Both |
| `frameaddress, offset` | Nowhere: its value is the address of the function's base plus `offset` (a pointer to something in the frame) | Both |
| `memory, R, offset` | At register `R` plus `offset` | Hand-written assembly only |

A variable in a register has no address, and a debugger writes a new value to the register itself,
in the innermost call only: a caller's register is wherever its callee saved it
(`#!case TestCPP65DebugRegisterVariables`).  In an optimised member function `this` has no place in
the frame: it is described where its value is, and its members are read through it
(`#!case TestCPP65DebugReleaseThis`).

### Markers while a function is written

<!-- tests TestIRLineMarkers -->

While a function is written, each back end writes marker lines among its instructions: a source
marker (`;@` and the source token) where the instructions' source changes, and a place marker
(`;#`, a variable's number and its place) where a variable's place changes.  The passes that work
on the written code ([`CIRLineMarkers`]) keep them with the line after them:

- a line taken out gives its markers to the next line kept;
- of several source markers before one line, only the last is kept, since the code of the others
  has gone;
- every place marker is kept, in the order written;
- a line added for an instruction (a `wth` written before an `add`) has that instruction's markers
  before it.

Then the source markers become `.line` directives (and a listing's comments), and the place markers
become `__dbg` labels and `.drange` lines (`#!case TestIRLineMarkers`).

### Inlined calls

<!-- tests TestCPP65DebugReleaseInlined -->

Each call inlined into a function has a `.dinline`, in the order the inliner made them; an inline's
index is its place among its function's `.dinline`s, from 0.  `parent` is the inline the call was
in, -1 for the function itself, so calls inlined into an inlined function nest.  The name is the
inlined function's as `.dfunction` gives it, or, for a function the unit didn't write (inlined from
another unit's code), its label (`_Triple__Fii`).  This is on purpose: the unit has the label of
such a function and not its C++ name, so the IDE's call stack shows the label for an inlined call of
one.  The file and line are those of the call.  Its `.dinspan` lines are the code that is its, which
may be in several pieces.

The inlined function's variables are `.dvariable`s of the function it was inlined into, with the
inline's index last, and its static locals `.dstatic`s with the index.  So a debugger shows an
inlined call as a call of its own, with its own variables and statics, above its caller, which is at
the line of the call (`#!case TestCPP65DebugReleaseInlined`).  A function the optimiser copies for a
constant argument has its variables too, described in each copy with code of its own; a copy inlined
everywhere leaves no code to describe.

### Globals and static locals

`.dglobal` describes a global, or a class's static data member, by its name as C++ writes it,
qualified (`NS::giCount`), at its label.  `.dstatic` describes a function's static local by its own
name, at its label; it is the function's (or its inline's) alone, so a debugger finds it only in
that function (`#!case TestCPP65DebugVariables`).

### Types

`.dtype` gives the unit's types, numbered from 0 in the order the unit first needed them: every
type a variable, a global or a function's result has, and every type those need.  A type's own
`const` and `volatile` are left out (a `const int` global has the type `int`), and a key leaves
them out at every level, so `char*` and `const char*` are one type, in a unit and in the linked
program, named as the first of them described: a debugger may show one as the other.  Each has:

- **key**: what names it the same in every unit.  A class or an enum is its name and where it is
  defined, or declared in a unit that only declares it, `CAbstractFile@AbstractFile.h(30)` (the
  file's short name and the line), so two local classes of one name are different types.  A class
  declared in a header and defined in a unit is two types: `SPair@Pair.h(1)` in the units that see
  only the declaration and `SPair@Main.cpp(2)` in the one that defines it.  A template's instance is
  keyed by the template's place, so it is one type in every unit; a pointer is `*` and its target's
  key, a reference `&` or `&&` and its target's, an array `[n]` and its element's; any other type is
  its name.
- **name**: as C++ writes it (`CShape*`, `int[3]`).  A `typedef` isn't a type of its own.
- **kind**: `void`, `bool`, `integer`, `float`, `enum`, `pointer`, `reference`, `array`, `class` or
  `function`.  A pointer to a member and `std::nullptr_t` are `pointer`s with no target.
- **flags**: 1, signed; 2, shown as a character (`char`, `signed char`, `unsigned char`,
  `wchar_t`, `char16_t`, `char32_t`); 4, a union; 8, a class only declared where it was described.
- **bytes**: its size; 0 for a function, or a class only declared.
- **target**: what a pointer points at, what a reference refers to, an array's element, an enum's
  underlying integer type; -1 for none.
- **count**: an array's elements.

`.dmember` lines after a `.dtype` are its members.  A class has its bases (`base`, at their offsets;
virtual bases where a complete object of the class has them), its vtable pointer (`vtable`, no name
and no type, at its offset) and its named fields (`field`, at their offsets in bytes, with a
bit-field's first bit and its width), but not its static data members.  An enum has its enumerators
(`enumerator`, no type, its value).  A class with a base, a vtable pointer, a bit-field and an enum
field has four members, and the enum two (`#!case TestCPP65DebugVariables`).

### An example

`Twice` from a W65C816 Release build with inlining, `Triple` (another unit's) inlined into it at
line 34 (the file's full name is shortened here):

```text
_Twice__Fi:
		.dfunction "Twice", long, 0
		.width (A, X), 16
		.relax
		lda [S + 4]
		.global _Twice__Fi.a
_Twice__Fi.a:
		phd
		pha
		tsc
		sec
		sbc 26
		tcs
		tcd
		.dframe D, 33
		.dsaved D, -4
		.dbase D
__dbg2:
		.line "/path/to/Main.cpp", 33
		lda [_gi + 0]:24
		clc
		adc [D + 27]
		sta [D + 23]
__dbg3:
__dbg5:
		.line "/path/to/Main.cpp", 34
		asl A
		asl A
		sec
		sbc [D + 23]
		tax
__dbg4:
		inx
		txa
		tay
		tdc
		clc
		adc 28
		tcs
		tya
		pld
		rtl

		.dvariable parameter, "x", 0, ranges, 0, 31, 36
		.drange __dbg2, __dbg3, frame, 27
		.dvariable local, "y", 0, ranges, 0, 33, 36
		.drange __dbg3, __dbg4, frame, 23
__dbg6:
		.dinline -1, "_Triple__Fii", "/path/to/Main.cpp", 34
		.dinspan __dbg5, __dbg6
		.fingerprint "_Twice__Fi", 1756976007, 1796397333
		.dtype 0, "int", "int", integer, 1, 2, -1, 0
```

The frame address is D + 33: the 26 bytes taken from S, the 2 of the pushed A, and 5.  `x`, passed
in A and pushed by the prologue, is at D + 27 while its value is live, and `y` is at D + 23 from
where it is stored until the inlined code has read it.

## What an optimised build keeps

<!-- tests TestCPP65DebugModes TestCPP65DebugRelease TestCPP65DebugValuesEverywhere -->

Every build describes every function's frame, so the stack can be walked at every instruction:
TestCppCompiler65Lib walks each program it builds with records at every step and compares the walk
with the calls really made ([`CAsm65FrameCheck`]).  What differs is the variables.

| Build | Its variables | Inlining | Frames |
|---|---|---|---|
| `Debug` ([`CCPPCompileOptions::mbDebuggable`], the rest optimised) | Each named variable and parameter in a frame place of its own that always holds its value: `frame` or `indirect` | None | Every function with variables has one; no tail calls |
| `Unoptimised` | As `Debug`, and every line is stepped as written | None | As `Debug` |
| Release | Where the optimiser left them: `frame`, `ranges` or `none` | Inlined calls are described | Only where needed; on the 65C64 tail calls |

The three give the same results, on both processors, and the stack walks at every step of each
(`#!case TestCPP65DebugModes`).

A Release build describes, without changing any code:

- a variable that stays in memory for the whole function, an array, an object or one whose address
  is taken, as `frame`; so too a parameter whose address is taken, or an object its caller pushed,
  where it was passed;
- a variable or parameter the optimiser keeps as values, `this` among them, as `ranges`: where each
  value is while it is live, or the constant it is;
- each inlined call, with its variables and statics ([Inlined calls](#inlined-calls)).

It loses:

- while a variable's value is only in A, or folded into an address, it has no range; a variable
  the optimiser splits into values (a 65C64 array kept as its elements' values) is `none`;
- an object passed by its address has no place of its own in a Release build: `none`;
- a variable before its first value and after its value's last use;
- the line of code the optimiser took out or moved: a line whose code all went has no address in
  the line table;
- on the 65C64, a function that ends in a jump to another (a tail call) has left the stack by the
  time the other runs, so it isn't in a walk from there.

Of `main` in a Release build, the array, the object and the `int` whose address is taken are in the
frame, and an `int` the optimiser folds is its value (`#!case TestCPP65DebugRelease`).  Once the
call taking the `int`'s address is inlined, the `int` too is only values, described by its ranges.

A Release variable never shows a value it doesn't hold: a frame place is described only while it is
the variable's alone, and a register only while the value is live in it.  Built Release, with and
without inlining, every variable a debugger can read at every step holds a value it held at some
point of the same program built Debug (`#!case TestCPP65DebugValuesEverywhere`).

## How the linker gathers them

<!-- tests TestCPPDebugLinkedRecords -->

[`CAsm65Linker::BuildDebugInfo`] makes a program's debug information from its objects once it has
placed their sections:

- each source line at its address in a placed section, and a line 0 (no line) at the end of each
  section that has lines, so code after it isn't taken for its last line;
- the fingerprints of each object that has a placed section;
- each placed function, with its variables, ranges, saved registers and inlines, at its addresses;
  each placed global, and each static local whose function is placed.  The records of what the
  linker leaves out (an unused function, the copies of a shared function it didn't keep) go with it;
- every type, kept once however many units describe it, by its key.  A class only declared where
  one unit described it is replaced by another unit's full description.  Type indices are the
  program's, not the unit's.

`#!case TestCPPDebugLinkedRecords` links two units on both processors and finds the line 0 at the
end of a function's section, no record of a function the linker left out, and a template's instance
that one unit uses only by a pointer (only declared there) kept once, with the other unit's members.

Where two sections of one object are placed one after the other, the line 0 at the end of the
first and the first line of the second are at the same address, and the line 0 wins: the second
function's first instruction has no line, so a debugger finds no line there.

The program's records are for the processor its objects were assembled for.  A module's are
written as if it were loaded at 0, and the IDE moves them to where the kernal loaded it
([`CAsmDebugInfo::Move`]).

## Debug file

`hcp65build` writes the debug information beside the program, its name with `.debug` added:
`hello.exe.debug`, `OS.SYS.debug`, `UART.DRV.debug`.  [`CAsmDebugInfo`] writes and reads it; a
debugger written in C++ can link AssemblerLib and read it with that, and Assembler65Lib for what the
records' numbers are on the 65's processors ([`Asm65DebugProcessor`]).

The file is a BaseLib chunk file ([`CChunkFile`]): a header, then named chunks, each read by its
name, in the order below (the chunk file's own headers, indices and table of names are BaseLib's).
Inside a chunk an int8 is a byte, an int32 4 bytes, an int64 8 bytes, a bool a byte, all
little-endian, and a string as [`CChars`] writes one.  Each chunk after a header starts with an
int32 count, then that many entries, each the fields given, int32 unless said.  An index is an
entry's place in its chunk, from 0; 0xFFFFFFFF is none.  Once linked a place's section is
0xFFFFFFFE and its offset is the address.

| Chunk | Holds |
|---|---|
| `Header` | The string `Asm65LineTable` and the version, 1. |
| `Files` | Each file's full name. |
| `Lines` | Address, file index, line, order: where a line's code starts, the last added of those at one address being the one.  Sorted by address. |
| `Fingerprints` | Label (a string), hash, time (int64). |
| `DebugHeader` | The string `Asm65DebugRecords`, the version, 8, and the processor (int8): 1 the W65C816, 2 the 65C64. |
| `Functions` | Name; start (section, offset); end; end of the prologue; entry (int8); frame kind (int8); frame register (int8); frame offset; frame adjustment; base register (int8, 255 the frame address); first saved, number saved; result type; first variable, number of variables; first inline, number of inlines. |
| `Variables` | Name; type; where (int8); parameter (bool); offset; first line; last line; inline (-1 for the function's own); first range, number of ranges. |
| `Globals` | Name; type; place (section, offset); function (none for a global); inline. |
| `Types` | Key; name; kind (int8); flags (int8); bytes; target; count; first member, number of members. |
| `Members` | Name; kind (int8); type; offset or value (int64); first bit (int8); bits (int8). |
| `Saved` | Register number, or address; memory (bool); bytes (int8); offset. |
| `Ranges` | From; to; place (int8); register (int8); offset; value (int64). |
| `Inlines` | Name; file; line; parent; first span, number of spans.  Then a count of spans, each from and to. |

A function's variables, saved registers and inlines, a variable's ranges, a type's members and an
inline's spans are each consecutive entries of their chunk.  The numbers the fields hold:

| Field | Values |
|---|---|
| Entry | 0 `long`, 1 `short`, 2 `interrupt`, 3 `userinterrupt` |
| Frame kind | 0 followed, 1 a register plus the offset, 2 the address held at a register plus the offset, plus the adjustment |
| Where, place | 0 `none`, 1 `frame`, 2 `indirect`, 3 `ranges`, 4 `register`, 5 `memory`, 6 `address`, 7 `value`, 8 `frameaddress` |
| Type kind | 0 `void`, 1 `bool`, 2 `integer`, 3 `float`, 4 `enum`, 5 `pointer`, 6 `reference`, 7 `array`, 8 `class`, 9 `function` |
| Member kind | 0 `base`, 1 `field`, 2 `vtable`, 3 `enumerator` |
| W65C816 registers | 0 S, 1 D, 2 C, 3 X, 4 Y, 5 P |
| 65C64 registers | 0 S, 1 V, 2 W, 3 A, 4 B, 5 X, 6 Y, 7 P |

A file of another version isn't read: every build writes its debug information again.

## How the IDE's debugger uses them

<!-- tests TestCPP65DebugStack TestCPP65DebugValues TestCPP65DebugWindows -->

The IDE reads a program's `.debug` file when a build finishes ([`CIDELineTables`]) and uses each
part of it so:

| Part | Used for |
|---|---|
| The line table | Source breakpoints, stepping a line, the line each call is at ([breakpoints and line tables](../../ide/design/debugger.md#breakpoints-and-line-tables), [stepping](../../ide/design/debugger.md#stepping)) |
| Functions, frames and saved registers | Walking the stack: the Call Stack ([`CAsm65StackWalker`], [a stop](../../ide/design/debugger.md#a-stop-walking-the-stack)) |
| Variables and ranges | Locals, Autos and the Call Stack's parameters ([the windows](../../ide/debugging.md#locals-autos-and-watch)) |
| Globals and static locals | Watches, and what a name means at a line |
| Types | How a value is shown and edited, its members ([`CCPP65DebugValues`], [`CCPP65DebugWatch`]) |
| Inlines | An inlined call's row, and stepping over or out of it |
| A function's result type | What it returned, just after a step out |

Stopped in a recursion, the stack walks back through each call to `main` and the start-up (which has
no records), each call's variables read where its records say, on both processors, Debug and
Unoptimised (`#!case TestCPP65DebugStack`).  Values are shown as their types say (enums by their
enumerators, a pointer to an object by its dynamic class, bit-fields, arrays) and can be edited
(`#!case TestCPP65DebugValues`); the Call Stack, Locals and Autos, and what a function returned, are
made from the records (`#!case TestCPP65DebugWindows`).
