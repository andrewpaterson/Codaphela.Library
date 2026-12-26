REPORT D: assemblers, linker, assembly output, runtime routines
(stopped early on the coordinator's instruction; all six pages were read in full, checking was partly done: see E)

Pages (P1-P6):
P1 /home/andrew/Codaphela/HCP65/Libraries/Assembler65Lib/Docs/compiler/assembler-w65c816.md
P2 /home/andrew/Codaphela/HCP65/Libraries/Assembler65Lib/Docs/compiler/linker.md
P3 /home/andrew/Codaphela/HCP65/Libraries/Assembler65Lib/Docs/compiler/design/assembler.md
P4 /home/andrew/Codaphela/CommonLibraries/Libraries/AssemblerLib/Docs/compiler/design/assemblerlib.md
P5 /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/reference/output.md
P6 /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/reference/runtime.md
Code roots: A65 = /home/andrew/Codaphela/HCP65/Libraries/Assembler65Lib, CCL = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib,
C65 = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib, LIBC = /home/andrew/Codaphela/HCP65/Libraries/Libc65

A. FINDINGS

1. P5:89-98 | ERROR (incomplete list) | verified
   - "The kinds the compiler uses:" then six kinds: text, rodata, data, bss, init, fini.
   - The compiler also writes `tdata` and `tinit` sections, for `thread_local` objects on the W65C816 (the target with
     thread blocks): CCL/CPPUnitData.cpp:163 (`bThread ? "tdata" : ...`), :335 (a thread_local's exit node in tdata),
     CCL/CPPGlobals.cpp:889 (`AppendStartUpEntry("tinit", ...)`), CCL/CPPTarget.cpp:308 (`.section tdata.ThreadExitList, keep`),
     C65/CPPTargetW65C816.cpp:195 (HasThreadBlocks true).  The page never mentions thread_local at all.
   - Add two rows: `tdata` | W65C816: `thread_local` objects, their guards and exit nodes, as zeros (`.space`); and
     `tinit` | W65C816: the address of a routine that makes a `thread_local` object in a new thread.  The option row
     at P5:113 "(or `bss.label`)" should become "(or `bss.label`, `tdata.label`)".

2. P3:192-206 | ERROR (order of steps) | verified
   - "In order:" then the rows Layout / DefineLinkerSymbols, ResolveSymbols / LayoutSeldom / Relocate.
   - CAsm65Linker::Link (A65/Asm65Linker.cpp:421 on) calls Layout, then LayoutSeldom and FillSeldomTrampolines, then
     DefineLinkerSymbols and ResolveSymbols.  The LayoutSeldom row belongs above the DefineLinkerSymbols row.  Also
     AddStubs runs after FindMissing in both branches but MarkEarly runs after AddStubs (table has that right).
   - Move the `LayoutSeldom` row to straight after the `Layout` row.

3. P3:162-163 | INCONSISTENCY (page against itself and code) | verified
   - "its kind ([`EAsm65SectionKind`]: text, rodata, init, fini, data, bss; ..."
   - The enum has eight kinds, tinit and tdata too (A65/Asm65Object.h:66-77); P3:217 itself lists all eight.
   - "text, rodata, init, fini, data, bss, tinit, tdata".

4. P5:144-146 | INCONSISTENCY (against data.md and code) | verified
   - "on the 65C64 4 for an object of 4 bytes or more ..., or what `alignas` asks; on the W65C816 none, as alignment there is 1."
   - `alignas` is honoured on the W65C816 too: CCL/CPPGlobals.cpp:952-961 (VariableDataAlignment takes the larger of the
     target's alignment and what alignas asks), and
     /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/data.md:211 "`alignas` asks for more and gets it, on either processor".
   - "on the W65C816 none, as alignment there is 1, unless `alignas` asks."

5. P5:364 | ERROR (citation) | verified
   - "whether distinct literals are distinct objects is the implementation's to say ([lex.string] p12)"
   - In N4140 that sentence ("Whether all string literals are distinct ...") is [lex.string] p13
     (/home/andrew/Codaphela/build/n4140/n4140.txt, section starting line 2264: "[p13]" then that sentence).
   - "[lex.string] p13".

6. P3:329-332 | RULE (stale status, plan file) | verified
   - "the records are still being extended by the debugger's plans in HCP65-IDE ([`HCP65IDE/DebuggerPlan.txt`] and those beside it)."
   - All five debugger plans are "Status: finished 2026-11-26"
     (/home/andrew/Codaphela/HCP65-IDE/HCP65IDE/HCP65IDE/DebuggerPlan.txt, DebuggerFPlan.txt, DebuggerFixesPlan.txt,
     DebuggerGapsPlan.txt, Debugger65C64Plan.txt, line 1 of each).
   - Delete the clause from "; the records are still being extended" to the end of the sentence.

7. /home/andrew/Codaphela/HCP65-IDE/HCP65Build/Docs/compiler/building.md:135 against P2:49 | INCONSISTENCY (cross-page; building.md is another reviewer's) | verified
   - building.md: "[Linker and Outputs](linker.md) describes the three kinds of file."  P2:49: "A build writes one of four
     kinds of file" (Executable, Image, Module, Coprocessor), and building.md's own table has four.
   - building.md: "the four kinds of file".

8. P2:132, P3:314 (and building.md:111) | ERROR (off by one / two statements disagree) | verified
   - "`Limit`, on all four, is the highest address the linker may place anything at."
   - The linker's error is `mauiEnd > muiLimit` (A65/Asm65Linker.cpp:1450), so a program may end exactly at the limit: the
     limit is one past the highest byte.  P2:119-120 itself says of a coprocessor "`Limit` is the size of the address
     space", and A65/Asm65Coprocessor.h says "the linker places nothing at or above it".
   - "`Limit`, on all four, is where everything the linker places must end: nothing is placed at or above it."

9. P2:16-17 against P2:23 and P2:44 | INCONSISTENCY (one term, two things) | verified
   - "Inline and template functions, vtables, thunks and runtime routines are written by every unit that uses them, each
     in a COMDAT section" / "Libc65 and the runtime are linked as libraries".
   - The routines a unit writes are the compiler's own (R_Pure, R_BadCast, the 65C64's R_DivideSigned: CCL/CPPUnit.cpp:2068);
     the W65C816's `R816_` runtime is Libc65 assembly linked as libraries (P6:31-34).  A reader can't tell which "runtime" is which.
   - P2:16: "... thunks and the routines the compiler writes into a unit (`R_Pure`, the 65C64's `R_DivideSigned`) ...";
     P2:23: "Libc65 and the W65C816's runtime routines (`R816_...`) are linked as libraries: ...".

10. P1:55 and P1:73-76 | INCONSISTENCY (page against itself; a rule left out) | verified
   - Table: "`[value]` | Absolute, in the data bank"; text: "it is an error unless the label is in the instruction's bank."
   - The missing link is in A65/AssemblerW65C816Syntax.txt:83-85 and A65/AsmW65C816Instructions.cpp:594-597: the data bank
     is taken to be the program bank; write `:24` when it isn't.  P2:40-41 has the same gap.
   - After "in the instruction's bank" add: "(the assembler takes the data bank to be the program bank: write `:24` when it isn't)".

11. P4:53 | INCONSISTENCY (against code) | verified
   - CAsmLinker row: "... what nothing uses left out, lazy functions, a late part."
   - The interface also has seldom code: SetSeldom, AddSeldomEntry, AddSeldomForbidden
     (/home/andrew/Codaphela/CommonLibraries/Libraries/AssemblerLib/AsmLinker.h:52-54).
   - "... lazy functions, a late part, seldom code."

12. P3:190-297 | ORDER (something used before/without being explained) | verified
   - The steps table (P3:199-201) speaks of "late code", "a late or seldom entry" and MarkEarly, and the Linker section
     has subsections for Lazy loading and Seldom code, but none for late code: SetLate/AddLateEntry are never named on
     the page.  The user page has it (/home/andrew/Codaphela/HCP65/Libraries/Assembler65Lib/Docs/65c64/linking.md:207 "Late code").
   - Add a "### Late code" subsection before "### Seldom code" ([`CAsm65Linker::SetLate`], [`CAsm65Linker::AddLateEntry`],
     LayoutLate: late text placed from the region's start, one that doesn't fit placed early), or at least a link to
     linking.md#late-code where the table first says "late".

13. P6:300 and P6:528-535 | INCONSISTENCY (table against the file) | verified for the file, likely for the table
   - "`IRW65C816Runtime-Common.asm` | The divides, `R816_Mul64`, the shifts, BCD, `R816_CopyBytes`, the zero counts and their tables."
   - The file also holds R_GuardAcquire, R_GuardRelease, R_GuardAbort and R_PushExitNode (LIBC/IRW65C816Runtime-Common.asm:3058,
     3142-3143, 3193-3195).  P6's "Routines on other pages" table lists R_DynamicCast, R_Pure, R_BadCast, R_RecursiveInit
     for Objects at Run Time but none of these four (objects.md does name R_GuardAcquire; I did not open its section).
   - Add to the file row: "; and the shared static local guards' and exit list's routines (`R_GuardAcquire`,
     `R_GuardRelease`, `R_GuardAbort`, `R_PushExitNode`)", and add those names to the last table's Objects / Start-up rows.

14. P6:90 against P6:261 | INCONSISTENCY (page against itself) | verified
   - "**Pushed routines** (the 64 bit multiply and divides, the zero counts and BCD)"
   - R816_CopyBytes is a pushed routine too (P6:261 "called as a C function"; C65/IRW65C816Runtime.cpp table: bScratch false).
   - "(the 64 bit multiply and divides, the zero counts, BCD and `R816_CopyBytes`)".

15. P3:341 | INCONSISTENCY (against code) | verified
   - "[`CAsm65Memory`] | Flat memory for a 65C64 program ..."
   - It is the W65C816's test memory too (A65/Asm65Memory.h:90-92; A65/AssemblerW65C816Syntax.txt:139-142).
   - "Flat memory for a 65C64 or W65C816 program ...".

16. P5:221-223 and P5:270-272 | ERROR (citation says more than the paragraph) | unsure (p6 not read to its end before I was stopped)
   - "requires the program to have one of each ([basic.def.odr] p6)" and "break [basic.def.odr] p6, which needs no diagnostic".
   - In N4140 "no diagnostic required" is [basic.def.odr] p4's wording (n4140.txt: section at line 2839, p4); p6 allows
     several definitions under conditions and makes a breach undefined behaviour.
   - Proposed: "... break [basic.def.odr] p6: the behaviour is undefined, and the program has the first unit's."  Check p6's last sentence first.

17. P6:31-33 | ERROR (small) | verified
   - "Libc65's are linked as libraries, each in a section of its own"
   - The four 64 bit divides share one section, `text.R816_Div64` (LIBC/IRW65C816Runtime-Common.asm:41-45); the pairs
     UDiv16/URem16, SDiv16/SRem16, UDiv32/URem32, SDiv32/SRem32, Clz16/Clz32, Ctz16/Ctz32 share one each, and the three
     wide 16 bit multiplies share `text.R816_MulWide16` (LIBC/IRW65C816Runtime-MathTables.asm:770-773).
   - "each routine, or family of routines with one body, in a section of its own".

18. P3 throughout, P4:12-13, P4:149-150 | RULE (plan and notes files; dates of who/when) | verified
   - Plan/notes .txt files named to the reader: P3:9-16 (three files "hold the rules": Assembler65C64Syntax.txt,
     AssemblerW65C816Syntax.txt, W65C816Names.txt "the finished plan"), P3:88, P3:156, P3:228 ("`Kernal/ClockPlan.txt`"),
     P3:288 ("The plan's `jml [slot]`": which plan is not said), P3:332 (DebuggerPlan.txt), P3:366; P4:13 ("(`AssemblerLibPlan.txt`)"),
     P4:150 ("renaming them is for a later plan").
   - Dates of when a thing was built, in brackets through the text: P3:55, 58, 64, 66, 88, 103, 124, 149, 184, 228, 244,
     255, 259, 267, 306-309 (in the table's Class cells), 319, 360; P4:12 ("Moved in steps from 2026-12-07 to 2026-12-09").
     The brief's rule names "(decided ...)" dates; these are build dates, so I rate the breach likely, not certain.
   - Drop the dates and the plan names; P3:288 "The plan's `jml [slot]`" -> "A `jml [slot]`".

19. P6:34-37 | WRITING (can't be parsed) | verified
   - "A coprocessor program's ([`CCPP65Builder::SetCoprocessor`]) leaves out [`CPP65_LIBC65_KERNAL_UNIT`], Libc65's kernal calls,"
   - A possessive with no noun.  "A coprocessor program's Libc65 ([`CCPP65Builder::SetCoprocessor`]) leaves out ...".

20. P6:273 and P6:279-282 | WRITING (one letter, two meanings) | verified
   - "reads entry n & 63 of `R816_Bits<n>` ... X being n times the entry's size"; the table header writes `R816_Bits<n>` nowhere but the text does.
   - `<n>` in the name is the width (16, 32, 64: C65/IRW65C816Runtime.cpp:205-229) and n in `1 << n` is the count.
   - "reads entry n & 63 of `R816_Bits16`, `R816_Bits32` or `R816_Bits64`, by the value's width".

21. P2:146-150 | WRITING (thing used, never introduced) | verified
   - "look for `(linker stubs)` in the map first."
   - The page never says a map is written or where; building.md:135-137 says it is `<program>.map` beside the program.
   - Add to P2's Debug info section (or a new line there): "The linker's map, `<program>.map`, is written beside it too."

22. P5:160 | WRITING | verified
   - "`.align n` | Data of more than one byte's alignment" -> "Data whose alignment is more than 1".

23. P5:164 | WRITING (pronoun) | verified
   - "`.relax` | W65C816 only: after it, so a branch too far ..." ("it" is the `.width` of the row above)
   - "W65C816 only: after the `.width`, so that a branch too far for its byte is made long".

24. P6:7 and P3:6 | RULE (page framing) | verified
   - P6:7 "This page lists each routine by the name a listing shows, ..."; P3:6-7 "this page is for a programmer who will change them".
   - P6: "Each routine is listed by the name a listing shows, ..."; P3: "What follows is for a programmer who will change them: ...".

25. P4:10-28 and P4:56-59 | ORDER / RULE (a design page as a change log) | verified
   - Three paragraphs after the first (P4:10-28) tell how the code was moved ("Why: ...", "Moved in steps", "The scripts
     that run HCP65's suites moved with them"), before the reader is told what is in the library; P4:56 "The names lost
     the 65 as they moved".  P4:25 is also one line of about 150 columns (wrapping broken; not reflowed, per the brief).
   - Put "What is in it" straight after the first paragraph; gather the history into one short section after
     "Interfaces", "Why it is a library of its own", in the present tense.

26. P4:6 | WRITING (pronoun) | verified
   - "... ([Assembler and Linker](assembler.md)).  It is split the way WindowLib and X11Lib are" ("It" follows Assembler65Lib but means the pair)
   - "The two are split the way WindowLib and X11Lib are".

27. P1:140-141, P3:94-95 | ERROR (small) | verified
   - "checked against MicroprocessorLib's W65C816 simulator by `TestAsmW65C816Opcodes`"
   - The test compares against CW65C816InstructionFactory, the simulator's instruction table, with two allowed
     differences (jml is JMP there; per is a stack instruction):
     /home/andrew/Codaphela/HCP65/Tests/TestAssembler65Lib/TestAssembler65Lib/TestAsmW65C816.cpp:73-95.
   - "checked against the instruction table of MicroprocessorLib's W65C816 simulator".

28. P6:334-335 | ERROR (small) | verified
   - "declared in Libc65's [`Libc65/softfloat.cpp`]" - they are defined there (LIBC/softfloat.cpp:651-683). "defined in".

29. P2 section order | ORDER | verified
   - "Missing names" (P2:144) is last, after Outputs and Debug info, though it is about linking, and the one sentence on
     a missing `R816_` routine sits alone under "W65C816" (P2:44-45).  The heading "W65C816" (P2:33) covers only banks.
   - Order: What a compiled unit gives the linker; Linker's symbols; Banks (W65C816); Missing names (with P2:44-45 moved
     into it); Outputs; Debug info.

Other WRITING of the same sorts, not listed singly: about 10 more, mostly in P3 and P4: long table cells holding a
paragraph (P3:24-28, 52-53, 196-205, 345-346; P4:34-54), and sentences that lean on internal names without a gloss
(P3:55-58 "shared text it had already emitted", P4:17-21).  P1, P2, P5 and P6 have few.

Checked and found right (so they needn't be rechecked): P1's registers, flags, every operand mode, the `.width`,
`.relax` and `.word24` rules, the widths unknown after xce/plp/rti, mvn/mvp operand order, `beq C + 3` / `brl`
(A65/AsmW65C816Assembler.cpp, AsmW65C816Instructions.cpp); P2's kind order, `__<kind>_start/_end/__end`, bank rules,
the four output kinds and all four XML examples against the real projects (HCP65ModPlay, HCP65Boot, HCP65UARTBoard,
Raster65Pixels .vcxproj); P3's 16 passes, "Labels did not settle", include depth 8, object version 6, stub `$DB`,
default text `$10000`, limit `$80000`, defaults stub-missing and remove-unused on; P4's 22 files, magic strings;
P5's two function examples, the global examples, the section options, the label forms, string literal bytes, against
TestCPPObjectsAndNames.cpp:1866-2212 and TestCPP65Generator.cpp:323-360; P6's scratch layout (D+5, D+15, D+19, D+23),
every R816_ name and its class (scratch/pushed/frame), the three files' contents, table sizes, BCD and CopyBytes
argument bytes (12), every register suffix in the memory table, the soft float names, frame of 186 bytes, the
divide-by-zero table against TestCPPCallsAndRuntime.cpp:1065-1150, [expr.mul] p4 and [expr.shift] p1.  Every link
and anchor on all six pages resolves (script over the Docs folders).

B. PER PAGE

P1 assembler-w65c816.md: order is sound (registers, widths, operands, jumps, data, bank 0, the rest, C++ use) and the
writing is clear and short.  Its one weakness is leaving out the data-bank assumption (finding 10).
P2 linker.md: good writing; order would be better with Missing names moved up beside the bank rules (finding 29), and
"runtime" is used for two things (finding 9).
P3 design/assembler.md: order is sound but for the missing Late code section and the misplaced step row.  What hurts it
most is history in the text: dates in brackets on nearly every section and plan files named to the reader; table cells
that are whole paragraphs come second.
P4 design/assemblerlib.md: the weakest of the six in order: it opens with four paragraphs of how the code was moved
before saying what the library holds, and reads partly as a change log.  Sentences are dense with bracketed references.
P5 reference/output.md: well ordered (a unit, sections, directives, labels, shared, globals, extern, strings, tables,
assembly) and well written; its fault is completeness (thread_local's sections, alignas) and two citations.
P6 reference/runtime.md: well ordered and accurate against the assembly as far as I checked; small slips only
(a broken sentence, n used twice, lists a routine or two short).

C. EDITS MADE

None.

D. FACTS

- Linker places kinds in the order text, rodata, init, fini, tinit, data, bss, tdata | P2:27, P3:217
- Text starts at $10000 by default | P2:92, P3:217
- W65C816 bank size $10000; only `at` sections in bank 0 | P2:35-39, P3:223-225
- Compiler's default limit CPP65_HEAP_ADDRESS = $80000 | P3:52
- Missing names stubbed and unused sections removed, on by default in the compiler's link | P3:52
- Stub is `stp`, $DB on the W65C816; map shows `(linker stubs)` | P2:147-149, P3:251-253
- At most 16 passes (ASM65_MAX_PASSES), `.include` 8 deep | P3:76, P3:109
- Object version 6 (ASM65_OBJECT_VERSION) | P3:176
- Four output kinds: Executable, Image, Module, Coprocessor; debug info `<program>.debug` | P2:49-132, P2:136, P3:319
- Coprocessor address space 1MB, Limit 0x100000 | P2:116-128
- Section name = kind, dot, label; examples `text._Add__Fii`, `data._gTotal`, `rodata.Str0` | P5:24-25
- Register entry suffixes `.ab` (65C64), `.ax` (W65C816); W65C816 writes `.width (A, X), 16` and `.relax` after the plain label | P5:31-63
- W65C816 `int` 2 bytes, pointers 4 bytes (`.long`) on both; W65C816 alignment 1 | P5:76, P5:296
- String labels `Str<n>` local; shared ones `Str_` + 32 hex digits, global COMDAT | P5:344-347
- Start-up labels `R_Initialise<n>`, `R_Finalise<n>`; static local `S0_n`, guard `G0_n` | P5:93-98, P5:189
- W65C816 frame: 22 bytes of scratch D+1..D+22, own values from D+23; operand a at D+15, b at D+19; remainder left at D+5 | P6:78-85, P6:187
- Copies over 64 bytes (8 preferring size) are calls: `_memcpy.aby` (65C64), `R816_CopyBytes` (W65C816) | P6:58-59, P6:247-265
- W65C816 `size_t` is 16 bits; 32 bit count forms `memset32` etc. | P6:502-505
- MathMult and MathInvertHigh are 128KB each; MathTables option picks IRW65C816Runtime-MathTables.asm or -MathSafe.asm | P6:276-277, P6:295-302
- Soft float: W65C816 frame operand entries `name.dp` (X, Y offsets, A result offset), frame of 186 bytes, about 450 bytes of stack | P6:415-438

E. COVERAGE

Read in full, every line: all six pages (P1 1-157, P2 1-150, P3 1-370, P4 1-150, P5 1-428, P6 1-535).
Checking not reached when stopped:
- P5: the Labels table rows one by one (only the forms tested by TestCPPOutputLabelBindings were checked); the
  "definition is refused" list (P5:308-322); [basic.link] p3, [dcl.type.cv] p4 and [dcl.fct.spec] p4 were located in
  N4140 at those paragraph numbers but their text not read against the page; [basic.def.odr] p6 not read to its end.
- P6: the 65C64 soft float and signed divide register rules (which registers are kept) against the 65C64 assembly and
  calling.md; the multiply selection rules (P6:142-158) against the back end; the claims about `__builtin_popcount`.
- P3: the lazy and seldom subsections against Asm65LinkerLazy.cpp / Asm65LinkerSeldom.cpp; the "Rest of the library" table but for CAsm65Memory.
- P4: the Profile and Debug data sections against AssemblerLib's code (only names were checked to exist).
- No comparison of my pages' restated facts with calling.md, startup.md or objects.md beyond the anchors.
