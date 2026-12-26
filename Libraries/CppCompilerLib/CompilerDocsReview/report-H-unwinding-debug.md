REVIEW OF unwinding.md, exceptions.md, debug.md, listings.md (all in /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/)

Checked against: Libc65's exception.cpp / `exception` / new.cpp / stdlib.cpp, CPP65IRFrontEndExceptions.cpp, the two back ends, CPPProgramLinker.cpp, the start-up code, AsmDebugRecords.h/.cpp, AsmLineTable.cpp, Asm65BaseDebug.cpp, Asm65DebugProcessor.h/.cpp, CPP65DebugWriter.cpp, CPPBuild.cpp, AsmProfile.cpp, CPP65ListingIndex.cpp, IDEBuilding.cpp, TestCPPConformanceCases.h, N4140's text, and the linked pages calling.md, startup.md, testing.md. Every link and anchor on the four pages resolves (script, with my own slug rule), and every `#!case` name exists in the test sources. No edits were made.

Path shorthand: REF = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference ; CCL = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib ; LIBC = /home/andrew/Codaphela/HCP65/Libraries/Libc65 ; CASES = /home/andrew/Codaphela/HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPConformanceCases.h

A. FINDINGS

1. REF/unwinding.md:545-547 | ERROR (stale) | verified
- "It stays true in a terminate handler called for an exception nobody caught, which C++14 says is false there: [except.handle] p7 counts [`std::terminate`] entered for a throw as a handler ([uncaught] p1)."
- No longer true. `__Terminate` calls `__BeginCatch` when an exception is in flight (LIBC/exception.cpp:155-162), which decrements `uiUncaught`; the start-up calls `___Terminate` (LIBC/Start65C64.asm:36-40, HCP65/User/UserStart.asm:137-140). Case `UncaughtExceptionInTerminate` expects false (CASES:4277-4281). exceptions.md:671-675 says false. The two pages contradict each other.
- Replace with: "In a terminate handler called for an exception (one nobody caught, or one stopped by a `noexcept` function) it is false: [`__Terminate`] makes the exception the one being handled before it calls the handler, as [except.handle] p7 counts [`std::terminate`] entered for a throw as a handler (`#!case UncaughtExceptionInTerminate`, `#!case UncaughtExceptionLeavesNoexcept`)." If the cases are added here, the section's `<!-- tests -->` comment may need them too.

2. REF/exceptions.md:436-439 | ERROR (stale) | verified
- "An exception that leaves a function registered with [`atexit`] is lost instead ([Start-up and Exit](startup.md#atexit)), where C++14 calls [`std::terminate`] ([except.terminate] p1)."
- The linked section says the opposite: REF/startup.md:398-399 "An exception that leaves such a function calls [`std::terminate`] ([support.start.term] p8, `#!case AtExitThrowsTerminates`)", and that case expects the terminate handler to run (CASES:4253-4256).
- Replace with: "An exception that leaves a function registered with [`atexit`] calls [`std::terminate`] too ([except.terminate] p1, [Start-up and Exit](startup.md#atexit))."

3. REF/unwinding.md:456-460 | ERROR / INCONSISTENCY (with 485 and exceptions.md:627-629) | verified
- "A function no exception may leave has no exit with the carry set: a function declared `noexcept` or `throw()` with no list ... the code calls [`__Terminate`] instead"
- A `throw()` function is not a terminating one: `mbDynamic` is set for `throw()` too (CCL/CPPExceptionSpec.h:42), `FunctionTerminates` excludes it (CCL/CPP65IRFrontEndExceptions.cpp:131-134) and `WayOut` sends it to `UnexpectedBlock` (:651-656). The page's own line 485 says so, as does case `ThrowNothingSpecUnexpected`.
- Replace "a function declared `noexcept` or `throw()` with no list" with "a function declared `noexcept`". Optionally add after line 462: "A `throw()` function has no such exit either, but goes to [`std::unexpected`] first (below)."

4. REF/debug.md:157-159 | ERROR | verified
- "On the 65C64 the stub calls the body, so the body (at the label with `.a`, `.ax` or `.axy` after it) has a `.dfunction` of its own"
- (a) `.ax` and `.axy` are the W65C816's letters; the 65C64's are `a`, `b`, `y` (HCP65/Libraries/CppCompiler65Lib/IR65Backend.h:200; REF/calling.md:215, 222-229; listings.md:126-127 shows `_Sum__FPii.ab`). (b) The 65C64 stub falls through into the body unless the function also takes stack arguments; only then does it call the body (REF/calling.md:266-268; listings.md:123-128; IR65Backend.cpp:1198-1200).
- Replace with: "On the 65C64 the stub may call the body (when the function also takes arguments on the stack; otherwise it runs on into it), so the body, at the label with its register suffix (`.a`, `.ab`, `.aby`), always has a `.dfunction` of its own, with the same name, and the variables are the body's".

5. REF/unwinding.md:567-583 (table) and 553-554 | INCONSISTENCY | verified
- The routines table has no row for `__MatchExact`, which the page says the compiled code calls (line 371) and the compiler emits (CCL/CPP65IRFrontEndExceptions.cpp:37, 1185). Line 553-554 says the routines are "declared at the end of `<exception>` and `<new>`": `__MatchExact` is declared in neither (LIBC/exception:169-180), and the three `exception_ptr` routines are declared at the top (LIBC/exception:15-17).
- Add a row: "| [`__MatchExact`] | the handler type's type info | the object, or 0 | Whether the newest exception in flight is of exactly that type (a handler of a reference to a pointer that isn't a reference to `const`). |". Change "declared at the end of" to "declared in", and either say `__MatchExact` isn't declared in the header or treat that as a gap in the code.

6. REF/exceptions.md:671-672 | ERROR (citation) | verified
- "An exception that calls [`std::terminate`] is being handled while the terminate handler runs ([except.handle] p9)"
- N4140 [except.handle] p9 only says `std::terminate` is called when no handler is found. The rule is p7 (implicit handler active when std::terminate() is entered due to a throw) with p8 (the currently handled exception). unwinding.md:546 cites p7.
- Replace "([except.handle] p9)" with "([except.handle] p7, p8)". The same number is in the comment at LIBC/exception.cpp:154 and the cases' comments.

7. REF/exceptions.md:488-489 | INCONSISTENCY (with unwinding.md:48-51) | verified
- "The compiler uses the same answer to leave out its test for an exception after a call"
- Not for a call through a pointer. The `noexcept` operator follows the pointer's declared specification (CCL/CPPExceptions.cpp:1410-1432, case `NoexceptFunctionPointer`), but the run-time test is written for every pointer call (CCL/CPP65IRFrontEndExceptions.cpp:53-56), as unwinding.md:48-51 says.
- Replace with: "The compiler leaves out its test for an exception after a call of a function declared so, but not after a call through a pointer, which is always tested ([Exception Unwinding](unwinding.md#carry-flag))."

8. REF/exceptions.md:719-720 and REF/unwinding.md:619-620 | ERROR (small) | verified
- "The terminate and unexpected handlers, and the blocks ... are the program's, which its threads share under a lock" / "...shared under a lock."
- Only the pool's bits and an `exception_ptr`'s count are taken under `gsExceptionsLock` (LIBC/exception.cpp:214, 224, 238, 260, 287, 304). The handlers are read and written with no lock (:141-146, 170-172, 676-712).
- Reword: "The terminate and unexpected handlers are the program's, shared by its threads; the blocks and an `exception_ptr`'s count are shared under a lock."

9. REF/unwinding.md:536 and 576 | ERROR (imprecise) | verified
- "[`std::terminate`] (Libc65's [`__Terminate`]) calls the handler ..." and the table row "`__Terminate` | | doesn't return | [`std::terminate`]."
- Two functions. `std::terminate()` calls the static `Terminate()` (LIBC/exception.cpp:692-696). `__Terminate`, what compiled code and the start-up call, first makes the newest exception in flight the one being handled (:155-162). That is why `UncaughtExceptionTerminateCalled` gives true and `UncaughtExceptionInTerminate` false.
- Line 536: "[`std::terminate`], and [`__Terminate`] after making the exception in flight the one being handled, call the handler ...". Table row: "Makes the newest exception in flight the one being handled, then [`std::terminate`]."

10. REF/exceptions.md:759-777 ("Where the compiler differs") | INCONSISTENCY | likely
- `__BeginCatch` runs before the handler's parameter is copied (CCL/CPP65IRFrontEndExceptions.cpp:1228-1230), so [`std::uncaught_exception`] is already false during that copy, where [except.uncaught] p1 has it true until the handler is active. No case I found covers it. Either list it or confirm it is intended. Once finding 2 is fixed, the atexit sentence needs no row.

11. REF/exceptions.md:159 | ERROR (small) | verified
- "an object of 80 bytes (... `#!case ThrowLargeObject`)": the case throws `struct Big { int a[20]; }` (CASES:3135-3138): 80 bytes on the 65C64, 40 on the W65C816.
- "an object of 20 `int`s (80 bytes on the 65C64)".

12. REF/unwinding.md:364-365 vs REF/exceptions.md:399 | INCONSISTENCY (small) | verified
- unwinding: "`int` doesn't match `long`, `unsigned int` or `short`"; exceptions: "`long`, `unsigned` or `char`". Case `NoArithmeticConversion` tries `long`, `unsigned`, `char` (CASES:3044-3045). In unwinding.md change "`short`" to "`char`".

13. REF/unwinding.md:366-368 | INCONSISTENCY (case doesn't show the claim) | verified
- "`B**` doesn't match `A**`" is followed by `#!case PointerIsNotReferenceToClass`, which throws `&d` at `catch (B&)` (CASES:3115-3117). No cited case shows `B**`/`A**` (true by `Qualifies`, LIBC/exception.cpp:434-460).
- Add "a pointer to a class doesn't match a reference to its base" to the list, as exceptions.md:400-401 has it.

14. REF/unwinding.md:345-347 | WRITING (term used two ways) | verified
- "its kind, the low byte of its second word; ... (bits 8 and 9 of the same word)". Elsewhere on the page a word is 2 bytes on the W65C816 (line 153). A type info's words are 4 bytes on both (LIBC/exception.cpp:13-14, 34-38); REF/objects.md:295 says "the kind word".
- "its kind, the low byte of its kind word (the 4 bytes after its name's pointer); ... (bits 8 and 9 of the kind word)".

15. REF/exceptions.md:518-520 and 534 | WRITING (reads two ways) | verified against [except.spec] p3, p4
- "`noexcept(false)` agrees with none" reads as "agrees with nothing". Use "`noexcept(false)` agrees with a declaration that has none" (both places).

16. REF/exceptions.md:105-107 | ERROR (small) | verified against [except.handle] p15
- "C++14 leaves the value undefined for a function other than `main`." It is undefined behaviour, not only the value. "In C++14 that is undefined behaviour for a function other than `main`."

17. REF/exceptions.md:109-112 | WRITING (repetition) | verified
- The first two sentences say one thing twice, and the first fits a constructor only (p11: a destructor's handler follows all its members and bases).
- "A constructor's handler is entered only after the bases and members made so far are destroyed, and a destructor's after all of its members and bases are ([except.handle] p11, `#!case FunctionTryMembersDestroyedFirst`, `#!case ConstructorFunctionTryBodyThrows`)."

18. REF/exceptions.md:334-336 | WRITING
- States the rule, then its exception, in a way that contradicts itself. "A destructor declared without an exception specification is `noexcept` unless a member's or base's destructor allows exceptions ([class.dtor] p3), and an exception that would leave it calls ...".

19. REF/exceptions.md:394-397 | WRITING
- "g++ takes them all through the pointer conversions." No clear referent. "g++ lets `catch (B*& r)` take a `D*` too, through the pointer conversion."

20. REF/unwinding.md:582-583 | WRITING (ambiguous) | verified
- "...none of them returns without throwing." Can be read as all the routines. "...whose calls are tested: none of those five returns without throwing."

21. REF/unwinding.md:38 vs 44 | WRITING (looks like a slip) | verified as two different sequences
- Table exit "`tdc`, `clc`, `adc n`, `tcs`"; prose "`tsc`, `clc`, `adc n`, `tcs` does the same". Line 44 should say "removing the arguments (`tsc`, `clc`, `adc n`, `tcs`) clears it too".

22. REF/unwinding.md:326-329 | WRITING (hard to parse)
- "...and what the `try` made is undone before its handlers are entered.  A constructor's or destructor's handler that reaches its end rethrows."

23. REF/debug.md:7-8 | RULE (page framing) / INCONSISTENCY with the last section | verified
- "this page links to them rather than repeat them", yet lines 506-528 summarise just that. Delete the clause.

24. REF/debug.md:146 | WRITING | unsure
- "a kernel's interrupt from user mode" beside "kernal" elsewhere (line 151). The code comment also says "kernel's" (Asm65DebugProcessor.h:69), so it may be generic. Left unedited.

25. REF/debug.md:155-159 | ORDER (small) | verified
- The register-stub paragraph cites `#!case TestCPP65C64DebugFrames` in "Functions", whose tests comment doesn't list it (its home is "Frames", 163). It would sit better at the end of "Frames".

26. REF/listings.md:24-27 vs 251-252 | INCONSISTENCY (apparent) | verified both are true
- "in the one directory, with no sub directories" and "every `.lst` file in the build's listing directory and the directories below it" (IDEBuilding.cpp:1190-1198). Drop "and the directories below it" or say why.

27. REF/listings.md:277-279 | WRITING (small) | verified by tracing CPP65ListingIndex.cpp:167-275
- "its line 4 is lines 8 to 11": line 9 is the `.line`, which the range leaves out. "its line 4 is the label `L1` (line 8) and lines 10 to 11".

28. REF/listings.md:272 | ERROR (tiny) | verified
- The reader doesn't require the comma in `.line` (CPP65ListingIndex.cpp:345-349). Harmless.

29. REF/listings.md:456-460 | WRITING / RULE (history, not description)
- The `sscanf` paragraph, with timings from a past state, belongs on a design page or in a comment.

30. REF/testing.md:6 vs REF/listings.md:15 | INCONSISTENCY (precision; testing.md isn't mine) | verified
- testing.md: "`Listing/` beside a solution"; listings.md: "`Listing/<toolchain>/<configuration>`" (HCP65-IDE/Tests/TestBuildLib/TestBuildLib/TestBuild.cpp:111: `Listing/HCP65C816/Debug`). Otherwise the two agree. testing.md names `TEST_PROJECT65_MEASURE_FRAMES` as an alias, which listings.md doesn't.

31. REF/unwinding.md:76-78, 89-92 | ORDER (small)
- Step 3 uses "destroyer" before lines 89-92 explain it; a "(below)" would help.

More WRITING of the same sorts, not itemised (about 15): chains of four to eight bare `#!case` citations inside one sentence (exceptions.md:314-327, 527-556); paragraphs over eight lines with several ideas (exceptions.md:545-556, 588-594; listings.md:268-275); lines breaking the wrap (unwinding.md:224, listings.md:442, 228-229).

B. PER PAGE

unwinding.md: Order sound. Writing good and concrete; its weakness is staleness against the runtime (findings 1, 3, 5, 9).

exceptions.md: Order follows clause 15 and is sound. Clear in the rule sections; "Declarations must agree" degrades into strings of case names, the habit that hurts most.

debug.md: Order sound; the marker-line paragraph (75-88) is internals placed before `.drange` is introduced and would read better after "Where a value is". Format tables match the code exactly. Writing good.

listings.md: Order sound; formats match the writer, reader and index. Good writing but for finding 29 and the long paragraph at 268-275, which should be a list.

C. EDITS MADE

None.

D. FACTS

- `SException` header is 28 bytes on the W65C816, 32 on the 65C64 | REF/unwinding.md:205-207
- Four pooled blocks of 64 bytes | REF/unwinding.md:198-199; REF/exceptions.md:750
- Runtime labels `___AllocateException`, `___FreeException`, `___Throw`, `___Match`, `___MatchExact`, `___BeginCatch`, `___EndCatch`, `___Rethrow`, `___Terminate`, `___Unexpected`, `___ThrowBadException`, `___ThrowBadCast`, `___ThrowBadTypeid`, `___ThrowBadArrayNewLength` | REF/unwinding.md:567-580
- Throwing return: carry set; 65C64 `cmp S, S` then `ret`, W65C816 `sec` then `rtl` | REF/unwinding.md:36-40
- W65C816 keeps the carry across argument removal up to 8 bytes (`ply`) | REF/unwinding.md:40
- `R_Exceptions`: COMDAT byte, weak reference from start-up | REF/unwinding.md:60-62
- Destroyer label `R_DestroyThrown` + mangled type; type infos `_E__3`, `_3i` | REF/unwinding.md:89-92
- `size_t` 2 bytes (W65C816) / 4 (65C64); pointer 4 bytes; pointer returned in A, or A low and X high | REF/unwinding.md:559-561
- `std::exception_ptr` is one pointer, 4 bytes | REF/unwinding.md:440
- `abort` is `_Exit(EXIT_FAILURE)`; status 1 | REF/unwinding.md:538-539; REF/exceptions.md:664
- Uncaught: wholly unwound, `main`'s locals too; a `noexcept` function's own locals not destroyed | REF/exceptions.md:751-752; REF/unwinding.md:464-470
- Linker error "f is assembly and is called by C++ that tests for an exception: declare it noexcept" | REF/unwinding.md:597-598
- "throw can't be used: the program is built without exceptions (the Exceptions option)" | REF/exceptions.md:728-729
- Debug file `<program>.debug`; chunks `Header` (`Asm65LineTable`, 1), `Files`, `Lines`, `Fingerprints`, `DebugHeader` (`Asm65DebugRecords`, 8, processor 1 W65C816 / 2 65C64), `Functions`, `Variables`, `Globals`, `Types`, `Members`, `Saved`, `Ranges`, `Inlines` | REF/debug.md:475-489
- Register numbers: W65C816 S D C X Y P (0-5); 65C64 S V W A B X Y P (0-7) | REF/debug.md:501-502
- Frames: W65C816 `.dsaved D, -4`, n = bytes from S + 5; 65C64 `.dsaved V, -7`, n = frame bytes + 8 | REF/debug.md:176, 183-186
- `.fingerprint`: 32 bit FNV-1a of the IR before optimisation; seconds since 1970; decimal in a listing, hex in a profile | REF/debug.md:69-71; REF/listings.md:75-77, 434
- `hcp65build` always sets the line table and writes listings; `Listing/<toolchain>/<configuration>`; `<unit>.lst` | REF/debug.md:28-29; REF/listings.md:14-16, 23-24
- Profile records `cycles`, `function <label> <direct page> <calls> <recursive> <hash> <time> <cycles>`, `total`, `line`, `callsite`, `tree` | REF/listings.md:422-429
- `TEST_PROJECT65_LISTINGS`, `TEST_CPP_CONFORMANCE_LISTINGS`, `TEST_PROJECT65_PROFILE`, `TEST_PROJECT65_PROFILE_REPORT` (60 rows), `TEST_PROJECT65_FRAME_PROFILE`, `TEST_CPP65_SAME_CODE`; only the W65C816 build uses a profile | REF/listings.md:20-21, 340-343, 465, 478-479; REF/debug.md:38

E. COVERAGE

All four pages were read in full, every line: unwinding.md (1-641), exceptions.md (1-782), debug.md (1-528), listings.md (1-493). Nothing was left unreached.

What was read but not checked against code:
- debug.md: which registers each back end writes in `.drange` (line 249), the `.dvariable` scope and order rules (212-219), the linker's gathering (435-458), the "What an optimised build keeps" lists, and the IDE's use of each part (510-528).
- listings.md: "What a run measures" (347-377) against the recorder, the report's columns (464-473), "What a profile-guided build reads" (477-493), and the import rule (226-230).
- exceptions.md: the "Declarations must agree" cases individually, and the linked library.md, options.md#tail-calls, libc65.md#threads sections for restated facts.
- unwinding.md: the assembly listings (taken as real output) and the W65C816 exit sequence beyond `IR816ClearExitCarries`.
