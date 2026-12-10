# AssemblerLib Design

AssemblerLib (`CommonLibraries/Libraries/AssemblerLib`, on BaseLib only) holds what a toolchain's parts share that
isn't one processor's: the data that describes a linked program, and the interfaces a processor's assembler, objects
and linker implement.  Assembler65Lib in HCP65 is the implementation for the 65C64 and the
W65C816 ([Assembler and Linker](assembler.md)).  It is split the way WindowLib and X11Lib are: WindowLib declares the
window, canvas and clipboard, X11Lib implements them, and the program makes the one it uses and passes it in.  Here
the implementation is in another repository.

Why: CommonLibraries' libraries included Assembler65Lib's headers from HCP65 (CppCompilerLib in 11 files,
EmulatorDebugLib's profiler), so CommonLibraries couldn't be built or tested without HCP65 checked out beside it, and
a change across both needed commits in both, in the right order.  I'm not a fan of that.  Moved in steps from
2026-12-07 to 2026-12-09 (`AssemblerLibPlan.txt`): the profile, the debug data, the interfaces, the 65 back end, the
records' processors, and the tests that run 65 code.  Now CommonLibraries builds and runs its tests with no HCP65
beside it, and its `Tests/CheckAlone.py` keeps it so.

## What is in it

| Class | Is |
|---|---|
| [`CAsmProfile`] | The functions' profiles from runs of a linked program, added up over runs: each function's calls, cycles and direct page accesses; each line's entries and cycles; each line's call sites; and the call tree.  Read and written as text ([`CAsmProfile::Write`], [`CAsmProfile::Read`]); a report for a person ([`CAsmProfile::WriteReport`]). |
| [`CAsmLineTable`] | The linker's line table: from an address to the source line its code is for, and the linked functions' fingerprints. |
| [`CAsmProfileProgram`], [`CAsmProfileCounts`], [`CAsmProfileCounter`] | What a counter is told of a program (its functions, the addresses that start a call, where each line starts), what it counted, and the counter itself, fed a described step at a time ([`SAsmProfileStep`]). |
| [`CAsmDebugRecords`] | What a debugger knows of a program beyond its lines: its functions' frames, saved registers, variables and inlined calls; its globals and their types; at places in its sections or, once linked, at addresses. |
| [`CAsmDebugInfo`] | What a debugger knows of a linked program: its line table and its records, written beside it as `<program>.debug`. |
| [`SAsmStackFrame`], [`SAsmStackRegisters`], [`EAsmStackSpace`] | A function on the stack as a stack walk finds it: where it is, its registers as far as they are known, the memory its code runs in, its frame address and its records. |
| [`CAsmSource`], [`CAsmTextSource`] | Where an assembler reads its source from, a line at a time, each pass from the start; text in memory. |
| [`CAsmErrors`] | An assembler's and a linker's errors, as `line:column: message` lines. |
| [`AsmWriteMagic`], [`AsmReadMagic`], [`AsmWriteText`], [`AsmReadText`] | The chunk files' text and magic, as the line table and the records write them. |

And the interfaces a toolchain implements:

| Interface | Is | The 65's |
|---|---|---|
| [`CAsmObject`] | An assembled unit: the compiler only names it, empties it to assemble its unit again, and asks whether it defines a symbol ([`CAsmObject::DefinesSymbol`]). | [`CAsm65Object`] |
| [`CAsmLibrary`] | Objects linked as a library, only those another object needs; it makes the objects it holds. | [`CAsm65Library`] |
| [`CAsmAssembler`] | A source in, an object out. | [`CAsm65C64Assembler`], [`CAsmW65C816Assembler`] |
| [`CAsmLinker`] | Objects and libraries in, a placed program, its line table and debug info out, with the toolchain's settings: where the text starts and must end, banks, missing labels stubbed, what nothing uses left out, lazy functions, a late part. | [`CAsm65Linker`] |
| [`CAsmDebugProcessor`] | A processor as debug records name it: its number in them, its name, its registers (the stack pointer first) with their names and sizes, and its kinds of entry. | [`CAsm65DebugProcessor`], one for each processor ([`Asm65DebugProcessor`]) |

The names lost the 65 as they moved: `CAsm65Profile` is [`CAsmProfile`], `CAsm65LineTable` is [`CAsmLineTable`],
and so on.  The line table's and the records' magic strings are still `Asm65LineTable` and `Asm65DebugRecords`,
so the objects and debug files written before the move still read.

## The interfaces

They are what CppCompilerLib's generic build reaches a toolchain through: the target it is given makes them, as it
makes its back end ([`CCPPTarget::NewAssembler`], [`CCPPTarget::NewLinker`], [`CCPPTarget::NewLibrary`], as
[`CCPPTarget::NewBackend`]).  [`CCPPTarget::Assemble`] assembles a source with the target's assembler, and the
program linker ([`CCPPProgramLinker`]) makes its linker and libraries when the target is set
([`CCPPProgramLinker::MakeLinker`]), keeping the settings given before then.  The host's target makes none: it builds
nothing.  Each has what the compiler uses of it and no more; the rest is the toolchain's.  The 65 builder
([`CCPP65Builder`]), whose targets are the 65's, gives its callers the 65's own: the linker, with its relocatable
modules and kept symbols; its output; and the units' objects ([`CCPP65Builder::GetLinker`],
[`CCPP65Builder::GetOutput`], [`CCPP65Builder::GetUnitObject`]).

The HCP65 kernal reads objects with Assembler65Lib's own reader: there the object isn't a [`CAsmObject`] (it has no
virtual functions), so the reader the kernal compiles is the same as before (`__LIBC65__`, as the object's debug
records aren't there either).

## The profile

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
Assembler65Lib's profiled cores all ask it.

## The debug data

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
- The Lib65 suites' profiled runs (`TEST_PROJECT65_PROFILE`) give the same profile as before the move.
- TestAssembler65Lib's tests of the directives, the records written and read back and linked, and the stack walker on
  frames of each shape; TestCppCompiler65Lib's debug tests on compiled programs, walking and reading their variables;
  the IDE's debugger checks in both emulators.
- Every program the compiler's tests, the Lib65 suites and TestLibc65 build is assembled and linked through the
  interfaces; TestAssembler65Lib uses the 65's directly.  A builder whose target has no linker builds nothing
  ([Inside the Compiler](../inside.md), `TestCPP65JobsNoTarget`).
- CommonLibraries' `Tests/CheckAlone.py`, which the site build runs, fails if CommonLibraries' code includes an HCP65
  library or a CMake file, project, solution or card names an HCP65 folder; with `-build` it builds and runs every
  CommonLibraries suite from a copy of CommonLibraries alone.

## Decisions

- An AssemblerLib in CommonLibraries with the interfaces, Assembler65Lib the implementation, on the model of WindowLib
  and X11Lib (2026-12-07).
- What moves is renamed without the 65, every user in the three repositories changed (2026-12-08).
- No factory and no registry: each program makes what it uses and passes it in (2026-12-08).
- CppCompilerLib no longer chooses a target by an enum: a build ([`CCPPBuild::SetTarget`]), a unit
  ([`CCPPUnit::Init`]) and a check ([`CCPPSemanticPass::Check`]) take the [`CCPPTarget`] their caller made, the host's
  ([`GetCPPHostTarget`]) the default.  [`CCPP65Builder`] has no default: its caller sets one, for the 65C64 too, and
  until then it adds and builds nothing ([`CCPP65Builder::SetTarget`]).  The IDE's are BuildLib's
  ([`CBuildConfiguration::GetToolchainTarget`]) (2026-12-08).
- What an instruction does, for the profile, is MicroprocessorLib's, for both processors; the counter takes a
  described step (2026-12-08).
- The records' processors, registers and kinds of entry are the toolchain's, behind a description AssemblerLib
  declares and Assembler65Lib implements for each processor, passed in by whoever reads them (2026-12-09).
- The counter moved whole, with no counter interface: it has only one implementation, which knows no processor, and
  the debug server's profiler holds one (2026-12-08).
- W65C816 profiles count direct page accesses through `[dp]` and `[dp],y` too (2026-12-08): Assembler65Lib's opcode
  table had missed them, which the test of MicroprocessorLib's against it found; the table was fixed to match.
- AssemblerLib has its own copy of the chunk helpers; the 65 object keeps its own, so the HCP65 kernal, which
  compiles the object's reader, compiles nothing more (2026-12-08).
- The records and the line table keep their magic strings, `Asm65DebugRecords` and `Asm65LineTable`, and their
  versions: the files written before the move still read (2026-12-08).
- The records moved whole, the 65's processors and registers in them, to move back out to Assembler65Lib once the 65
  back end was HCP65's (2026-12-08); they did (2026-12-09).
- A stack walk's frames are AssemblerLib's, the walkers Assembler65Lib's; reading a stopped simulator's registers
  into a frame is the walker's processor's ([`AsmW65C816StackRegisters`], [`Asm65C64StackRegisters`]), so
  AssemblerLib stays on BaseLib only (2026-12-08).
- The object, library, assembler and linker interfaces have what the compiler uses of them, nothing it doesn't (an
  object's fingerprints are only the 65 linker's), and no output: only the 65 builder gives the linked bytes out,
  from the 65's linker (2026-12-08).
- The target makes them, as it makes its back end; the 65 builder knows its targets make the 65's (2026-12-08).
- An assembler's source and errors are AssemblerLib's ([`CAsmSource`], [`CAsmErrors`]); the 65's `.include` source
  stays Assembler65Lib's ([`CAsm65IncludeSource`]) (2026-12-08).
- CppCompilerLib's 65 back end is HCP65's CppCompiler65Lib: the targets, the IR65 and IRW65C816 back ends, the 65
  builder, the debugger's values and watches, the listing index.  CppCompilerLib includes nothing of HCP65's, and
  its front end is in CppCompilerLib still, named for the 65 where it was (2026-12-08).  The compiler's tests that
  compile 65 code are HCP65's TestCppCompiler65Lib; CommonLibraries' TestCppCompilerLib tests the front end and the
  IR, and builds and runs with nothing of HCP65's beside it (2026-12-08).
- The tests that need HCP65's libraries are HCP65's: the Lib65 suites (TestBaseLib65, TestStandardLib65,
  TestSupportLib65) and TestEmulatorDebugLib moved to `HCP65/Tests`, from where they read CommonLibraries' libraries
  and test projects (2026-12-09).  So is TestBaseLib's HCP65 build, the IDE's run of it on the HCP65, which links
  Libc65 and UserLib's start up: HCP65's `Tests/TestBaseLibHCP65` is a project of TestBaseLib's files where they are,
  with its card and run configuration, and CommonLibraries' files name no HCP65 folder (2026-12-09).  The scripts
  that run HCP65's suites moved with them, CommonLibraries' sweep keeping its own suites (2026-12-09).

## Not done

- The 22 front end files that are CppCompilerLib's but named for the 65 ([`CCPP65IRFrontEnd`], [`SCPP65Type`] and the
  rest) keep their names; renaming them is for a later plan.
