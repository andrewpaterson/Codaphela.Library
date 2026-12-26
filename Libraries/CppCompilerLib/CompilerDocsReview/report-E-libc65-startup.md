REPORT E: Libc65, the language support library, start-up and exit

Pages:
 L  = /home/andrew/Codaphela/HCP65/Libraries/Libc65/Docs/compiler/libc65.md
 D  = /home/andrew/Codaphela/HCP65/Libraries/Libc65/Docs/compiler/design/libc65.md
 LB = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/library.md
 S  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/startup.md
Code roots: LIBC = /home/andrew/Codaphela/HCP65/Libraries/Libc65, N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt

Stopped early on the coordinator's instruction: the checks I had not reached are listed in E.  No edits were made.

A. FINDINGS

1. L:342-344 | ERROR | verified
   - "`math.h` has [`fabs`], [`sqrt`] ... [`modf`] (exact), and [`exp`], [`log`], [`log10`], [`pow`], [`sin`], [`cos`],
     [`tan`], [`atan`], [`asin`], [`acos`] and [`atan2`], with their `f` and `l` forms."
   - LIBC/math.h:13-79 has no `log10f`; no `l` form of sin, cos, tan, atan, asin, acos, atan2 (nor of ldexp, frexp,
     modf, which L:358 does say).  The `l` forms that exist are fabsl, sqrtl, floorl, ceill, truncl, roundl, fmodl,
     powl, logl, log10l, expl, fminl, fmaxl.  The page also leaves out `hypot`/`hypotf`, `lround`/`lroundf`,
     `llround`/`llroundf` and the macros HUGE_VAL, HUGE_VALF, INFINITY, NAN, M_PI, all in math.h.
   - Propose: "... each with its `f` form but [`log10`]; the `l` forms are those of [`fabs`], [`sqrt`], [`floor`],
     [`ceil`], [`trunc`], [`round`], [`fmod`], [`pow`], [`log`], [`log10`], [`exp`], [`fmin`] and [`fmax`].  It also has
     [`hypot`], [`lround`] and [`llround`] with their `f` forms."  (D:88-90 "and their `f` and `l` forms" for frexp,
     ldexp, modf has the same slip: they have no `l` forms.)

2. L:140 against LB:357 | INCONSISTENCY | verified
   - L: "A block from [`malloc`] is aligned to 4 bytes"; LB: "The memory comes from [`malloc`] ...: aligned to 8 on both
     processors".
   - CommonLibraries/Libraries/BaseLib/TrueMallocator.h:39-44 (TRUE_MALLOCATOR_ALIGNMENT_LOG2 3 in a 32 bit build: 8
     bytes), CPPTargetW65C816.cpp:165 (`__STDCPP_DEFAULT_NEW_ALIGNMENT__=8UL`), basic.md:679, casts-and-memory.md:565,
     baselib/memory.md:91 all say 8.  The case L cites only tests `& 3` (TestLibc65Stdlib.cpp:949-971).
   - Propose L: "A block from [`malloc`] is aligned to 8 bytes, whatever its size" (the case checks 4).

3. L:333-334 and D:59-60 | ERROR | verified against the table both cite, which side is stale unknown
   - "25 to 220 cycles a call for normal operands, 20 to 96 times faster than the compiled C++" (D: "the table is at
     the top of [`softfloat65C64.asm`]").
   - LIBC/softfloat65C64.asm:27-33: the cycles run from 19 (to int) to 218 (double sqrt), and the ratios from 13
     (from long long, 545/42) to 127 (float sqrt, 16980/134).
   - Propose: "19 to 218 cycles a call, 13 to 127 times ..." or remeasure; say it once (the design page) and link.

4. D:204-205 | ERROR | verified
   - "... `BaseLib/BankMallocator.cpp` and [`stdlibW65C816.asm`] (the kernal call), as TestLibc65 does.
     [`CCPPTargetW65C816::GetLibc65Units`] doesn't list them."
   - HCP65/Libraries/CppCompiler65Lib/CPPTargetW65C816.cpp:308 lists "stdlibW65C816.asm" (and CPP65Builder.cpp:300
     drops it for a coprocessor program).  Only the two BaseLib units aren't listed.  The file is also no longer one
     kernal call: it has stdio's device call, the host file call, the break call, the time call and the locks
     (LIBC/stdlibW65C816.asm:1-136).
   - Propose: "... adds their units itself: `BaseLib/TrueMallocator.cpp`, and on the W65C816
     `BaseLib/BankMallocator.cpp`, as TestLibc65 does.  [`CCPPTargetW65C816::GetLibc65Units`] doesn't list those; it
     does list [`stdlibW65C816.asm`], Libc65's kernal calls."

5. S:265 | ERROR (citation) | verified
   - "C++ allows it ([class.temporary] p6)"
   - N4140's [class.temporary] has 5 paragraphs; a reference bound to a temporary is p5.  Propose "[class.temporary] p5".

6. LB:561 | ERROR (citation) | verified
   - "`std::move_if_noexcept(t)` ... ([forward] p7)"
   - N4140 [forward] p7 is the example for `std::move`; `move_if_noexcept`'s Returns is p9.  Propose "[forward] p9".

7. D:276-278 against LB:129-132 | INCONSISTENCY | likely (D stale)
   - D: "it runs a program of [`offsetof`] and `sizeof`, since [`offsetof`] isn't a constant initialiser to it"
   - LB: "which the compiler works out as a constant ..., so it can be used in a constant expression"; extensions.md:231-233
     says the same and cites TestCPPExtensionsOffsetof using it in `static_assert`.  D repeats a comment in
     HCP65/Tests/TestBaseLib65/TestBaseLib65/TestFatW65C816Layout.cpp:15-16 that looks stale too.
   - Propose D: drop "since [`offsetof`] isn't a constant initialiser to it", or say why the program is still run.

8. D:11-12 | RULE | verified
   - "The maths tables were planned in [`MathTables/MathTables.txt`].  It is finished and folded into this page; it is
     kept as the record [`CppCompilerLib/W65C816.txt`] cites."
   - A website page pointing at two internal plan files.  Propose deleting the paragraph.

9. D:3-5 | RULE | verified
   - "[Libc65] says what the C library has ...  This page says why they are built the way they are ..."
   - Page framing.  Propose opening with the content: "Libc65's soft float and string routines are hand written
     assembly, with the C++ kept as the reference; ..." and keep the links to the sibling pages after it.
   - Lesser cases of the same: LB:8-10 "Each rule is given in this page's own words ...", LB:14 "This page says what
     its C++ headers declare".

10. D throughout | RULE | unsure (measurement dates may be wanted; decision dates are not)
   - Dated history as headings and narrative: D:64 "On 2026-10-30 the W65C816 was found running the compiled ...",
     D:70 "(2026-10-30 to 2026-10-31; ...)", D:151 "On 2026-10-29 17 of ...", D:184 "**Tables out of ROM: the split
     (2026-11-06).**", D:194, D:231 "**The bugs and the benchmark (2026-10-30).**", D:251, D:256 "**Why assembly
     (2026-10-31).**", D:281 "FAT12 was dropped ... (2026-10-31; ...)", D:287, D:305 "**Only the reading in assembly
     (2026-12-11).**", D:325 table head "Before (2026-10-31)".
   - D:256, 281 and 305 date decisions, which the rule forbids; the others date measurements.  Propose taking the
     dates out of the bold run-in heads and the decision sentences, keeping a date only beside a measured number.

11. S:235-273 ("### Each thread's own") | ORDER | verified by reading
   - The section on `thread_local` blocks, `tinit` and `__ThreadDelta` is a subsection of "## main", between main's
     result and "### Its arguments".  It has nothing to do with `main`, and it leaves the next heading, "Its
     arguments", with no referent.
   - Propose moving it to the end of "## Initialising globals" (after "Exceptions at start-up"), where S:125-128
     already points to it with "(below)", and renaming S:275 "### main's arguments".

12. L:171-191 ("### On a coprocessor") and L:193-293 ("## Input and output") | ORDER | verified by reading
   - "On a coprocessor" is under "## Memory" but says what a coprocessor program may use of the whole library
     (runtime, string.h, math.h, no stdio, assert).  "Input and output" also holds how a program ends (L:258-262),
     all of `time.h` (L:264-293) and `printf`'s rounding (L:255-256); its `<!-- tests -->` comment lists the Time
     tests.  "## Headers" holds the string functions, ctype, strtol, getenv, rand, qsort and signal as loose
     paragraphs after its table.
   - Propose `##` sections: Headers (table only) / Strings / Conversions and other stdlib functions / Signals /
     What it is written in / Memory / Input and output / Time / Ending a program (two lines and a link to
     Start-up and Exit) / Floating point / Maths library / Coprocessor programs / Reentrancy / Threads / Testing.

13. D:227-331 ("## FAT16 and FAT32 in W65C816 assembly") | ORDER | judgement
   - 105 of the page's 350 lines are BaseLib's FAT code: its sixteen bugs, its benchmark, boot time.  Only the
     "C++ for reference, assembly for speed" pattern ties it to Libc65.  BaseLib has
     /home/andrew/Codaphela/CommonLibraries/Libraries/BaseLib/Docs/libraries/baselib/fat.md, which links here
     (fat.md:399).  Propose moving the section to fat.md (or a BaseLib design page) and leaving the table row at D:25
     with a link.

14. LB:36-54 and LB:711 | INCONSISTENCY | verified
   - "Libc65 has every header of Table 16, each as a hosted implementation has it ...:" then a table that includes
     `<utility>`.  N4140 [compliance] Table 16 has no `<utility>`.  LB:711 ("Table 16's, and C's of above") leaves it
     out again.
   - Propose LB:37: "Libc65 has every header of Table 16, and `<utility>` beside them, ..."; LB:711: "Table 16's,
     `<utility>`, and C's of [above]".

15. LB:312-316 against S:384-385, S:437 | INCONSISTENCY | verified
   - LB: "[`atexit`] ... takes at least 32, and the 33rd returns nonzero"; "[`at_quick_exit`] ... at least 32".
     S: "at most 32 can be registered, and the 33rd call returns -1".
   - LIBC/stdlib.cpp:992 ATEXIT_MAX 32, :1074 AT_QUICK_EXIT_MAX 32, both return -1 when full.  "At least 32" is the
     standard's wording and contradicts the 33rd failing.  Propose LB: "it takes 32, the fewest C++14 allows, and
     the 33rd returns -1".

16. L:98 | WRITING / likely ERROR | verified against LIBC/string.cpp:1-5
   - "On the W65C816, `stringW65C816_16.asm` (...) and `stringW65C816.asm` (...) replace the block and vector
     functions, using `mvn` and `mvp`.  On the 65C64, `string65C64.asm`."
   - "Block and vector" are the 65C64's instructions (D:110-112), not functions of the W65C816; the last sentence
     has no verb.  Propose: "C++, the reference: all but [`strstr`] is assembly on both processors.  On the W65C816,
     `stringW65C816_16.asm` (...) and `stringW65C816.asm` (...), the moves by `mvn` and `mvp`.  On the 65C64,
     `string65C64.asm`, by its block and vector instructions."

17. L:137-138 | ERROR (omission) | verified
   - "On the emulators the heap is `0008:0000` to `000F:FFFF`, or above the program from `0020:0000` when there is
     more than 2MB of memory."
   - LIBC/stdlib.cpp:47-70: with more than 16MB it is from `0100:0000`, past the devices' page; with 2MB to 16MB it
     ends at the memory's end or `00FE:FFFF`.  Propose adding "..., or from `0100:0000` when there is more than 16MB".

18. S:75-77 against S:64 | INCONSISTENCY | verified
   - Prose: "The heap is set up by Libc65 at the first [`malloc`], not by the start-up"; the table's Heap row says the
     coprocessor's start-up does set it up (HCP65/Coprocessor/CoprocStart.asm, `___HeapInit`).
   - Propose: "..., not by the start-up, but for a coprocessor's".

19. L:264-292 | INCONSISTENCY (term) | verified
   - "kernel" ten times in the time paragraphs, "kernal" 25 times in the rest of the page (and in D, LB, S).
     Propose "kernal" throughout (link targets `kernel-calls.md` stay).

20. S:314-325 | ORDER | verified by reading
   - The table's columns are headed "1", "2", "3" and explained only in the paragraph after it.  Propose heads
     "Thread-local destructors | atexit and the exit list | fini table", and drop the paragraph's numbering.

21. S:167-181 | ORDER | verified by reading
   - "exit list" is used in the table at S:170-171 and at S:174 and defined at S:177; "COMDAT section" (S:181) is
     never explained.  Propose moving the "An *exit list* is ..." paragraph above the table, and "in a section the
     linker keeps one copy of".

22. L:34 | WRITING | verified
   - Table row "`ctype.h`, `time.h`, `signal.h`, `errno.h`, `assert.h` |  |" has an empty Has cell.  Propose "The
     classifications; time and the clock; signals; [`errno`] and its four codes; [`assert`] (below)".  The table
     also leaves out `libc65lock.h`, which L:423 uses.

23. L:244-247 | WRITING | verified against LIBC/stdio.cpp:144-148
   - "A byte written with [`fputc`] was a kernal call of its own." Past tense of a state the reader never saw.
     Propose: "Without the buffer each [`fputc`] would be a kernal call of its own."

24. L:268-273 | WRITING
   - "The sums, and whether the registers are a date (1980-01-01 if they aren't, or there is no clock), are here, in
     the program, where there is room"; "the day one the month has (the 29th of February 2100 isn't)".  Both need a
     second reading.  Propose: "The kernal only moves the clock's BCD registers.  `time.cpp` converts them and checks
     that they are a date; if they aren't, or there is no clock, the time is 1980-01-01. ... a date from 2000-01-01
     to 2199-12-31 23:59:59, with a day the month has (2100 has no 29th of February)".

25. L:217-219 | WRITING
   - "A `0x` with no digit after it is taken, `x` and all, as 0, and a number's `e` and sign with no digit after them
     are taken and the number is what came before, as glibc's are ([`strtol`] and [`strtod`] leave the `x` and the
     `e`)."  Three clauses, two "taken", an unclear "as glibc's are".  Propose two sentences, one for `0x`, one for
     the exponent, each ending "as glibc's `sscanf` does".

26. S:187-192 | WRITING
   - "... is made after all of the unit's own globals, where the unit writes its instances, even when a global
     defined before others reads it: that global reads 0."  "Defined before others" has no clear meaning.  Propose:
     "... even when one of those globals reads it: that global reads 0."

27. S:66-70 | WRITING
   - "The W65C816's stack has to stay above the kernal's stack canary at `$0200`": only under the kernal is there a
     canary.  Propose "Under the kernal the stack has to stay above ...".

28. LB:679-680 against LB:666-667 | WRITING | verified against LIBC/atomic:118-160
   - "The 65C64 reads and writes 32 bits in one instruction, so has none."  On the 65C64 a 4 byte atomic load still
     calls the general routine `__AtomicLoad32`, so the reason given reads as if it were in line.  Propose: "The
     65C64 has none: its 4 byte loads and stores use the general routine."

29. LB:352 against LB:415 | INCONSISTENCY (table against prose) | verified against LIBC/new.cpp
   - Table: sized `operator delete` is "[`free`]: the size is ignored"; prose: "Libc65's sized forms call the unsized
     ones".  Propose the cell "the unsized form: the size is ignored".

30. L:352 against L:342 | WRITING
   - "the exact functions and [`sqrt`]": `sqrt` is already in the list L:342 calls exact.  Drop "and [`sqrt`]".

31. LB:429 | ERROR (citation, minor) | verified
   - "can't be copied or assigned ([type.info] p1)": the deleted copy operations are in the section's synopsis; p1
     is about what the class describes.  Propose "([type.info])".

32. S, LB | WRITING (style, site-wide) | verified
   - A case cited bare at a sentence's end reads as part of it: S:34, 371, 373, 386, 396, 400-402, 409, 419, 430,
     449, 458 ("... ends the program with 3 `#!case TestLibc65StdlibExit`."); LB:58, 69, 121, 440, 452, 661.
     Elsewhere on the same pages, and always in L, it is "(`#!case Name`)".  The other reference pages do both too
     (access.md 110 of 120 bare), so this wants one decision for the site.

33. Duplicated between L and D (ORDER): the two string files and their 16 bit entries (L:98, D:138-141, nearly word
    for word); the 65C64 soft float's speed (L:333, D:59); the frame operand entries (L:334-336, D:102-103); MemSwp
    and the bit finders (L:119-122, D:146-147); the coprocessor program's Libc65 (L:171-191, D:219-225); the heap by
    banks (L:150-169, D:201-214).  Apart from findings 3 and 16 I found no fact the two state differently.

More WRITING of the same sorts, not listed: about 10 (paragraphs of several ideas, chiefly L:199-202, L:214-221,
LB:357-361, LB:627-634, S:277-285; lines not wrapped at 100 columns at LB:67 and LB:698).

B. PER PAGE

L (libc65.md): the order is the weakest of the four: "Headers" and "Input and output" are grab-bags and the
coprocessor section sits under Memory (finding 12 has the order).  The writing is terse to a fault: long sentences
of clauses joined by commas and colons with words left for the reader to supply.

D (design/libc65.md): order is sound for its Libc65 part, but a third of it is BaseLib's FAT history, and the whole
is told as a dated diary, which the house rules for design pages are against.  Paragraphs are short and clear; the
habit that hurts is history ("was found", "followed", "was dropped") in place of what the code does and why.

LB (library.md): well ordered, following clause 18's own order, with the summary tables at the end.  The writing
is the best of the set; its faults are the two wrong citations and a few tables that disagree with their prose.

S (startup.md): good order but for "Each thread's own" under "main" and two terms used before they are defined.
Clear writing; bare case names at sentence ends are its commonest blemish.

C. EDITS MADE

None.

D. FACTS

- `size_t` is `unsigned int` on both: 2 bytes on the W65C816 (`SIZE_MAX` 65535), 4 on the 65C64 | L:25, LB:111, LB:714
- `ptrdiff_t` is `long` on the W65C816, `int` on the 65C64, 4 bytes on both | L:25, LB:112
- `max_align_t` is `long long`, 8 bytes, aligned to 1 on the W65C816 and 4 on the 65C64 | LB:113
- `NULL` is `0L`; `nullptr_t` 4 bytes | LB:114-115
- `int16_t` is `int` on the W65C816, `short` on the 65C64; `int32_t` is `long` on the W65C816, `int` on the 65C64 | L:25, LB:264-265
- `wchar_t` and `char16_t` 16 bits unsigned, `char32_t` 32 bits unsigned, `char` signed | LB:167-176
- `time_t` is `long long`, 64 bits; `clock` in milliseconds from 256 ticks a second | L:275, L:281
- `va_list` is `char*`, 4 bytes; W65C816 arguments in 16 bit units | LB:534-537
- `malloc` aligned to 8 (LB:357) / to 4 (L:140): see finding 2
- Heap on the emulators `0008:0000` to `000F:FFFF` (512KB); under the kernal `0020:0000` to `00FA:FFFF`, maths tables at `00FB:0000`; coprocessor to `000E:FFFF` | L:137, L:163-164, L:172
- Kernal heap block at `$FF0300`; banks mapped by COP 13 | S:49, D:211-212
- `atexit` and `at_quick_exit` take 32 each | L:260, S:385, S:437, LB:313-315
- `EXIT_FAILURE` 1; `abort` is `_Exit(EXIT_FAILURE)`, raises no SIGABRT | L:261, S:429-431, LB:323
- Stack top: 65C64 S = `001F:FFFF`; W65C816 S = `$EFFF`; D = 0 from reset, `$0100` under the kernal and on a coprocessor | S:60-61
- 65C64 image loaded at `0001:0000`; W65C816 reset vector `$00FFFC`, `jml Start` at `$00FF00` | S:40-45
- Start-up symbols: `Start`, `UserStart`, `CoprocStart`; `_main`; `__Exit`, `__Exit.a`, `__ExitEnd`; `__ExitList`, `__ThreadExitList`; `__ThreadDelta` at `$F000` under the kernal | S:23-26, S:95-99, S:418-421
- Tables `__init_start`/`__init_end`, `__fini_start`/`__fini_end`, `__tinit_start`/`__tinit_end`, `__tdata_start`/`__tdata_end`; entries 4 bytes aligned to 4; exit node 8 bytes | S:141-144, S:178, S:241-248
- Kernal exit is `cop 0`; console line buffer 128 bytes; file buffer 512 (`BUFSIZ`) | S:93, L:201, L:244
- Soft float on the 65C64: 25 to 220 cycles, 20 to 96 times the C++ (see finding 3) | L:333, D:59
- `__STDC_HOSTED__` is 1 though the implementation is freestanding | LB:71
- Options and defines: `KeepUnusedObjects` / `hcp65build -keep-unused-objects`; `__HCP65_THREADS__`; `__HCP65_COPROCESSOR__`; `__W65C816_ASSEMBLY__` | S:459, L:408, L:186, D:22-28

E. COVERAGE

Read in full, every line: all four pages (L 1-437, D 1-350, LB 1-755, S 1-464).

Checked against code: the types and limits (stddef.h, stdint.h, limits.h, float.h, `limits`), stdlib.h/cstdlib/stdlib.cpp
(heap, atexit, exit, rand, qsort, strtol), string.h, signal.h/signal.cpp, math.h, time.h, stdio.h and parts of stdio.cpp,
`new`/new.cpp, typeinfo, utility, initializer_list, exception (declarations only), atomic (partly); the start-ups
(Start65C64.asm, UserStart.asm, CoprocStart.asm, CCPPTargetW65C816::AppendStartUp, CCPPTarget::AppendExitLists); the
targets' unit lists and CCPP65Builder.  Every N4140 citation in L, LB and S was checked for its section and
paragraph existing and read against the paragraph's opening; every link and anchor in the four pages resolves.

Not reached:
- Markdown mechanics (table cell counts, unclosed code spans, doubled words): the script for it did not run.
- D's measured numbers other than finding 3 (cycle counts, suite totals, FAT sizes and times) and the FAT bug list
  against BaseLib's code and tests.
- L: `host.h`'s behaviour (L:223-242), `sscanf`'s details, `strftime`, the reentrancy table and the Threads section
  against stdio.cpp, host.cpp, time.cpp and exception.cpp.
- LB: `<type_traits>` (LB:571-620) against the header and the cases; `inttypes.h`'s macros; exception.cpp.
- S: the init table's order across units, the forms of `main` refused at link time (S:289-290), `main`'s
  arguments in the compiler's tests (S:281-285), and what the cited cases actually do.
