REPORT C: the two back ends and the calling conventions

Stopped early at the coordinator's word.  All six pages were read in full; the checking against code was most of the way
through (see E).  No edits were made.

Short names used below:
  U816  = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/w65c816.md
  U64   = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/65c64.md
  D816  = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/design/w65c816.md
  D64   = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/compiler/design/65c64.md
  CC    = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib/Docs/65c64/calling-convention.md
  CALL  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/calling.md
  B65   = /home/andrew/Codaphela/HCP65/Libraries/CppCompiler65Lib
  CL    = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib

A. FINDINGS

1. CALL:675-677 | ERROR | verified
   - "On the W65C816 it must not call [`memcpy`], [`memmove`] or [`memset`] while the program may be in one"
   - Stale: these routines are reentrant now.  B65/Docs/compiler/reference/runtime.md:507-510 (the section this sentence
     links to) says "so they are reentrant: an interrupt handler may call one ... while the program is in one";
     /home/andrew/Codaphela/HCP65/Libraries/Libc65/Docs/compiler/libc65.md:378 says every string.h function is reentrant
     and names these three; D816:212-214 says "They now run each move from the stack instead".
   - Delete the sentence, or replace with: "On the W65C816 it may call [`memcpy`], [`memmove`] and [`memset`]: they run
     their block moves from the stack ([Runtime Routines](runtime.md#memory-and-string-functions))."

2. D816:139 | ERROR | verified
   - "Every function that isn't variadic takes register arguments, C linkage included."
   - A function with a parameter of class type takes none either: CL/CPP65IRFrontEndValues.cpp:2171-2180
     (MarkFunctionSymbol: `!mbVariadic && !bPieces`).  CALL:200-201 and CALL:382-385 and U816:54-55 say it rightly.
   - "Every function that isn't variadic and has no parameter of class type takes register arguments, C linkage included."

3. U64:9-10 | ERROR | verified
   - "a function that isn't variadic gets its first three arguments of 32 bits or less in A, B and Y"
   - Same omission as finding 2 (same code).  Also CC:6 "a call by name passes its first arguments ... in A, B and Y" gives
     neither exception; as a summary that is tolerable, but U64 names one exception and leaves out the other.
   - "a function that isn't variadic and has no object parameter gets ..."

4. D816:385-386 against D816:36-37 (and D816:9-10) | INCONSISTENCY | likely (the check of the SFT platform's own pages was
   cut off; auto-memory records the SFT65C816 platform as finished 2026-12-21)
   - Not done: "The real machine: a memory map description, a ROM image as the link's output, a start up that copies,
     swaps and clears, C interrupt handlers, and the emulator modelling the swap."
   - The same page says at 36-37: "Programs for the SFT816 itself are built by HCP65-IDE into a ROM, which a hand written
     start up in the SFT65 repository copies into RAM before swapping the two, and run on the SFT816's emulator there."
     So the ROM image, the copying start up and the emulator exist; the Not done item names done things.
   - Cut the item down to what is really left (C interrupt handlers, perhaps the memory map description), and change
     line 9-10's "the last speed ideas and the real machine" to match.

5. D64:298 and D64:327 against D64:284 | INCONSISTENCY | verified (code), wording likely
   - 298: "Forwarders aren't turned into jumps."  327 (measured and left out, "not built"): "Forwarders as jumps: 0.01%
     of the instructions run are a `jsr` then a `ret`."
   - The same page's pass table (284) has 65C64TailCalls, which makes a call in tail position that pushed nothing a
     `jmp` (B65/IR65Backend.cpp:277, RunTailCalls at 440 on), and CL/Docs/compiler/design/ir.md:270-274 says 6.9% to 10% of
     the 65C64's calls went through a tail jump.  A forwarder whose arguments are in registers is such a call.  What line
     298 means is the inliner's switch (`bForwardersJump = false`, B65/CPPTarget65C64.cpp:382), which the reader can't know.
   - 298: "The inliner isn't told that forwarders are jumps, as the W65C816's is."  327: add "(2026-11-14; the tail call
     pass of 2026-12-05 now makes one whose arguments are in registers a `jmp`)", or remove the item.  "What the work
     bought" (D64:304-320) has no row for tail calls (0.195% fewer cycles, ir.md:270).

6. U64:8-9 and D64:4-5 against CC | INCONSISTENCY | verified
   - U64: "The calling convention, the registers and the pseudo registers are described with the processor, in
     [Calling Convention](../65c64/calling-convention.md)."  D64: "the registers, the pseudo registers and the calling
     convention are described for users in [65C64 Code] and [Calling Convention]".
   - CC is now 15 lines: a summary that sends the reader on to compiler/reference/calling.md; it describes neither the
     registers nor the pseudo registers.  U816:66 links reference/calling.md directly.
   - U64: "The calling convention, the registers and the pseudo registers are described in
     [Calling Conventions](reference/calling.md)."  D64: link [Calling Conventions](../reference/calling.md) likewise.

7. CALL:213-216 against CALL:226,233 | INCONSISTENCY | verified
   - "a dot, then a letter for each argument (each word of it on the W65C816)"
   - On the 65C64 it is a letter for each 32 bit unit, not each argument: `_Wide__Fxi.ssa` (CALL:226) has two letters
     for the one `long long`, and CALL:233 says "names both of `a`'s units".  Code: CL/IRBackend.cpp:702-717 (one letter
     a unit; CL/IRBackend.h:87 "the W65C816's words; the 65C64's registers, one for 32 bits").
   - "a dot, then a letter for each unit of each argument (a word on the W65C816, 32 bits on the 65C64)"

8. U64:35 against D64:149-150 | INCONSISTENCY | verified
   - U64 table: "X or Y | Nothing that changes them (a call, the soft float routines, `mul` and `div`) happens while the
     value is live."
   - `mul` and `div` change Y only; X lives across them.  B65/IR65BackendInternal.h:33-35 (IR65F_CHANGES_Y "mul and div:
     change Y"), B65/IR65Places.cpp:1466-1471.  And what changes both is any runtime routine (the signed divide's too),
     not only the soft float.  D64's table is right.
   - Two rows: "X | No call or runtime routine happens while the value is live." / "Y | As X, and no `mul` or `div`."

9. CALL:588-589 and 593-594 against D816:121-124 | INCONSISTENCY | verified
   - CALL: "are more than 3 times what aligning costs a call" and "whose accesses are more than 3 times the cost".
     D816: "are at least 3 times the cost".
   - Code is `>=`: B65/IRW65C816Frames.cpp:1108 and 1114.  D816 is right.
   - CALL: "at least 3 times" in both bullets.

10. CALL:654-660 | INCONSISTENCY | verified
   - "on the 65C64 (`jmp`) once the function's frame is gone and when its arguments are all in registers ... On the
     W65C816 a function that only passes its own arguments on ... is a jump too, whatever the option, except in code built
     for the debugger."
   - "except in code built for the debugger" is attached only to the W65C816's forwarders; the 65C64's tail jumps are off
     for a debugger too, and have an option of their own that the paragraph doesn't name
     (CL/IRBackend.cpp:81: `mpcOptions->mbTailCalls && !mpcOptions->mbDebuggable`; CL/Docs/compiler/reference/options.md:197-201).
   - "A call that is the last thing a function does may be a jump, but never in code built for the debugger: on the
     65C64 (`jmp`, [`CCPPCompileOptions::mbTailCalls`], on) ...".

11. D816:345-354 against U816:404-437 and HCP65/CLAUDE.md's rule | INCONSISTENCY | verified
   - "`asl`, `lda #0`, `adc #$FFFF`, `eor #$FFFF`", "`eor #$8000`", "`and #$FF`"
   - The compiler's W65C816 assembly has no `#` and writes `0xFFFF` (U816:406-409 shows the same sequence as
     `lda 0` / `adc 0xFFFF` / `eor 0xFFFF`); HCP65/CLAUDE.md: generated assembly writes `0xFF`, never `$FF`.
   - Write them as the assembler takes them: `lda 0`, `adc 0xFFFF`, `eor 0xFFFF`, `eor 0x8000`, `and 0xFF`.

12. D816:77 against CALL:254-256 | INCONSISTENCY | likely (a wording trap, not a wrong fact)
   - D816 table: "Results widened | No | The 65C64 returns narrow results as 32 bits; here they stay 16."
   - Read plainly this says the 65C64's callee hands back an extended value; CALL says on both processors "the caller
     extends or masks it itself", and the test proves it (HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/
     TestCPPCallsAndRuntime.cpp:722 on: `_NarrowU` returns 0x123456FD and the caller reads 253).  WidensResults is the IR
     type of the result (CL/CPP65IRFrontEnd.cpp:1070-1082).
   - "The 65C64's IR types a narrow result as 32 bits (the caller still masks it); here it stays 16."

13. CALL:17-19 | ERROR | verified (N4140 [expr.call] p8)
   - "the order in which a call's arguments are worked out, which it leaves unspecified ([expr.call] p8)"
   - p8 is a note and says the evaluations "are all unsequenced relative to one another".  The paragraph number is right;
     the word isn't the standard's.
   - "which it leaves unsequenced".

14. CALL:65-68 | INCONSISTENCY | verified against CALL:39 and CALL:90-93
   - "That V is kept is the whole promise"
   - The At a glance table and the pseudo register table say a call also keeps S, `[$80]` to `[$FF]` and the registers'
     widths.  The sentence means "of V, W and B".
   - "Of the three only V is kept: with those options or without them, W and B may change across any call."

15. D816:3-4 | INCONSISTENCY | verified
   - "[The W65C816](../w65c816.md) says what the compiler makes for the W65C816: the model, the calling convention, the
     frames and the arithmetic."
   - The page's title is "W65C816 Code" (D64:5 links its sibling as "65C64 Code"), and it has no section on frames: they
     are on reference/calling.md.
   - "[W65C816 Code](../w65c816.md) ... the model, the calling convention, the arithmetic and where values are kept;
     frames are on [Calling Conventions](../reference/calling.md#frames)."

16. D816:9-12, 60, 162, 326; D64:8-17, 31-33, 42, 52, 117-118, 269 | RULE | verified (the files exist in CL, but for
    IR65Reshape.txt, which is deleted)
   - D816: "The plan the target was built from is [`CppCompilerLib/W65C816.txt`] ... Two finished plans were folded into
     this page ... [`CppCompilerLib/Size16Plan.txt`] ... [`CppCompilerLib/W65C816AlignmentPlan.txt`]"; 60 "The design and
     the numbers are [`CppCompilerLib/MixedModelPlan.txt`]"; 162 "([`CppCompilerLib/CodeGenerationHandoff.txt`])";
     326 "Step 7 of the plan was measured" (a plan step number).
   - D64: "Three files beside the code hold more:" CPP65Generator.txt, IR.txt, CodeGenerationHandoff.txt, "the rules the
     CLAUDE.md files and `ConsolidationPlan.txt` point at"; 42 and 52 `CppCompilerLib/IR65Reshape.txt` ("is in the history
     up to CommonLibraries f98a108e0"); 117-118 "The details are in [`CppCompilerLib/CPP65Generator.txt`]"; 269 "see
     `ExceptionsPlan.txt` in the [front end design]".
   - Website pages pointing the reader at internal plan and notes files.  D64:8-17 is the worst: a whole opening section
     of them, with the CLAUDE.md files named.  Remove, or keep at most one closing line per page naming the record.

17. D816:3-7 and D64:3-6 | RULE | verified
   - D816 opens with what another page says, then "This page says why it is made that way ...".  D64: "this page is for
     a programmer who will change it: how it is built, why, and what was measured and thrown away."
   - Page framing.  Open with the content: D816 could start at "The W65C816 goes through the IR only" or at the machine.

18. D816:16, 232, 237-252, 203, 366 and D64:21-27, 42-50 | RULE | likely (borderline: dated history, not "who decided")
   - "was first described (2026-10-25)", "How it came about: - 2026-10-29: ... - 2026-11-18: ... - 2026-11-19:",
     "Each counter was decided on its own", "(2026-11-06)", "`FastFunctions` were removed from every project
     (2026-10-29)".  D64: "From 2026-10-23 the generator ...", "On 2026-10-30 the 65C64 moved ...".
   - The dates on measurements are useful.  The dated change logs (D816:237-252 above all) say when, not why, and read as
     a diary; the rule against "who chose what or when" covers them.  D816:234-255 would be better as what the types are
     now and why, without the four dated steps.

19. U816:107-108 and U816:196-197 | INCONSISTENCY (duplicate) | verified
   - "A 32 bit value used once, by the next instruction, is read into A a word at a time as that instruction goes
     (`#!case TestIR816BackendFused`)" is said twice, in Arithmetic and in Where values are kept.  Keep the second.

20. U816:22-23 and U816:50; U816:63-64 and U816:234-236 | ORDER (duplicate) | verified
   - "Every function is called with `jsl` and returns with `rtl`" opens both Model's first bullet and Calling convention;
     the call through a pointer is explained at 63-64 and again, in full, at 234-236.

21. U64:46-47 | ORDER | verified
   - "A multiply by a constant of a few signed digits is shifts and adds." sits in Register allocation; it is said again,
     in its place, at U64:102-105.  Remove it from 46-47.

22. D816:116-117 and D816:126 | INCONSISTENCY (duplicate) | verified
   - "never for a function that can recurse" in the paragraph, then a bullet "Never for a function that may recurse ...
     or a variadic one."  CALL:586 adds a third condition, "or that ends in a jump to another", which D816 has only under
     Tail calls (185-186).  One list, with all three.

23. U816:430-432 | WRITING | unsure (the listing isn't checked by a test; the 65C64's is, by TestCPPSumOn65C64)
   - "ldx [D + 33]  ; the result in A and X / ldy [D + 31]"
   - The loop's comments say `[D + 27]`/`[D + 29]` are iTotal and `[D + 31]`/`[D + 33]` the sign extended element; the
     return then reads 31/33.  Presumably the elided code copies iTotal to a shared place, but as shown the example
     looks as if it returns the last element.  Add a comment ("iTotal, copied to the place the element had"), or show
     the copy.

24. CALL:501-502 | WRITING | unsure (unchecked against the prologue's order)
   - "Then it pushes each pseudo register from `[$80]` up that it uses:" followed by an example that pushes none, and
     D64:156-161 says a kept pseudo register is taken only where there is no frame yet.  Say when it happens or drop it
     here (CALL:90-97 already says it for the frameless case).

WRITING, the worst of them:

25. U816:85 "In line, a byte at a time a word along where that's quicker." and U816:154 "moves whole words first, then a
    byte a word at a time" -- can't be parsed.  Suggest: "In line: whole words moved first, then a byte, then the bits
    that are left."
26. D64:93-96 "(a shift by a constant past 64, a negative one read unsigned, is by 64, which leaves 0 as that amount in a
    register does: the assembler refuses a negative amount, and such a shift is undefined, so it is code that doesn't
    run: `#!case Diff09NegativeShift`)" -- three colons, one sentence; and line 96 is 182 columns, unwrapped.  Suggest:
    "a shift by a constant of more than 64, as a negative one read unsigned is, becomes a shift by 64, which leaves 0.
    The assembler refuses a negative amount.  Such a shift is undefined, so the code never runs."
27. U816:271-272 "an exit that doesn't add to S clears the carry with `clc`, and the usual exit's `adc` leaves it clear
    with none" -- "with none" has nothing to refer to.  "...and the usual exit needs none: its `adc` leaves the carry clear."
28. U816:210-212 "An `rtl` that returns to where its call comes back to is a return, even when its address was passed as
    an argument" -- opaque without knowing the pointer-call trick.
29. U816:220-222 "TimSort's merge loop, two arms in an endless loop left by `goto` and `break` and then a galloping loop,
    gives the native result in under 1.2 million cycles in that order" -- one sentence, three ideas; line 222 unwrapped.
30. U816:224-226 "an instruction both ways of an `if` work out is worked out once, and a loop's counter is replaced by
    another value it steps, also when the loop runs no times".
31. U816:243 "or when a pointer moves back (X would change without a carry)" -- the reason can't be followed.
32. U816:261-264 "what a function knows is in memory survives a call to one that writes none of it (two that call each
    other and store only to their frames write nothing), but not a call to one that writes it, or calls one that does".
33. U816:283-290: the volatile paragraph is one eight-line sentence of three test write-ups; make it a list.
34. U816:298-299 "The unit leaves out the functions the assembly has (...), so both objects are in the program" -- the
    "so" doesn't follow.
35. U816:344-345 and U64:185-186 "The smallest function ... is its section, its label, the widths it starts with, and the
    result in A and X" -- a function "is" a list; "compiles to its section, ...".
36. U64:198-200 "Its stack entry takes the arguments pushed into A and B ... which a call with its arguments in A and B
    jumps to" -- reads as "pushed into A"; and a call doesn't jump.  "Its stack entry loads the pushed arguments into A
    and B and runs on into its register entry, `_Sum__FPKst.ab`, which a call by name calls."
37. U64:67-75: a nine line paragraph of six ideas (V pushed first, V's width, `[n + V]`, W and `cpy W, 0`, a pushed
    parameter's place).  "and one where W is 0 already goes" (72-73): "goes" for "is removed" reads as "runs".  The same
    "goes" at D64:280 ("a compare the flags already hold goes") and D64:282.
38. U64:70-71 "Where V is a home, `[n + V]` is any memory, a device's register say: a store to it read straight back is
    read again".
39. U64:50-53: one sentence, three semicolons, three unrelated facts.
40. U64:105-106 "which takes a step for each byte of B: a multiplier below 256 is multiplied with B 8 bits wide" and
    U64:108-109 "a value squared is both operands, copied from A to B".
41. U64:128 "The passes before tell a pseudo register by its `+ W`" -- needs "from other memory".
42. D816:65 "Its assembler is in Assembler65Lib's style" -- "Its" follows two paragraphs on near data; a stray one line
    paragraph.
43. D816:170 "They were at most 0.1% to 0.7% of the calls" -- "at most" with a range.
44. D816:340 "TestBaseLib65 816 compiles in 32 s, was 19 s" -- "816 compiles" is shorthand; and the table's rows are
    out of date order (2026-12-03 between 10-31 and 11-06, 10-29 last).
45. D816:366 "`FastFunctions` were removed from every project" -- never explained.
46. D816:113-117 "A frame is aligned only where it is really worth it, as a bit of speed lost may be worth a bit more
    stack kept; never for a function that can recurse; and frames past the page stay eligible."
47. D816:85-90 and 234-255, D64:21-33: paragraphs over eight lines with several ideas.
48. CALL:372-380: the paragraph's wrapping is broken at 377-379 and it holds three subjects (lifetimes, when the copy
    is made, a copy constructor with defaults); split it.
49. CALL:244-252: nine lines, dense; the unsigned and signed cases would read better as two bullets.
50. Unwrapped lines (past the page's own wrap; not reflowed, as told): U816:222, 313; U64:9, 116, 128, 130, 155, 157;
    D64:96, 227, 241, 257.

About 15 more of the same sort were seen and not listed: compressed "X is Y" sentences where a verb is wanted
(U816:98-99, 116-117, 192-194; U64:83-89), and parenthetical asides carrying the main fact (D64:153-156, D816:176-186).
No typos, doubled words, broken tables or unclosed code spans were found (scripted scan of all six pages), and every
link and anchor in the six pages resolves (scripted, against the Docs folders).

B. PER PAGE

U816 (w65c816.md): the order is sound up to Arithmetic, then it turns into a write-up of tests section by section; the
example, which makes Model and Calling convention concrete, is last and would serve better straight after Calling
convention.  The habit that hurts it most is the compressed test-note sentence ("X is Y (`#!case`)"), several to a
paragraph, which a user can't read without the test in front of them.

U64 (65c64.md): the order doesn't match its sibling's for no reason: it has no Calling convention heading (the summary
is in the introduction), Memory comes first, and Register allocation, which is design matter, comes before Arithmetic.
I'd put: introduction, Calling convention (the summary and the link), Memory, An example, Arithmetic and memory,
Register allocation, Passes over the code, Start up, Programs it is tested on.  The writing is clearer than U816's but
for the V/W/B paragraph (67-75).

D816 (design/w65c816.md): the order is sound (machine, model, frames, calls, widths, alignment, allocation, speed, not
done).  What hurts it is history told by date, and plan files named where the reason should be; its Not done list is
stale (finding 4).

D64 (design/65c64.md): it opens with three notes files and two sections of history (Why IR only, Parts' three rounds)
before anything about how the back end works; I'd start at Parts' table and How a function is written, and move the
history to the end or cut it.  "What the work bought", "What was measured and left out" and "Not done" are dated to
2026-11-13/14 and don't know about the tail call pass.

CC (calling-convention.md): fine as a short pointer; its summary agrees with CALL fact for fact (it leaves out the
registers' widths among what a call keeps, and the two exceptions to register arguments).

CALL (reference/calling.md): the best written of the set and soundly ordered; examples were checked by hand (the
offsets in the `Mix`, `Sum`, `Add` and pointer call listings, the 25 and 22 byte variadic sums, the suffix table) and
are right.  Its faults are the stale interrupt sentence (finding 1) and a few sentences that overstate ("the whole
promise").

The calling conventions compared fact by fact (U816, D816, CALL for the W65C816; U64, D64, CC, CALL for the 65C64):
register arguments (A, X, Y a word each; A, B, Y an argument each), `this` (first argument; X), results (A, A and X,
64 bits through the hidden pointer; A, all 64 bits), who removes (the caller), what a call keeps, the frame's layout
(scratch 1-22, temporaries from 23, link 5 bytes), the two entries, variadic calls and tail calls all agree, and agree
with the code, but for findings 2, 3, 7, 8, 9, 10 and 12.

The user page / design page split:
- The 65C64's convention is summarised four times: U64:8-12, CC:5-9, D64:115-118 with 260-265, and CALL in full.
- U64's homes table (33-40) is D64's (147-157) with less detail, and differs from it (finding 8); U64:67-75 repeats
  D64's V and W sections.
- The six 65C64 passes are described three times: U64:119-131, D64:277-284 and peephole.md.
- D816:46-48 repeats U816's Model list; D816:25-30 repeats U816:33-34 and the start up's facts.
- The W65C816's frame is described in CALL:533-576 and D816:83-105 (both have the layout table), and the aligned
  frame's rule in CALL:578-595 and D816:111-130 (they differ: finding 9).
- U816's Where values are kept (173-207) covers the ground of D816's Register allocation (290-314), in places in more
  detail than the design page (X's three cost classes).

C. EDITS MADE

None.

D. FACTS

- W65C816 register arguments: A, X, Y, a word each; suffix letters `a`, `x`, `y`, `s` | CALL:33, 213-216; U816:52-57
- 65C64 register arguments: A, B, Y, an argument of 32 bits or less each; `this` in X; result in A | CALL:33-37; CC:6-8; U64:9-12
- No register arguments for a variadic function or one with a parameter of class type | CALL:200-201, 382-385; U816:54-55
- 65C64 keeps V, S, `[$80]` to `[$FF]` and the registers' widths; A, B, X, Y, W, `[$00]` to `[$7F]` may change | CALL:39-40; CC:8-9
- W65C816 keeps D, S, the data bank, the mode; A, X, Y, flags may change | CALL:39-40; U816:59-60
- W65C816 results: A; A and X; 64 bits and objects through a hidden pointer | CALL:413-416; U816:59
- W65C816 `int` 2 bytes, pointer 4 bytes (24 bit address, zero top byte), `long` 32 | U816:26-31; D816:71-72
- `size_t` is `unsigned int`, 16 bits on the W65C816; `ptrdiff_t` stays `long` | D816:234, 245-246; U816:36-38
- W65C816 stack top `$EFFF`; D 0 at start; bss cleared; ends with `stp` | U816:309-316; D816:29
- 65C64 stack top `$1FFFFF`, program at `0001:0000`, pseudo registers `0000:0000` to `0000:00FF` | U64:16-21, 152; CALL:85
- W65C816 frame: scratch `[D + 1]` to `[D + 22]`, temporaries from 23, link 5 bytes; frame limit 48KB | D816:96-104; CALL:563-576
- Aligned frames: accesses at least 3 times the cost (6 cycles, 10 an argument word, 12 past the page), weighted 8 a loop, three levels; a ten thousandth of profiled cycles | D816:119-125
- Argument removal on the W65C816: `ply` up to 4 bytes, up to 8 when the carry is tested | CALL:146-150; U816:272
- Tail calls: [`CCPPCompileOptions::mbTailCalls`] on; [`CCPPCompileOptions::mbW65C816TailCalls`] off | CALL:654-657; U816:256-257; D816:170
- [`CCPPCompileOptions::mbRegisterArguments`] on; `TEST_PROJECT65_STACK_ARGUMENTS` | CALL:22-24; D816:158-159
- W65C816 peephole: eleven passes; 65C64: six passes (StoreLoads, Flags, Widths, Peephole, PseudoWithoutW, TailCalls) | U816:12; U64:116-131; D64:279-284
- Inline limits: W65C816 64/128/192, 64 calls; 65C64 24/48/96, 32 calls; 4 preferring size | D816:79; D64:294-295
- `alignof` 1 for every type on the W65C816, members padded to 2 | D816:265-267
- W65C816 runtime routines: `R816_Mul16`, `R816_Mul32`, `R816_Mul64`, `R816_UMulWide32`, `R816_SMulWide16`, `R816_UDiv32`, `R816_UDiv16`, `R816_URem16`, `R816_Clz16`, `R816_Shl32`; 65C64 `R_DivideSigned`, `R_DivideSigned64` | U816:86-150; D64:258
- [`va_list`] is `char*`; [`va_start`] rounds up to a word on the W65C816 | CALL:337-340

E. WHAT WAS READ

All six pages were read in full, every line: U816 (1-440), U64 (1-251), D816 (1-396), D64 (1-350), CC (1-15),
CALL (1-681).

Checked against the code: the register argument rule and suffix, register stub, argument removal, start up of both
targets, targets' constants and inline limits, the 65C64's pass list and pipeline, home allocation, the aligned frame
decision, the back ends' constants, tail call options, the routine names, [expr.call] p4, p7 and p8, the quoted error
messages, `stdarg.h`, and every link and anchor.

Not checked (unchecked claims, none flagged above unless marked unsure): the measurements and percentages on both design
pages; U816's and CALL's W65C816 listings against real compiler output; the 65C64 prologue's order of pushes
(finding 24); the SFT816 platform's pages (finding 4); D816's Widths and Alignment facts beyond the targets' constants;
the `#!case` names against the tests (the site's coverage check does that).
