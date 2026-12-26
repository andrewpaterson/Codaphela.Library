REPORT I: lexical.md and basic.md (stopped early on the coordinator's instruction)

Pages (P = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler/reference):
  P/lexical.md, P/basic.md, compared with P/index.md.
N4140 = /home/andrew/Codaphela/build/n4140/n4140.txt.  CCL = CommonLibraries/Libraries/CppCompilerLib.

State of the checking when stopped: both pages and index.md were read in full.  lexical.md's citations were
checked against N4140's text (about 75 paragraphs printed and compared; those not listed below agreed), and its
compiler numbers against the code.  basic.md's citations were NOT checked against N4140's text: every basic.md
finding below that depends on N4140 is marked "unchecked" and comes from reading only.

A. FINDINGS

1. P/lexical.md:134-136 | ERROR | verified
   - "followed by any letters, digits, `_`, `.`, `'` between digits, and `e+`, `e-`, `E+`, `E-`, `p+`, `p-`, `P+`
     or `P-` ([lex.ppnumber] p1)"
   - N4140's pp-number grammar ([lex.ppnumber], before p1) has only `e sign` and `E sign`; `p sign` is C++17's.
     It also has `' digit` and `' nondigit`, not "between digits".  So in C++14 `0x1p-3` is three tokens
     (`0x1p`, `-`, `3`), not one preprocessing number.
   - Proposed: "... `.`, a `'` before a digit or letter, and `e+`, `e-`, `E+` or `E-` ([lex.ppnumber]).  The
     compiler also takes `p+`, `p-`, `P+` and `P-`, C++17's, for hexadecimal floating literals."
   - The same mistake is carried at P/lexical.md:479-481: "where C++14 has `0x1p-2` a preprocessing number that is
     no literal, and so needs one".  In C++14 it is `0x1p` (a user-defined literal with suffix `p`), `-` and `2`.
     Proposed: "where C++14 reads `0x1p-2` as `0x1p`, a user-defined literal, minus 2".

2. P/lexical.md:447-448 | ERROR | verified
   - "**An escape that is none of these** (`'\q'`) is undefined in C++14 ([lex.ccon] p3)."
   - N4140 [lex.ccon] p3: such escapes "are conditionally-supported, with implementation-defined semantics".
     N4140's index of implementation-defined behaviour lists it, and P/index.md:183 answers it as such.
   - Proposed: "(`'\q'`) is conditionally-supported in C++14, its meaning the implementation's ([lex.ccon] p3)."

3. P/lexical.md:405 | ERROR and INCONSISTENCY | verified (code)
   - "`'abcde'` is `'bcde'`, as g++ has it, a `long` on both processors `#!case TestCPPLexMulticharacterLiterals`"
   - On the 65C64 it is an `int`.  A multi-character literal is a CCTInt token (CCL/CppTokeniser.cpp:806-810),
     and CCPP65TypeChecker::IntegerLiteralType (CCL/CPP65TypeChecker.cpp:7268-7294) gives `int` when the value
     is at most `int`'s largest, else `long`: `0x62636465` fits the 65C64's `int`.  The page's own table
     (line 386, "`int`, or `long` on the W65C816 when `int` doesn't hold it") and lines 406-408 say so too.  The
     test only asserts `sizeof('abcde') == sizeof(long)`, which an `int` passes on the 65C64
     (HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPBasicAndConversions.cpp:1421-1435; its
     comment has the same mistake).
   - Proposed: "... as g++ has it: an `int` on the 65C64 and a `long` on the W65C816".
   - Related, likely: by the same code a four character literal whose first byte is `0x80` or more
     (`'\x80\0\0\0'`) is a `long` on the 65C64 too, which the table's row at 386 doesn't say.

4. P/lexical.md:449-450 | ERROR (citation) | verified
   - "A numeric escape too large for its type has a value the implementation gives ([lex.ccon] p3)"
   - That is [lex.ccon] p4 (p3 is the table of escapes).  The next bullet's "C++14 has no limit to its digits"
     (line 453) is p4 too and has no citation.  Proposed: "([lex.ccon] p4)" in both.

5. P/lexical.md:493 | ERROR (citation) | verified
   - "its type chosen by its prefix ([lex.string] p8 to p11)"
   - p8 narrow, p10 `u`, p11 `U`, p12 `L` (p9 is the UTF-8 value).  Proposed: "([lex.string] p8 to p12)".

6. P/lexical.md:118-120 | ERROR (citation) | verified
   - "The text is split into preprocessing tokens: header names, names, ... ([lex.pptoken] p1)"
   - The categories are [lex.pptoken] p2 (p1 is about converting to tokens).  Proposed: "([lex.pptoken] p2)".

7. P/lexical.md:1122-1146 against 1187-1188 | INCONSISTENCY | verified
   - "These macros are defined in every unit" (table) has no `__STDC__` row; the list under it says
     "`__STDC__` is `1` on both processors", as does P/index.md:126 and the code
     (HCP65/Libraries/CppCompiler65Lib/CPPTarget65C64.cpp:124, CPPTargetW65C816.cpp:165).
   - Proposed: add the row "| `__STDC__` | `1` | `1` |".  The table also leaves out `__HCP65__`/`__SFT65__`
     (line 1183), which is right if the table is the compiler's only; say so in the lead-in.

8. P/lexical.md:1166-1169 | INCONSISTENCY (size_t leftover) | verified (code), likely (intent)
   - "It is a [`size_t`] on the host ..., but `8UL`, an `unsigned long`, on the processors."
   - True of the code (CPPTarget65C64.cpp:123, CPPTargetW65C816.cpp:164 define `8UL`), but `size_t` is
     `unsigned int` on both processors now (P/index.md:201), and C++17 makes the macro a `size_t`.  `8UL` looks
     like a leftover of `size_t` being `unsigned long`; on the W65C816 it is 32 bits where `size_t` is 16.
     Either the code should define `8U`, or the page should say it differs from C++17's type.  This is the only
     `size_t` leftover I found: basic.md:10-11 and 810-812 and index.md:46, 199, 201 agree with each other
     (`size_t` `unsigned int`, 16 bits on the W65C816; `ptrdiff_t` `long` there, `int` on the 65C64).

9. P/lexical.md:3-6 and the page's end | ORDER / INCONSISTENCY | verified
   - "Each rule is said with its section of N4140; then what N4140 leaves to the implementation and the
     compiler's answer; where the compiler differs from C++14; and what it doesn't do."
   - The page has no "Left to the implementation" or "Where the compiler differs" section, as basic.md has
     (basic.md:989, 1011) and as its sister pages link to (`declarations.md#left-to-the-implementation`).  It
     ends with "Implementation limits" and "What isn't supported"; the answers and differences are scattered in
     the sections.  Either add the two closing sections or reword the introduction ("in each section").
     The differences a closing section would gather, as the body has them: UTF-8 kept instead of universal
     character names (33); LF CR as a new-line (26); a decimal literal from 2^63 taken as `unsigned long long`
     (368); a multi-character literal a `long` (407); `L'ab'` an `int` (411); `u8` character literals (427);
     hexadecimal floats (477); a string to `char*` (527); `"%"PRId64` replaced (637); the Microsoft suffixes
     (325); `#include_next`, `#warning` (669); an empty macro and `NAME(...)` as 0 in `#if` (741-752); `#if`
     overflow wrapping (764); the `__has_` operators (793); a directive in a call's arguments (940); named
     variadic parameters and `, ## __VA_ARGS__` (982-992); `_Pragma` ignored (1108); `__DATE__`/`__TIME__` not
     constant (1160); `__STDC_HOSTED__` 1 though freestanding (1163); `#undef` of a predefined macro (1195).

10. P/basic.md:996 against 570-571 and 1024-1025 | INCONSISTENCY | likely (startup.md not opened)
   - Table: "Other forms of `main` | None besides C++14's two"; body: "The compiler takes some forms of `main`
     C++14 refuses"; Where the compiler differs: "Some forms of `main` are accepted that C++14 refuses".
     P/index.md:162 has the table's wording.  One of them needs qualifying, e.g. "None by design; some forms
     C++14 refuses are not diagnosed ([forms refused and accepted](startup.md#forms-refused-and-accepted))".

11. P/basic.md:989-1009 | INCONSISTENCY | verified against index.md and N4140's index
   - The table says it is "What C++14 leaves to the implementation in this clause", but leaves out two clause 3
     entries of N4140's index that the body answers: the values of a trivially copyable type, [basic.types]
     (body 737, "Every bit of an integer is a value bit"; P/index.md:219 links to this page for it), and
     alignment itself, [basic.align] (body 935-936; P/index.md:106).  Add both rows.

12. P/lexical.md:1155-1158 | WRITING (two readings) / possible ERROR | verified for g++, unsure for the compiler
   - "Used in a macro, or in a call's arguments over several lines, it is the line of the outermost macro name
     written in the source, as g++ has it"
   - Reads as if `__LINE__` written as an argument on a later line gives the macro name's line.  g++ 13.3 gives
     that `__LINE__`'s own line (tried: `N(` on line 6, `__LINE__` on line 7, gives 7); only a `__LINE__` in
     the replacement list gives the name's line.  The test covers only the second
     (CommonLibraries/Tests/TestCppCompilerLib/TestCppCompilerLib/TestPreprocessor.cpp:2251-2268).  What the
     compiler does for the first I did not establish (CCL/CPPMacroExpander.cpp:877-884).
   - Proposed: "Used in a macro's replacement list it is the line of the outermost macro name written in the
     source, even when the call's arguments run over several lines, as g++ has it".

13. P/lexical.md:846-850 | INCONSISTENCY | unsure (code check interrupted)
   - "... then each project's own directory and its include directories, the projects in the solution's order;
     ... A unit's own project directory is searched last."
   - "each project's own directory" in solution order and "a unit's own project directory is searched last"
     can't both be read plainly.  The code to check is HCP65-IDE/Libraries/BuildLib/HCP65Build.cpp:187-194 and
     505-517, CCL/Project.cpp:289-290 and CCL/CPPBuild.cpp:767; P/index.md:184 gives only "Libc65's directory,
     then the projects' include directories".

14. P/lexical.md:663-664 | ERROR (restated rule) | likely
   - "a non-directive, which C++14 lets an implementation give a meaning or not ([cpp] p1)"
   - N4140 has `# non-directive` in [cpp] p1's grammar and only says ([cpp] p2) it shall not begin with a
     directive's name; nothing lets an implementation give it a meaning (that is C++17's
     conditionally-supported directive).  Proposed: "a non-directive, to which C++14 gives no meaning ([cpp]
     p1, p2).  The compiler refuses it".

15. P/lexical.md:516-517 against P/index.md:130 | INCONSISTENCY | unchecked against output.md
   - lexical: "a unit's equal literals are one string, different units' are not"; index: "... but one in all of
     them where they are in functions that units share".  lexical.md leaves the exception out.

16. P/lexical.md:156-157 | ERROR (citation, small) | verified
   - "([lex.digraph] p1, [lex.key] p2)" for the list of digraphs and words: the table is [lex.digraph] p2 (p1
     only says alternative tokens exist).  Proposed: "([lex.digraph] p2, [lex.key] p2)".

17. P/lexical.md:698 | ERROR (citation, small) | verified
   - "Refused, each a conditional that isn't one ([cpp.cond] p1)": only the first row (no expression) is
     [cpp.cond] p1; the others break [cpp] p1's grammar.  Proposed: "([cpp] p1, [cpp.cond] p1)".

18. P/basic.md:383 | ERROR (citation) | unchecked (from memory of N4140)
   - "The arguments' namespaces aren't searched ([basic.lookup.argdep] p3):" heads five bullets; the first two
     (a qualified name, a name in parentheses) are p1's, only the last three are p3's.

19. P/basic.md:763-766 | ERROR (restated rule, small) | unchecked
   - The list of literal types leaves out `void`, which C++14's [basic.types] p10 has; the lead-in "one a
     `constexpr` variable may have" hides it.  Either add "and `void`" or say the list is of object types.

20. P/basic.md:794-797 | WRITING | n/a
   - "An expression of type `void` is a call of a `void` function, a cast to `void`, an operand of `,` and of
     `?:`, or what a `void` function returns with `return`"
   - Mixes what has type `void` with where such an expression may be used ([basic.fundamental] p9 is the
     second).  Proposed: "An expression of type `void` (a call of a `void` function, a cast to `void`) may be
     used only as an expression statement, an operand of `,`, the second or third operand of `?:`, or in a
     `void` function's `return`".

21. P/basic.md:755-757 | WRITING | n/a
   - "A class is complete after its closing brace, and in the bodies of the member functions of the class it
     is defined in, which may use a nested class defined after them"
   - "the class it is defined in" has no clear referent.  Proposed: "A class is complete after its closing
     brace, and already in its member functions' bodies, which may use a nested class defined after them".

22. P/basic.md:671-673 | WRITING | n/a
   - "is the one with one parameter; for a class that declares none, its two parameter `operator delete(void*,
     size_t)`": "declares none" reads as no `operator delete` at all.  Proposed: "for a class that declares no
     one parameter form, its two parameter ...".

23. P/lexical.md:748-752 | WRITING | unchecked against the tests
   - "`#if EMPTY(1)` and `#if FUNC(X_TOKE | Y_TOKE)` are false": the paragraph before uses `EMPTY` for a macro
     defined as nothing, and this one is about "a name that isn't a macro".  A reader can't tell which `EMPTY`
     is.  Use another name, or say "`EMPTY` not defined here".  Line 748 is also broken short ("is 0 with").

24. P/lexical.md:366-367 | WRITING | n/a
   - "A literal no type of its list holds is refused when no type holds it at all" can't be parsed at first
     reading.  Proposed: "A literal too large for every type of its list is refused only if `unsigned long
     long` doesn't hold it either".

25. P/lexical.md:1245 | WRITING | verified (code)
   - "200 files, the unit's own the first: a unit includes 199 headers each in the last, and the 200th is
     refused": "the 200th" is the 200th header, the 201st file.  Code: MAX_INCLUDE_DEPTH 200
     (CCL/CPPPreprocessor.cpp:43, 224) and TestCPPLexIncludeDepth.  Proposed: "... and a 200th header is
     refused".

26. P/lexical.md:472-473 | WRITING | n/a
   - "a suffix that isn't one of the two, `1.0u`": the suffixes are `f`, `F`, `l`, `L`.  "one of them".

27. P/basic.md:1028-1031 | ORDER | n/a
   - The "What isn't supported:" paragraph sits unheaded under "Where the compiler differs"; lexical.md has it
     as a `##` section.  Give basic.md the same heading.

28. P/basic.md:1006 | INCONSISTENCY (small) | n/a
   - The table's "on the W65C816 a 24 bit address with a zero top byte" is not said in the body (826-829 says
     only "4 bytes" and links to data.md).

29. Unchecked citation doubts in basic.md, from reading only (check against N4140 before acting):
   - 270-272: "[basic.scope.hiding] p3" is placed after the sentence on `using` declarations, which p3 doesn't
     cover.
   - 497-501: "a class's members, when the class has external linkage" is [basic.link] p5, cited as p4.
   - 826-827: "a pointer to a class object and a pointer to its first member are the same address" is
     [class.mem], cited as [basic.compound] p3, p4.
   - 862-863: "an enumeration its underlying type's [rank]": [conv.rank] gives enumerations no rank.

Further WRITING of the same sorts, not listed: about ten more in lexical.md (long sentences stringing several
cases and `#!case` citations together, e.g. 549-555, 1045-1052; lines 1183-1186 wrapped past 100 columns) and
about eight in basic.md (paragraphs of nine or more lines holding several rules, e.g. 146-155, 396-404,
563-571).

B. PER PAGE

lexical.md: the order is sound and follows clauses 2 then 16; the only structural fault is the missing closing
sections its introduction promises (finding 9).  The writing is dense but accurate in tone; what hurts most is
packing a rule, its exceptions and four or five case citations into one sentence, and citing N4140 paragraphs a
little loosely (five wrong paragraph numbers in about 75 checked).

basic.md: the order is sound (clause 3's order, then the two closing sections), and the introduction matches the
contents.  The writing is good; its habit is long comma-chained sentences where a pronoun's referent drifts
(findings 20-22), and the closing table is not quite complete against index.md (10, 11).

C. EDITS MADE

None.

D. FACTS

- `#include` nesting limit 200 files, the unit the first | P/lexical.md:1245; P/index.md:159
- `__cplusplus` is `201402L` | P/lexical.md:1126
- `__STDC_HOSTED__` 1; `__STDC__` 1 on both processors | P/lexical.md:1131, 1187
- `__STDCPP_DEFAULT_NEW_ALIGNMENT__` is `8UL` on both; 8 or 16 on the host | P/lexical.md:1132, 1200
- `__cpp_hex_float` 201603, `__cpp_binary_literals` 201304, `__cpp_digit_separators` 201309 | P/lexical.md:1133-1135
- `__W65C816__`, `__65C64__`, `__LIBC65__`, `__W65C816_ASSEMBLY__`; `__HCP65__`/`__SFT65__` from the build | P/lexical.md:1142-1145, 1183
- Pragmas acted on: `once`, `pack`; `_Pragma` ignored | P/lexical.md:1094-1112
- `int` 16 bits on the W65C816, 32 on the 65C64; `long` 32, `long long` 64 on both | P/lexical.md:345-346
- `size_t` `unsigned int` on both; `ptrdiff_t` `long` on the W65C816, `int` on the 65C64 | P/basic.md:810-812
- `wchar_t` and `char16_t` 16 bits unsigned (`unsigned short`), UTF-16; `char32_t` `unsigned int` (65C64) or `unsigned long` (W65C816) | P/lexical.md:503; P/basic.md:788-789
- `char` is signed; `'\xFF'` is -1 | P/lexical.md:385; P/basic.md:779
- Multi-character literal: last four characters, first highest, `'AB'` is `0x4142` | P/lexical.md:402-405
- Integer literal: at most 255 characters, value at most 64 bits | P/lexical.md:332-333
- Hexadecimal escape: at most 8 digits | P/lexical.md:453
- Header extensions: none, `.h`, `.hh`, `.hpp`, `.hxx`, `.inl`, `.rh` | P/lexical.md:872-873
- Every pointer 4 bytes on both; `sizeof(nullptr)` 4 | P/basic.md:827; P/lexical.md:592
- `alignof` 1 for every type on the W65C816; the size up to 4 on the 65C64; `max_align_t` is `long long` | P/basic.md:918, 935
- Libc65's allocation functions align to 8 on both processors | P/basic.md:679, 931
- `main`'s label is `_main`, public | P/basic.md:565
- Argument-dependent lookup follows bases and template arguments 16 deep | P/basic.md:372

E. COVERAGE

- P/lexical.md: read in full, lines 1-1266.  Citations checked against N4140's text: all of clause 2 and 16's
  that the page cites.  Code checked: predefined macros, include depth, integer suffixes, character literal
  values and types, escapes, header extensions, `__LINE__`/`__DATE__`.  Not reached: the include search order
  (finding 13), `__has_cpp_attribute`'s values, the `#if` tests, the linked sections of options.md beyond its
  include paragraph, building.md, diagnostics.md, extensions.md, output.md.
- P/basic.md: read in full, lines 1-1031.  Not reached: any check of its citations against N4140's text, of its
  numbers against the code or Libc65's headers (`max_align_t`, the 16 deep limit, the heap's alignment, the
  volatile table), and the linked sections of startup.md and data.md.
- P/index.md: read in full, lines 1-230, and its clause 2, 3 and 16 rows compared with the two pages (findings
  7, 8, 10, 11, 13, 15; the other rows agree).
