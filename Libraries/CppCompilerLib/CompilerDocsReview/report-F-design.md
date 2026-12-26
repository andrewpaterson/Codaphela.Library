REPORT F: the compiler's design pages (index, front-end, self-hosting, test-suites, differential)

Stopped early at the coordinator's word.  All five pages were read in full (section E); the checking was cut short.
No edits were made.

Paths: DESIGN = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/design
       CCL    = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib
       H65    = /home/andrew/Codaphela/HCP65
Line numbers are the files' as found.

A. FINDINGS

1. DESIGN/index.md:20-23 | ERROR | verified
   - "The plans the compiler is still being built from ...: [`W65C816.txt`], [`TailCallPlan.txt`] and
     [`DifferentialTestingPlan.txt`]" and "[`Cpp14CompliancePlan.txt`] (finished 2026-12-23)".
   - TailCallPlan.txt's status line is "finished 2026-12-22" (CCL/TailCallPlan.txt:1).  Cpp14CompliancePlan.txt's is
     "in progress 2026-12-25 ... B129, and B130 to B134 ... planned" (CCL/Cpp14CompliancePlan.txt:1-2), reopened
     after the page said finished.  DifferentialFindings.txt (in progress) isn't listed.
   - Proposed: "still being built from: [`W65C816.txt`], [`Cpp14CompliancePlan.txt`] and
     [`DifferentialTestingPlan.txt`] (with [`DifferentialFindings.txt`])"; move TailCallPlan.txt to the finished
     list.  Better, drop the dates (finding 30).

2. DESIGN/front-end.md:660 | ERROR | verified
   - "Clause 15 (the Exceptions group, built with the option on) | All 180 pass."
   - The Exceptions group has 246 cases (H65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPConformanceCases.h
     :2948-4390, 246 names counted).  "180" dates from 2026-11-26 though the table is headed "State on 2026-12-25".
   - Proposed: "All pass." (no count), or "All 246 pass."

3. DESIGN/front-end.md:655-661 | INCONSISTENCY | verified
   - The compliance table lists clauses 2-16, the Exceptions group, Stage1-10 and Works.
   - The suite also has groups Clause18, Clause20, Clause29 and Differential, all with empty not-done lists
     (TestCPPConformance.cpp:107-110).  The page itself names clause 20's cases at line 360.
   - Proposed: first row "Clauses 2, 3, 4, 6 to 10, 12 to 14, 16, 18, 20 and 29, and the Differential group".

4. DESIGN/front-end.md:663-664 | ERROR (stale) | verified
   - "The gaps found since the sweeps, the checks owed on Windows and the freestanding headers are done".
   - The plan has B129 to B134 planned and not built (CCL/Cpp14CompliancePlan.txt:1-2, 68).
   - Proposed: "... are done but for the gaps found last (a friend function known by its parameters too, and five
     more), which [`Cpp14CompliancePlan.txt`] lists"; and add them to Not done.

5. DESIGN/front-end.md:740-741 | RULE (Not done item that is done) | verified
   - "Some comments are older than the code: [`CCPPAccess`]'s says the protected rule ... isn't checked ...;
     [`CCPPErrors`]'s names a "65C64 generator" stage that is gone."
   - Both comments are fixed: CCL/CPPAccess.h:56-57 says the rule is refused "([class.protected] 1,
     CheckProtectedObject)"; CCL/CPPErrors.h:30-46 names no generator stage.
   - Proposed: delete the bullet.

6. DESIGN/front-end.md:705 | ERROR (stale count) | verified
   - "Every one of the compiler's tests (3,174 on 2026-12-22 ...)".
   - H65/Website/tools/check_test_coverage.py prints today "The compiler's tests: 4435 written up ... of 4435".
   - Proposed: drop the number ("Every one of the compiler's tests (the clause cases, ...)") or say 4,435.

7. DESIGN/front-end.md:693-694 | ERROR / INCONSISTENCY | verified against N4140, likely as a fault
   - Under "Deliberately not as the standard says": "`delete[]` of elements with no destructor, and `::delete` of a
     polymorphic object, call the `operator delete` without a size, as [expr.delete] 10 allows."
   - Self-contradiction: an item under "not as the standard says" that says the standard allows it.  And N4140
     [expr.delete] p10 (build/n4140/n4140.txt:10313) doesn't allow it: "If the type is complete and ... finds both
     ... the selected deallocation function shall be the one with two parameters."  The "unspecified" wording is the
     later defect report (CWG 1788), which g++ applies.  The reference restates the same claim
     (CCL/Docs/compiler/reference/casts-and-memory.md:663, 686: "where C++14 doesn't say") - not my page, tell its
     reviewer.
   - Proposed: "... without a size, where [expr.delete] 10 as printed asks for the sized one (g++ does the same,
     following CWG 1788)", or move the bullet out of the list if it is held to be allowed.

8. DESIGN/differential.md:204 | ERROR (citation) | verified
   - "as [dcl.init] 17.6.3 has it".
   - N4140's [dcl.init] p17 has 17.6.1 and 17.6.2 only (n4140.txt:17791, 17805, then 17.7).  The rule meant ("to a
     derived class thereof ... The result of the call ... is then used to direct-initialize") is 17.6.2.
   - Proposed: "[dcl.init] 17.6.2".

9. DESIGN/differential.md:230 | ERROR | verified
   - Finding 44 "Fixed in | 7fc219b37".
   - No such commit in CommonLibraries, HCP65 or HCP65-IDE (git cat-file -e).  The fix is 3f37c9117 (2026-12-16,
     "finding 44 of differential testing fixed").  DifferentialFindings.txt:1403 has the same dead hash.  Every other
     hash on the page, and front-end.md:700's 2edee582b, exists.
   - Proposed: "3f37c9117".

10. DESIGN/test-suites.md:172-179, 344-345 | ERROR (stale counts) | verified
   - "Test calls in `main`": 215, 76, 106, 69 "(Test calls counted 2026-12-22.)"; "far under the 188 it runs".
   - Counted today in CommonLibraries/Tests/<Suite>/<Suite>/<Suite>.cpp: TestBaseLib 226, TestStandardLib 82,
     TestSupportLib 112, TestWindowLib 71.  TestBaseLib leaves 22 out on both, so about 204 programs on the 65C64,
     not 188 (not run to confirm).  The minimums (101/30,001/155/30,001; 57/4,877/55/4,662; 51/25,533/47/17,051;
     59/10,571/53/8,883) and the libraries' order all agree with H65/Tests/Test*65/*/Test*65Tests.cpp.
   - Proposed: 226, 82, 112, 71; "(counted 2026-12-26)"; "the 204 it runs" or no number.

11. DESIGN/test-suites.md:192-203 | INCONSISTENCY (table against the code) | verified
   - TestBaseLib65's "Left out" table misses four guarded tests: TestNativeThread and TestSealedCommit (in the
     NO_65_THREADS guard, "Threads: only on the HCP65's kernal") and TestSocket and TestSystemRandom (NO_65X,
     "Sockets and the system's random source are the host's") (CommonLibraries/Tests/TestBaseLib/TestBaseLib/
     TestBaseLib.cpp:400-403, 475-481).  The table's first row puts TestCodabase with the transaction tests; in the
     code it shares TestIndexTreeAccess's NO_65X guard (467), the other three are under NO_65_THREADS.
   - Proposed rows: "TestNativeThread, TestWriteTransaction, TestReadTransaction, TestTransactionConcurrency,
     TestSealedCommit, TestCodabase | both | Threads ..."; "TestSocket, TestSystemRandom | both | Sockets and the
     system's random source are the host's."

12. DESIGN/test-suites.md:239-245 | INCONSISTENCY | verified
   - TestWindowLib65's table misses TestMergeView, left out on the W65C816 (TestWindowLib.cpp, `#ifndef NO_816
     //Over a 65 suite's 6G instructions on the W65C816: 42.6G cycles there (8.4G on the 65C64)`).
   - Proposed row: "TestMergeView | W65C816 | Over 6G instructions: 42.6G cycles; it runs on the 65C64."  (The
     comment's 8.4G on the 65C64 is over the 8G limit the page gives: unchecked, worth a look.)
   - TestStandardLib65's and TestSupportLib65's tables agree with the guards (5 and 16 tests).

13. DESIGN/test-suites.md:43-48, 172, 179-183 | ERROR (stale) / INCONSISTENCY | verified
   - "takes each `Test...();` call inside `main` as a test"; "A call inside `#ifndef NO_65X`, `NO_816` or
     `NO_65C64`"; "`NO_65X` for both processors, `NO_816` for the W65C816"; "The guards replaced lists in
     TestBaseLib65Tests.cpp".
   - The calls are now `TEST_PART(TestX());` in a `Test...Calls(void)` function for TestBaseLib and TestStandardLib
     (TestBaseLib.cpp:240; the harness takes `main` or `void Test...Calls(void)`,
     H65/Tests/TestBaseLib65/TestBaseLib65/TestProject65.cpp:191-204).  The harness reads a fourth guard,
     `NO_65_THREADS` (TestProject65.cpp:107, 118; CommonLibraries/Libraries/TestLib/Assert.h:36-42), which the page
     first names at line 70 without saying what it is.  The last sentence is history a reader can't use.
   - Proposed: "takes each test call in the test project's `main`, or in its `Test...Calls` function, as a test";
     list all four guards with what each means; drop "The guards replaced lists ...".

14. DESIGN/test-suites.md:77 | ERROR | verified
   - "(`XW65C816.asm` and `XW65C816_16.asm` for `X.asm`)".
   - The 65C64 unit is `X65C64.asm` (TestProject65.cpp:589 "XW65C816.asm for X65C64.asm", 602
     "stringW65C816.asm for string65C64.asm").
   - Proposed: "for `X65C64.asm`".

15. DESIGN/self-hosting.md:79-80 | ERROR (stale) | verified
   - "3. **Files**: Libc65's `stdio` goes through the simulator's host file device ...  On the machine it needs the
     FAT32 file system."
   - Under the HCP65 kernal Libc65's files are the SD card's, through the kernal's file calls
     (H65/Libraries/Libc65/host.cpp:2, 40-45; H65/Libraries/Libc65/Docs/compiler/libc65.md:36, 224).
   - Proposed: remove it as a blocker, or reword: "Files: on the simulator they are the host's; under the HCP65
     kernal they are the SD card's already."  Renumber after it.

16. DESIGN/self-hosting.md:59-61 against 89 | INCONSISTENCY | likely
   - Built: "The header cache: a header preprocessed once ... is replayed for every unit".  Candidate: "the header
     cache's tokens on the spill store, so each header is kept once instead of preprocessed per unit".
   - The cache already keeps each header once; what the candidate would buy is the tokens out of memory.
   - Proposed: "the header cache's tokens on the spill store, so they aren't all held in memory".

17. DESIGN/self-hosting.md:68-97, 112 | WRITING (broken Markdown) | likely (not rendered; mkdocs.yml has no sane_lists)
   - The list "1. 2. 3.", a paragraph "To fit the machine:", then "4. 5. 6.".  Python-Markdown starts each ordered
     list at 1, so the second renders 1 to 3, and "the choice on code size (item 4)" (line 112) and "the list above"
     point at the wrong items.
   - Proposed: make each item a `###` heading or a bold lead with no number, and say "the choice on code size".

18. DESIGN/test-suites.md:293-294 | INCONSISTENCY | verified (page against itself)
   - "All four suites took the W65C816 ...; TestSupportLib65 was ported last (2026-10-30)".
   - TestWindowLib65 was made on 2026-12-11 and first ran on the W65C816 then (lines 235, 253).  With TestLibc65
     the page has five suites.
   - Proposed: "TestBaseLib65, TestStandardLib65 and TestSupportLib65 took the W65C816 ...; TestSupportLib65 last
     (2026-10-30) ...  TestWindowLib65 ran on both from its start."

19. DESIGN/differential.md:238 | INCONSISTENCY | verified (page against itself)
   - "17 to 23 and 25 to 44 are fixed (above)".  The table and the plan's status line have 1 to 23 and 25 to 44.
   - Proposed: "1 to 23 and 25 to 44 are fixed".

20. DESIGN/differential.md:50-56 against 46-48, 237, 254-259 | INCONSISTENCY | verified (page against itself)
   - The runs table ends at 2026-12-12, whose row says "findings 18 to 20 so far"; the text speaks of the nights of
     2026-12-14 and 2026-12-15 and of "Two nights' 117,706 compiles".
   - Proposed: add the two nights' rows (numbers in DifferentialFindings.txt; not checked) and drop "so far".

21. DESIGN/differential.md:41-42 | INCONSISTENCY (against the tool) | verified
   - "b, with no bit-fields and 64 bit arithmetic kept".
   - Set b is `--no-bitfields --no-unions --no-volatiles --no-packed-struct`, integer size 4
     (H65/Tests/TestCppCompiler65Lib/Differential/difftest.py:36-41).
   - Proposed: "b, with no bit-fields, unions, volatiles or packed structs, at integer size 4".

22. DESIGN/differential.md:25-36 | INCONSISTENCY | verified
   - The step table and "4 hours ... 4 ... 2 of EMI, then triage and up to 2 hours of reducing" leave out tracing,
     which the night does for up to an hour (night.py:5, 23, 391, `-trace-hours 1`); line 104 mentions it later.
   - Proposed: a "Trace | `trace.py`" row before Triage, and "an hour of tracing" in the sentence.
   - Checked and right: 12 jobs, 50 GB, 0.1 s, 20 million steps, 60/90/20 s, 600 s, 10 s, 200 lines, 0.1 to 0.9,
     50 variants, 16 KB, the four switches, the first five kept, "and six refused" for finding 25.

23. DESIGN/differential.md:62-63, 73, 77-78 | INCONSISTENCY | verified (page against itself and the plan)
   - "A correct W65C816 prints another checksum for many of Csmith's programs" against "none of the first 300
     depended on the width" and "in the first 296 programs it found no width difference"; and 300 against 296.
     The plan has 296 of 303 (CCL/DifferentialTestingPlan.txt:405, 722); the nights' rows show 41 of 32,046.
   - Proposed: "for a few of Csmith's programs (41 of one night's 32,046)"; "none of the first 296".

24. DESIGN/front-end.md:696 | WRITING (link text) | verified
   - "([W65C816 Code](w65c816.md))".  From this folder the link is the design page, "W65C816 Back End Design",
     which is where `alignof` is (H65/Libraries/CppCompiler65Lib/Docs/compiler/design/w65c816.md:265); "W65C816
     Code" is the title of ../w65c816.md, which doesn't mention it.
   - Proposed: "([W65C816 Back End Design](w65c816.md#alignment-and-padding))".

25. DESIGN/front-end.md:616 | WRITING (link) | likely
   - "(the IR side is [Intermediate Representation](ir.md))" links to design/ir.md ("IR and Optimiser Design");
     the page of that title, which describes `thrown` (CCL/Docs/compiler/ir.md:66, 130, 206-218), is ../ir.md.
   - Proposed: "[Intermediate Representation](../ir.md)".

26. Terms across pages | INCONSISTENCY | verified
   - test-suites.md calls them "the 65 suites" and their code "the harness", run on "simulators";
     CCL/Docs/compiler/testing.md:45-60 calls them "the Lib65 suites", "a runner", run on "the emulators" (as
     HCP65's CLAUDE.md says "Lib65 suites").  test-suites.md:249 has "HCP65 kernel" where the page elsewhere says
     "kernal" (58, 70, 73).
   - Proposed: one name (Lib65 suites), one of harness/runner, and "kernal" at 249.

27. DESIGN/test-suites.md:119 | WRITING | verified
   - "(`TEST_PROJECT65_MAX_STEPS`)" reads as an environment switch beside `TEST_PROJECT65_STEPS`; it is a #define
     (TestProject65.cpp:68).  Proposed: [`TEST_PROJECT65_MAX_STEPS`], or drop it.

28. RULE: plan .txt files named to the reader (verified by grep; 21 places)
   - index.md:20-23 (seven plans); front-end.md:309, 314, 446, 555, 638, 664, 666, 710, 739; differential.md:13,
     16, 263; test-suites.md:59 ("HCP65-IDE's TestBaseLibOnHCP65Plan.txt").
   - The brief's rule says website pages don't point at plan files; CommonLibraries' CLAUDE.md does keep finished
     plans "as that record".  If the rule stands: delete index.md's last paragraph, and each "X.txt ... is kept
     only as the record code cites by step" sentence (they tell the reader nothing about the design); front-end.md's
     Not done (739) should then list what is open, not point at CompilerDocsPlan.txt.

29. RULE: plan residue a reader can't know (verified by reading)
   - front-end.md:106 "The clause 16 sweep (2026-11-22)"; 275 "the clause sweeps (2026-11-20 and 21)"; 283, 309,
     715 "the semantic layer plan", "The plan finished on 2026-12-06"; 364-365, 385-395 "finding 26 ... 30" with the
     generator's class name `K4` never introduced; 638 "(its stage 10 being the IDE's refactorings)"; 661 "Stage1 to
     Stage10, Works"; 737 "(stage 9d's rest)", "(9e)".
   - differential.md:13-15 "its steps 13 and 14"; 54 "questions 19 to 21's checks"; 172 "g-cpp-98328".
   - test-suites.md:199, 224 "whose comment gives no reason of its own for it/them" (a note about a code comment,
     not a reason; give the reason or say "in TestModPlayer's guard").
   - self-hosting.md:6 "There is no plan file".

30. RULE: who or when (dates as diary) | verified by reading
   - front-end.md has about 30 dates used as narrative: 9, 48-49 ("rewritten on 2026-10-21 (rather than mending the
     old one ...)"), 61 "(since 2026-11-29)", 136 "How it was proved, 2026-10-21:", 195, 282, 428-429, 453, 555,
     563, 585, 603, 643, 653, 700, 721 "(2026-11-15)", 722, 727.  A date beside a measurement is useful; the rest
     can go.  test-suites.md (about 25) and differential.md (about 20) are the same; self-hosting.md's are all
     beside measurements.  index.md:21-23 "(finished 2026-12-01)" four times.
   - differential.md:182 "Nothing is fixed unasked ... the findings to fix are chosen from it" and front-end.md:649-
     650 "fix those chosen from the list" say who chooses.  Proposed: "A finding is fixed when it is picked from the
     list, which is ranked worst first".
   - differential.md:254-257 "No finding is open. ..." is a diary entry, not a Not done item; move its facts to
     Findings.  263 "Once the plan is finished, this page takes over ..." is a note to the author.

31. DESIGN/front-end.md:698-711 | ORDER | n/a
   - "## Reference" is about the documentation (the reference pages, the coverage check), not the front end.
     Proposed: move it to index.md (or the site's documentation design), leaving a line under C++14 compliance.

32. DESIGN/front-end.md:341-396 | ORDER / WRITING
   - "Type checker and IR front end" ends in a 12 item list, nine of them one finding each about conversion
     functions and assignment.  Proposed: its own heading, "Where the check and a build must agree", the first
     three bullets kept there and the conversion ones grouped under "Conversion functions and assignment".

33. DESIGN/front-end.md:632-636 | WRITING
   - A bullet list with no lead-in holding four unlike things (carry clear on return; interrupts; "Dynamic
     exception specifications, `throw(...)` lists, are built"; a tuning rule).  Proposed: lead with "Also:", or
     fold the first two into the scheme's paragraph and drop "are built".

WRITING, the worst of the rest (front-end.md unless said):
34. 591-593 "went from 423 to 451 bytes to 59 on the W65C816, and from 188 to 202 to 34" reads as three values.
    Proposed: "from between 423 and 451 bytes to 59 ..., and from between 188 and 202 to 34".
35. 587 "`dynamic_cast` (first to make BaseLib's [`Ptr::IsInstanceOfTemplateClass`] cheap)": words missing.
    Proposed: "(built first to make ... cheap)".
36. 313-314 "Its source, the code review of 2026-11-21, is ...": "Its" has no referent (the plan is four sentences
    back).  Proposed: "The plan came from the code review ...".
37. 136 "How it was proved, 2026-10-21: every one of ..." is a fragment.  Proposed: "It was proved by preprocessing
    every one of the 1,573 units ... and comparing ...".
38. 562-568 one paragraph, three ideas (MSVC layout, virtual bases the Itanium way in one 50 word sentence, the
    difference kept, the test).  Split; make the virtual base points a list.
39. 603-607 "off, `throw` and `try` are errors and ... opts in" (off twice); "The IDE checks a file with its build
    configuration's options, made by the build's own code" can't be followed.
40. 682-684 "`unsigned int(3)`, a cast of more than one word": the type is of more than one word.  Proposed: "a
    cast `T(x)` whose type is more than one word, such as `unsigned int(3)`".
41. 20-25 the stage named "Mean"; Proposed "Meaning" or "Semantics".
42. 36-38 line 37 is 175 columns (two sentences joined on one line); 706 is 132.  Wrapping only.
43. 104 "Phase 1's trigraphs": say "translation phase 1".  COMDAT (501, 583) and VTT (300, 565) are never
    explained.
44. 552 "the conformance case ConstexprFloatAgrees" isn't written `#!case ConstexprFloatAgrees` (the case exists,
    TestCPPConformanceCases.h:1103); 568 `TestCPP65GeneratorVirtualBaseLayouts` and 443 `TestCPP65Declarations`
    likewise plain.
45. self-hosting.md:9 "Nothing has run on a W65C816 yet" (also 109): the suites run there; say "The compiler has
    not run on a W65C816 yet".
46. self-hosting.md:20-26 table: "Parser tokens 29M" is a count among MB rows; "at the start of the work" has no
    work named; parts given in KB and then "about 0.2MB".
47. self-hosting.md:77-78 "(Libc65 has had the [`sscanf`] ... since 2026-12-11.)" is a note that something is no
    longer a gap: delete.
48. test-suites.md:119-130 one block of 12 lines with four ideas (the limit, its history, three tests' counts, the
    frame check).  Split; the limit's history ("Until 2026-12-19 ... 4,000 million ... until 2026-12-25 ...
    6,000 million") exists only because the tables below still say "over 4G" and "over 6G": change the tables to
    "over the limit" and drop the history.
49. test-suites.md:21-27 a 14 item list as run-on prose; 253-258 the same (five faults).  Make them lists.
50. test-suites.md:213-216 "TestSetUnknown was 5.0G ... (4.77G to 3.43G ...)": 5.0G against 4.77G, and the time
    given is TestBaseLib65's in the TestStandardLib65 section.
51. test-suites.md:247-251 one sentence with a dated parenthesis and two guards; can't be parsed at first reading.
52. differential.md:232-238 the paragraph of which run found which finding: "Its first 600 programs with them
    found one more, and its first night ... three of the four groups it had time to reduce, and one of Csmith's,
    and checking finding 17 one more" names no finding, and 22, 23 and 25 to 39 are never placed.  Give numbers
    or cut it to the table.
53. differential.md:46-48 "Two nights' 117,706 compiles took 3.9 s or less but for finding 44's three, 106 to 367
    s, which a night had seen only as past 600 s" and 169-172 (60 s, 20 s, 600 s, 90 s in three sentences): say
    once what each limit is.
54. differential.md:240-241 "[class.copy] p31" where the pages write "[class.copy] 31".
55. differential.md:77-88 a 12 line paragraph (why Csmith, what cppgen writes as a 60 word list, swarm testing,
    exceptions, how it was built); 100-107 another of 8 with four ideas.  The feature list should be a list.
More of the same sort, not listed: about 15 long paragraphs in front-end.md (48-59, 182-187, 189-196, 282-283,
579-585, 609-617, 619-625, 643-651), about 10 undefined shorthand words, and the "(below)"/"(above)" pointers
(front-end.md 31, 139, 297, 328, 695, 720) that should be links to the heading.

Not finished when stopped (unchecked): the table-cell and backtick check of the five pages; the runs table's
numbers and the reducer's rules against the tools; front-end.md's figures (605 and "about 130" functions: a rough
count of CCL/CPPUnit.h gave about 110); test-suites.md's timings; self-hosting.md's "forward and friend
declarations stay eager" against front-end.md:220-221.

B. PER PAGE

index.md: order sound; the table matches mkdocs.yml's Design block (same ten pages, same order) and the files that
exist.  Its last paragraph is a dated plan list that is already wrong twice.

front-end.md: the order follows the pipeline and is sound up to Exceptions; "Reference" doesn't belong, and the
findings list inside "Type checker and IR front end" wants its own heading.  The writing is accurate and dense;
what hurts most is history told as dates and plan names, and paragraphs holding three or four ideas.

self-hosting.md: order sound (what must fit, what is built, what blocks, measuring, not done); "Measuring" could
come before "What is built", which leans on the survey.  Clear writing; its faults are the numbered list that
won't render as numbered, one stale blocker and one stale candidate.

test-suites.md: order sound.  The facts in code (limits, addresses, minimums, switches) check out; the counts and
the left-out tables have fallen behind the test projects, and the harness section describes `main` as it was.
Worst habit: dated asides and run-on lists inside sentences.

differential.md: order sound, though "Why the W65C816 prints other checksums" would read better before the runs
table that speaks of "the width's".  The numbers match the tools.  Worst habit: diary narrative (the runs table
stopping at 12-12, the paragraph after the findings table, Not done's first item).

C. EDITS MADE

None.

D. FACTS

- constexpr limits 512 nested calls, 1,048,576 full-expressions; options muiConstantDepth, muiConstantSteps |
  DESIGN/front-end.md:545-547 (right: CCL/CPPCompileOptions.h:35-36)
- exceptions off by default (mbExceptions); missing-override warning on by default (mbWarnMissingOverride) |
  front-end.md:571, 603-604 (right)
- lazy headers on by default (CCPP65Builder::SetLazyHeaders) | self-hosting.md:53-54 (right: CCL/CPPBuild.cpp:67)
- semantic pass's known misses: three cases, one clause 11, two clause 20 | front-end.md:358-360 (right)
- Clause 11 fails AccessFriendByNameOnlyRefused on both; clause 5 ConstantInactiveUnionMemberRefused on the 65C64 |
  front-end.md:658-659 (right)
- Exceptions group "180" cases | front-end.md:660 (wrong: 246)
- compiler's tests "3,174" | front-end.md:705 (now 4,435)
- vtable part: two words before it (distance to object start, type info), 8 bytes a part | front-end.md:579-585
- runtime routines R_DynamicCast, R_RecursiveInit; build option KeepUnusedObjects | front-end.md:588, 672, 680
- SPreprocessedToken 28 bytes; spill store blobs at most 64KB, 1KB records | self-hosting.md:21, 39-40 (right)
- compiler linked for the W65C816 3,368,051 bytes; machine 512KB ROM, 512KB RAM, 128MB SDRAM | self-hosting.md:14, 25
- suites take `W65C816` or `816`, any other argument exits with 2 | test-suites.md:6-7 (right)
- 4 workers (TEST_PROJECT65_RUNS); 8,000 million instructions a program (TEST_PROJECT65_STEPS overrides) |
  test-suites.md:100, 119 (right; testing.md:84, 87 agree)
- 65C64: 64MB, program to 001C:0000, heap 0100:0000-0400:0000; W65C816: 16MB, program to 0080:0000 |
  test-suites.md:138-142 (right)
- devices: console 00FF:0100, host files 00FF:0200, memory size 00FF:0300 | test-suites.md:88-89, 135 (right)
- with 2MB or less the heap is 0008:0000-000F:FFFF | test-suites.md:145-146, 273
- TestLibc65: results from 0010:0000, bytes from 0010:8000; the W65C816 gets 400 times the instructions |
  test-suites.md:272, 277 (right)
- suite minimums (finding 10) | test-suites.md:174-177 (right)
- differential night: 12 jobs, 50 GB, 0.1 s native, 20 million steps, slow compile 60 s | differential.md:28-36, 46
- 448 KB below Libc65's heap; W65C816 maths tables 256 KB loaded outside the program | differential.md:115
- finding 43: CPPCR_RvalueToReference below ellipsis, MSVC's `T&` to an rvalue | differential.md:229; front-end.md:690

E. COVERAGE

Read in full, every line: index.md (1-23), front-end.md (1-741), self-hosting.md (1-113), test-suites.md (1-345),
differential.md (1-263).  None left unread.
Checked by script: every link and anchor on the five pages (all resolve); every `#!case` on them (all exist);
every commit hash (one dead, finding 9).  Not reached: see the end of section A.
