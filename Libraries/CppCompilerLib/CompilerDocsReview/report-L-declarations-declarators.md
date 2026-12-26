REPORT L: declarations.md and declarators.md (C++14 clauses 7 and 8)

Pages:
  DCL  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/declarations.md
  DTOR = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/declarators.md
  IDX  = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/index.md
N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt.  Cases = /home/andrew/Codaphela/HCP65/Tests/TestCppCompiler65Lib/Conformance/Clauses/*.txt
and .../TestCppCompiler65Lib/TestCPPConformanceCases.h.  Stopped early on the coordinator's instruction: see E.

A. FINDINGS

1. DCL:1245 | INCONSISTENCY (ERROR) | verified
   - "It accepts many declarations C++14 refuses ... enumerations with values no type holds or a type that isn't an integer"
   - The body says the opposite at DCL:689-692: values no type holds "are refused" (`#!case DclEnumNoTypeHoldsRefused`,
     `#!case DclEnumPastLargestRefused`).  Both cases are REFUSED (Clause07w.txt:138, :142), and the code reports
     "No integer type holds all the enumeration's values" (CppCompilerLib/CPPEnums.cpp:306-310).
   - Replace with: "enumerations with a type that isn't an integer".

2. DCL:1222, IDX:208 (and data.md:161-162) | INCONSISTENCY | verified
   - "The first of `int`, `unsigned int`, `long`, `unsigned long` and `long long` that holds the values"
   - The body (DCL:665-666) lists six types, ending "`long long` and `unsigned long long`", and DCL:684-688 and the table
     row DCL:677 show `unsigned long long` chosen.  The code agrees with the body (CPPEnums.cpp:311-315, bAnyUnsigned
     gives 8 bytes unsigned; case DclEnumUnsignedLongLong, Clause07w.txt:112).  The code's own comment
     (CPPEnums.cpp:90-91) has the same five-type list.
   - In all three tables/sentences: "... `unsigned long`, `long long` and `unsigned long long` that holds ...".

3. DCL:935 | ERROR | verified
   - "The compiler labels its members `_Unnamed0__` and the name"
   - The label is `__Unnamed0__x` (two leading underscores): names.md:366-368, and TestCPP65IR.cpp:1203
     (`"__Unnamed0__x:"`, `"__Unnamed0__F__Fi:"`).  names.md:371-372 says `_Unnamed0__x` is what a namespace the program
     itself calls `Unnamed0` gives, so the page's form names the wrong thing.
   - "labels its members `__Unnamed0__` and the name".

4. DTOR:318-321, 478, 1107-1109 | ERROR / INCONSISTENCY | verified
   - "a later parameter names it where it isn't evaluated ([dcl.fct] p5, [basic.scope.pdecl] p1): in its type ... and in a
     default argument's `sizeof`"
   - N4140 [dcl.fct.default] p9 refuses this: "parameters of a function shall not be used in a default argument, even if
     they are not evaluated", with the example `int h(int a, int b = sizeof(a)); // error`.  The compiler takes it (case
     BasicParameterInLaterParameterType, Clause03.txt:1474: `int H(const int a, decltype(a)* p = 0, int b = sizeof(a))`),
     which is CWG 2082, the same resolution the page cites for locals.  The page presents it as C++14's rule, the
     "may not use ... another parameter" bullet (DTOR:478) doesn't say the unevaluated use is taken, and the differences
     list (DTOR:1107-1109) names only the local.
   - At 321 add "(C++14's [dcl.fct.default] p9 refuses the last; the compiler follows CWG 2082)"; at 478 add "but where
     it isn't evaluated, `int b = sizeof(a)`, it is taken (CWG 2082)"; at 1108 "a default argument may name a local or
     an earlier parameter where it isn't evaluated".

5. DCL:783-784 | ERROR (citation) | verified
   - "An enumeration defined outside the class or namespace that declared it is that scope's member still ([dcl.enum] p10)."
   - N4140 [dcl.enum] p10 is the integral promotion of unscoped enumerations.  The paragraph on an enum-specifier with
     a nested-name-specifier is [dcl.enum] p4; where enumerators are declared is p11.
   - "([dcl.enum] p4)".

6. DTOR:463-464 | ERROR (citation) | verified
   - "A template's instance's default argument is worked out only where a call takes it ([temp.inst] p12)"
   - N4140 [temp.inst] p12 is about which namespace an implicit instance is placed in.  Default argument instantiation
     is [temp.inst] p13.
   - "([temp.inst] p13)".

7. DTOR:1102 (and 237-238) | ERROR (example) | likely
   - "A pointer or a reference to an array of unknown bound, `int (*p)[] = &a` ([dcl.array] p3, tried)" under "It refuses
     these, which C++14 takes"
   - The type is valid in C++14, but `int (*p)[] = &a` with `a` an `int[N]` is not: C++14 has no conversion from
     `int (*)[N]` to `int (*)[]` (that came with C++20), so C++14 refuses that line too.  Unchecked what the "tried"
     program's `a` was.
   - Give an example C++14 takes: "`extern int a[]; int (*p)[] = &a;`", or just the declaration `int (*p)[];`.

8. DCL:1179 | ERROR | verified (N4140 grammar)
   - "The compiler takes them where C++14 has them: ... on a base class and on an enumeration and its enumerators"
   - C++14 has no attributes on enumerators: [dcl.enum] p1's grammar is `enumerator: identifier` (they are C++17's).
     Unchecked what TestCppParserBaseAndEnumAttributes parses.
   - "... on a base class and on an enumeration; and on enumerators, which is C++17's".

9. DTOR:791-792 | ERROR (wording says the opposite) | verified against the case
   - "a string with more characters than the array, its zero not counted: `char a[3] = \"abc\"`"
   - "abc" has three characters without its zero and the array three elements, so by these words it fits.  It is
     refused because the zero is counted ([dcl.init.string] p2; case DclCharacterArrayTooLongRefused, Clause08.txt:596).
   - "a string with more characters than the array, its zero counted: `char a[3] = \"abc\"`".

10. DCL:667-668 | ERROR (rule restated loosely) | verified
   - "([dcl.enum] p7 leaves the choice to the implementation, but no larger than `int` where `int` will do)"
   - p7: "shall not be larger than int unless the value of an enumerator cannot fit in an int or unsigned int".
   - "but no larger than `int` where `int` or `unsigned int` will do".

11. DTOR:920-922 against DTOR:961-962 | INCONSISTENCY | verified against the case
   - Item 2: "An empty list for a class with a default constructor value initialises it ...; for a class without one it is
     refused (`#!case DclListEmptyNoDefaultRefused`)"; later: "a class without a default constructor gets its
     initializer-list constructor with an empty list, `V d{}`".
   - The case's class has only `C(int)` (Clause08.txt:763).  Item 2's second half is too wide.
   - "for a class with neither a default constructor nor an initializer-list constructor it is refused".

12. DTOR:1032-1033 | ERROR (wording) | verified in code
   - "A floating point constant is never narrowing: `float f{ 1e300 }` ... and `float f{ 16777217 }`"
   - 16777217 is an integer constant.  What the code does is: a constant converted to a floating type never narrows
     (CPP65TypeChecker.cpp, `Narrows`: `if (psTo->IsFloat()) return !bConstant;` and the float branch's `!bConstant`).
   - "A constant converted to a floating type is never narrowing: ...".  Likewise DTOR:1093 "and of floating point
     constants" -> "and of constants converted to a floating type".
   - Related, DTOR:992-995: the two rules are given as "unless the value is a constant"; C++14's are "a constant in the
     type's range" and "a constant the type holds exactly" ([dcl.init.list] p7.2, p7.3).  As written the rule and the
     later "short of C++14's rule" bullet don't disagree visibly.  Add "that the type holds" to each.

13. DTOR:966-967, 1107 against DCL:535-538 | INCONSISTENCY | verified
   - DTOR: "`auto x{5}` is an `int` ..., as N3922 later made C++14"; "It follows later resolutions of C++14".  DCL: "the
     compiler takes the rule C++17 has (N3922), as g++ and MSVC do in their C++14 modes".
   - N3922 is C++17's rule; it didn't change C++14.  Use DCL's words on DTOR: "as C++17 has it (N3922)".

14. DCL:1214-1227 against IDX:112 | INCONSISTENCY | verified
   - IDX has a clause 7 entry the page's table lacks: "An attribute with a namespace | [dcl.attr.grammar] | A `gnu::` one is
     the attribute without it; any other namespace's is ignored" (N4140 [dcl.attr.grammar] p3, implementation-defined).
   - Add the row "[dcl.attr.grammar] p3 | An attribute with a namespace | ..." and say it in the Attributes section.

15. DCL:1226; DTOR:1081, 1094, 1097-1098 | INCONSISTENCY (entries not in the body) | verified by reading
   - DCL:1226 "[dcl.link] p9 ... their layout is C++'s": the Linkage specifications section says only the label and the
     call, nothing of objects' layout.
   - DTOR:1081: a reference member's 4 bytes is said only in the table (the References section never says it).
   - DTOR:1094 (a class defined in a parameter's type), 1097-1098 (a scoped enumerator as a bound; a pointer to an array
     of an abstract class) are only in the list.  DCL:1231 promises "each said in its section above"; DTOR makes no such
     promise but the brief asks for it.

16. DCL:1249-1250 | INCONSISTENCY | verified by reading
   - "C++17's nested namespace definitions and its other declarations, but for `inline` variables"
   - The body refuses one of C++17's two inline variables (DCL:213-215, a static data member declared `inline`) and takes
     C++17's `[[nodiscard]]`, `[[maybe_unused]]`, `[[fallthrough]]` (DCL:1194).
   - "... but for `inline` variables at namespace scope and C++17's attributes".

17. DTOR:1113-1114, 221-222, 381 | ORDER / RULE | verified (N4140)
   - "Not supported: An array initialised from another array ... is refused as something the compiler doesn't support
     yet; C++14 refuses it too"; "A conversion function outside a class is refused as something the compiler doesn't
     support."
   - Neither is a missing feature: C++14 refuses both ([dcl.init] p17.5; conversion functions are members).  Only the
     message is misleading.  "yet" is undated status.  Take the array item out of "Not supported" and say at 381
     "..., as C++14 refuses it".  The sentence at 381 also dangles at the end of a section it doesn't belong to.

18. DTOR:355-381 | ORDER | n/a
   - Section "What a function's declaration is checked for" is an inventory of one test function
     (TestCPP65GeneratorFunctionDeclarations), half of it other clauses' rules.  Every clause 8 item is already said in
     its own section.  Fold the citations into those sections and drop the section, or cut it to one sentence.

19. DCL:640 before 658-663; 662-663 against 694-695 | ORDER | n/a
   - "fixed underlying type" is used in Enumerators before Underlying type defines it: put Underlying type first.
   - "The type written must be an integer type" (662) and "A fixed type that isn't an integer type, `enum E : float`, is
     accepted and taken as `int`, which C++14 refuses" (694-695, a stray paragraph with a broken wrap) are at opposite
     ends of the section; the second belongs straight after the first.

20. DCL:250-251 | ERROR (rule too wide) | verified
   - "In one scope a `typedef` may be declared again for the type it already names ([dcl.typedef] p3, p6)"
   - p3 is "In a given non-class scope"; in a class only a class-name may be so redeclared (p4).
   - "In a scope that isn't a class ...".

21. DTOR:809-810 | ERROR (rule loses its direction) | verified
   - "Types are *reference-related* when they are the same, or one is a base of the other"
   - [dcl.init.ref] p4: T1 is reference-related to T2 if the same or T1 is a base of T2.
   - "or the reference's type is a base of the other".

22. DCL:519-521, 609-611, 833-834 | ERROR (citations, minor) | verified
   - 519: the list (condition, static member, `new auto`) is [dcl.spec.auto] p4 and p5; only p4 is cited.
   - 609-610: "`enum Q` declares no enumeration ([dcl.type.elab] p2)": the rule is [basic.lookup.elab] p2.
   - 611: "only by `enum Q : int;` or `enum class Q;` ([dcl.enum] p2)": opaque declarations are p3 (p2 has only the
     enum-base rule).
   - 834: "What is declared inside is a member of it ([namespace.def] p2, p3)": that is [namespace.memdef] p3; p2, p3
     belong on the sentence before.
   - 1199-1203: `[[deprecated("a", "b")]]` is [dcl.attr.deprecated] p1, not among the three cited.

23. DCL:203-204 | ERROR (overstated) | verified against optimiser.md "Inlining"
   - "decides it by the function's size alone"
   - The inliner also weighs where the call is (a loop, a hot call), constant arguments, `noinline`/`weak`.
   - "decides it by size, not by the specifier".

24. DTOR:566 | ERROR (overstated) | likely
   - "Defaulted functions don't throw: `noexcept(D())` and `noexcept(D(a))` are true."
   - A defaulted function has the exception specification the implicit one would ([dcl.fct.def.default] p2); it throws
     if a member's does.  "These defaulted functions don't throw".

25. site-wide, DTOR:947, 1027, 1094, 1098, 1102 | WRITING (shorthand) | verified
   - "(tried)" is never explained (IDX "What the tests cover" says only "A rule no test shows is written as the compiler
     does it").  47 uses over 8 reference pages.  Explain it once in IDX.

WRITING (worst; about 25 more of the same sorts on the two pages)

26. DCL:69-85 (17 lines), 262-274 (13), 783-796 (14), 798-810 (13), 874-890 (17); DTOR:100-111, 726-737 (12 each):
    lists of cases written as one run-on paragraph, several ideas each.  Make each a list.
27. DCL:262: "The bounds of the arrays it names are worked out where it is declared": "it" (a typedef) has no referent
    in the paragraph.
28. DCL:790-792, 885: a rule stated as a fact but cited with Refused cases: "The definition names an enumeration that
    scope declared `...NotDeclaredRefused`", "It is declared again as what it is".  Both want "must".
29. DCL:1021-1036: "A base that is an instance is asked as the instance it is"; "a name that only the class template of
    its explicit specialisation has is refused"; "A base's member class template is the class's too ..., named in the
    class ... or through another that uses it from there ..., of a private base ... (whose member can't be named without
    the declaration ...)".  Can't be parsed without the cases open.
30. DCL:505-506: "needs an object, which there is none of but in a trailing return type".
31. DCL:684-688: "An enumerator only `unsigned long long` holds makes the enumeration one ... So does the enumerator after
    the largest `long long`": the referent of "So does" is four clauses back.
32. DCL:705-706, 804: "another than `int` and than every other enumeration", "is another than one with a type": say
    "different from".
33. DCL:617-618: "[`CCPPParser::ParseEnumSpecifier`] says so where the name is read": says what?
34. DCL:198-200: "`#!case InlineStringLiteral` ... have them in one unit": unclear.
35. DCL:935-937: "labels its members ..., local to the unit's object, and so are its classes' vtables": broken parallel.
36. DCL:369-375: "It may not have" follows "body", but the list has `virtual` on the function and its parameter types.
37. DCL:560: "two `return 1L;`s": the case has `return 1L;` and `return 2L;` (TestCPPConformanceCases.h:999).
38. DTOR, throughout (637-639, 659-669, 704-718, 748-755, 815-828, 858-871): examples use the cases' own names
    (`P`, `C`, `M`, `Outer`, `FromInt`, `Wrapper`, `WithStatic`, `Nested`, `Deep`, `OutOfClass`, `TakeI`, `cw`) without
    saying what they are: "fills `p`, `c` and both of `q`" means nothing without the case's source.
39. DTOR:87-94: "What may be parameters is a function's all the same"; "What is wrong in the brackets is an error of the
    initialiser's".
40. DTOR:106-108: "So it is before `.` and `[` ..., `==` and `?` ..., and a comma": what is?
41. DTOR:151-153: "A reference with no initialiser ... It may be left out only for": "It" is the initialiser, the subject
    was the reference.
42. DTOR:425-441: "It is refused where it is written": referent a paragraph back; the bullet "no constructor takes ..., or
    only a private one ... or an explicit one, for a parameter ... or a reference ..., as the parameter is copy
    initialised ...; a call that takes it is refused too ..., a template's" is five ideas in one.
43. DTOR:485: "These two rules hold": which two is two paragraphs and 70 lines back.
44. DTOR:572-573: "So `OutOfClass` with a constructor defaulted outside leaves `v` to its default member initialiser":
    doesn't say what it shows (that value initialisation doesn't zero it first).
45. DTOR:930-942: items 5 and 6 of the list: "A list of one value whose type a reference can bind to, or for a type that
    isn't a class"; "A class's is made as an object of it is: an aggregate's ..., a local's, an rvalue reference's and an
    empty list's".
46. DTOR:1105-1109: "And it does these differently:" heads a list of one.
47. DTOR:955, 962 | RULE | "initializer-list constructor" in prose (the page writes "initialise" elsewhere); N4140's
    term, so perhaps deliberate.
48. DTOR:146 (130 columns), DCL:800 (113), DCL:667-669 and 694-695 (short broken lines): wrapping.

B. PER PAGE

declarations.md: the order follows clause 7 and is sound, but for Enumerators before Underlying type (finding 19) and
the stray paragraph at 694.  The rules and citations are nearly all right (about 95 checked on this page, 5 wrong or
loose).  What hurts the writing most is the case list as prose: a sentence broken by five to fifteen `#!case` names, so
that "so is", "it" and "one" lose their referents; the closing summary has gone stale against the body in two places.

declarators.md: order sound; the test-inventory section (355-381) and "Not supported" are the weak parts.  Citations:
about 75 checked, 2 wrong.  Its worst habit is quoting the cases' identifiers as if the reader had the source, with the
same run-on case lists in Default arguments and List initialisation.

C. EDITS MADE

None.

D. FACTS

- `int` 16 bits on the W65C816, 32 on the 65C64 | DCL:470, DTOR:17
- `char` is signed; `long double` is `double` | DCL:471
- `sizeof(long)` is 4 on both | DCL:66
- A pointer is 4 bytes on both; a reference member is 4 bytes | DTOR:131, 1081
- `size_t` is `unsigned int`, 16 bits on the W65C816 | DTOR:246
- W65C816 frame at most 48KB (`IR816_MAX_FRAME_BYTES` 0xC000); `char a[50000]` local refused | DTOR:252
- `sizeof` of 65536 bytes or more is given modulo 65536 on the W65C816 | DTOR:251
- Unscoped enum's underlying type: first of int, unsigned int, long, unsigned long, long long, unsigned long long | DCL:665
- `enum { A = 0x7FFF, B }` is `unsigned int` (2) on the W65C816, `int` (4) on the 65C64 | DCL:674
- A scoped enumeration with no type is `int` | DCL:661
- `struct alignas(8) S { char c; }` has alignment 8 and size 8 on both | DCL:1210
- static_assert's error is "The static_assert failed", without the message | DCL:90
- Narrowing error: "The conversion could lose some of the value, which an initialiser in braces may not" | DTOR:1009
- `mbWarnNarrowing` is off by default | DTOR:1035
- Any linkage string but "C++" is C linkage (code: any string not containing `C++`, CPPUnit.cpp:1031) | DCL:1161
- C linkage label is `_` and the name; calls are as C++'s | DCL:1147-1150
- Unnamed namespace members' labels `__Unnamed0__name` (page says `_Unnamed0__`) | DCL:935
- Inline function's static local label `_Counter__Fv__S0_s` | DCL:187
- `asm` in a function body only; refused at namespace scope | DCL:1115-1119
- Attributes acted on: `deprecated` (warning), `used`, `noinline`, `weak`; `noreturn`, `carries_dependency` do nothing | DCL:1190-1197
- Default arguments are worked out the last first, before the arguments given | DTOR:1083
- 65C64 runs one thread; W65C816 threads each have their own `thread_local` copies | DCL:145-149

E. COVERAGE

Read in full, every line: declarations.md (1-1250), declarators.md (1-1116), and index.md (1-230) for the table.
Checked: all N4140 citations in clauses 7 and 8 that the two pages make (about 170, against the text); every link and
anchor on both pages (all resolve); tables, code spans, doubled words and spelling by script (clean); the enum
underlying type, narrowing, linkage string, static_assert, frame limit and warning option against the code; about 25
cases against the page's words.
Not reached: the remaining cases' sources (most hand-written ones, and the default argument, using-declaration and
reference cases); `enum E : unsigned char { X = 255, Y }` giving `Y` 0; the "accepted, which C++14 refuses" lists
(not tried against the compiler: no builds allowed); TestCppParserBaseAndEnumAttributes; DclDefaultedAndDeleted; the
`[[carries_dependency]]` claim against Libc65's `<atomic>`; data.md's and extensions.md's restated facts beyond the
sections quoted above.
