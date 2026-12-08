# AssemblerLib Design

AssemblerLib (`CommonLibraries/Libraries/AssemblerLib`, on BaseLib only) holds what a toolchain's parts share that
isn't one processor's: the data that describes a linked program, and, as it grows, the interfaces a processor's
assembler, objects and linker implement.  Assembler65Lib in HCP65 is the implementation for the 65C64 and the
W65C816 ([Assembler and Linker](assembler.md)).  It is split the way WindowLib and X11Lib are: WindowLib declares the
window, canvas and clipboard, X11Lib implements them, and the program makes the one it uses and passes it in.  Here
the implementation is in another repository.

Why: CommonLibraries' libraries included Assembler65Lib's headers from HCP65 (CppCompilerLib in 11 files,
EmulatorDebugLib's profiler), so CommonLibraries couldn't be built or tested without HCP65 checked out beside it, and
a change across both needed commits in both, in the right order.  I'm not a fan of that.  Being moved in steps; the
first, the profile, is done (2026-12-08).

## What is in it

| Class | Is |
|---|---|
| [`CAsmProfile`] | The functions' profiles from runs of a linked program, added up over runs: each function's calls, cycles and direct page accesses, each line's entries and cycles, each line's call sites and the call tree.  Read and written as text ([`CAsmProfile::Write`], [`CAsmProfile::Read`]); a report for a person ([`CAsmProfile::WriteReport`]). |
| [`CAsmLineTable`] | The linker's line table: from an address to the source line its code is for, and the linked functions' fingerprints. |
| [`CAsmProfileProgram`], [`CAsmProfileCounts`], [`CAsmProfileCounter`] | What a counter is told of a program (its functions, the addresses that start a call, where each line starts), what it counted, and the counter itself, fed a described step at a time ([`SAsmProfileStep`]). |
| [`AsmWriteMagic`], [`AsmReadMagic`], [`AsmWriteText`], [`AsmReadText`] | The chunk files' text and magic, as the line table writes them. |

The names lost the 65 as they moved: `CAsm65Profile` is [`CAsmProfile`], `CAsm65LineTable` is [`CAsmLineTable`],
and so on.  The line table's magic string is still `Asm65LineTable`, so the debug files written before the move
still read.

## The profile

A profile is counted by whatever runs the program, an instruction at a time.  The compiler's tests run it on
Assembler65Lib's own cores ([`CAsm65ProfiledCore::Run`], which stays there with the cores and the recorder,
[`CAsm65ProfileRecorder`]); the IDE's Profile command counts it in the emulator, where EmulatorDebugLib's profiler
([`CDebugProfiler`]) holds a [`CAsmProfileCounter`] ([Debugger Design](../../ide/design/debugger.md)).  Either way
the counter is given each step already described: its address, cycles, the stack and frame before and after it, and
whether it calls, returns, sets the frame or has a frame operand.

The counter knows no processor.  What an opcode does is MicroprocessorLib's: [`CFast65C64::IsCallOrJump`] and
[`CFast65C64::IsReturn`] for the 65C64, [`CFastW65C816::IsCall`], [`CFastW65C816::IsReturn`],
[`CFastW65C816::SetsFrame`] and [`CFastW65C816::HasDirectPageOperand`] for the W65C816
([Simulators](../../libraries/microprocessorlib/simulators.md)).  The flat debug targets, the HCP65 emulator and
Assembler65Lib's profiled cores all ask it.

## Tests

AssemblerLib has no suite of its own; what uses it tests it:

- TestCppCompilerLib's profile tests run programs through [`CAsm65ProfiledCore::Run`] and check the profiles, the
  reports, the call tree and reading a profile back ([Listings](../reference/listings.md)).
- TestEmulatorDebugLib's debug server test counts a program on the W65C816's flat target; the IDE's profile checks
  count programs in both emulators.
- TestMicroprocessorLib checks the W65C816's step descriptions against its instruction factory, and
  TestAssembler65Lib checks them against Assembler65Lib's opcode tables, on all 256 opcodes.
- The Lib65 suites' profiled runs (`TEST_PROJECT65_PROFILE`) give the same profile as before the move.

## Decisions

- An AssemblerLib in CommonLibraries with the interfaces, Assembler65Lib the implementation, on the model of WindowLib
  and X11Lib (2026-12-07).
- What moves is renamed without the 65, every user in the three repositories changed (2026-12-08).
- No factory and no registry: each program makes what it uses and passes it in (2026-12-08).
- What an instruction does, for the profile, is MicroprocessorLib's, for both processors; the counter takes a
  described step (2026-12-08).
- The counter moved whole, with no counter interface: it has only one implementation, which knows no processor, and
  the debug server's profiler holds one (2026-12-08).
- W65C816 profiles count direct page accesses through `[dp]` and `[dp],y` too (2026-12-08): Assembler65Lib's opcode
  table had missed them, which the test of MicroprocessorLib's against it found; the table was fixed to match.
- AssemblerLib has its own copy of the chunk helpers; the 65 object keeps its own, so the HCP65 kernal, which
  compiles the object's reader, compiles nothing more (2026-12-08).

## Not done

- The debug records, the debug info and a stack walk's frames, still Assembler65Lib's.
- The object, assembler and linker interfaces, and CppCompilerLib's 65 back end moved to HCP65 behind a target
  interface; until then CppCompilerLib still includes Assembler65Lib.
- The CommonLibraries tests that run 65 code (the Lib65 suites, TestEmulatorDebugLib) still link Assembler65Lib.
