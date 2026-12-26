REVIEW REPORT: overloading.md and templates.md (stopped early on the coordinator's instruction)

OV = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/overloading.md
TP = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference/templates.md
N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt
Cases = /home/andrew/Codaphela/HCP65/Tests/TestCppCompiler65Lib/Conformance/Clauses/

About 150 citations were read against N4140's text (nearly every one in clause 13, and most in clause 14).  Those not
listed below agreed.  No C++17 rule is stated as C++14's.

A. FINDINGS

1. OV:1295-1296 | INCONSISTENCY | verified
   - "An overloaded `&&` or `||` of a class that also converts to `bool` isn't called: the operands are converted and
     the built-in operator done"
   - Contradicts the body, OV:326-331 ("works both operands out ... though the class converts to `bool` too"), the
     case OverLogicalOperators (Cases/Clause13.txt: S has operator&& and operator bool, and the operator function is
     called), and operators.md:158-160.
   - Delete the entry.

2. OV:1297-1298 | INCONSISTENCY | verified
   - "An `operator&` that isn't a member is never called; `&s` is the built-in address"
   - Contradicts OV:341-343 ("calls the `operator&` that takes it, a member or not") and the case OverAddressOperator
     (Cases/Clause13.txt: `int operator&(const S&)` in a namespace, `int operator&(E&)`, all called).
   - Delete the entry.  With 1 and 2 gone the "And it chooses another function here" list is empty: delete its lead-in.

3. OV:657-658 and OV:1283-1284 | INCONSISTENCY | verified
   - "the compiler ... never binds an rvalue reference to a function lvalue ...: `f(g)` with only `f(void (&&)())` is
     refused"; "It refuses ...: `void (&&r)() = g;`, and `f(g)` of an `f(void (&&)())`"
   - Contradicts OV:906-907 ("`int (&&)(int)` binds to a function's name too"), the case OverFunctionReferences
     (`int (&&u)(char) = V;`), the case OverFunctionNameArguments (Cases/Clause13.txt ~1113-1157: `K(W)` with only
     `K(int (&&r)(int))`, `int (&&r)(int) = *pf;`, `N(V)` choosing `N(int (&)(int))` over `N(int (&&)(int))`), and
     CPPUnit.h:98-99 (CPPCR_RvalueToConst: "or a function to T&&, which T& takes better").
   - Delete the bracketed remark at OV:657-658 and the entry at OV:1283-1284.

4. OV:442-444 and OV:1286-1287 | INCONSISTENCY | verified
   - "The compiler doesn't take the `explicit` ones in a direct initialisation: `bool b(s);` with only an
     `explicit operator bool` is refused"
   - conversions.md:45-49, which it links to, says `bool t(e);` is taken, with the case
     ConvExplicitDirectInitialisation (Cases/Clause04.txt: `bool t(e); int i(e); int j{e};`, globals, members,
     `new bool(e)`).
   - Replace OV:442-444 with "A direct initialisation takes the `explicit` ones: `bool b(s);` with only an
     `explicit operator bool` ([Standard Conversions](conversions.md#conversion-sequences))"; delete OV:1286-1287.

5. TP:636 | ERROR | verified
   - "([temp.expl.spec] p20)" for a friend specialisation declared `inline` or with a default argument.
   - N4140's [temp.expl.spec] has 19 paragraphs.  The rule is [temp.friend] p9.
   - "([temp.friend] p9)".

6. TP:1466 | ERROR | verified (that it is wrong); unsure (the right one)
   - "A call to one takes the default arguments of its template ([temp.expl.spec] p21, ...)"
   - No p21 in N4140.  I found no N4140 paragraph saying this; [temp.inst] p3 mentions default arguments of explicit
     specialisations but says something else.  Drop the citation or find the right one.

7. TP:1033 | ERROR | verified
   - "The names the class template gives its parameters end with its declaration ([basic.scope.temp] p1)"
   - p1 is about a template template parameter's own parameters.  The rule is p2 (declarative region) and p3 (scope).
   - "([basic.scope.temp] p2, p3)".

8. TP:372 | ERROR | verified
   - "naming `A<int>` defined it ([temp.inst] p2)"
   - That a class's implicit instantiation defines its unscoped member enumerations is [temp.inst] p1.
   - "([temp.inst] p1)".

9. TP:784 and TP:789 | ERROR | verified
   - "([temp.expl.spec] p4, ...)" for an explicit specialisation not having the template's member types, and for
     declaring as a type what the template declares as a value.
   - p4 is about specialising a member of an implicitly instantiated class.  "its members need not have the same
     names, types, etc." is p5 (which TP:803 cites for the same point).
   - "[temp.expl.spec] p5" in both.

10. TP:1661-1665 | ERROR | verified
   - "the parameter may add `const` or `volatile` to what a pointer or reference refers to, `ByConstPointer(const T*)`
     from a `const int*` giving `int`; a qualification conversion; or ..."
   - [temp.deduct.call] p4's three cases are: (4.1) P a reference, the deduced type more cv-qualified than the
     argument; (4.2) a pointer argument reaching the deduced type by a qualification conversion; (4.3) a derived
     class.  The page's first item runs 4.1 and 4.2 together, and its example differs in nothing (`const T*` from
     `const int*` is an exact deduction).
   - "a reference parameter may refer to a more qualified type than the argument, `ByConstReference(const T&)` from
     an `int` giving `int`; a pointer argument may need a qualification conversion, `ByConstPointer(const T*)` from an
     `int*` giving `int`; or ..." (check the cases named have those calls).

11. OV:798-811 | INCONSISTENCY | verified
   - "Ranks the compiler uses" table has ten rows.
   - ECPPConversionRank (CPPUnit.h:85-101) has eleven: CPPCR_FixedPromotion ("An enum's value to its fixed
     underlying type"), between Qualification and Promotion, is missing; and CPPCR_RvalueToConst is also "a function
     to T&&", which the row doesn't say.
   - Add a row after Qualification: "| Fixed promotion | An enumeration's value to its fixed underlying type |";
     in row 2 add "or a function bound to `T&&`".

12. OV:580-581 | ERROR | likely
   - "from a derived class a derived to base *Conversion*, a rank of its own below the others ([over.best.ics] p6)"
   - p6: "A derived-to-base Conversion has Conversion rank".  It isn't a rank of its own; the page's own table
     (OV:806) puts it in Conversion.  Ranks aren't introduced until the next section either.
   - "a derived to base *Conversion*, which ranks as a Conversion".

13. OV:387-392 and OV:398 | ERROR | verified
   - "`S b = 1` calls `S(long)`, the only converting one" given under [over.match.ctor]; "A class `S` copy initialised
     from an object of another class `T`" under [over.match.copy].
   - [over.match.ctor] covers copy initialisation only from the same or a derived class.  `S b = 1` is
     [over.match.copy] (p1.1: the converting constructors), which applies to any initialiser, not only a class's.
   - Move the `S b = 1` example to the next section; there write "from an expression of another type".

14. TP:1928 against TP:96-97 | INCONSISTENCY | likely
   - Differs: "Two template parameters of one name, `template<class T, class T>` ([temp.local] p6)" is accepted.
     Body: only "a member named as one of the template's parameters is refused", with no case named.
   - The acceptance isn't said in the body.  The code agrees with both (CppParserDeclarations.cpp:1310 skips the
     template's own scope).  The case exists: BasicTemplateParameterRedeclaredRefused (Cases/Clause03.txt:498).
   - Add to TP:97: "`#!case BasicTemplateParameterRedeclaredRefused`.  Two parameters of one name,
     `template<class T, class T>`, are accepted".

15. OV:1288-1291; OV:228-230; OV:817 | INCONSISTENCY | verified (by reading the page)
   - The Differs entry on a deleted defaulted move constructor is nowhere in the body.  Two differences in the body
     aren't in the Differs list: "A base's template with the same parameters as one of the class's own is not hidden
     as the standard says" (OV:228-230) and "`char* p = "x"` is still accepted" (OV:817).
   - Add each where it is missing.

16. TP:1557 | ERROR | likely
   - "are each defined once ([basic.def.odr] p1, [temp.expl.spec] p5)"
   - "an explicit specialization shall be defined at most once in a program" is [temp.spec] p5.
   - "[temp.spec] p5".

17. TP:1175 | ERROR | likely
   - "is the same template ... ([temp.over.link] p4, [dcl.fct.default] p4)"
   - p4 is about expressions in a signature; when two declarations are one template is p6.
   - "[temp.over.link] p6".

18. TP:893-895 | ERROR | likely
   - "A template without a pack is more specialised than one with ... ([temp.deduct.partial] p8, p11, ...)"
   - p8 does it; p11 is about parameters left without a value.  And the sentence is wider than N4140:
     [temp.func.order] p5's example makes `f(T, U...)` against `f(T)` ambiguous for `f(&i)`.  What the compiler does
     there is unchecked.
   - Cite p8 only; narrow the sentence to the case shown (`K(T...)` against `K(T)`), or say what the compiler does
     for `f(T, U...)` against `f(T)`.

19. TP:652-653 against TP:477-479 | INCONSISTENCY | verified
   - "declared ... at namespace scope or as a member of a class template defined outside its class"; later "A member
     class template is partially specialised in its class ... or outside it".
   - "at namespace scope, or in its class for a member template".

20. TP:1890 against options.md:28 | INCONSISTENCY | verified
   - "The compile option [`CCPPCompileOptions::muiInstantiationDepth`] sets another limit"
   - options.md's table says Template depth has no build option and no project setting.  Only the tests set it.
   - Add "which no build option or project setting sets yet".

21. TP:1894-1897 | ERROR | verified
   - Example message: "needed by D<9>, needed by D<8>, ..., needed by D<0>"
   - CPPInstantiator.cpp:214-225 names the nearest eight, then ", ...", then the first.  At a limit of 10 the message
     names D<9> to D<2>, then "...", then D<0>.  The page's "..." reads as part of the message but stands for six
     names as well.
   - Write the message out in full.

22. TP:1257 against TP:1915-1922 | INCONSISTENCY | likely
   - "A virtual member function of an instance whose objects are made is made with the class's vtable"
   - [temp.inst] p11 leaves this unspecified; it is an answer to an open point but isn't in the Left to the
     implementation table.  Add a row.

23. TP:1327 | ERROR | unsure
   - "Its type is the one the declaration gives ([temp.explicit] p3)"
   - The p3 text I read is about the declaration's form and where it appears, not the variable's type.  The sentence
     is also backwards: it means the declaration must give the variable's type.

24. TP:558-569 | ERROR | unsure (unchecked against the code)
   - "These expansions are taken", eight rows.
   - [temp.variadic] p4 also allows a pack expansion in a dynamic exception specification, an attribute list, an
     alignment specifier and a template parameter pack (`template<T... V>`).  The page doesn't say whether these are
     taken or refused, and Not supported doesn't list them.

25. OV:621 | ERROR | likely
   - "Only the literal 0 is a null pointer constant ([conv.ptr] p1)"
   - p1: an integer literal with value zero, or a prvalue of `std::nullptr_t`.
   - "Of integers, only a literal zero is a null pointer constant".

26. TP:1579 | RULE | verified
   - "`CCPPTemplateDefinitions` finds by a key" is a plain span; the class exists (CPPTemplateDefinitions.h:37).
   - [`CCPPTemplateDefinitions`].

27. TP:1909 | RULE | verified
   - "(compiled for both processors and checked, TestCppCompiler65Lib Release x64, 2026-12-22)": a dated note.  The
     timings at TP:1905-1908 (fourfold to fivefold a level, 2.8 GB at nine levels) are unchecked and read like a
     fault that may since have been fixed.

28. TP:1952 | INCONSISTENCY | verified
   - Not supported: "`export` templates, removed from C++ in C++11".  It isn't C++14, so it isn't something
     unsupported; TP:59-60 already says it.  Delete the entry.

29. OV:196 | ERROR | verified (small)
   - "has as candidates the functions its name's lookup finds ([over.call.func] p1)": p1 only names the forms; the
     candidates are p2 and p3.  Cite "p1-p3" and drop the later "(p2)", "(p3)" or keep them.

30. OV:524-532 | ERROR | unsure (small)
   - The list of tie-breakers reads as complete but leaves out [over.match.best] p1.5 (a reference to a function
     bound through a conversion function).

WRITING (worst; both pages)

31. OV:475-500: one paragraph of 26 lines listing about 22 cases as run-on prose.  Make it a list or table (where
    a braced list copy initialises / where it is direct).
32. TP:324-350: one paragraph of 27 lines on member enumerations defined outside, several ideas; TP:346 is one
    150-column line (wrapping, not edited).  Needs a heading of its own ("Member enumerations") and a list.
33. TP:852-870: 19 lines, how declarations are compared, mixing the difference from C++14, the key's spelling rules
    and six cases.
34. TP:769-800: two paragraphs of 18 and 13 lines; "the name is the class template's value but where only a type
    can be, before a declarator's name" (TP:796-797) can't be parsed at first reading.
35. "(tried)" is used about 20 times across both pages (OV:208, 242, 499, 551, 718, 752, 775, 817, 869, 1043, 1234,
    1265, 1291; TP:350, 384, 492, 1948).  It is internal shorthand for "tried by hand, no test": say once what it
    means, or give each a case.
36. OV:1038: "are worked out the right first": "are worked out right to left".
37. TP:532: "one that is going": "an rvalue".
38. OV:163-168: five rules in one paragraph, then a list restating them; "(p5)" and "(p4)" there have lost their
    section.
39. OV:574: a new paragraph's sentence starts straight after a case with no blank line, and "(p10)" follows a
    different section's citation ([over.best.ics] p4 is two sentences back; fine, but [over.ics.ref] p1 ... "(p2)" at
    OV:582-583 switches section silently in the same way).
40. TP:1104: "A base written as an explicit specialisation is, `A<long>`, has its members for the parser": unparsable.
41. TP:1326-1328: see 23.
42. TP:481: "One instance may have its own of a member template": "may have its own definition of".
43. TP:940-942: a line broken after four words (wrapping).
44. OV:19-22 and OV:1240-1256 say the same thing (promotions by processor) at both ends; fine, but the introduction
    says "some enumerations" and the table has no enumeration row.
45. TP:1146: "an error of type" reads as a typo for "a type error".
    About 30 more of the same sorts: paragraphs over eight lines holding lists of cases (the commonest fault, in
    nearly every section of both pages), bare "(p3)" citations whose section is two sentences back, and "it"/"one"
    with a distant referent.

B. PER PAGE

overloading.md: the order is sound and follows clause 13; "What an operator function returns" sits among the
candidate sections where it doesn't belong (it is about value categories; move it under Overloaded operators), and
"Ranks the compiler uses" would serve better before the cases that depend on it.  The rules are stated accurately;
the real damage is the stale end sections: four of the Differs entries are contradicted by the body and the tests.
The habit that hurts most is long paragraphs that are lists of cases.

templates.md: it follows N4140's order, so deduction (the last 300 lines) comes after partial ordering, partial
specialisation matching and alias templates, which all use it; the forward links cover that.  Friends are in two
places (TP:593, TP:1152), and explicit-specialisation material sits under "Members of partial specialisations"
(TP:769-808).  A reader can find a rule by heading, but at 16,000 words it should be split in three: templates and
their kinds (to Variable templates, TP:1-988); names and instantiation (Name resolution to One definition, plus
Limits, TP:989-1585, 1882-1910); deduction (Function template specialisations, TP:1586-1881); with the three end
sections kept on the first.  The writing is accurate but dense: a third of the text is about how the parser copes,
which belongs on a design page.

C. EDITS MADE

None.

D. FACTS

- Template instantiation depth limit 1024 by default, no build option | TP:1887, options.md:28, CPPCompileOptions.h:37
- Depth error names the nearest eight instances and the first | TP:1891-1892
- `int` 2 bytes on the W65C816, 4 on the 65C64; `long` 4 on both | TP:20-21
- `unsigned short`, `wchar_t`, `char16_t` promote to `unsigned int` on the W65C816, `int` on the 65C64 | OV:1248-1249
- `char32_t` calls `f(unsigned long)` on the W65C816, `f(unsigned int)` on the 65C64 | OV:1250
- A call's arguments, and an operator function's operands, are evaluated right to left | OV:1038-1041
- A class rvalue binds to a non-const lvalue reference (as MSVC), ranked below ellipsis | OV:1264-1271
- Built-in operators are considered only when no operator function takes the operands, with a warning | OV:349-352
- A direct initialisation takes an explicit conversion function (the page says not: finding 4) | OV:442, conversions.md:45
- `char* p = "x"` is accepted | OV:817
- Function template instances are made at the end of the unit | TP:1179-1182
- `export` is refused | TP:59-60
- An explicit specialisation in a class is refused (C++14's rule) | TP:1446-1452
- `extern template`: the unit writes only inline, constexpr and in-class functions of the instance | TP:1365-1366
- Labels `_SBox__T_i__Get`, `_Twice__T_i__Fi` for instances | TP:1372
- An explicitly instantiated variable is defined in a COMDAT section | TP:1326-1327
- Template template argument matching is C++14's (no C++17 relaxation) | TP:272-274
- A zero or negative array bound in a parameter's type is a hard error, not a substitution failure | TP:1805
- Literal operators accepted as members, `extern "C"`, with default arguments | OV:1230-1234

E. COVERAGE

Both pages were read in full: overloading.md lines 1-1304, templates.md lines 1-1958.
Not finished:
- A script checking that every `#!case` name exists and is in its section's tests comment was cut off.  Its first run
  listed about 70 names not found among Cases/*.txt (AmbiguousCall, Operators, PackBases, Sfinae, ...); one,
  AmbiguousCall, I found in TestCppCompiler65Lib/TestCPPConformanceCases.h, and the rest are probably there too, but
  that is unconfirmed.
- Links and anchors to other pages were checked only for conversions.md#conversion-sequences,
  operators.md#operands-of-class-type and differential.md#findings (all exist).
- Compiler claims checked against code or cases: the ranks, the depth limit and message, the promotions table, and
  findings 1-4, 14.  The "(tried)" claims, the timings, the clang/g++ comparisons and most "Refused" cases were not.
