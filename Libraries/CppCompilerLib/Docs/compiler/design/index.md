# Compiler Design

How the compiler is designed, for whoever changes it: why each part is built as it is, and what
isn't done.  [Inside the Compiler](../inside.md) and the pages beside it describe what the compiler
does; these pages don't repeat them.

| Page | Is |
|---|---|
| [Front End](front-end.md) | The preprocessor, parser, declarations, types, constant expressions, exceptions and C++14 compliance. |
| [IR and Optimiser](ir.md) | Why there is an IR, the IR front end, the optimiser's passes and their order, inlining and profiles. |
| [W65C816 Back End](w65c816.md) | The target machine, the large model, D as the frame, calls, widths, alignment, allocation and speed. |
| [65C64 Back End](65c64.md) | The back end's shape, its registers (V, W and B as homes), its passes and the choices it makes. |
| [Self-Hosting](self-hosting.md) | Compiling the compiler for the W65C816 and running it there: where that stands and what blocks it. |
| [Assembler and Linker](assembler.md) | The assemblers, objects and libraries, the linker, its outputs and debug info, and the toolchain's shape. |
| [AssemblerLib](assemblerlib.md) | What the toolchain shares that isn't one processor's, in CommonLibraries: the interfaces an assembler, object, library and linker implement, the profile, the line table, the counter, the debug records and a processor's description. |
| [Libc65](libc65.md) | The C library and runtime: soft float, string routines, the maths tables, the heap. |
| [65 Test Suites](test-suites.md) | The libraries' own tests compiled for and run on the simulators: the harness, each suite and what it leaves out. |
| [Differential Testing](differential.md) | Random programs from Csmith run by gcc and on both processors, their checksums compared: the nightly run, triage, reducing, and the findings fixed. |

## Reference pages

The [reference](../reference/index.md) states every rule a test shows: one page for each clause of
N4140 and one for each part of the ABI.  Every one of the compiler's tests (the clause cases, the
hand-written cases and the test functions; the IDE's own parts are left out) is named under the
section that states it, and the site build fails on one with no home
(`Website/tools/check_test_coverage.py`).  So a new test needs its section written.  Its citations
were checked against N4140's text.
