REPORT J: conversions.md, expressions.md, operators.md (stopped early on instruction; see E for what was and wasn't checked)

Pages (all under /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/):
conversions.md, expressions.md, operators.md.  N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt.

A. FINDINGS

1. expressions.md:862 (also 641-642) | ERROR | verified
   - "[expr.call] p4 | A parameter destroyed at the function's end or the full expression's | By the class (a)"
   - N4140 does not leave this open.  [expr.call] p4: "The lifetime of a parameter ends when the function in which it
     is defined returns."  (The implementation-defined choice came later, with CWG 1880 in C++17.)
   - Take the row out of "Left to the implementation"; where the compiler destroys a parameter at the end of the full
     expression, list it under "Where the compiler differs" instead, and say so at 641-642.

2. expressions.md:870-871 | ERROR | verified
   - "whether it is trivially copyable, standard-layout or a literal type follow from its members' layout"
   - [expr.prim.lambda] p3 lists size/alignment, trivially copyable, standard-layout and "a POD class"; the same
     paragraph says the closure type is never a literal type.
   - "... trivially copyable, standard-layout or a POD class ...".

3. Wrong paragraph numbers in expressions.md (each checked against N4140's text) | ERROR | verified
   - :39  "([expr] p6)" for the list of xvalues: that is the note in [expr] p7 (p6 is the cv-qualified prvalue
     adjustment).  -> "[expr] p7".
   - :314 "[dcl.spec.auto] p6": p6 is "A program that uses auto ... in a context not explicitly allowed ... is
     ill-formed".  Deduction from a return is p7, several returns p9.  -> "[dcl.spec.auto] p7, p9".
   - :354 "([expr.prim.lambda] p8, p10, p12)": the rule that an odr-used local must be captured is p13 (p12 defines
     implicit capture).  -> "p8, p10, p13".
   - :405 "([expr.prim.lambda] p18)" for decltype((x)): that is p19.  -> "p19".
   - :442 "([expr.prim.lambda] p16)" for nested lambdas: p16 is capture by reference; nested is p17.  -> "p17".
   - :513 "([expr.prim.lambda] p13)" for a lambda in a default argument: that is p14.  -> "p14".
   - :865 "[expr.prim.lambda] p15 | Whether a capture by reference is a member": that is p16 ("It is unspecified
     whether additional unnamed non-static data members are declared ... captured by reference").  -> "p16".
   - :253 "([expr.prim.general] p8)" for the category of a qualified name: p8 is the unqualified identifier; class
     members are p9, namespace members p10.  -> "p9, p10".
   - :429 "([expr.prim.lambda] p9, p18)" for capturing this by name or by default (likely): naming it is p10, the
     default capture p12; p18 fits the next sentence.  -> "p10, p12, p18".
   - :378 "needn't capture what it doesn't odr-use ([expr.prim.lambda] p12)" (likely): p13 states it; p12 only
     defines implicit capture.  -> "p12, p13".
   - :810 "([expr.ref] p5)" sits on "A member found in a base class is the member of the object's base subobject";
     p5 is the ambiguity rule the next paragraph (812-816) states.  Move the citation to "Then the access is
     ambiguous and refused".

4. conversions.md:52-54 | ERROR | likely (N4140 verified; compiler unchecked)
   - "converts when the class has exactly one conversion function to an integer or unscoped enumeration type"
   - [conv] p5: the functions are searched for those returning a T the context allows and "There shall be exactly
     one such T" (two functions to the same type are allowed); [stmt.switch] p2 allows conversion "to an integral or
     enumeration type", scoped ones included.
   - "converts when its conversion functions that aren't explicit give exactly one integer or enumeration type", or,
     if the compiler really requires one function / unscoped only, say that it differs.

5. conversions.md:289-292 against 317-319 | INCONSISTENCY | unchecked against the code
   - "In a constant expression it is then refused: constexpr long x = (long)1e30;" and later "A conversion the
     compiler works out as an integral constant (an enumerator's value, an array's bound) ... makes X 0 ... and
     isn't refused."  An enumerator's value is a constant expression, so the two disagree as written.
   - Say at 289 "In a constexpr variable's initialiser it is refused ...", and at 317 that the enumerator and array
     bound cases are where the compiler differs (it should refuse them).

6. expressions.md:141 against 144-145 | INCONSISTENCY | unchecked (TestCPPExprEvaluationOrder not opened)
   - "a = b ... built in or a class's | b, then a" but "x.f(a) ... | x or p, then the arguments" and a non-member
     operator "b, then a: it is a call".  A class's a = b is a.operator=(b), which by row 144 would be a then b.
     The table doesn't say which holds for a member operator (a + b with a member operator+ is not in the table
     either).  Needs the test read and one row added for member operator functions.

7. conversions.md:17 | INCONSISTENCY | verified
   - "N4140 leaves two things in this clause to the implementation"
   - index.md:166 lists a further clause 4 entry, "[conv.rank]: the rank of an extended signed integer type"
     (answer: there are none), and [conv.lval] p2 (2.5) makes reading an invalid pointer value
     implementation-defined.  -> "N4140 leaves these to the implementation in this clause" and add the rank entry.

8. expressions.md:57-58 against conversions.md:158-173 | INCONSISTENCY | verified
   - "types narrower than int, bool and unscoped enumerations become int, or unsigned int where int can't hold
     every value"
   - conversions.md has enumerations, wchar_t, char32_t and bit-fields going on to long, unsigned long, long long
     (its table, 185-191); and "narrower than int" is wrong for short on the W65C816 (same width, lower rank).
   - "types of lower rank than int ... become int or unsigned int; an enumeration or char32_t the first type that
     holds it ([Integral promotions](conversions.md#integral-promotions))".

9. expressions.md:853-868, end sections against the body | INCONSISTENCY | verified by reading
   - Rows 865 ("capture by reference is a member ... Yes, 4 bytes") and 866 ("order of the closure's members: the
     order captured") are said nowhere in the page's body (Captures, 325-411), only here.
   - "Where the compiler differs" (874-886) leaves out what the body or the sister pages give as differences:
     parameter destruction (finding 1).  It is otherwise in step with the body (namespace-scope default capture
     365-367, constexpr double 394-395, objects to "..." 712-713) and with index.md:163.

10. Structure across the three pages | ORDER | verified by reading
   - Only expressions.md ends with "Left to the implementation" and "Where the compiler differs".  conversions.md
     and operators.md put the implementation-defined list in the introduction (conversions.md:17-22,
     operators.md:28-34) and scatter the differences: conversions.md:110-112 (string literal to char*), 317-319;
     operators.md:140-151 (built-in candidates), 405-407 (noexcept of a constant call), 455-463 ("Three things
     differ"), 738-740 (?: beside throw is always a prvalue).  A reader looking for differences has no one place.
     Give both pages the same two closing sections.

11. operators.md:29-30 | ERROR (citation) | verified
   - "each type's alignment ([expr.alignof])": [expr.alignof] p1-p3 say nothing implementation-defined; the entry
     is [basic.align], as index.md:106 has it.  -> "([basic.align])".

12. operators.md:789-803 | INCONSISTENCY | verified against [expr.cond] p4-p6
   - The list is introduced by "Otherwise the result is a prvalue ... and then", but its last item gives
     `c ? "ab" : "cd"` as "a const char (&)[3]" (an lvalue, the p4 case of "lvalues of one type") and
     `c ? D() : d` (the p3 class case).  Move the first to "lvalues of one type" and the second to "Class operands".
   - "Otherwise" at 789 follows "Class operands", but its antecedent is the lvalue case two sections up; N4140's
     order is p3 class operands, p4 glvalues of one type, p5-p6.  Either follow that order or start 789 with "When
     neither of the above holds".

13. expressions.md:133 | ERROR (term) | verified
   - "between two sequence points": C++14 has no sequence points; [intro.execution] p15 says "unsequenced".
   - "one whose two changes of a scalar, or a change and a read of it, are unsequenced has undefined behaviour".

14. expressions.md:110-112 | INCONSISTENCY | verified by reading
   - "Signed +, -, *, unary - and << wrap ...: ... and INT_MIN / -1 is INT_MIN": "/" is not in the list the examples
     illustrate.  Add "/" (of the least value by -1) to the list, as operators.md:515-517 says.

15. conversions.md:203 | ERROR (overstatement) | likely
   - "A promotion is a better conversion than any other in overload resolution": an exact match ranks above a
     promotion.  -> "than any conversion but an exact match".

16. conversions.md:158-160 | ERROR (citation) | verified
   - bool is listed among the types "[conv.prom] p1" promotes; p1 excludes bool ("other than bool, char16_t,
     char32_t, or wchar_t"), p6 is bool's.  Move bool to its own clause: "bool promotes to int, 0 or 1
     ([conv.prom] p6)".

17. conversions.md:507-508 against the table 510-520 | INCONSISTENCY | verified
   - "Step 5 above is where the processors differ", yet the row "int + unsigned short" differs through step 2 (the
     promotion).  -> "Steps 2 and 5 are where the processors differ".

18. operators.md:503 | unsure | unchecked (TestCPPDivisionByZero not opened)
   - Column head "W65C816, 8 and 16 bits": operands are promoted to a 16 bit int before a divide, so "8 bits" needs
     checking or dropping.  Also unchecked: 511 ("7L / 0 is 0xFFFF", "100000L % 0 is 160") and the shift table
     598-603.

19. expressions.md:434 | unsure | N4140 read, compiler unchecked
   - "A lambda in a non-static data member's initialiser may capture this": [expr.prim.lambda] p9 forbids a
     simple-capture or capture-default on a lambda not in block scope, so by N4140's letter this is a difference
     (g++ takes it too).  If so it belongs in "Where the compiler differs" beside the namespace-scope default capture.

20. conversions.md:180-191 | INCONSISTENCY (presentation) | verified
   - Bold marks the differing W65C816 cells in rows 183-185 but not in rows 186-191, which differ as much.

WRITING (worst first; none edited)

21. conversions.md:45-47 "So may `T x{e}`, a global's and a static local's, a member's initialiser in a
    constructor, `m(e)` or `m{e}`, and `new T(e)`": can't be parsed; make it a list ("the direct initialiser of a
    global, of a static local, ...").
22. operators.md:852-853 "An xvalue is no left operand either ... Refused are, on the left of = or a compound
    assignment, and not of a class:": "either" has no antecedent (prvalues come later, in the table at 872), and the
    second sentence is tangled.  Move the "Refused too" table before it.
23. operators.md:199-201 "and so is `&m` in a member function, which is `&this->m`, an int*, not an int S::*":
    reads as if `&m` itself were refused; what is refused is initialising an `int S::*` from it.
24. expressions.md:361 "A local the body uses for more than its value ...: `[] { return a; }`": the example uses
    only its value.  Say "A local that isn't a constant, used with no capture that takes it".
25. expressions.md:134-135 "What the compiler does, on both processors, which TestCPPExprEvaluationOrder records
    (but for the braced lists):" is not a sentence; 161-162 then repeats two rows of the table.
26. conversions.md:63-64 "The value of a type that isn't a class is the type without const and volatile": a value
    isn't a type.  "The value's type, where it isn't a class, loses const and volatile".
27. expressions.md:90-95 and 92-93 "A temporary it makes is made and destroyed"; conversions.md:104 "It is a
    condition, a void* and an argument for ..." (it "serves as"); both need a verb that says what happens.
28. expressions.md:63 "can be compared with <, == and ?: of their own type": ?: doesn't compare.
29. operators.md:28-30 "([expr.sizeof] p1, [`size_t`] [expr.sizeof] p6)": two things run together; write
    "the type of sizeof's result, size_t ([expr.sizeof] p6)".
30. conversions.md:471-472 "gives true, a float or a double, a constant or a value read at run time": add "whether".
31. operators.md:313-316 the sizeof bullet ("and so is sizeof(s.m), of a member type sizeof(S::T), of a call ...")
    is a run-on; make it a list.
32. conversions.md:92-93: the sentence ends in a colon that introduces a list about something else.
33. operators.md:115 "The compiler looks for one as [`CCPPBinder::BindOperator`] does": the compiler is that
    function; "([`CCPPBinder::BindOperator`])".
34. conversions.md:143 "(and `&cpp` to ...)": `cpp` is never declared.
35. operators.md:750 "`int& ref = n ? a : b;` binds to `b`": only for n of 0, which isn't said.
36. operators.md:590 "-8 >> 10 and -1L >> 5 stay -1": only the second "stays".
37. operators.md:901-902 "`arr[(0, 2)]` indexes by 2" under "the comma operator only in brackets": a subscript is
    not such a context in C++14; the example misleads.
38. "brackets" is used for parentheses in operators.md (199, 301, 431, 901) while expressions.md says
    "parentheses" throughout and uses "brackets" for [ ] (283).  One thing under two names; use "parentheses".
39. operators.md:742 heading "lvalues of one type" is the only heading starting lower case that isn't a keyword.
40. expressions.md:746-747 "A constructor's arguments, in parentheses are worked out the last first": stray comma
    (drop it).  Not edited, as I was stopped before the editing pass.
41. Status words a reader can't use: "(tried)" operators.md:335, 403, 407, 738; "(tried, no case)" 455; "The first
    four rows were tried on both processors" 95.  Say "no test shows this" or add the case.
42. expressions.md:458 "A generic lambda with a pack of its own (below)": generic lambdas are used before their
    section (462); swap "Parameter packs" and "Generic lambdas".
43. Long lines breaking the 100 column wrap: conversions.md:318; odd short break conversions.md:476.
About 15 more of the same sorts across the three pages: overlong paragraphs that are lists in prose
(conversions.md:357-364, expressions.md:596-604, operators.md:270-277, 823-843), and "which"/"it" with a distant
referent.

B. PER PAGE

conversions.md: order is sound (clause 4's own order, the rank section last where N4140 has it); the introduction
carries the implementation-defined list a closing section should hold.  Writing is good on rules and tables; its
habit that hurts is packing a case list into one sentence with possessives standing for nouns ("a global's and a
static local's").

expressions.md: order is sound and follows clause 5; move "Generic lambdas" before "Parameter packs".  The closing
sections are the right idea but hold the page's worst errors (finding 1, 2, the p15/p16 row), and the lambda
section's paragraph numbers are off by one in six places, as if numbered from another draft.

operators.md: order is sound up to the conditional operator, whose subsections are out of N4140's order with a
dangling "Otherwise" (finding 12), and the assignment section puts xvalues before the plain refusals.  It has no
closing sections though it states more differences from C++14 than the other two.  Writing is dense but accurate;
the habit that hurts is "(tried)" and bare case lists run into prose.

C. EDITS MADE

None.

D. FACTS

- int 16 bits W65C816, 32 bits 65C64; short 16, long 32 on both | conversions.md:12-13, operators.md:23-24
- long long, double, long double 8 bytes; float 4; bool 1; wchar_t, char16_t 2; char32_t 4; pointers 4 | operators.md:330-332
- size_t is unsigned int (16 bits on the W65C816); sizeof(char[70000]) is 4464 there | operators.md:332-335
- ptrdiff_t is long on the W65C816, int on the 65C64 | operators.md:558-560
- alignof 1 for every type on the W65C816; the type's size up to 4 on the 65C64 | operators.md:354-357
- unsigned short, wchar_t, char16_t promote to unsigned int on the W65C816, int on the 65C64; char32_t to unsigned long / unsigned int | conversions.md:183-185
- wchar_t and char16_t rank with unsigned short; char32_t with unsigned long (W65C816) / unsigned int (65C64) | conversions.md:487-489
- long + unsigned int is long on the W65C816, unsigned long on the 65C64 | conversions.md:514, expressions.md:77
- Signed conversion that doesn't fit keeps the low bits: (signed char)200 is -56 | conversions.md:235-236
- Floating conversions round to nearest, ties to even | conversions.md:20-21, 272
- Float to integer out of range gives 0x80000000 / 0x8000000000000000 (0 or low 16 bits for a W65C816 int) | conversions.md:296-314
- >> of a negative value is arithmetic: -8 >> 1 is -4 | operators.md:589-590
- Signed overflow wraps; INT_MIN / -1 is INT_MIN | expressions.md:110-112, operators.md:515-517
- x / 0 at run time: all ones unsigned, -1 or 1 signed, x % 0 is x (65C64 and W65C816 16 bit) | operators.md:503-507
- Arguments are worked out last first; built-in binary operands left first; assignment right first | expressions.md:139-146
- Libc65's NULL is 0L; null pointer is all zero bits | conversions.md:363-364
- A data member pointer holds the offset plus 1; null is 0; 4 bytes | conversions.md:438-439, operators.md:436-437, 465-466
- Every class object is refused as a "..." argument | expressions.md:713
- Closure of one int is 2 / 4 bytes, an empty one 1 byte; a reference capture is 4 bytes | expressions.md:296-298, 865
- Option name MultiWordCasts | expressions.md:745

E. COVERAGE

Read in full, every line: conversions.md (1-526), expressions.md (1-886), operators.md (1-902), and index.md
(1-230) for its implementation-defined table.

Checked:
- N4140: every citation on the three pages was pulled from n4140.txt with its paragraph's text (about 230) and
  compared; all are right but those in findings 1-4, 11, 16.  In particular [expr.ref] p4, [expr.sub] p1,
  [expr.mptr.oper] p6, [expr.cond] p2, [expr.rel] p2 and [expr.add] p8 say what the pages say.
- Arithmetic: every example value and table on the three pages worked by hand for both processors; no wrong
  value found.
- Links: every link and anchor on the three pages resolves.
- Index.md rows for [conv.double], [conv.fpint], [conv.integral], [expr.shift], [expr.call], [expr.sizeof],
  [expr.add]/ptrdiff_t, size_t and alignment agree with the pages (but for findings 7 and 11).
- Tests opened and found to agree: TestCPPConvFloatToIntOutOfRange (every row of conversions.md:303-314), and the
  cases ConvRankValues, ConvPromotionUnsignedShortValue, ConvPromotionWidths, ConvIntegralNarrowSigned,
  ConvIntegralUnsigned, ShiftRules, AdditiveArithmetic, UnaryComplement, UnaryPlusMinus, PreIncrementForms,
  CompoundAssignment, AssignmentRules.

Not reached:
- The test functions TestCPPExprEvaluationOrder, TestCPPExprOverflowWraps, TestCPPDivisionByZero,
  TestCPPShiftsTooFar, TestCPPNegateLeast, TestCPPConvFloatRounding, TestCPPConvIntegralByProcessor,
  TestCPP65GeneratorConversions, TestCPPPointerComparisons, TestCPP65GeneratorOperatorTypes (so findings 6 and 18
  and the tables at expressions.md:137-149, operators.md:503-511 and 598-603 are unchecked against the tests).
- Any check against the compiler's code (message texts quoted, the MultiWordCasts option, CCPP65Types::Arithmetic).
- The linked pages' restated facts (data.md, calling.md, objects.md, runtime.md) were not opened.
- No editing pass was made.
