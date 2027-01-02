# Start-up and Exit

What runs before `main` and after it on each processor: the start-up code a program is linked
with; how globals and other objects with static storage are made before `main` and destroyed after
it; what `main` is given and what its result becomes; and the ways a program ends (returning from
`main`, [`exit`], [`_Exit`], [`abort`] and [`quick_exit`]).  This is what a program can rely on
about its globals' order, and what assembly that replaces the start-up must do.

C++14 leaves much of this to the implementation: how a program is started ([basic.start.main]
p1), whether `main` takes more forms than the two it requires (p2), the order of the dynamic
initialisation of globals in different units ([basic.start.init] p2), and what a program's status
means to whatever ran it ([support.start.term] p8).  The answers are below.

## Start-up code

<!-- tests TestCPP65GeneratorStartUpFile -->

A program is linked with one start-up, which is the first code to run.  Which one depends on the
processor and on what runs the program:

| Program | Start-up | Starts at |
|---|---|---|
| 65C64 | Libc65's `Start65C64.asm`, listed with the project's sources | `Start` |
| W65C816, run by the HCP65 kernal | HCP65/User's `UserStart.asm` | `UserStart` |
| W65C816, run from reset without the kernal | The compiler's own | `Start` |
| W65C816, a coprocessor's program | HCP65/Coprocessor's `CoprocStart.asm` | `CoprocStart` |

A coprocessor's program, and how its start-up tells the main processor it is ready, is on
[Coprocessors](../../hcp65/coprocessors.md).

The compiler writes a start-up for each processor ([`CCPPTarget65C64::AppendStartUp`] and
[`CCPPTargetW65C816::AppendStartUp`]); a program built by [`CCPP65Builder`], as the compiler's and
Libc65's tests are, has it linked first.  `Start65C64.asm` is the 65C64's, word for word after its
comment lines, and a test fails if the two ever differ (`#!case TestCPP65GeneratorStartUpFile`).
`UserStart.asm` is written by hand: it does what the compiler's W65C816 start-up does, and then ends
the program through the kernal.

### How a program is entered

- **65C64.**  The program's image is loaded at `0001:0000`, the start of its text, where the
  start-up's section is placed because it is linked first, and the processor starts there.  The
  start-up holds no reset vector: that is left to whatever loads the program, the 65C64 emulator or
  the compiler's tests' simulator.
- **W65C816 from reset.**  The start-up puts the reset vector at `$00FFFC` and a `jml Start` at
  `$00FF00`, since bank 0 holds only the stack, the direct page, the vectors and their stubs; the
  start-up itself is linked from bank 1.  It begins in emulation mode, as reset leaves the
  processor.
- **W65C816 under the kernal.**  An executable's entry is the symbol `UserStart`.  The kernal maps
  the process's banks, places the program's sections, writes the heap's block at `$FF0300` (where
  the heap is, and what of it `UserHeapSize` asked to be mapped at once), and starts the program at
  `UserStart` with an `rti`: in user mode, in native mode with 8 bit registers, interrupts off, and
  S at the top of the process's bank 0.  [Memory Management](../../hcp65/memory.md) has the
  process's memory.

### What it sets up

| | 65C64 | W65C816 from reset | W65C816 under the kernal | W65C816 coprocessor |
|---|---|---|---|---|
| Registers | A, B, X and Y 32 bits | native mode, 16 bits | 16 bits | native mode, 16 bits |
| Stack | S = `001F:FFFF` | S = `$EFFF` in bank 0 | S = `$EFFF` in the process's bank 0 | S = `$EFFF` in bank 0 |
| Direct page | W = 0 | D = 0 | D = `$0100` | D = `$0100` |
| Globals with no initialiser | in the data, as zeros | in the bss, cleared | in the bss, cleared | in the bss, cleared |
| Maths tables | none | none | loaded by the kernal if linked | copied in by the main processor's driver if linked |
| Heap | not set up | not set up | not set up | Libc65's, if [`malloc`] is linked: from the program's end to the maths tables or bank `$0F` |

On the 65C64 the first 4 bytes pushed are at `001F:FFFC`, and W = 0 puts the pseudo registers at
`0000:0000`.  Under the kernal the direct page is above the kernal's canary at `$0000`, and the data
bank is set to the start-up's bank.  The stack's top is [`CCPPTarget::GetStackTop`].  Under the
kernal the stack has to stay above the kernal's stack canary at `$0200`; nothing checks that it does
until a kernal call.

Only the W65C816 has a bss: there a global with no initialiser takes no room in the program's image,
and the start-up clears it, up to 64KB a word at a time and more a byte at a time.  On the 65C64
such a global is in the data as zeros.  Either way it starts as zero, as [basic.start.init] p2
requires.  The heap is set up by Libc65 at the first [`malloc`], not by the start-up (a
coprocessor's start-up does set it up): from the kernal's heap block under the kernal, otherwise
over all the memory it has ([Libc65](../libc65.md#memory)).  A program that never allocates has no
heap.

### What it does

Each start-up then:

1. calls each entry of the init table, first to last: the routines that make globals whose
   initialisation runs code ([Initialising globals](#initialising-globals));
2. calls `main`: `UserStart` with the command line's `argc` and `argv`, the compiler's start-ups
   with nothing in its arguments ([main's arguments](#mains-arguments));
3. in a program built with exceptions, calls [`std::terminate`] if an exception left `main`;
4. runs the exit lists: Libc65's `__RunAtExit` when Libc65's `stdlib.cpp` is linked, else the
   compiler's `R_RunExitLists` if any unit wrote it ([Ending the program](#ending-the-program));
5. calls each entry of the fini table, last to first;
6. stops with `main`'s result: `stp` with it in A, or under the kernal, after Libc65 has written
   what waits for the console and its files (`__StdioFlush`, when `stdio.cpp` is linked), the
   kernal's exit call (`cop 0`) with it in A.

It also defines [`_Exit`] and the heads of the two exit lists, `__ExitList` and
`__ThreadExitList`, as data that starts as 0 (`data.ExitLists`; on the W65C816 the thread's head is
in `tdata`).  The W65C816's start-ups also define the word `__ThreadDelta`: the compiler's as a word
of 0 in its data, `UserStart` as the address `$F000` the kernal writes it at
([each thread's own](#each-threads-own)).  `__RunAtExit`, `R_RunExitLists`,
[`std::terminate`] and the console's flush are weak references: a program that has none of them
links none of them, and the start-up skips the step.

The start-up's own code is kept by the linker however little the program uses it, and on the
65C64 it is resident when functions are loaded lazily.

## Initialising globals

A variable with static storage (a global, a static data member, a variable in a namespace) is
initialised in one of two ways ([basic.start.init] p2):

- **Constant initialisation.**  Its value is worked out when the unit is compiled, and written
  into the program's data: nothing runs.  This is a constant expression's value, a pointer to an
  object of static storage, a reference bound to one, and an object made by a `constexpr`
  constructor from constants, even when the variable isn't `constexpr`
  (`#!case BasicConstantInitialisationOfObjects`, `#!case BasicConstantInitialisationTables`).
  The initialiser is the definition's, so a variable that a header declares `extern` first, or a
  static member, is no different (`#!case BasicConstantInitialisationAfterExtern`).
- **Dynamic initialisation.**  Anything else: an initialiser that calls a function that isn't
  `constexpr`, or reads a variable that isn't constant, or an object whose constructor isn't
  `constexpr`.  The variable is in the data as zeros until its routine in the init table makes it.

A global with no initialiser and nothing to make it (`int g;`, or `S gs;` with a trivial default
constructor and no destructor) is zeros, and has no routine (`#!case TestCPPOutputTrivialGlobals`).

A program whose start-up doesn't run the init table, as a ROM's own may not, can have only globals
that are constants or zeros.  The linker refuses one that needs a routine, and names it
([Start up](../../65c64/linking.md#start-up)).

So every constant initialisation is done before any dynamic one, and a dynamic initialiser that
reads a global defined later in its unit reads its constant value if it has one, and zero if it
doesn't.  In `#!case BasicStaticBeforeDynamicInitialisation`, `int a = ReadB();` comes before
`int b = 7;` and reads 7.  Had `b` been `int b = Make();`, `a` would have read 0.

A `thread_local` variable is made at start-up as a global is, in the same order, for the program's
first thread.  Its destructor is on a list of its own (see
[the order of destruction](#order-of-destruction)).  On the 65C64 there is one thread; on the
W65C816 a program the kernal runs can have more, each with its own copy (below).  A static local
isn't made at start-up: it is made the first time control passes its declaration ([stmt.dcl] p4),
with a guard byte of its own that [Objects at Run Time](objects.md) describes.

### Routines and tables

For each global with dynamic initialisation the unit writes a routine, `R_Initialise<n>`, that
makes it, and, for each global of a class with a destructor, one that destroys it, `R_Finalise<n>`.
`<n>` is the unit's number for the global, counted from 0 over the globals it defines and the
temporaries its global references are bound to.  The routines' labels aren't public, so two units'
can't clash.  A static local's destroying routine is `R_Finalise` followed by the static local's
label (`R_FinaliseS0_t`).  [Names](names.md) has the labels of the globals themselves.

The init table is the `init` sections, and the fini table the `fini` sections.  Each entry is a
4 byte address, aligned to 4, on both processors.  The linker places the sections by kind (`text`,
`rodata`, `init`, `fini`, `data` then `bss`) and defines `__init_start`, `__init_end`,
`__fini_start` and `__fini_end` around them ([Linker](../linker.md)), which the start-up walks.
For `S gs(4);` the W65C816 writes:

```text
		.section data._gs
		.global _gs
_gs:
		.byte 0
		.byte 0
		.section init.R_Initialise0, associated data._gs
		.align 4
		.long R_Initialise0
		.section bss._gs__ExitNode, associated data._gs
		.align 4
_gs__ExitNode:
		.space 8
```

Each `init` and `fini` section is *associated* with its global's data: the linker keeps it only if
it keeps the global ([Unused objects](#unused-objects)).

An *exit list* is a list of two-pointer nodes, each the next node and the routine to call; a global
on one has its node beside it (`<label>__ExitNode`, 8 bytes on both processors).  A node is pushed
when its object has been made ([`CCPP65IRFrontEnd::PushExitNode`]), so the lists hold what was made
in the order it was made.  `R_RunExitLists`, which a unit that pushes anything writes, runs them; it
is in a section the linker keeps one copy of, so a program has one.

Where a global's destructor is called from depends on how it was made:

| The global | Made by | Destroyed by |
|---|---|---|
| Constant initialised | nothing: it is data | its `R_Finalise<n>`, from the fini table |
| Dynamically initialised | its `R_Initialise<n>`, from the init table | its `R_Finalise<n>`, from an exit list |
| A static local | its function, the first time | its `R_Finalise`, from an exit list |

The table is for objects of a class with a destructor; an object with none isn't destroyed.  A
dynamically made global's `R_Initialise<n>` pushes it on an exit list once it is made, and a
static local's function does when it makes it.

### Order within a unit and across units

<!-- tests TestCPPCallsTemplateStaticOrder TestCPPCallsUnitOrder -->

Within a unit the dynamic initialisations are done in the order of the definitions
(`#!case BasicDynamicInitialisationOrder`), as [basic.start.init] p2 requires.  A static data member
of an instance of a class template, whose initialisation C++14 leaves unordered, is made after all
of the unit's own globals, where the unit writes its instances, even when one of those globals reads
it: that global reads 0 (`#!case TestCPPCallsTemplateStaticOrder`).  g++ makes it first there.

Across units the init table is in link order: the program's own units in the order they are given
to the linker, then the library units the link pulls in, which come after them however they were
given (`#!case TestCPPCallsUnitOrder`).  C++14 doesn't
order the units ([basic.start.init] p2), and a program shouldn't rely on this one: a global that
another unit's initialiser needs is best made by a function that returns a static local, which is
made the first time it is asked for.  Every dynamic initialisation is done before `main` is called,
which [basic.start.init] p4 allows but doesn't require.

### Exceptions at start-up

<!-- tests TestCPPCallsStartUpExceptions -->

The routines in the init and fini tables let no exception out.  An exception that leaves a
global's constructor, or the destructor of an object being destroyed at exit, calls
[`std::terminate`] ([except.terminate] p1), which by default ends the program as [`abort`] does: the
program's status is 1.  That holds for a global made dynamically, one constant initialised and a
static local; and a terminate handler, if one is set, is called instead
(`#!case TestCPPCallsStartUpExceptions`).  A program built without exceptions can't throw
([Exception Handling](exceptions.md)).

### Each thread's own

<!-- tests TestCPP816ThreadBlocks -->

On the W65C816 ([`CCPPTarget::HasThreadBlocks`]) every `thread_local` variable is in a `tdata`
section.  The linker puts them together, after the bss and last, as one block from
`__tdata_start` to `__tdata_end`.

The block holds zeros: even a constant initialiser is made by a routine.  So a new thread's copy
needs only clearing, not a copy of the first, and the block has no bytes in the program's file.
The start-up clears it with the bss, from `__bss_start` to `__tdata_end`.

A variable's routine is in the init table, for the first thread.  It is also in a second table,
`tinit` (`__tinit_start` to `__tinit_end`), which each thread the kernal starts runs before its
entry (HCP65/User's [`UserThreadBegin`]).  C++ lets a `thread_local` at namespace scope be made
either way ([basic.stc.thread] p2, [basic.start.init] p4): here each thread makes all of its own as
it starts.  A block-scope `thread_local` is made the first time its thread passes the declaration,
with its guard in the block too, so each thread has its own guard.

A `thread_local` is reached at its label plus the 32-bit word `__ThreadDelta`: how far the running
thread's copy is from the linked block, 0 for the first thread.  The compiler's own start-up and the
coprocessors' have one thread, and define the word as 0 in their data; under the kernal it is at
`$F000` in the program's bank 0, which the kernal writes as it switches to each of the program's
threads ([Memory Map](../../hcp65/memory-map.md#a-processs-bank-0)).  A thread's destructors go on
its own `__ThreadExitList` (it is in the block), which HCP65/User's [`KernalEndThread`] runs, last
made first, as the thread ends.

One case isn't supported yet.  A `thread_local` reference bound to a temporary
(`thread_local const T& r = T(6);`) is refused on the W65C816, with "A thread_local reference bound
to a temporary is not supported by the compiler yet" ([`CCPPGlobals::TemporaryType`]).  C++ allows
it ([class.temporary] p5), but the temporary would have to be each thread's own, made by a `tinit`
routine, and the reference set by another to the running thread's copy, and the compiler has no
routine for an address in the block.  A reference bound to an object (`thread_local int& r = gi;`)
is made as any `thread_local` is.  Nothing in the libraries uses one.

`#!case TestCPP816ThreadBlocks` makes a second copy of the block by hand: it clears an array, moves
the word to it, runs the `tinit` table, and checks that a `thread_local` `int`, an array, an object
with a destructor and a block-scope counter are each the copy's, that the object's destructor is on
the copy's exit list, and that the first thread's copy is left as it was.

## main

<!-- tests TestCPPCallsMainWithoutReturn -->

`main` is called by the start-up, and is named `_main` on both processors whatever its
parameters: its name isn't mangled.  The start-up calls it with `jsr` on the 65C64 and `jsl` on the
W65C816.

| | 65C64 | W65C816 |
|---|---|---|
| Its result | A, 32 bits | A, 16 bits |
| The program's status | A when the processor stops | A when it stops; under the kernal the exit code |

Under the kernal the exit code is the 16 bits of A, which the program that ran it gets from
[`KernalExecute`].

A `main` that ends without a `return` returns 0 ([basic.start.main] p5), whatever A held
before (`#!case TestCPPCallsMainWithoutReturn`).  Its result is then what
[`exit`] is given ([Returning from main](#returning-from-main)): a result wider than `int`'s bits
loses its upper bits, so `return 70000;` gives 4464 on the W65C816.

### main's arguments

C++14 requires `int main()` and `int main(int argc, char* argv[])` ([basic.start.main] p2).  The
compiler accepts both.  A program the HCP65 kernal runs gets its command line: its start-up pushes
`argv` and `argc` and calls `main` at its stack entry, then takes them off, so a `main` declared
with no parameters is called the same way ([Kernel Calls](../../hcp65/kernel-calls.md#programs)).
The compiler's own start-ups give no arguments: there is no command line.  A `main` with parameters
there reads them from above the start-up's return address, past the stack's top.  On the W65C816
that is bank 0 from `$F000`, and on the 65C64 past `001F:FFFF`, outside the memory the simulator
gives a program.  Both read as zeros in the compiler's tests, so there `argc` is 0 and `argv` is
null on both processors.

### Forms refused and accepted

A `main` that is `static`, `inline`, `constexpr` or deleted is refused when the program is linked,
not when it is compiled: no unit defines the `_main` the start-up calls ([basic.start.main] p3).
These are accepted, which C++14 refuses:

- a `main` whose result isn't `int` (`void main()`, `long main()`); a `void main` returns whatever
  is in A;
- calling `main` from the program, and taking its address ([basic.start.main] p3).

A `main` in a namespace, or a member function named `main`, is an ordinary function, as C++14 has
it.

### An exception that leaves main

In a program built with exceptions a function returns with the carry set when an exception is
leaving it ([Calling Conventions](calling.md)).  The start-up tests the carry after `main` returns,
and calls [`std::terminate`] if it is set ([except.handle] p9).  Libc65's [`std::terminate`]
calls the terminate handler, which by default ends the program as [`abort`] does.  If
[`std::terminate`] isn't linked, nothing in the program can throw: the 65C64's and the bare
W65C816's start-ups stop there, and `UserStart` goes on as if `main` had returned.  Without
exceptions the carry isn't looked at.

## Ending the program

A program ends in one of five ways.  What each runs:

| Way | `thread_local` objects | [`atexit`] functions and the exit list | Fini table | Automatic objects | Status |
|---|---|---|---|---|---|
| Returning from `main` | yes | yes | yes | `main`'s, as it returns | `main`'s result |
| [`exit`] | yes | yes | yes | none | its argument |
| [`quick_exit`] | no | no, its [`at_quick_exit`] functions instead | no | none | its argument |
| [`_Exit`] | no | no | no | none | its argument |
| [`abort`] | no | no | no | none | 1 ([`EXIT_FAILURE`]) |

The first three columns are the three parts of [the order of destruction](#order-of-destruction).

Under the kernal each way writes what Libc65 holds for the console and its files before the
program ends: [`_Exit`] does, and the others end with it.  On the 65C64 and on the W65C816 without
the kernal nothing is written, since nothing is held.

### Order of destruction

<!-- tests TestCPP816ExitOrder -->

Objects with static storage are destroyed in the reverse of the order they were made
([basic.start.term] p1), and a function [`atexit`] registers is called in the reverse of the order
of the registrations and the objects made, taken together ([basic.start.term] p3).  The start-up
does it in three parts:

1. the `thread_local` objects' exit list, last made first;
2. the exit list: the [`atexit`] functions, the dynamically made globals and the static locals,
   last made or registered first;
3. the fini table, last entry first: the constant initialised globals with destructors.

Each node is taken off its list before its routine is called, so a routine that registers another
function or makes another static local has it run too.  The constant initialised globals are
destroyed last because they were made first, before any code ran.

A global of a class with a destructor and no initialiser, whose constructor does nothing (`S gs;`
with a trivial default constructor), is treated as dynamically made, on purpose and on both
processors: it has an `R_Initialise<n>` that only puts it on the exit list, so it is destroyed from
there in its place among the dynamically made globals, not from the fini table.  It starts as zero
bits, in the data on the 65C64 and in the bss on the W65C816.

`#!case TestCPP816ExitOrder` makes, in this order, `ga` and `gb` dynamically, with the
`thread_local` `gt` between them; a static local `s` in `main`; and `gc` by a `constexpr`
constructor.  They are made in the order `ga`, `gt`, `gb`, `s` (`gc` is data), and destroyed in the
order `gt`, `s`, `gb`, `ga`, `gc`.  The test links no Libc65, so the compiler's `R_RunExitLists`
runs the lists.

### Returning from main

<!-- tests TestLibc65StdlibExit TestCPPCallsExitFromConstructor -->

Returning from `main` destroys `main`'s automatic objects, as any return does, and then does what
`exit(result)` does ([basic.start.main] p5).  Calling [`exit`] destroys the objects with static
storage and calls the [`atexit`] functions in the order above, then ends the program with its
argument as the status.  It doesn't return, and no automatic object of any function still running is
destroyed, `main`'s included ([basic.start.main] p4): a call of `exit(3)` five calls deep returns
from none of them, runs the destructors of globals, and ends the program with 3
(`#!case TestLibc65StdlibExit`).  [`exit`] called by a global's constructor at start-up destroys the
globals already made and ends the program then; `main` isn't called, and the globals after it aren't
made (`#!case TestCPPCallsExitFromConstructor`).

[`exit`] is Libc65's: it runs the exit lists with `__RunAtExit`, calls the fini table backwards, and
calls [`_Exit`].  [`EXIT_SUCCESS`] is 0 and [`EXIT_FAILURE`] 1; the status is passed on as it is, so
any other value means what whatever ran the program makes of it.

### atexit

<!-- tests TestLibc65StdlibAtExit TestCPPCallsAtExitDuringExit AtExitThrowsTerminates
AtExitCatchesItsOwn AtQuickExitThrowsTerminates StaticDestructorThrowsTerminates -->

[`atexit`] registers a function to be called when the program ends by returning from `main` or by
[`exit`], and returns 0; at most 32 can be registered, and the 33rd call returns -1
(`#!case TestLibc65StdlibAtExit`).  A function is pushed on the same exit list as the objects made
at start-up and the static locals, so the functions run last registered first, after any object made
after them is destroyed and before any made before them:

- `atexit(First); atexit(Second);` in `main` runs `Second`, then `First`, then the destructor of a
  global made before `main`;
- a static local made between two registrations is destroyed between the two functions.

[`_Exit`] runs none of them.  A function registered while the lists are being run, by another
[`atexit`] function or a destructor, is run too, before those already on the list, and so is one
that it registers in turn (`#!case TestCPPCallsAtExitDuringExit`).

An exception that leaves such a function calls [`std::terminate`] ([support.start.term] p8,
`#!case AtExitThrowsTerminates`), as one does that leaves a function [`at_quick_exit`] registers
(`#!case AtQuickExitThrowsTerminates`) or a static object's destructor
(`#!case StaticDestructorThrowsTerminates`).  One the function handles itself is any other
(`#!case AtExitCatchesItsOwn`).

### _Exit

<!-- tests TestCPP816Exit TestLibc65StdlibUnderscoreExit -->

[`_Exit`] ends the program at once with its argument as the status: no destructor and no [`atexit`]
function runs (`#!case TestLibc65StdlibUnderscoreExit`).  It is the start-up's, not Libc65's, so a
program without Libc65 can declare and call it:

```{.cpp .no-check}
extern "C" void _Exit(int iStatus);
int main(void) { _Exit(37); return 1; }		// ends with 37
```

It has two labels, as a function with C linkage may ([Calling Conventions](calling.md)): `__Exit.a`,
which compiled code calls with the status in A, and `__Exit`, which takes it from the stack, for a
call through a pointer (`#!case TestCPP816Exit`).  Both stop at once: on the 65C64 and the bare
W65C816 with `stp`, and under the kernal by its exit call.  In the compiler's start-ups the label
`__ExitEnd` follows its code, so a debugger or test can tell that a program stopped in [`_Exit`];
`UserStart` has no such label.  There is no POSIX `_exit`.

### abort

<!-- tests TestLibc65StdlibAbort -->

[`abort`] is `_Exit(EXIT_FAILURE)`: the program ends at once with status 1, and neither the
[`atexit`] functions nor the destructors of globals run (`#!case TestLibc65StdlibAbort`).  It raises
no [`SIGABRT`], so a handler that [`signal`] set for it isn't called.

### quick_exit and at_quick_exit

<!-- tests TestCPPCallsQuickExit -->

[`at_quick_exit`] registers a function for [`quick_exit`], at most 32, on a list of its own.
[`quick_exit`] calls those functions, last registered first, and then [`_Exit`]: no destructor and
no [`atexit`] function runs ([support.start.term] p12, `#!case SupportCstdlib`,
`#!case TestCPPCallsQuickExit`).

## Unused objects

<!-- tests TestCPP816KeepUnusedObjects -->

The linker leaves out what nothing refers to.  A global's `init` and `fini` entries go with its
data, so a global nothing refers to is not made and not destroyed, even when its constructor or
initialiser does something else: a global `SLog gsNobodyUses;` whose constructor and destructor
write to memory writes nothing (`#!case TestCPP816KeepUnusedObjects`).  That holds for an
initialiser that calls a function, `int gu = Count();`, too: `Count` isn't called.  What refers to a
global is counted after the optimiser has run: `(void)gs;` refers to nothing.

C++14 requires a variable with static storage whose initialisation or destruction has an effect to
be kept, used or not ([basic.stc.static] p2).  Two things keep one:

- `__attribute__((used))` on its declaration keeps that one global ([Extensions](extensions.md)), as
  Libc65's tests do for a global that is there only for its destructor
  (`#!case TestLibc65StdlibExit`);
- the `KeepUnusedObjects` option (`hcp65build -keep-unused-objects`,
  [`CCPPCompileOptions::mbKeepUnusedObjects`]) keeps the init and fini entries of every global in
  the program, and with them the globals ([Compile Options](options.md#unused-objects)).

A library's unit the program doesn't need is never linked, so its globals aren't made, whichever is
used.
