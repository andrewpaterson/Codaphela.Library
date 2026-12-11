# Compiler Design

How the compiler is designed and why, for whoever changes it: the decisions behind each part, with their reasons and
dates, and what isn't done.  [Inside the Compiler](../inside.md) and the pages beside it describe what the compiler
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
| [Libc65](libc65.md) | The C library and runtime: soft float, string routines, the maths tables, the heap, FAT in assembly. |
| [The 65 Test Suites](test-suites.md) | The libraries' own tests compiled for and run on the simulators: the harness, each suite and its exclusions. |
| [Differential Testing](differential.md) | Random programs from Csmith run by gcc and on both processors, their checksums compared: the nightly run, triage, reducing, and the findings fixed. |

The plans the compiler is still being built from stay beside its code: [`CppCompilerLib/Cpp14CompliancePlan.txt`] and
[`CppCompilerLib/W65C816.txt`].  `ConsolidationPlan.txt` (finished 2026-12-01), `OptimiserFollowUpPlan.txt`
(finished 2026-12-04) and [`CppCompilerLib/SemanticLayerPlan.txt`] (finished 2026-12-06) are kept as the records
their steps are cited by.
