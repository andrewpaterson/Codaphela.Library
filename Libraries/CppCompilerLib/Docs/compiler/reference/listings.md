# Listings and Profiles

A build can write two kinds of file beside its program.  A *listing* is a unit's assembly with each
C++ source line as a comment above the code compiled from it: the IDE reads a build's listings to
show the code under each line.  A *profile* is what a run of the program measured: each function's
calls and cycles, each source line's, and each call site's.  A later build for the W65C816 can be
guided by it.  [Listings, Profiling and Testing](../testing.md) is the overview of the tools that
make them.

## Writing listings

<!-- tests TestCPP65GeneratorListing -->

`hcp65build` writes a listing of every C++ unit it compiles, so the IDE's builds always have them.
A solution's go in `Listing/<platform>/<configuration>` beside it;
a plain command line's go where `-listings` says ([Building Programs](../building.md)).  Both are
written with the line table on, so the listings carry the `.line` directives the IDE needs
([Listing index](#listing-index)).  A program that drives the compiler from C++ asks for
them with [`CCPP65Builder::SetListingDirectory`], and for the line table with
[`CCPP65Builder::SetLineTable`].  The compiler's test suites take a directory from
`TEST_PROJECT65_LISTINGS` and `TEST_CPP_CONFORMANCE_LISTINGS`.

A listing is named for its unit: the unit's file name with `.lst` in place of its extension.  Where
it is in the listing directory depends on how the unit reached the builder
([`CCPPBuild::GetListingPath`]):

- **A project's unit** is in a folder with its project's name, at the unit's path in the project.
  `Chars.cpp` of BaseLib is listed as `BaseLib/Chars.lst`, and its `Sub/Chars.cpp` would be
  `BaseLib/Sub/Chars.lst`.  So units of one name in two projects, or in two folders of one, are all
  listed (`#!case TestCPP65JobsSameNames`).
- **A source given as text** is in no project, and its listing is directly in the directory:
  `Listed.cpp` is `Listed.lst` (`#!case TestCPP65GeneratorListing`).

Two units of one folder whose names differ only in the extension, `Util.c` and `Util.cpp`, have one
listing between them, the last one written.

What was in the directory before is cleared in one of two ways:

- A build that can use the last build's objects deletes the `.lst` files that are none of its
  units', in the folders too, and leaves every other file.
- Any other build by `hcp65build` or the IDE deletes the whole directory first, whatever is in it: a
  solution's build with `-rebuild`, and a plain command line that compiles without linking a program.
  So don't give `-listings` a directory that holds anything else.

Every way a unit reaches the builder is listed: a project's units, a source given as text, and a
unit linked in with [`CCPP65Builder::LinkWith`].  These units have no listing:

- a unit that compiles to no code (all of it left out by `#if`);
- a unit of assembly, such as Libc65's `.asm` files.

A unit that `#error` stops still has its listing, of the code of the functions before the
`#error`, though the build fails.

A listing isn't one of the [compile options](options.md): it changes nothing in the code.  The
listing is the assembly the unit compiles to, with comment lines added; without the comments it is
the same text as the unit compiled with no listing, on both processors
(`#!case TestCPP65GeneratorListing`).  The comments can be had without a file
([`CCPPBuild::SetListing`]), as the compiler's tests do to look at a unit's code.

## What a listing holds

A listing is the unit's assembly as the assembler is given it: every section, label, directive and
instruction the unit has, in order.  [Assembly Output](output.md) says what those are (the sections
and their names, the directives and which labels are public); [Calling Conventions](calling.md)
says what the code does with registers and frames.  The assembler's syntax is on
[Assembler](../../65c64/assembler.md) and [W65C816 Assembler](../assembler-w65c816.md).

It is written before the unit is assembled and linked, so it has no addresses and no bytes.  Where
each line's code was placed is in the program's line table, in its `.exe.debug` file
([Debug Records](debug.md)); where each section was placed is in the linker's map.

Each line of a listing is one of these:

| Line | Written | Is |
|---|---|---|
| `\t\t.section text._Sum__FPii` | Always | The start of a function, global, table or string literal ([Sections](output.md#sections)). |
| `_Sum__FPii:` | Always | A label, in the first column: a function's labels, a place in its code (`L5`), a global. |
| `\t\tlda [S + 8]` | Always | An instruction, after two tabs. |
| `\t\t.global _Sum__FPii` | Always | Any other directive ([Directives](output.md#directives)), after two tabs. |
| `\t\t; Test.cpp(4): for (...)` | Always | The C++ line the code after it is for ([Source lines](#source-lines)). |
| `\t\t.line "/Src/Test.cpp", 4` | Line table | The same line for the line table, the file's full name in quotes. |
| `__dbg0:` | Line table | A label the debug records name. |
| `\t\t.dfunction "Sum"` and the other `.d` records | Line table | A debug record ([Debug Records](debug.md)). |
| `\t\t.fingerprint "_Sum__FPii", 951599100, 1796397333` | Line table | After a function's code: its label, the hash of its code and when it was compiled. |
| An empty line | Always | After each function's code. |

`\t` is a tab.  The functions come first, in the order the unit writes them, then the unit's data,
its tables and its string literals.  On the W65C816 each function's plain label is followed by
`.width (A, X), 16` and `.relax`; the 65C64's code has neither.

The `.fingerprint`'s hash (in decimal) is a 32 bit FNV-1a hash of the function's IR as it was
before it was optimised, so the same code gives the same hash in every build; its time is in
seconds since 1970.  A profile keeps both, to tell whether a function it measured is still the
code being built ([Profile file](#profile-file)).

## Source lines

<!-- tests TestCPPListingLineDirective -->

Where the source of the code changes to another line, the listing has a comment line: two tabs, a
semicolon, the source file's name without its directory, the line's number from 1 in brackets, a
colon, and the line's text without its indent.  With the line table on, a `.line` directive comes
just before the comment, with the file's full name (a backslash or a quote in it escaped with a
backslash) and the same number.  Code is listed under the comment before it.

- **A line's code in several places** has a comment at each.  A `for` loop's condition comes before
  its body, and its step after it, so the loop's line is listed again after the body's lines
  (`#!case TestCPP65GeneratorListing`).  The same line twice in a row has one comment.
- **Code with no line** comes before the first comment: a function's stack entry and its prologue.
  The prologue's last few instructions may be listed under the function's first line
  (`int main(void)`), when they set up what its statements use, such as a local array's address.
  The epilogue is listed under the line before it.
- **A line whose code is gone** has no comment: a call that was inlined, with nothing of its own
  left, or a statement the optimiser removed.
- **A line of a header** is listed by the header's name, `Head.h(10)`, in each unit whose code it
  is in: an inline function's, a template's.
- **The numbers are the file's own lines**: a `#line` directive doesn't change them, nor the file's
  name, though it changes `__LINE__` (`#!case TestCPPListingLineDirective`).

This program's `Sum`, on each processor:

```cpp
int Sum(int* p, int n)
{
	int t = 0;
	for (int i = 0; i < n; i++)
	{
		t += p[i];
	}
	return t;
}
```

On the 65C64:

```text
		.section text._Sum__FPii
		.global _Sum__FPii
_Sum__FPii:
		cpy B, [9 + S]
		cpy A, [5 + S]
		.global _Sum__FPii.ab
_Sum__FPii.ab:
		psh V
		cpy V, A
		cpy W, B
L1:
		; Test.cpp(4): for (int i = 0; i < n; i++)
		cpy A, 0
		cmp A, W
		braso (n, v), L5
		cpy Y, 0
		bra L3
L5:
		cpy Y, 0
		cpy X, 0
L2:
		; Test.cpp(6): t += p[i];
		add Y, [V]
		; Test.cpp(4): for (int i = 0; i < n; i++)
		add X, 1
		add V, 4
		cmp X, W
		braso (n, v), L2
L3:
		; Test.cpp(8): return t;
		cpy A, Y
L4:
		pul V
		ret
```

On the W65C816, from the register entry on (the stack entry before it loads A, X and Y from the
stack):

```text
_Sum__FPii.axy:
		phd
		phy
		phx
		pha
		...
		sta [D + 39]
		; Test.cpp(4): for (int i = 0; i < n; i++)
		sec
		lda 0
		sbc [D + 37]
		...
		ldx 0
L2:
		; Test.cpp(6): t += p[i];
		lda [[D + 23]:24]
		clc
		adc [D + 27]
		sta [D + 27]
		; Test.cpp(4): for (int i = 0; i < n; i++)
		inx
		...
		bmi L2
		lda [D + 27]
		sta [D + 29]
L3:
		; Test.cpp(8): return t;
		ldy [D + 29]
		lda [D + 39]
		tcs
		tya
		pld
		rtl
```

## Inlined code

<!-- tests TestCPP816ListingInlinedFromUnit TestCPP816LocalSymbols -->

A function inlined from the same unit is listed by its own lines: its code in the caller is under
the callee's comments, and the call's line is listed again for the code after it.  With
`int Square(int x) { return x * x; }` inlined into `Sum`, `Sum`'s loop body reads:

```text
		; Test.cpp(11): t += Square(p[i]);
		cpy Y, [[4]]
		; Test.cpp(3): return x * x;
		cpy A, Y
		cpy B, Y
		cpy W, 0
		mul
		cpy A, Y
		; Test.cpp(11): t += Square(p[i]);
		add V, A
```

On both processors a unit also inlines the small functions of the units compiled before it (the
imports).  An imported function comes as IR without its source positions, so its code is listed
under the line that calls it, never by the other unit's file or lines.  `Main.cpp` calling
`Maths.cpp`'s `Triple` on its line 27 has `Triple`'s code under
`; Main.cpp(27): int r = Triple(gi, 5);`, no call of `_Triple`, and no line of `Maths.cpp`.  A line
that is nothing but the call (`y = Triple(y, 1);`) is still listed, with the inlined code under it
(`#!case TestCPP816ListingInlinedFromUnit`).  With the line table on, a `.dinline` record names the
inlined function, at the calling line ([Debug Records](debug.md)).

A function is imported when it is small, has external linkage, isn't weak or variadic, and names
nothing its own unit keeps to itself: no string literal (but one of a function that units share),
`static` global, static local or `static` function of its unit, since the same name means another
thing in the unit calling it ([`CIRImports::IsExportable`]).  A function that names one stays a
call, and its code is listed in its own unit only.  `Name.cpp`'s `GetName` (returning a string
literal), `GetCount` (reading a `static` global) and `Next` (stepping a static local) are each
called from `Main.cpp`, which has a string, a `siCount` and a static local `si` of its own: each
call reaches `Name.cpp`'s (`#!case TestCPP816LocalSymbols`).

A project built for the debugger
(`Debug`, [Compile Options](options.md#optimiser-and-debugger)) inlines nothing, so each
function's code is listed in its own function by its own lines.

## Listing index

<!-- tests TestCPP65ListingIndexText TestCPP65ListingIndexBuild -->

[`CCPP65ListingIndex`] reads a build's listings and finds where each line of each source file went:
the *places* of a line, each a function in a listing, and in each place the *ranges* of listing
lines that are the line's code.  It reads only the `.line` directives, so it needs listings written
with the line table on, as `hcp65build`'s are.  A line can be in many places: a header's inline
function in each unit that uses it, a function inlined at each call, a template in each of its
instances.

The IDE reads one after each HCP65 build that succeeds: every `.lst` file in the build's listing
directory, added to the listings of the solutions it built before.  How it shows them (a mark in the
gutter beside each line with code, and the code under the line when the mark is clicked) is on
[Building and Running](../../ide/building.md#listings-in-the-editor).

A listing is read a line at a time; a line may end in a line feed or a carriage return and a line
feed.  The index takes this from each line:

| Line | The index |
|---|---|
| Starts in the first column | A label: kept in the range being read |
| Indented, `.line "file", n` | Ends the range being read and starts line n's (n from 1) |
| Indented, `.section name` | Ends the range; the function is `name` less `text.` and any `, comdat` |
| Indented, `.fingerprint ...` | Ends the range |
| Anything else indented | Code: kept in the range (instructions, comments, the other directives) |
| Empty | Kept, unless it ends the range |

So a line's range runs from the listing line after its `.line` up to the next `.line`, `.section` or
`.fingerprint`, less the empty lines at its end:

- The labels just before a `.line`, with nothing but labels between them and it, are its line's:
  they are where its code is jumped to, not the end of the line before.
- Code before a function's first `.line` (its prologue) is no line's.
- A `.line` that isn't a quoted name, a comma and a number of 1 or more ends the range and starts
  none.
- A range with no code, or before any `.section`, is dropped.
- The debug records after a function's code, before its `.fingerprint`, are in the range of its last
  line, on purpose: they are directives, so the IDE shows them under that line with the code.

In this listing (its own line numbers on the left, from 0), `A.cpp`'s line 3 is in two pieces of
`_f`, lines 6 to 7 and 14 to 15; its line 4 is the label `L1` (line 8) and lines 10 to 11;
`Head.h`'s line 10 is lines 17 to 18; and `phd`, before the first `.line`, is no line's
(`#!case TestCPP65ListingIndexText`):

```text
 0		.section text._f
 1		.global _f
 2	_f:
 3		.width (A, X), 16
 4		phd
 5		.line "C:\\Src\\A.cpp", 3
 6		; A.cpp(3): for (i = 0; i < n; i++)
 7		lda 0
 8	L1:
 9		.line "C:\\Src\\A.cpp", 4
10		; A.cpp(4): s += i;
11		clc
12
13		.line "C:\\Src\\A.cpp", 3
14		; A.cpp(3): for (i = 0; i < n; i++)
15		inc A
16		.line "C:\\Src\\Head.h", 10
17		; Head.h(10): return x;
18		rtl
19
20		.fingerprint "_f", 1, 2
```

What the index answers:

- **A line's places** ([`CCPP65ListingIndex::GetPlaces`]): one for each function of each listing
  that has the line's code, in the order the listings were read, then by function; each place's
  ranges in the order they are in the listing.  `Head.h`'s line 10, in `_f` of the first listing and
  `_h` of the second, has two places (`#!case TestCPP65ListingIndexText`).  A line with no code, and
  a file no listing has, has none.
- **A range's text** ([`CCPP65ListingIndex::AppendRange`]): its labels, then its code, without the
  `.line`: line 4's is `L1:`, its comment and `clc`.
- **A file's lines with code** ([`CCPP65ListingIndex::GetLines`]): each once, in order.
- **Files are found whatever their case and slashes**: `c:/src/a.CPP` finds `C:\Src\A.cpp`, and a
  header named with forward slashes in one listing and backslashes in another is one file.

A build's own listings are read the same way: with the line table on, `Main.cpp`'s line 27 is in
`_main` in `Main.lst`, its range starting with the line's comment and holding `main`'s `rtl`, and
`Maths.cpp`'s line 13 is in `_Triple__Fii` in `Maths.lst` (`#!case TestCPP65ListingIndexBuild`).  A
listing file that can't be read adds nothing.

## Profiles

<!-- tests TestCPP65Profile TestCPP65ProfileTree -->

A profile is made by running a linked program on either processor's emulator through
[`CAsm65ProfiledCore::Run`]: the core steps the W65C816 or the 65C64 and says what each instruction
is (as MicroprocessorLib describes it).  Whatever steps the processor feeds each instruction run,
one at a time, to a recorder ([`CAsm65ProfileRecorder`]) that counts it: its address, its cycles, S
and the direct page before and after it, and whether it calls, returns or sets the direct page.  The
recorder is given the linker's map, which says where each function's text section is, and the
program's line table, which says which source line each address is for, and adds the run to the
profile when it ends.  Without a line table only the functions are measured.

The IDE's Profile command ([Profiling](../../ide/profiling.md)) counts a program in the emulator
instead, with [`CAsmProfileCounter`]: the same counts, sent back and made into a profile by
[`CAsm65ProfileRecorder::AddCounts`].  The Lib65 suites' runner profiles too
([Running the Lib65 suites](../testing.md#running-the-lib65-suites)): `TEST_PROJECT65_PROFILE`
names the file to write, builds with the line table on, runs the programs one after another into
the one profile and writes it when they are done; `TEST_PROJECT65_PROFILE_REPORT` also writes the
report.

### What a run measures

- **Functions** are the text sections in the map.  A *call* is reaching the start of one by a
  call or a jump (so a tail call is a call), or reaching another global label in it (an assembly
  section's second entry).  A register entry reached from its own stack entry, just before it, is
  the same call.  Calls are followed by S: a call entered below S is over once the stack is back
  above it.
- **Recursion**: a function called while a call of it is still running, directly or through
  others, is recursive.
- **Direct page accesses** (the W65C816): each instruction with a direct page operand counts for
  the function that last set D to its value (`tcd`), so a runtime routine's count for its caller.
  The 65C64 has no direct page: its counts are 0.
- **Lines**: each address's line is the line table's entry at or before it, up to the next entry.
  Each instruction's cycles go to its line in the function its code is in (inlined code is the
  caller's).  A line is *entered* when its first address is run.  Code with no line (a runtime
  routine, assembly) adds its cycles to the *runtime cycles* of the last line run, the line that
  called it.  A line in several pieces in one function has its pieces' instructions and cycles
  added, and the most entries of any one piece.
- **A function's cycles** are its lines' cycles and runtime cycles.
- **Call sites**: for each function, the calls of it from each source line, and the cycles inside
  them with everything they called.  A recursive call's cycles are counted again in the call it is
  in.
- **A function's total cycles** are the cycles inside its calls, with everything they called.  A
  call made while one of the function's is still running (recursion) is inside that one, and isn't
  counted again.
- **The call tree**: each path of calls from the run's start,
  `main` then `Twice` then `Leaf`, is a node, with the calls made along it, the cycles inside them
  (its children's too) and its own cycles (the function's lines' and runtime cycles there).  A
  recursive call is folded into the node of the call it was made in: `Down` calling itself is one
  node, its cycles not counted again, and what the inner calls call are that node's children.
  `#!case TestCPP65ProfileTree` checks a program whose `main` calls `Twice`, which calls `Leaf`
  twice, then `Leaf` itself and `Down`, recursive, which calls `Leaf` at the bottom.
- **The run's cycles** are all the processor ran from the run's start to the program's stop.

In this program `Mix` is called 500 times from `main`'s loop and 5 times by `Down`, which calls
itself.  The profile has `Mix` called 505 times and not recursive, `Down` recursive, `main` called
once, the call's line in `main` entered 500 times and `Mix`'s first line 505 times, and its total
the 65C64's cycles from the start to the stop (`#!case TestCPP65Profile`):

```cpp
int Mix(int a, int b)
{
	int x = a * 3 + b;
	x ^= (x >> 2); x += a & 7; x -= b | 5; x ^= x << 1;
	return x;
}
int Down(int i)
{
	if (i == 0) { return 1; }
	return Down(i - 1) + Mix(i, 2);
}
int main(void)
{
	int	i;
	int	iSum;
	iSum = 0;
	for (i = 0; i < 500; i++)
	{
		iSum += Mix(i, iSum & 255);
	}
	return iSum + Down(5);
}
```

(The test's `Mix` has more lines like its second, so the call's line in `main` is its line 30.)

A run adds to the profile it is given, so one profile can hold many programs' runs.  With the line
table, each function takes the fingerprint of the code that ran; one the profile held for other
code (another hash) is measured again from nothing.

### Profile file

<!-- tests TestCPPListingProfileFile -->

[`CAsmProfile::Write`] writes a profile as text, a record a line, each a word and its fields
separated by spaces:

```text
cycles <cycles>
function <label> <direct page> <calls> <recursive> <hash> <time> <cycles>
total <cycles>
line <line> <entries> <instructions> <cycles> <runtime cycles> <file>
callsite <line> <calls> <cycles> <callee> <file>
tree <depth> <calls> <cycles> <own cycles> <label>
```

| Record | Fields |
|---|---|
| `cycles` | The cycles of all the runs. |
| `function` | A function that ran: its label, its direct page accesses, its calls, `1` if it was recursive else `0`, its fingerprint's hash (in hex, `0` for none) and time, and its cycles. |
| `total` | The cycles inside the calls of the `function` before it, with everything they called; left out when it is 0. |
| `line` | A line of the `function` before it: its number (from 1), its entries, instructions, cycles and runtime cycles, and its file's full name. |
| `callsite` | Calls of `callee` from `line` of `file`: how many and the cycles inside them. |
| `tree` | A node of the call tree: its depth (0 for a call made from the run's start, in no function), the calls along its path, the cycles inside them and its own, and its function's label. |

`cycles` comes first, then each function that was called or ran a cycle, in label order, each
followed by its `total` and its lines; then the call sites, and the call tree last, each node after
its parent and before its next sibling, siblings in label order.  A file's name is the rest of its
line, so it may have spaces.  The lines and call sites are sorted as text, not by number.

[`CAsmProfile::Read`] adds a file's records to the profile it has, so several runs' files can be
added together.  A `total` adds to the `function` before it; a `tree` node is added to the node of
the same path.  An older profile's line, `<label> <direct page> <calls> <recursive>`, is still
read, as a function with no lines.

A `function` whose hash isn't 0 and differs from the one already held for its label is of other
code.  It replaces what was held, lines too; with the same hash it is added to.  A function of
other code forgets its nodes in the tree, and the nodes under them, as it does its lines: the tree
is made again for it from the runs that follow.  `#!case TestCPPListingProfileFile` reads a file of
each record, writes it back, and reads a function again with another hash and with the same one.

### Report

[`CAsmProfile::WriteReport`] writes, for a person, where the cycles went: the run's cycles, then
three tables of the most cycles first, each cut to the first so many rows (60 in the Lib65 suites'
runner):

- **Lines**: each source line's cycles with the runtime's it called (in all the functions its code
  is in), its share of the run, its own code's cycles, the times it was entered, `File.cpp(line)
  in` the function it ran most in, and the line's text, read from the source file.
- **Functions**: each function's cycles, its share of the run, its calls and its label.
- **Call sites**: the cycles inside the calls, their share, how many there were, and
  `callee <- File.cpp(line):` with the calling line's text.

### What a profile-guided build reads

A program that drives the compiler gives it a profile with [`CCPP65Builder::SetFrameProfile`]; the
Lib65 suites' runner reads one from the file `TEST_PROJECT65_FRAME_PROFILE` names.  Only the
W65C816's build uses it; the 65C64's is the same with a profile or without.  What it changes is on
[Profile-guided optimisation](../optimiser.md#profile-guided-optimisation); what it reads is:

| Read | For |
|---|---|
| `cycles` | The measure of hot: a call or division is hot when what it saves, times how often it ran, is a large enough share of the run's cycles. |
| A `line`'s entries, in the calling function | How often a call or a byte division on that line ran: the inliner inlines hot calls first, and larger callees for them; a hot byte division reads a table. |
| A `function`'s hash | Whether the profile is of the caller as it is now: if the caller's hash isn't 0 and isn't its fingerprint, its calls' counts are unknown, and none of them is hot. |
| A line's entries in every function | The count of a call in a function the profile doesn't have, or in code inlined from another function. |
| A `function`'s direct page accesses, calls and recursion | Whether its frame is aligned to a page ([Aligned frames](calling.md#aligned-frames)).  The function is looked up by its register entry's label first, then by its plain label; a run names each function by its text section, so only the plain label is ever in a profile. |

A call the profiled build inlined left its line no code of its own: its count is then how often
the profiled build entered the callee's copy there, the most entries of the callee's first lines in
the caller.  A line is found by its function's label, its file's full name and its number, so a
profile guides the build of the same files in the same place.
