REPORT K: casts-and-memory.md, constants.md, statements.md (stopped early on request)

Pages (all under /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/):
casts-and-memory.md, constants.md, statements.md.  "N4140 nnnn" is a line of /home/andrew/Codaphela/build/n4140/n4140.txt.
"Tried" means compiled (compile only, both targets, output in the scratchpad) with the existing
/home/andrew/Codaphela/build/HCP65IDERelease/hcp65build of 2026-12-25 20:30; nothing was built or run in the checkouts.

A. FINDINGS

1. casts-and-memory.md:662-663 and :686 | ERROR | verified
   - "C++14 leaves the choice between the two global forms open for the last two rows ([expr.delete] p10)"; table row
     "[expr.delete] p10 | Which global operator delete is called where C++14 doesn't say".
   - This is C++17's rule.  N4140 [expr.delete] p10 (N4140 10314-10319) leaves nothing open: if the type is complete and
     lookup finds both usual forms, "the selected deallocation function shall be the one with two parameters.
     Otherwise, the selected deallocation function shall be the function with one parameter."  Both global forms are
     always found, being declared in every unit ([basic.stc.dynamic] p2).  So for an array without a count and for
     `::delete` of an object with a virtual destructor, N4140 asks for the sized form and the compiler calls the
     unsized one (CPP65IRFrontEndObjects.cpp:1993-1998, whose comment repeats the misreading).
   - Proposed: delete the row at :686; at :662 write "C++14 asks for the sized form in the last two rows too
     ([expr.delete] p10), which can't be given a size for an array with no count; C++17 leaves the choice open, and the
     compiler calls the one that takes the pointer alone."; add both to "Where the compiler differs".

2. casts-and-memory.md:611-613 | ERROR | verified (N4140), tried
   - "`delete` of a `void*` is taken ... C++14 leaves it undefined."
   - C++14 makes it ill-formed: [expr.delete] p1 "The operand shall be of pointer to object type or of class type",
     and its footnote 80 says a `void*` can't be deleted because void is no object type (N4140 10201, 10338-10341).
     The compiler accepts `void* p = 0; delete p;` (tried).  It is not in "Where the compiler differs" (:693-698).
   - Proposed: "C++14 refuses it: `void*` is no pointer to an object ([expr.delete] p1)."; add "`delete` of a `void*`
     ([delete](#delete))" to the accepts list at :693.

3. casts-and-memory.md:646-649 | ERROR (difference not said) | verified
   - "When the program declares the global `operator delete(void*, size_t)` (`<new>` declares it) and the object's
     size is known, that one is called ...; otherwise the one that takes the pointer alone."
   - N4140 [basic.stc.dynamic] p2 declares `operator delete(void*, std::size_t)` and the array form implicitly in
     every translation unit, so C++14 calls the sized form for a complete type whether or not the unit includes
     `<new>`.  The compiler calls it only when the unit has the declaration (CPPBinder.cpp:1415-1449,
     CCPPBinder::FindDeallocation; KeepsArrayCount's comment at :1516-1521 says a unit may not have it).  A unit
     without `<new>` therefore calls the unsized one where C++14 has the sized.  Not said as a difference anywhere on
     the page.
   - Proposed: add to "Where the compiler differs": "the global sized `operator delete` is called only in a unit that
     declares it; C++14 declares it in every unit ([basic.stc.dynamic] p2)".

4. casts-and-memory.md:568-571 and :701-702 against basic.md:931-933 and :1018 | INCONSISTENCY | verified
   - This page: the compiler refuses `new` of a class aligned to more than 8.  basic.md:931-933: "a `new` of a type
     aligned more strictly than 8 gets an address that is a multiple of 8 only"; basic.md:1018: "It accepts what C++14
     refuses: ... a `new` of a type aligned more strictly than 8, which it gives 8".
   - The code refuses it (CPP65TypeChecker.cpp:3884-3888; test TestCPPNewAlignment,
     HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPOperatorsAndClasses.cpp:822-880; `::new A` tried,
     refused).  basic.md is stale on both lines.
   - Also this page's own account of C++14 is one-sided: [basic.align] p9's first sentence is "If a request for a
     specific extended alignment in a specific context is not supported by an implementation, the program is
     ill-formed", and [expr.new] p1 makes support for over-aligned types implementation-defined.  Refusing is
     therefore an answer C++14 allows, as index.md:191 has it ("Over-aligned types ... `new` aligns to 8 only"), not
     a difference.  Proposed: move the third bullet of "Where the compiler differs" (:701-702) to a row of "Left to
     the implementation": "[expr.new] p1, [basic.align] p9 | Whether over-aligned types are supported by `new` | Not
     past 8: the `new` is refused"; reword :568-569 to say C++14 lets an implementation refuse it or fail the
     allocation.

5. casts-and-memory.md:565-566 against HCP65/Libraries/Libc65/Docs/compiler/libc65.md:140 | INCONSISTENCY | verified
   - Here (and library.md:357, basic.md:679): "Libc65's are aligned to 8".  libc65.md:140: "A block from [`malloc`]
     is aligned to 4 bytes, whatever its size" (its test checks only `& 3`).
   - CTrueMallocator's alignment is 8 in a 32 bit build (CommonLibraries/Libraries/BaseLib/TrueMallocator.h:39-44),
     so 8 is right for it; the W65C816's CBankMallocator was not checked.  libc65.md should say 8 (or the test and
     page should be brought to 8).

6. statements.md:488-502 | INCONSISTENCY (differs list not in the body) | verified, all tried
   - Five of the six "accepts" entries are said nowhere in the page's body: `return 1;` in a constructor or
     destructor (body :324 only says they return with no value); a narrowing `return { d };` (:320-322 says the list
     initialises "as `T t = { ... };` would", which would refuse it); an `int` `case` in a `switch` on a scoped
     enumeration (:129, :135-141 say nothing); `begin`/`end` found by ordinary lookup (:243-244 says only "found in
     the namespaces of the range's type", which is C++14's rule, not the compiler's); `begin` and `end` of different
     types (:249 says nothing).  All five are true of the compiler (tried on both targets).
   - Proposed: say each in its section (return, Case values, Range-based for) and link each entry to it, as the first
     entry does.

7. statements.md:118-119 | ERROR (C++14 misstated; difference not listed) | verified (N4140), tried
   - "an object of a class with exactly one conversion function to an integer or unscoped enumeration type"
     ([stmt.switch] p2).
   - N4140 [stmt.switch] p2: "contextually implicitly converted to an integral or enumeration type": scoped
     enumerations included.  The compiler refuses a class whose one conversion function gives an `enum class`
     ("The object doesn't convert to an integer", tried on both), so the sentence describes the compiler, not C++14.
   - Proposed: "...to an integer or enumeration type ([stmt.switch] p2, [conv] p5); the compiler takes only an
     integer or an unscoped enumeration", and add it to "It refuses this, which C++14 takes" at :504.

8. statements.md:432-436 against :488-506 | INCONSISTENCY | verified
   - The body says a static local of a class type with a constant initialiser is made when first reached "where
     C++14 initialises it before the block is entered", with a program that tells them apart (it compiles: tried).
     "Where the compiler differs" doesn't list it; the "Left to the implementation" row at :483 files it under
     "Early initialisation ... (allowed)", which is a different thing (C++14 requires constant initialisation,
     [stmt.dcl] p4).
   - Proposed: add to :504: "A static local of a class type with a constant initialiser is made when its declaration
     is first reached, not before its block is entered ([static locals](#static-locals))".
   - ORDER: :432-436 repeats :412-415 in the same section; merge them.

9. constants.md:204-206 | INCONSISTENCY | verified
   - "one whose value the unsigned type of the same width can't hold ([expr.shift] p2): `-1 << 1` on both
     processors, `3 << 30` on the W65C816 `#!case TestCPPConstantsOnEachProcessor`".
   - On the W65C816 `3 << 30` is a shift by more than the 16 bit width, the previous bullet's rule ([expr.shift] p1):
     the test expects "It shifts by the width of the number or more" (TestCPPOperatorsAndClasses.cpp:466), and the
     page's own table says "refused: shifts too far" (:592).  `-1 << 1` is not in that test.
   - Proposed: "`-1 << 1` on both processors, `3 << 15` on the W65C816" (tried: refused there, "Its signed arithmetic
     overflows", accepted on the 65C64), and move the `#!case` to the bullet above with `3 << 30`.

10. casts-and-memory.md:429-431 | ERROR (C++11's wording under a C++14 citation) | verified
   - "The first bound is any expression of an integer or unscoped enumeration type, or of a class with one conversion
     function to one, and is converted to an unsigned integer of a pointer's size, 4 bytes ([expr.new] p6)".
   - N4140 [expr.new] p6 says only "The expression in a noptr-new-declarator is implicitly converted to
     std::size_t" (N4140 9865-9866); the integer/unscoped enumeration/one conversion function wording is C++11's.
     And `size_t` is 16 bits on the W65C816 (:14), so "4 bytes" contradicts the citation as it stands.  The compiler
     does convert to a 4 byte unsigned (CPP65IRFrontEndObjects.cpp:1653) so that a count over 65535 is seen.
   - Proposed: "C++14 converts the first bound to `size_t` ([expr.new] p6).  The compiler takes an integer, an
     unscoped enumeration or a class with one conversion function to one, and converts it to a 4 byte unsigned
     integer on both processors, wider than the W65C816's `size_t`, so a count too big for it is caught (below)."

11. statements.md:171-172 | INCONSISTENCY | verified
   - "The code for the tests, and what the optimiser does with them, are on [Optimiser], [W65C816 Code] and [65C64
     Code]."
   - None of the three pages mentions a `switch` or its tests (grep of optimiser.md, HCP65/Libraries/CppCompiler65Lib/
     Docs/compiler/w65c816.md and 65c64.md).  Drop the sentence or add the material there.  (The chain of tests
     itself is right: CPP65IRFrontEndStatements.cpp:1500-1520.)

12. casts-and-memory.md:683 against :471-473 and :580-584 | INCONSISTENCY | verified
   - Table: "4 bytes, for a class with a destructor or ...".  Body: 4 bytes, 8 for elements aligned to 8.
   - And the body's "8 for elements aligned to 8" is itself narrow: the bytes are the elements' alignment when that
     is more than 4 (CPPBinder.cpp:1385-1391), so an `alignas(16)` class with its own `operator new[]` gets 16.
   - Proposed for the row: "4 bytes (the elements' alignment if that is more), for a class with ...".

13. casts-and-memory.md:674-686 against index.md:128 and :191 | INCONSISTENCY | verified
   - The page's table lacks two entries the implementation-defined table has for its sections: the class of the
     object `typeid` refers to ([expr.typeid] p1; index.md:128) and over-aligned types ([expr.new] p1; index.md:191,
     see finding 4).  Row :679 cites "[expr.reinterpret.cast] p3 to p5" where the body (:260) cites p4, p5; p3 is
     only a note.  Proposed: "p4, p5".

14. casts-and-memory.md:68-72 | ERROR | likely
   - "A cast down to a class the object is, or has as a base once, gives that subobject ... Anything else fails: `T`
     not in the object, in it more than once ..."
   - N4140 [expr.dynamic.cast] p8.1 needs only one `T` object derived from the subobject `v` points to, not `T` once
     in the whole object, and objects.md:443-447 says the routine does that ("An entry of `to` whose subobject, with
     `place` added, is `object` is the answer at once").  Proposed: "A cast down gives the `T` that `v`'s subobject
     is a public base of, when there is one such `T` ... Anything else fails: ... or, for a cast across, in it more
     than once".

15. casts-and-memory.md:152-155 and :678 | ERROR (loose) | likely
   - "A value that the enumeration's enumerators don't cover".  [expr.static.cast] p10 speaks of "the range of the
     enumeration values" ([dcl.enum]): a value between or just past the enumerators but inside that range is kept by
     C++14's own rule, not left open.  Proposed: "a value outside the range of the enumeration's values".

16. casts-and-memory.md:398-403 against the table at :395 | WRITING / unchecked
   - "A class without constructors of its own is zeroed before its members' constructors run" doesn't say for which
     form (`new C` or `new C()`); the table says `new M` leaves the other members uninitialised.  I was stopped before
     checking the code for this paragraph and the 30000 byte claim.

17. casts-and-memory.md:275-279 | ORDER | verified
   - The paragraph on converting a pointer to a function to a pointer to an object sits under "### Pointers and
     integers"; index.md:120 points at `#reinterpret_cast` for it.  Move it up before that heading (after :255).

18. casts-and-memory.md:445-447 | unchecked
   - "g++ and clang call the allocation function for these, and throw the [`std::bad_alloc`] it does": not checked,
     and doubtful for the array of arrays (g++ throws `bad_array_new_length` on a size overflow).  The cases
     `NewNegativeCharCount` and `NewArrayOfArraysNegativeCount` were not found in Conformance/Clauses/*.txt by my
     lookup; where they live was not followed up.

19. constants.md:537-539 | WRITING | verified
   - "the interpreter runs at most 64 instructions for each full-expression it allows" reads as a limit on each
     full-expression; it is one budget of 64 times the full-expressions allowed (IRInterpreter.cpp:108, :1265).
     Proposed: "the interpreter runs at most 64 times as many instructions as the full-expressions it allows".

20. casts-and-memory.md:618-620 | citation | likely
   - "gives the whole object's address to the most derived class's deallocation function ([expr.delete] p9)": the
     rule is [class.dtor] p12 (lookup at the virtual destructor's definition); p9 only says class functions are
     considered.  Proposed: "([class.dtor] p12)".

21. constants.md:209 | citation | unsure
   - "[basic.life] p6" for a local of a function that has returned: p6 covers storage not yet released; a returned
     function's locals' storage is.  No better paragraph found before I stopped.

22. constants.md:182-183 | WRITING | unsure
   - "The compiler also takes such a call in an exception specification ... which g++ and Clang refuse": [class.mem]
     p2, cited at :167, lists exception-specifications among the places the class is complete, so this is C++14's
     rule and "also" misleads.  (Tried: accepted.)

23. statements.md:190 | WRITING | likely
   - "`for (init condition; step) statement`" looks like a missing semicolon (the grammar's init includes its own).
     Proposed: "`for (init; condition; step) statement`".

24. Writing, all three pages (about 60 instances, not listed singly):
   - `#!case Name` set mid-sentence with no brackets, so the sentence reads on into a name: casts-and-memory.md:206,
     :445-446, :481-496, :577, :584; constants.md:38-40, :63-84, :126-147, :168-182; statements.md:38, :42-43, :55,
     :63 and most paragraphs after.  The bracketed form used elsewhere on the same pages reads better.
   - Paragraphs over eight lines with several ideas: casts-and-memory.md:398-405, :565-578; constants.md:70-84 (one
     bullet, eleven cases), :167-183; statements.md:350-360.
   - Layout slips, cosmetic: casts-and-memory.md:474 (one line of 160 columns), :534 (line broken short), :564-565
     (no blank line after the hidden comment, unlike every other section).

Outside the pages, seen in passing: CPP65IRFrontEndObjects.cpp:1583-1584 has "(the user, 2026-11-19: ...)" in a
comment, against the "write as the author" rule.

Checked and found right (no finding): about 90 N4140 citations across the three pages (every [expr.dynamic.cast],
[expr.typeid], [expr.static.cast], [expr.reinterpret.cast], [expr.const.cast], [expr.cast], [expr.new],
[expr.delete], [expr.const] p1-p6 and p2.x, and every clause 6 citation, plus [dcl.array] p1, [dcl.enum] p5,
[temp.arg.nontype] p1, [class.bit] p1, [dcl.dcl] p6, [dcl.align] p2, [except.spec] p1, [dcl.constexpr] p5 and p9,
[basic.start.init] p2, [conv.integral] p3, [conv.double] p1, [conv.fpint] p1, [expr.rel] p4, [expr.shift] p1-p3,
[expr.mul] p4, [expr] p4, [dcl.init] p12, [conv] p5, [class.temporary] p5, [new.delete.placement] p2, [type.info]
p9, [dcl.type.cv] p4, [lex.ext] p2, [class.mem] p2, [expr.unary.noexcept] p3); every link and anchor in the three
pages resolves; the limits (1,048,576 and 512, 64 a step; CPPCompileOptions.h:35-36, IRInterpreter.h:27-28) and
options.md:103-113; every quoted error message; the arithmetic in constants.md's tables and examples; `R_BadCast`
for a null `typeid`; `new`'s null test, the count's place and the too-many test (CPP65IRFrontEndObjects.cpp:
1589-1829); Libc65's `operator new` (new.cpp); the sized/unsized choice in classes; and by trying: every "(tried)"
claim of constants.md I reached (mutable member, reference variable, popcount/clz, noexcept in a class, (long)1e30,
1e39, union reads, const_cast of a local, static_cast from void*, ga + 5, alignas(2.0), unused enumerators, folded
float casts, pointer against a number), and the casts page's `const_cast<int*>(nullptr)`,
`reinterpret_cast<char>(nullptr)`, `(short)p`, `reinterpret_cast<int>(p)`, `new int[2]{1,2,3}`, `new int[3](1,2,3)`,
`new int[2][3]{...}`, delete of an incomplete class, and statements' `T(a), g++;` and goto past declarations.

B. PER PAGE

casts-and-memory.md: the order is sound (casts in N4140's order, then new, delete, the two closing sections); only
the function pointer paragraph is under the wrong heading.  The writing is dense but exact; what hurts it most is
sized deallocation and alignment stated with C++17's or a partial reading of C++14's rule, and closing tables that
have drifted from the body.

constants.md: the order is sound and the best of the three (rules, kinds of constant, where needed, how worked out,
limits, values).  Its habit is very long bullets that are lists of cases with unbracketed case names; its closing
lists agree with the body.

statements.md: the order follows clause 6 and reads well.  Its weakness is the end: "Where the compiler differs"
holds facts the body never states, and misses two differences the body or the compiler has (static locals of class
type, a switch on a class converting to a scoped enumeration).

C. EDITS MADE

None.

D. FACTS

- `int` 16 bits on the W65C816, 32 on the 65C64; `size_t` the same; a pointer 4 bytes on both | casts-and-memory.md:13-14
- W65C816 pointer keeps 24 bits; an integer converted to a pointer has its top byte zeroed | casts-and-memory.md:261-262
- `reinterpret_cast<int>(p)` taken on the 65C64, refused on the W65C816 | casts-and-memory.md:243-244
- Failed reference `dynamic_cast` and null `typeid` without exceptions stop at `R_BadCast` | casts-and-memory.md:77-78, :102-104
- Array count: 4 bytes on both, 8 for elements aligned to 8; kept for a class with a destructor or a sized `operator delete[]` | casts-and-memory.md:471-473
- Array too big for `size_t`: null, or `std::bad_array_new_length` with exceptions; `new long[16384]` null on the W65C816 | casts-and-memory.md:437-442
- Libc65's allocation functions aligned to 8; `new` of a class aligned to more is refused | casts-and-memory.md:565-571
- Without exceptions every allocation function's result is tested for null, Libc65's `operator new` returns null | casts-and-memory.md:555-559
- `new (p) T` calls no function and needs no `<new>` | casts-and-memory.md:531-534
- Allocation function called before the initialiser's arguments | casts-and-memory.md:407-409
- Libc65's sized `operator delete` calls the unsized one | casts-and-memory.md:666-668
- Constant limits 1,048,576 full-expressions, 512 calls deep, 64 instructions a full-expression; `muiConstantSteps`, `muiConstantDepth` | constants.md:536-540
- Messages `It takes too long to work out`, `Its calls go too deep to be worked out` | constants.md:544-545
- `noexcept` of a call that is a constant expression is false | constants.md:413-417
- `>>` of a negative value is arithmetic; `(signed char)200` is -56 | constants.md:650-651
- `long double` is `double`; compile-time floats equal the soft float's bit for bit | constants.md:618-622, :648
- A `switch` is a chain of tests in the order written, no jump table | statements.md:166-170
- A function falling off its end returns 0 or a null pointer, no warning | statements.md:334-338
- Static local reached again while being made: stops at `R_RecursiveInit`, or in `R_GuardAcquire` on the W65C816 | statements.md:484
- A static local of class type is made when first reached even with a constant initialiser | statements.md:432-436

E. COVERAGE

Read in full, every line: casts-and-memory.md (1-704), constants.md (1-674), statements.md (1-510), and index.md
(1-230) for the implementation-defined table.  Not reached in checking: casts-and-memory.md:398-403 (zeroing in
`new`) against the code; the g++/clang claim at :445-447; the values in the pointer/integer table (:264-272) against
TestCPPPointerIntegerMapping; statements' static local and falling-off-the-end claims against their tests (only
compiled); and most individual conformance cases were not opened (six were).
