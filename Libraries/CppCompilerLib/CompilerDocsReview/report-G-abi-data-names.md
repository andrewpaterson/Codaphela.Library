REPORT G: extensions.md, data.md, names.md, objects.md (stopped early on instruction; see E)

Pages, all in /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/
Code: CL = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib
Tests: T65 = /home/andrew/Codaphela/HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib

A. FINDINGS

1. data.md:161-162 | ERROR | verified
   - "takes the first of `int`, `unsigned int`, `long`, `unsigned long` and `long long` that holds all its enumerators' values"
   - The list leaves out `unsigned long long`.  CL/CPPEnums.cpp:313-317 makes the type 8 bytes unsigned when an
     enumerator needs it (bAnyUnsigned), and only refuses when no type holds them (:308-311); the chain's last
     step is signed 8 bytes (:333-336).
   - "takes the first of `int`, `unsigned int`, `long`, `unsigned long`, `long long` and `unsigned long long` that
     holds all its enumerators' values"

2. data.md:401-403 | ERROR (citation) | verified
   - "A plain `char`, `short`, `int`, `long` or `long long` bit-field is signed, as `char` is ... ([class.bit] p3, ...)"
   - N4140 [class.bit] p3 says nothing about a plain bit-field's sign (that sentence was C++11's; grep of
     n4140.txt for "bit-field is signed" and "plain (neither" finds nothing).  In C++14 `int c : 4` is signed
     because `int` is; only `char`'s sign is the implementation's ([basic.fundamental] p1).
   - Drop "[class.bit] p3" here, or: "A plain `short`, `int`, `long` or `long long` bit-field is signed, as its
     type is, and a plain `char` one is too, as `char` is ([basic.fundamental] p1)".

3. extensions.md:174 | ERROR | likely (from the code; not run)
   - "`__is_polymorphic(T)` | `T` is a class that declares or inherits a virtual function."
   - The trait is CCPPClass::IsPolymorphic (CL/CPP65TypeChecker.cpp TypeTraitValue, case CPP65TT_Polymorphic),
     which is CCPPVtable::IsPolymorphic: has a vtable pointer or secondary parts (CL/CPPVtable.cpp:599).  A class
     with a virtual base and no virtual function gets a vtable pointer (CL/CPPClassLayout.cpp PlaceVtablePointer,
     `|| mpcClass->HasVirtualBases()`), so `__is_polymorphic(struct B : virtual A {})` is true, which C++14's
     `is_polymorphic` is not.  No test covers the case (grep of the tests for is_polymorphic).
   - Either fix the code or say: "`T` is a class with a vtable: one that declares or inherits a virtual function,
     or has a virtual base (C++14's `is_polymorphic` is false for a class with only virtual bases)".

4. extensions.md:183 | ERROR (departure not said) | likely
   - "`__is_standard_layout(T)` | ... no vtable, no reference member, standard layout members and bases, and its
     members in only one class of its hierarchy ([class] p7)."
   - That is what the code checks (CL/CPP65TypeChecker.cpp:7066-7103), but [class] p7 also needs the same access
     control for all non-static data members (7.3) and no base of the first member's type (7.6); the code checks
     neither, so `struct S { int a; private: int b; };` is standard layout here.  The `__is_empty` row says its
     departures; this row doesn't.
   - Add: "C++14 also wants one access for all the data members and no base of the first member's type, which
     this doesn't check."

5. names.md:538-540 | INCONSISTENCY | verified
   - "`S0_w__ExitNode` or `_Shared__Fi__S0_w__ExitNode`, and the routine ... `R_FinaliseS0_w` or `R_Finalise_Shared__Fi__S0_w`"
   - The bullets just above (530-535) name the variable `S2_w` and the inline function `SharedGuard`.  The test
     pins `S2_w__ExitNode`, `R_FinaliseS2_w`, `_SharedGuard__Fi__S0_w__ExitNode`,
     `R_Finalise_SharedGuard__Fi__S0_w` (T65/TestCPPObjectsAndNames.cpp:1685-1690).
   - "`S2_w__ExitNode` or `_SharedGuard__Fi__S0_w__ExitNode`, ... `R_FinaliseS2_w` or
     `R_Finalise_SharedGuard__Fi__S0_w`".  (names.md:609's `R_FinaliseS0_w` could become `R_FinaliseS2_w` too.)

6. extensions.md:308 | ERROR (missed) | verified
   - "`__nullptr`, `__wchar_t` | `nullptr`, `wchar_t`."
   - The tokeniser also has g++'s `__null` as `nullptr` (CL/CppTokeniser.cpp:247; tested in
     CommonLibraries/Tests/TestCppCompilerLib/TestCppCompilerLib/TestCppIndex.cpp:548).  The page doesn't name it.
   - "`__nullptr`, `__null`, `__wchar_t` | `nullptr` (`__null` is g++'s `NULL`), `wchar_t`."
   Everything else in the keyword table matches CppTokeniser.cpp:187-247.

7. data.md:323-327 (and objects.md:27) | INCONSISTENCY | verified against the page's own table and the code
   - "A class with virtual functions or virtual bases has a vtable pointer ... It shares its first base's ...
     Otherwise the class has a pointer of its own, after its bases and before its fields."
   - The page's own `struct D : A, P { char d; };` (line 335, and 345-346) has neither: its first base has no
     pointer, it declares no virtual function, and it gets no pointer of its own (10 and 16 bytes).  The code
     gives a class its own pointer only when its own part has functions or it has virtual bases
     (CL/CPPClassLayout.cpp PlaceVtablePointer: `mapcFunctions.NumElements() > 0 || HasVirtualBases()`).
   - "Otherwise the class has a pointer of its own, after its bases and before its fields, when it has virtual
     bases or a virtual function that isn't only a later base's (one it declares itself, or an override): a class
     that only inherits a later base's, as `D` below, has that base's pointer alone."

8. data.md:221-223 | ERROR (incomplete) | likely
   - "on the 65C64 at a multiple of 4 for 4 bytes or more and of 2 for 2 bytes"
   - CL/CPPGlobals.cpp:937-943 (DataAlignment): 4 for 4 bytes or more *or any class*, whatever its size
     (`(psType->iBytes >= 4) || bClass`; callers pass `psElement->IsClass()`).  A 1 byte struct global is at a
     multiple of 4.
   - "at a multiple of 4 for 4 bytes or more and for any class, and of 2 for 2 bytes".

9. names.md:582 | INCONSISTENCY | likely
   - "`int (A::*pm)() = &A::F;` calls through `__vcall_0_1`"
   - `__vcall_p_s` is pointer place and slot.  No `A` is shown whose `F` is in slot 1; the `A` of this table's
     other rows and of objects.md:105 has `F` first (slot 0).  The test's label comes from
     `struct M { ...; virtual int F(); virtual int G(); }` and `&M::G` (T65/TestCPPObjectsAndNames.cpp:1736,
     1747, 1774).
   - "`struct M { virtual int F(); virtual int G(); };`, `int (M::*pm)() = &M::G;` calls through `__vcall_0_1`".

10. names.md:585-586 | INCONSISTENCY | likely
   - "A destructor's thunks are the destructor's label with these parts: `_A__1__t8`, `_A__opDeleting__t8`."
   - With the table's `struct C : A, B` the thunks in `B`'s part are `C`'s: `_C__1__t8`, `_C__opDeleting__t8`
     (T65/TestCPPObjectsAndNames.cpp:1783-1784; `t6` on the W65C816, which the sentence also leaves out).
   - "`_C__1__t8`, `_C__opDeleting__t8` (`t6` on the W65C816)".

11. names.md:404-408 | INCONSISTENCY (within the paragraph) | verified
   - "has `D`, a number and `__` before its name, the number counting those of the name written before it in the
     function.  The first has no number and the numbers go up in twos"
   - A count of the earlier ones would be 1, 2; the labels are `D2`, `D4` (test :1517-1518).  The two sentences
     don't agree, and the reader isn't told why twos.  (The code's own comment says "D1 and on",
     CL/CPPMangler.cpp above AppendLocalScope, which the test contradicts: worth fixing with the page.)
   - "has `D`, a number and `__` before its name: 2 for the second of the name in the function, 4 for the third,
     and so on in twos."

12. names.md:324-325 | ERROR (citation) | verified
   - "has its parameters as any function that isn't a member ([over.literal] p1)"
   - p1 is about the string-literal and the suffix; that a literal operator is a namespace-scope function is p2.
   - "([over.literal] p2)".

13. extensions.md:3 | ERROR (misstates the rule) | verified
   - "every name that has two underscores, or an underscore and a capital"
   - [global.names] p1: contains a double underscore, or *begins with* an underscore followed by an uppercase
     letter.  `a_B` is not reserved.  names.md:370 and 643-644 say it right.
   - "every name that has two underscores, or starts with an underscore and a capital".

14. names.md:102 and 77-78, 111, 116-118 | INCONSISTENCY (grammar against the page) | verified
   - `enum ::= (class "__" | local-scope | scopes) identifier` has no form for an enumeration without a name,
     which lines 418-420 give (`"_Unnamed_" identifier`; CL/CPPMangler.cpp AppendEnumName).
   - `label` has no production for string labels (`Str` number, `Str_` hash: lines 544-549), `__Bound`
     (516-517) or `__ExitNode` (518); line 117 says `compiler-label` is under "Labels the compiler adds", whose
     table (603-613) has none of the three.
   - `type-info ::= ... | "_" class "__3"` repeats what `class-part` already makes with `"3"`.
   - Add `| "_Unnamed_" identifier` to enum's last part; add the three to the grammar or to the Others table;
     drop `"3"` from one of the two productions.

15. names.md:490-494 | INCONSISTENCY | unsure
   - Closure table: `__Unnamed2__opCall`, `__Unnamed3__...`, `__Unnamed4__...` "in `int Lam2(int x)`"
   - The number is the closure's place among the unit's classes; the program shown has no classes before
     `Lam2`, and the test of the same function has `__Unnamed0`, `__Unnamed1`, `__Unnamed2`
     (T65/TestCPPObjectsAndNames.cpp:1641-1645).  Line 21-22 promises each example is what the listing holds
     "for the program shown".
   - Use 0, 1, 2, or say two classes come before it.

16. names.md:450 | INCONSISTENCY | verified (trivial)
   - "`TT<Box>()` is `_TT__T_YBoxE`": the pinned one is `TTf<Box>()`, `_TTf__T_YBoxE` (test :1559, 1596).  Fine
     as an illustration; only matters because of the promise at 21-22.

17. extensions.md:456-463 | ORDER / incomplete | verified
   - "Asking the preprocessor" lists `__has_builtin`, `__has_attribute`, `__has_feature`, `__has_extension`,
     `__has_cpp_attribute` but not `__has_include` and `__has_include_next`, which the preprocessor also has
     (CL/CPPPreprocessor.cpp:780-781; lexical.md:799-800) and which are not C++14.  The page nowhere points at
     the preprocessor's other additions (`#include_next`, `__COUNTER__`).
   - Add a sentence: "`__has_include`, `__has_include_next` and the preprocessor's other additions are on
     [Lexical Conventions](lexical.md#defined-and-the-__has_-operators)."

18. extensions.md:38-39 | WRITING (link) | verified
   - "The type traits, `__builtin_offsetof` and `__underlying_type` ... have sections of their own
     [below](#type-traits)": the one link goes to Type traits only; `offsetof` is its own `##` section
     (`#offsetof`), not under it.  Link each, or "sections of their own below".

19. extensions.md:413-414 | WRITING (two readings) | verified
   - "takes each form, and `_Pragma("pack(1)")`, through such a class": reads as if `_Pragma` packs; line 386
     and the test (T65/TestCPPOptionsAndOutput.cpp:647-648, struct M is 8 and 6) say it is ignored.
   - "takes each form, and `_Pragma("pack(1)")`, which changes nothing, through such a class".

WRITING (the worst; about 15 more of the same sorts, mostly long sentences joined by colons and commas)

20. objects.md:518-528, 597-604, 625-631 | WRITING | verified
   - Three paragraphs are lists written as one sentence, with the `#!case` names dropped in bare, not in
     brackets as everywhere else ("bound the first time its declaration is reached and not again
     `#!case DclStaticReferenceOnce` ([`CCPP65IRFrontEnd::VariableStorage`]).  It may refer to a global
     `#!case DclStaticReference`, to what a function returns `#!case ...`").  Each is 7 to 11 lines.  Make each a
     bulleted list, a case a bullet, the case name in brackets.

21. objects.md:577-582 | WRITING | verified against the test
   - "is laid out as a class whose members are those fields ..., except on the W65C816.  There each field is
     placed at a multiple of its size up to 4, as on the 65C64. ... The compiler keeps this on purpose: on the
     W65C816 a closure isn't laid out as a class with the same members is."  The rule is said twice and the
     first sentence is taken back by its own ending.
   - "On the 65C64 the closure is laid out as a class with those members.  On the W65C816 it is not: each field
     is at a multiple of its size, up to 4, as on the 65C64, and not at the W65C816's even offsets.  ...  This
     is on purpose."

22. extensions.md:162-164 | WRITING | -
   - "A class named must be defined where the trait is, but for the category traits (...) and `__is_base_of`'s
     base, as C++14 has it": "but for" reads as "except" only on a second pass.
   - "A class a trait names must be defined where the trait is written, except for the category traits (...)
     and for `__is_base_of`'s base, as in C++14".

23. data.md:127-128 | WRITING | -
   - "The null one is 0, so it is no member's, the first member's too, and zeroed memory holds null ones":
     can't be parsed at first reading.
   - "The null one is 0, which is no member's offset plus 1, not even the first member's, and zeroed memory
     holds null ones".

24. data.md:355 | WRITING (two readings) | -
   - "no non-static data members (bit-fields of width 0 included)": included among what must be absent, or
     allowed?  extensions.md:173 shows a width 0 bit-field makes the class not empty.
   - "no non-static data members, not even a bit-field of width 0".

25. names.md throughout, data.md:76 | WRITING (one thing under two names) | verified
   - names.md links pages in sentence case ("[Data layout]" 17, 219; "[Objects at run time]" 270, 569;
     "[Start-up and exit]" 519; "[Calling conventions]" 598; "[Runtime routines]" 612; "[Exception unwinding]"
     613; "[Assembly output]" 617; "[Local classes](#nested-and-local-classes)" 242) but "[Objects at Run
     Time]" at 660; the other three pages use the pages' titles.  data.md:76 has "[lexical conventions]".

26. extensions.md:117 | WRITING | - : line runs past 100 columns (a `#!case` was appended); house wrapping.

27. data.md:443-448 | WRITING | - : one sentence carries the ABI, the g++ comparison, the place, "once however
    many times it is a base", a case and "where the complete object puts it"; split after the bracket.

Checked and found right (no finding): the fundamental type sizes, `size_t`/`ptrdiff_t` (Libc65/stddef.h:10-14),
no 32 bit `size_t` leftover on any of the four pages; both targets' int, pointer, frame, object and member
alignment limits (CPPTargetW65C816.cpp:74-148, CPPTarget65C64.cpp:60-106, CPPTarget.cpp:67-90); every size and
offset in data.md's tables for members, pack, class layout, vtable pointer, bit-fields, wide bit-fields, unions,
virtual bases and the layouts file, worked by hand through CPPClassLayout.cpp and against
TestCPPData* (TestCPPObjectsAndNames.cpp:143-630); the member pointer values; the enum table; the mangler's
function, member, type, operator, namespace, local class, template argument and thunk rules and every pinned
label in TestCPPNames* and TestCPP65IRMangledNames/NamespaceLabels/OperatorLabels; all length prefixes in
names.md's examples; the label reader's two worked examples; the vtable part order, header, virtual base
offsets, VTT order, construction vtables, type info words, kinds and flags (CPPClassData.cpp, CPPVtable.cpp,
CPPVtable.h:67-79) and objects.md's three listings against the tests; thunk code for both processors; the
guard sizes; the builtins table against gasCPP65Builtins (CPPBuiltins.cpp:34-54) and the float builtins; the
memcpy limits 64 and 8 (CPPUnit.h:30-31); all 26 traits against CPP65TypeChecker.cpp:6574-6599; the four
attributes (CPPFunctionDeclarer.cpp:430, 1016-1017, CPPAttributes.cpp); `__int8/16/32/64`; the option names
against options.md; every link and anchor on the four pages (script; all resolve); the other N4140 citations I
printed ([dcl.align] p5, [intro.object] p6, [class.bit] p1 and p4, [class.mem] p13, [basic.types] p4 and p10,
[dcl.enum] p7, [stmt.dcl] p4, [basic.link] p4, p8, p9, [dcl.link] p6, [dcl.fct] p5, [namespace.def] p8,
[namespace.memdef] p3, [dcl.typedef] p9, [temp.type] p1, [expr.prim.lambda] p3, [basic.def.odr] p1 and p6,
[type.info] p9, [dcl.init.list] p3 and p6, [dcl.init.string] p2, [dcl.fct.def.general] p8, [dcl.asm] p1,
[cpp.pragma] p1, [dcl.attr.grammar] p5, [extern.names] p4, [support.types] p4, [class] p7, [expr.type.conv] p1,
[conv.ptr] p2, [expr.static.cast] p10, [expr.pre.incr] p1, [expr.rel] p2, [lex.name] p1, [class.local] p1,
[namespace.unnamed] p1).

B. PER PAGE

- data.md: order is sound (byte order, types, pointers, enums, alignment, class layout, bit-fields, unions,
  virtual bases, arrays, seeing a layout); the one wrinkle is that Alignment's `#pragma pack` and the vtable
  pointer are used before Class layout defines the vtable pointer, which the forward links cover.  The writing
  is good and the tables carry it; its habit is the over-compressed aside ("so it is no member's, the first
  member's too").
- names.md: order is sound (glance, characters, grammar, then a section a production, compiler labels, reading
  back, what keeps labels apart).  Writing is precise; what hurts is examples that drift from the pinned
  programs (findings 5, 9, 10, 15, 16) after the page promises they were read from listings, and a grammar that
  isn't quite the whole of what the sections give.
- objects.md: order is sound, though "Objects of a class with a vtable" (593) sits oddly between Closures and
  std::initializer_list: it is about where tables are written, and belongs after Vtables or with "Routines the
  compiler writes".  Its habit is the list written as one long sentence with bare case names (finding 20).
- extensions.md: order is sound; "Asking the preprocessor" and "Only for the IDE's checks" are rightly last.
  The introduction matches the contents.  Writing is the plainest of the four; its trait table's cells are long
  but each is one rule.

C. EDITS MADE

None.

D. FACTS

- `int` 2 bytes W65C816, 4 bytes 65C64; `long` 4, `long long` 8, `short` 2 on both | data.md:41-48
- `char` signed; `wchar_t`, `char16_t` 2 bytes unsigned; `char32_t` 4 unsigned | data.md:38, 49-50
- `size_t` is `unsigned int` on both (16 bits on the W65C816); `ptrdiff_t` `long` on W65C816, `int` on 65C64 | data.md:67-68
- `double` and `long double` 8 bytes IEEE; `float` 4 | data.md:51-52
- pointer 4 bytes on both; W65C816 24 bit address, zero fourth byte; null is all zero bits | data.md:113-116
- pointer to data member 4 bytes, offset + 1, null 0; pointer to member function 8 bytes (address, this adjustment) | data.md:127, 137-146
- `alignof` 1 for every type on W65C816; at most 4 on 65C64 (`alignof(double)` 4) | data.md:206-211
- member alignment: W65C816 at most 2; 65C64 as MSVC (double, long long 8) | data.md:189-198, 233-237
- `operator new`/`malloc` align to 8; `__STDCPP_DEFAULT_NEW_ALIGNMENT__` is `8UL` | data.md:225-227
- class order: non-virtual bases, vtable pointer, fields, padding, virtual bases | data.md:297-306
- empty class 1 byte; every empty base at offset 0 | data.md:356-366
- labels: `_Class__0` ctor, `__1` dtor, `__2` vtable, `__3` type info, `__4` VTT, `__5_offset_Base` construction vtable; `__B` base version; `_Class__opDeleting` | names.md:36-39, 263, 267-270, 558-563
- function label `_name__F` + Itanium type codes; `__Fv` at global scope with no parameters; unoverloaded member has no parameters | names.md:137-150
- register entry suffixes: 65C64 `a`, `b`, `y`; W65C816 `a`, `x`, `y`; `s` for a pushed one before a register one | names.md:593-599
- thunks `__t`n (this back), `__u`n (this on), `__CV`n (covariant), `__vcall_offset_slot` | names.md:578-582
- vtable words 4 bytes, tables aligned to 4; from vtable pointer p: p-8 offset to top, p-4 type info, p-12-4i virtual base i | objects.md:11-12, 49-54
- type info: name at 0, kind word at 4, entries at 8; kinds 1-8; pointer const bit 8, volatile bit 9 | objects.md:289-310
- static local guard: 1 byte on 65C64, 6 bytes on W65C816 unless `thread_local`; states 0, 1, 2 (3 waiting) | objects.md:473-474, 485, 512
- `new T[n]` count: 4 byte unsigned word before the first element, on both | objects.md:538-542
- `R_DynamicCast(object, from, to, place)`, place 4 bytes, -1 when unknown; `R_Pure`, `R_BadCast`, `R_RecursiveInit` written per unit | objects.md:429, 638-643
- `memcpy` copied in place for a constant count 1 to 64 (1 to 8 with `PreferSize`) | extensions.md:109-112
- `__builtin_clz`/`ctz` of 0 give the operand's width; constant expressions on the 65C64 only | extensions.md:63-66, 81-83
- attributes that do anything: `deprecated`, `used`, `noinline`, `weak`; options `KeepUnusedObjects`, `CConversions`, `MultiWordCasts` | extensions.md:248-251, 422, 452
- `__has_builtin`/`__has_attribute`/`__has_feature`/`__has_extension` are always 0 | extensions.md:458-459

E. COVERAGE

Read in full, every line: data.md (1-527), names.md (1-663), objects.md (1-643), extensions.md (1-472).

Not reached when stopped (claims left unchecked against code or tests):
- objects.md: `CCPPBinder::KeepsArrayCount`/`ArrayCountBytes` and the overflow rule (538-563); the full list
  under `CCPPClass::IsUnitClass` (364-370; only the first branches read); the W65C816 guard routines
  `R_GuardAcquire`/`Release`/`Abort` and state 3 (500-514); the virtual call listing (178-188); the W65C816
  `__vcall` description (257-260, code only skimmed); `R_BadCast`/`___ThrowBadTypeid` (386-388); the
  initializer_list rules (610-631); [expr.mptr.oper] p6's last sentence (the print was cut before it).
- names.md: `CCPPClosures::NameLambda` and the `__L` numbering (500-503, the test's labels were checked);
  `CCPPUnitData::StringLabel`'s 32 hex digits (544-549); `_O__opNew__S0_b` (536); the `café` example (59-62);
  `R_DestroyThrown`, `__dbg`, `___Throw` rows (606-613); the register suffixes were compared with calling.md
  only, not the code.
- extensions.md: that `memcpy32` exists; the `N::memcpy` behaviour (119-124); `__restrict`'s results `0x303`
  (281); `__func__`'s type and the refusals (342-348); the `asm` call's assumptions (362-365); the C sources
  table's first four rows against TestCPP816CConversions; tentative definitions (440-443); the "Only for the
  IDE's checks" section (465-472); TestCPPExtensionsAttributes was read only to its start.
- data.md: the `alignas` cases and the Arrays section against their conformance cases; the NaN and float
  statements (99-104) beyond the test's comment; the MSVC and g++ comparisons (340-351, 419-422, 469-474) can't
  be checked here.
- Cross-page comparison was done only where a link was followed (calling.md's suffix table, lexical.md's
  `__has_` table and `_Pragma`, options.md's option names); language.md's summaries of these pages were not
  opened.
