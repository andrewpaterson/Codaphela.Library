# AssemblerLib Design

AssemblerLib (`CommonLibraries/Libraries/AssemblerLib`, on BaseLib only) holds what a toolchain's parts share that isn't
one processor's: the data that describes a linked program, and the interfaces a processor's assembler, objects and
linker implement.  Assembler65Lib in HCP65 is the implementation for the 65C64 and the W65C816
([Assembler and Linker](assembler.md)).  The two are split the way WindowLib and X11Lib are: WindowLib declares the
window, canvas and clipboard, X11Lib implements them, and the program makes the one it uses and passes it in.  Here the
implementation is in another repository, and there is no factory and no registry.

## What is in it

| Class | Is |
|---|---|
| [`CAsmProfile`] | The functions' profiles from runs of a linked program, added up over runs: each function's calls, cycles and direct page accesses; each line's entries and cycles; each line's call sites; and the call tree.  Read and written as text ([`CAsmProfile::Write`], [`CAsmProfile::Read`]); a report for a person ([`CAsmProfile::WriteReport`]). |
| [`CAsmLineTable`] | The linker's line table: from an address to the source line its code is for, and the linked functions' fingerprints. |
| [`CAsmProfileProgram`], [`CAsmProfileCounts`], [`CAsmProfileCounter`] | What a counter is told of a program (its functions, the addresses that start a call, where each line starts), what it counted, and the counter itself, fed a described step at a time ([`SAsmProfileStep`]). |
| [`CAsmDebugRecords`] | What a debugger knows of a program beyond its lines: its functions' frames, saved registers, variables and inlined calls; its globals and their types; at places in its sections or, once linked, at addresses. |
| [`CAsmDebugInfo`] | What a debugger knows of a linked program: its line table and its records, written beside it as `<program>.debug`. |
| [`SAsmStackFrame`], [`SAsmStackRegisters`], [`EAsmStackSpace`] | A function on the stack as a stack walk finds it: where it is, its registers as far as they are known, the memory its code runs in, its frame address and its records. |
| [`CAsmSource`], [`CAsmTextSource`], [`CAsmFileSource`] | Where an assembler reads its source from, a line at a time, each pass from the start: text in memory; a file, a block of it in memory at a time. |
| [`CAsmErrors`] | An assembler's and a linker's errors, as `line:column: message` lines. |
| [`AsmWriteMagic`], [`AsmReadMagic`], [`AsmWriteText`], [`AsmReadText`] | The chunk files' text and magic, as the line table and the records write them. |

The 65's `.include` source stays Assembler65Lib's ([`CAsm65IncludeSource`]).

And the interfaces a toolchain implements:

| Interface | Is | The 65's |
|---|---|---|
| [`CAsmObject`] | An assembled unit: the compiler only names it, empties it to assemble its unit again, and asks whether it defines a symbol ([`CAsmObject::DefinesSymbol`]). | [`CAsm65Object`] |
| [`CAsmLibrary`] | Objects linked as a library, only those another object needs; it makes the objects it holds. | [`CAsm65Library`] |
| [`CAsmAssembler`] | A source in, an object out. | [`CAsm65C64Assembler`], [`CAsmW65C816Assembler`] |
| [`CAsmLinker`] | Objects and libraries in, a placed program, its line table and debug info out, with the toolchain's settings: where the text starts and must end, banks, missing labels stubbed, what nothing uses left out, lazy functions, a late part, seldom code. | [`CAsm65Linker`] |
| [`CAsmDebugProcessor`] | A processor as debug records name it: its number in them, its name, its registers (the stack pointer first) with their names and sizes, and its kinds of entry. | [`CAsm65DebugProcessor`], one for each processor ([`Asm65DebugProcessor`]) |

The line table's and the records' magic strings are `Asm65LineTable` and `Asm65DebugRecords`, from when they were
Assembler65Lib's, so that objects and debug files written then still read.

## Interfaces

They are what CppCompilerLib's generic build reaches a toolchain through: the target it is given makes them, as it
makes its back end ([`CCPPTarget::NewAssembler`], [`CCPPTarget::NewLinker`], [`CCPPTarget::NewLibrary`], as
[`CCPPTarget::NewBackend`]).  [`CCPPTarget::Assemble`] assembles a source with the target's assembler, and the
program linker ([`CCPPProgramLinker`]) makes its linker and libraries when the target is set
([`CCPPProgramLinker::MakeLinker`]), keeping the settings given before then.  The host's target makes none: it builds
nothing.  Each has what the compiler uses of it and no more (an object's fingerprints are only the 65 linker's); the
rest is the toolchain's.  None gives output: only the 65 builder gives the linked bytes out, from the 65's linker.
The 65 builder ([`CCPP65Builder`]), whose targets are the 65's, gives its callers the 65's own: the linker, with its
relocatable modules and kept symbols; its output; and the units' objects ([`CCPP65Builder::GetLinker`],
[`CCPP65Builder::GetOutput`], [`CCPP65Builder::GetUnitObject`]).

CppCompilerLib doesn't choose a target by an enum: a build ([`CCPPBuild::SetTarget`]), a unit ([`CCPPUnit::Init`])
and a check ([`CCPPSemanticPass::Check`]) take the [`CCPPTarget`] their caller made, the host's
([`GetCPPHostTarget`]) the default.  [`CCPP65Builder`] has no default: its caller sets one, for the 65C64 too, and
until then it adds and builds nothing ([`CCPP65Builder::SetTarget`]).  The IDE's targets are BuildLib's
([`CBuildConfiguration::GetToolchainTarget`]).

The HCP65 kernal reads objects with Assembler65Lib's own reader: there the object isn't a [`CAsmObject`] (it has no
virtual functions), so the reader the kernal compiles is the same as before (`__LIBC65__`, as the object's debug
records aren't there either).  AssemblerLib has its own copy of the chunk helpers, and the 65 object keeps its own,
so the kernal compiles nothing more.

## Why it is a library of its own

CommonLibraries builds and runs its tests with no HCP65 checked out beside it.  If its libraries included
Assembler65Lib's headers, as CppCompilerLib and EmulatorDebugLib once did, it couldn't, and a change to both would need
commits in both repositories, in the right order.  `Tests/CheckAlone.py` in CommonLibraries fails when something breaks
that.

So what needs HCP65 is HCP65's:

- CppCompiler65Lib is CppCompilerLib's 65 back end: the targets, the IR65 and IRW65C816 back ends, the 65 builder, the
  debugger's values and watches, and the listing index.  The front end is CppCompilerLib's, though some of its files
  are named for the 65.
- TestCppCompiler65Lib has the compiler's tests that compile 65 code; TestCppCompilerLib, in CommonLibraries, tests the
  front end and the IR.
- The Lib65 suites (TestBaseLib65, TestStandardLib65, TestSupportLib65 and TestWindowLib65) and TestEmulatorDebugLib are
  in `HCP65/Tests`, and read CommonLibraries' libraries and test projects from there.
- `Tests/TestBaseLibHCP65` in HCP65 is TestBaseLib run on the HCP65 by the IDE.  It links Libc65 and HCP65/User's start
  up, and is a project of TestBaseLib's files where they are, with a card and a run configuration of its own.

## Profile

A profile is counted by whatever runs the program, an instruction at a time.  The compiler's tests run it on
Assembler65Lib's own cores ([`CAsm65ProfiledCore::Run`], which stays there with the cores and the recorder,
[`CAsm65ProfileRecorder`]); the IDE's Profile command counts it in the emulator, where EmulatorDebugLib's profiler
([`CDebugProfiler`]) holds a [`CAsmProfileCounter`] ([Debugger Design](../../ide/design/debugger.md)).  Either way
the counter is given each step already described: its address, cycles, the stack and frame before and after it, and
whether it calls, returns, sets the frame or has a frame operand.

The counter knows no processor.  What an opcode does is MicroprocessorLib's: [`CFast65C64::IsCallOrJump`] and
[`CFast65C64::IsReturn`] for the 65C64; [`CFastW65C816::IsCall`], [`CFastW65C816::IsReturn`],
[`CFastW65C816::SetsFrame`] and [`CFastW65C816::HasDirectPageOperand`] for the W65C816
([Simulators](../../libraries/microprocessorlib/simulators.md)).  The flat debug targets, the HCP65 emulator and
Assembler65Lib's profiled cores all ask it.  There is no counter interface: the counter has only one implementation,
which knows no processor, and the debug server's profiler holds one.

W65C816 profiles count direct page accesses through `[dp]` and `[dp],y` too.  Assembler65Lib's opcode table had
missed them; the test of MicroprocessorLib's descriptions against it found that, and the table was fixed to match.

## Debug data

The assembler keeps a unit's debug records in its object, at places in its sections; the linker appends each
object's at their addresses and makes the program's [`CAsmDebugInfo`] ([Debug Records](../reference/debug.md)).
The 65 object holds its records ([`CAsm65Object::GetDebug`]) except in the HCP65 kernal, which reads objects but not
their records: it includes the records' header and compiles none of AssemblerLib.

The records name the processor they are for, its registers and how each function is got to, but AssemblerLib names
no processor: to it they are numbers.  What they mean is the toolchain's, described by a [`CAsmDebugProcessor`]: its
registers, their names and the bytes each is saved as, and its kinds of entry.  The assembler gives the records its
processor's description ([`CAsmDebugRecords::SetProcessor`]), which keep its number and fill in the size of a register
saved for a caller; the records' file is as before.  Whoever reads records gets the description for their number
([`CAsmDebugRecords::GetProcessor`]) from the toolchain and passes it to what needs it, as it makes a stack walker:
the 65's are Assembler65Lib's ([`Asm65DebugProcessor`], [`Asm65DebugProcessorNamed`] for the processor an emulator
names): the W65C816's and the 65C64's registers, and a function's entry by `jsl`, `jsr` or an interrupt
([`EAsm65DebugEntry`]).

A stack walk is Assembler65Lib's ([`CAsm65StackWalker`]); what it finds, the frames, is here, for the debuggers that
show them.  A stopped processor's registers are read into an [`SAsmStackRegisters`] by the toolchain that knows the
processor's simulator: [`AsmW65C816StackRegisters`] and [`Asm65C64StackRegisters`], beside their walkers, so
AssemblerLib needs no MicroprocessorLib.

## Tests

AssemblerLib has no suite of its own; what uses it tests it:

- TestCppCompiler65Lib's profile tests run programs through [`CAsm65ProfiledCore::Run`] and check the profiles, the
  reports, the call tree and reading a profile back ([Listings](../reference/listings.md)).
- TestEmulatorDebugLib's debug server test counts a program on the W65C816's flat target; the IDE's profile checks
  count programs in both emulators.
- TestMicroprocessorLib checks the W65C816's step descriptions against its instruction factory, and
  TestAssembler65Lib checks them against Assembler65Lib's opcode tables, on all 256 opcodes.
- The Lib65 suites' profiled runs (`TEST_PROJECT65_PROFILE`) give the profiles they gave when it was Assembler65Lib's.
- TestAssembler65Lib's tests of the directives, the records written and read back and linked, and the stack walker on
  frames of each shape; TestCppCompiler65Lib's debug tests on compiled programs, walking and reading their variables;
  the IDE's debugger checks in both emulators.
- Every program the compiler's tests, the Lib65 suites and TestLibc65 build is assembled and linked through the
  interfaces; TestAssembler65Lib uses the 65's directly.  A builder whose target has no linker builds nothing
  ([Inside the Compiler](../inside.md), `TestCPP65JobsNoTarget`).
- CommonLibraries' `Tests/CheckAlone.py`, which the site build runs, fails if CommonLibraries' code includes an HCP65
  library or a CMake file, project, solution or card names an HCP65 folder; with `-build` it builds and runs every
  CommonLibraries suite from a copy of CommonLibraries alone.

## Not done

- The 22 front end files that are CppCompilerLib's but named for the 65 ([`CCPP65IRFrontEnd`], [`SCPP65Type`] and the
  rest) keep their names.
