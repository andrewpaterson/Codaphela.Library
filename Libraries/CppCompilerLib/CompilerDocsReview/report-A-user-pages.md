REPORT A: the compiler's entry and user pages (stopped early on the coordinator's instruction)

Paths: C = /home/andrew/Codaphela/CommonLibraries/Libraries/CppCompilerLib/Docs/compiler
       B = /home/andrew/Codaphela/HCP65-IDE/HCP65Build/Docs/compiler

A. FINDINGS

1. C/index.md:58 | ERROR | verified
   - "| `long`, pointers, [`size_t`] | 32 bits | 32 bits |"
   - size_t is 16 bits on the W65C816: `typedef unsigned int size_t` (HCP65/Libraries/Libc65/stddef.h:10) and int is
     2 bytes (HCP65/Libraries/CppCompiler65Lib/CPPTargetW65C816.cpp, GetIntBytes returns 2).  It contradicts
     C/reference/index.md:46 (size_t 16 bits | 32 bits), C/language.md:29 and C/reference/library.md:714.
   - Replace with two rows: "| `int`, [`size_t`] | 16 bits | 32 bits |" (merging line 57) and
     "| `long`, pointers | 32 bits | 32 bits |".

2. C/reference/diagnostics.md:396-397 | ERROR | verified
   - "A narrow multiply's warning needs the optimiser's value ranges, so only a build gives it."
   - The multiply's warning ("Integer arithmetic widened") is the type checker's and the check does give it:
     TestCPP816CheckedWarnings asserts it from the check (HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/
     TestCPPW65C816.cpp:5876ff, the two `u * 0x39e7` cases).  The only warning that comes from the optimiser's value
     ranges is the comparison one, "In this function, once the values are followed: Comparison is always ..."
     (CommonLibraries/Libraries/CppCompilerLib/IROptimiserRanges.cpp:139, CPP65IRFrontEnd.cpp:516).
   - Propose: "The comparison warning that starts `In this function, once the values are followed` needs the
     optimiser's value ranges, so only a build gives it."

3. C/inside.md:119-121 | ERROR | verified
   - "C++ names can't contain `__` or start with a digit, so a label can't clash with one the compiler makes up:
     `L5` ..., `Str0` ..., `R_` and `R816_` for runtime routines."
   - C++ names can contain `__`; they are reserved to the implementation ([global.names] p1), as
     C/reference/names.md:64-67 says correctly.  And the reason `L5`, `Str0` and `R_...` can't clash is another one:
     every C++ name's label starts with `_` and these don't (names.md:613 "The runtime's labels have no `_` in
     front, so no C++ name can make one").
   - Propose: "C++ reserves names with `__` in them to the implementation, so a program's name can't look like one
     of the compiler's parts (`__F`, `__0`, `__T`); and every C++ name's label starts with `_`, so none can be one
     of the labels the compiler makes up, which don't: `L5` ..., `Str0` ..., `R_` and `R816_` ...".

4. C/reference/diagnostics.md:192-195 | INCONSISTENCY | verified (against the other page)
   - "Reading a union's member that isn't the one last given a value, in a constant expression, where the two
     members are the same size."
   - C/reference/constants.md:245-252 gives the rule as "only when the bytes read were never written", and says a
     `short` read from a union made by its `long` is accepted (different sizes).  C/language.md:148 has the
     constants.md wording.
   - Propose: "... in a constant expression, where every byte read was written by the member that was given a
     value: the read is refused only where it reaches bytes never written."

5. B/building.md:39 and C/testing.md:6 | ERROR | verified
   - "The program goes in `Output/<toolchain>/<configuration>` and the listings in `Listing/`, beside the solution";
     testing.md: "(`-listings`, or `Listing/` beside a solution)".
   - A solution's listings go in `Listing/<platform>/<configuration>` as the output does: CBuild::GetListingDirectory
     calls GetDirectory("Listing") (HCP65-IDE/Libraries/BuildLib/Build.cpp:76-111, 343-353); on disk
     HCP65/ModPlay/Listing/HCP65C816/{Debug,Release}.  (hcp65build's own -help has the same slip,
     BuildCommandLine.cpp:1139.)
   - Propose: "The program goes in `Output/<platform>/<configuration>` and the listings in
     `Listing/<platform>/<configuration>`, beside the solution (`Output/HCP65C816/Release`)."

6. B/building.md:39, 192 against 262, 279 | INCONSISTENCY | verified
   - "`Output/<toolchain>/<configuration>`", "default: `Output/<target>/Plain` and `Listing/<target>/Plain`"
   - The folder is the platform's name, not the toolchain's or `-target`'s value: `-target W65C816` writes
     `Output/HCP65C816/Plain`, as the page's own examples show (lines 262, 279 `Output/HCP65C64/Plain/hello.bin`);
     gaszBuildToolchainPlatforms, BuildConfiguration.cpp:44, BuildPlain.cpp:820-822.  A reader takes `<target>`
     for `W65C816`.
   - Propose `<platform>` in both places, with "(`HCP65C816` or `HCP65C64`)" at line 192.

7. B/building.md:95 and C/language.md:101 | WRITING (broken Markdown) | verified
   - "`Debug\|HCP65C816`", "`operator\|\|`"
   - In a code span in a table Python-Markdown keeps the backslash: the built site shows `Debug\|HCP65C816` and
     `operator\|\|` (HCP65/Website/site/compiler/building/index.html, .../language/index.html; reproduced with the
     site's venv).
   - Replace with the form the page uses elsewhere (building.md:31, 66, 168):
     `<code>Debug&#124;HCP65C816</code>` and `<code>operator&#124;&#124;</code>`.  Not edited (table cells).

8. B/building.md:135 against 98-109 | INCONSISTENCY | likely (linker.md not opened)
   - "[Linker and Outputs](linker.md) describes the three kinds of file."
   - The table just above has four things a link writes: Executable, Image, Module, Coprocessor.  C/index.md:36
     also says the linker "Writes executables, ROM images and relocatable modules", while its diagram (line 26)
     has a fourth, "loaded program".  Say four (or "the kinds of file"), and add coprocessor programs at index.md:36.

9. C/inside.md:46-48 against C/language.md:155, C/reference/lexical.md:1108-1112, 1266 | INCONSISTENCY | verified
   - "has most of C++17's: `__has_include`, `_Pragma`, `__VA_ARGS__` with the `, ##` rule, digit separators,
     binary literals and hexadecimal floats"
   - (a) `_Pragma` is listed as something the preprocessor has; lexical.md says it is read and ignored
     (`_Pragma("once")` does nothing) and language.md lists "`_Pragma` that does anything" as not supported.
     (b) Only `__has_include` and hexadecimal floats are C++17's; `_Pragma` and `__VA_ARGS__` are C++11's, digit
     separators and binary literals C++14's.
   - Propose: "... and has C++14's with some of C++17's: `__has_include` and hexadecimal floats, beside
     `__VA_ARGS__` with the `, ##` rule, digit separators and binary literals.  `_Pragma` is read and ignored."
   - Likewise C/language.md:155's row title "The preprocessor past C++14" holds `_Pragma`, which is C++11's
     ([cpp.pragma.op]); title it "The preprocessor".

10. C/reference/index.md:23-25 against the navigation | INCONSISTENCY / ORDER | verified
   - "How the compiler does its work ... is in the pages beside the reference: [Inside the Compiler] and the ones
     after it.  Those pages aren't needed to use the compiler."
   - In mkdocs.yml the pages after Inside the Compiler include W65C816 Assembler, Linker and Outputs, Libc65 and
     Listings, Profiling and Testing, which a user of the compiler does need.  See the order proposed in B below;
     with it the sentence becomes true.

11. C/testing.md:10-26 against B/quick-start.md:128-159 and C/inside.md:106 | INCONSISTENCY | verified
   - The same command (`hcp65build -program Sum Sum.cpp -listings Listing`) is shown with a listing of a different
     Sum.cpp: testing.md's is `_Sum__FPKij` with `Sum.cpp(9): for (i = 0; i < uiCount; i++)`; quick-start's
     Sum.cpp is `int Sum(int* pai, int iCount)` (label `_Sum__FPii`), with its `for` on line 7 and line 9
     `iTotal += pai[i];`.  testing.md never shows its source.  Use quick-start's Sum.cpp and its listing in
     testing.md, or show the source there.

12. C/reference/options.md:49-52 | WRITING | verified
   - "Seven are each project's own ... ([`CCPPCompileOptions::SetOwn`] takes the others from a project's options;
     `Unoptimised` is [`CCPP65Builder::SetUnoptimised`])."
   - "the others" comes before the one it excludes.  SetOwn copies six (CPPCompileOptions.cpp:91-99).
   - Propose: "(`Unoptimised` is [`CCPP65Builder::SetUnoptimised`]; [`CCPPCompileOptions::SetOwn`] takes the other
     six from a project's options)".

13. C/reference/diagnostics.md:296-304 and 353-358 | ORDER | verified
   - The warning of a template instance that has a class's name ("CTankTemplate<CGauge> has the name CTank") is
     the third paragraph of "Constants that don't fit", and the narrowing warning ("Integer conversion narrows")
     is the last paragraph of "Comparisons"; the warnings table (lines 259, 264) and B/building.md:90 link to
     those headings for them.  Neither heading says what is under it.  Give each its own `###` ("A template's
     instance that has a name", "Narrowing") and point the table's rows and building.md:90
     (`reference/diagnostics.md#comparisons`) at them.

14. C/reference/diagnostics.md:369-371 | RULE / WRITING | likely
   - "When the checks were made again at each level, each level more took three times as long, and 14 levels took
     two minutes: that was finding 44 of [differential testing]."
   - History and an internal number in a reference page.  Cut the sentence, or keep only "(found by differential
     testing)".

15. C/reference/index.md:112, 141, 149, 181, 190 | WRITING | verified
   - "(tried)", "(from the code)" in place of a page link.
   - Shorthand for where the answer came from, which the page never explains (constants.md:252, 265 use "(tried)"
     too).  Either explain once above the table ("An answer no page gives says how it was found: tried, or read
     from the code") or drop them.

16. B/building.md:236-238, 247-251, 275-278 | WRITING | verified
   - The long commands are wrapped over several lines with no line continuation, so they can't be pasted: a shell
     runs the first line alone.  End each wrapped line with ` \` (they are the Linux commands, as line 246's is),
     or say they are one line.

17. B/building.md:282 | INCONSISTENCY | likely (not run)
   - "Without BaseLib the link fails ... (`_CBankMallocator__Malloc.ax is used by stdlib.cpp but no unit defines
     it`)" follows the 65C64 example, but `.ax` is a W65C816 register entry (names.md:591-597: the 65C64's letters
     are a, b, y).  Move the sentence up under the W65C816 example, or quote the 65C64's label.

18. "Lib65 suites" | WRITING | verified
   - C/language.md:177, B/building.md:151 and C/testing.md:45, 56 use "the Lib65 suites" and nothing defines it
     (testing.md's table row lists the four suites without the name).  Define it at testing.md:42 ("... the Lib65
     suites") and at first use on the other two pages say "the libraries' 65 test suites
     ([Testing](testing.md#test-suites))".

19. C/reference/index.md:7-13 against 17-21 and the navigation | ORDER | verified
   - The introduction describes the language pages, then the ABI pages; the Pages table and the navigation have
     the ABI first.  Make the paragraph's order the table's.  Also the table's first row gives Diagnostics and
     Extensions a description and "Compile options" none.

20. C/reference/index.md throughout | INCONSISTENCY (names) | verified
   - Its links name pages in lower case ("[data layout]", "[compile options]", "[lexical conventions]") where the
     navigation, the pages' titles and every other page in the set use the titles ("Data Layout", "Compile
     Options").  Same pages, same order as the navigation; only the case differs.

21. C/reference/diagnostics.md:282-286 | WRITING | verified
   - "`40000u * 2` an `unsigned int`" is warned of, yet "`0u - 1` (unsigned arithmetic wraps by its rule)" isn't:
     the reason given covers both.  The code's rule (CPPConstantFolder.cpp:1264-1270): an unsigned subtraction or
     negation is taken as meant to wrap, a sum, product or shift that loses bits as a mistake.  Say that.

22. C/language.md:63 | WRITING | verified
   - "Multi character literals (`'\0MAN'`) are `long`" - only those `int` doesn't hold: `'ab'` is an `int`
     (lexical.md:386, 406-408).  Propose "Multi character literals of more than two characters (`'\0MAN'`) are
     `long`".

23. B/building.md:325 | WRITING | verified
   - "`SetNoFloats`, `SetMathTables`, `SetLimit`, `SetStubMissing`, `SetRemoveUnused` | As the options above." -
     no option above is "remove unused" (it is the builder's default, CPP65Builder.h:54-56).  Give it its own
     words: "`SetRemoveUnused`: leave out what nothing uses (on unless turned off)".

24. C/index.md:40-41 | RULE (dated status) | unsure
   - "The library was called CppParserLib until November 2026" - a dated note on the entry page; a newcomer has no
     use for it.  Not checked against git.  Consider moving it to the design pages.

25. C/inside.md:113 | ERROR | unsure (not checked in code)
   - "A static function or global | `_name`, local to the unit's object" - a static function with parameters would
     have `__F` and their codes as any function has (names.md:32); `_name` reads as if it had none.

26. C/inside.md:115 | WRITING | verified
   - "The type codes are those of the Itanium C++ ABI ... `C` length and name for a class, `N` for an enum" - the
     fundamental codes, P, R and K are Itanium's; `C` and `N` are the compiler's own (names.md:234-235).  Say "The
     fundamental types' codes are those of the Itanium C++ ABI".

Checked and found right (no finding): every link and anchor in the nine pages resolves (script over the site's
sources); the implementation-defined table has all 127 entries of N4140's index, in its order, each with the
right section name (compared with build/n4140/impldef.txt), and rows 104, 106, 117, 130, 138, 143, 159, 160, 171,
178, 179/180/184, 189, 191, 199, 201, 208, 212, 215, 220, 227 say what their linked sections say; hcp65build's
solution and plain options, defaults, exit codes and the `-card` message (BuildCommandLine.cpp, BuildPlain.cpp);
the seven whole-program and seven own settings (BuildConfigurationProject.cpp:52, 164-212); options.md's defaults
(CPPCompileOptions.cpp:25-52) and message texts; the 31 TEST_PROJECT65_ variables of testing.md
(TestProject65.cpp); the 65C64's five passes left out and two more preferring size (CPPTarget65C64.cpp:415-428,
CPPTarget.cpp:549-556); the warnings' message starts; quick-start's files, solutions and emulator switches.
Index.md's Pages list is the navigation's pages, in its order, under its names.

WRITING beyond these: about a dozen more of the same sorts were seen and not written up (long single-idea-per-
clause sentences joined by colons and semicolons in building.md's table cells, lines 36, 107, 109; "it" with a far
referent in inside.md:25-34; the nine-line paragraph at diagnostics.md:389-397).

B. PER PAGE

- index.md: order sound (what it is, parts, what it compiles, pages).  Writing good; the one fault is the size_t
  row.
- quick-start.md: order sound, numbered steps a newcomer can follow; opens with "This page goes from nothing to"
  (the house rule on page framing: borderline, it says what the reader will do).  Writing clear.
- building.md: order sound (solution, project settings, profile, plain command line, layouts, example, from C++).
  Hurt most by very long table cells that hold whole paragraphs (-card, the HCP65Link rows) and by unpastable
  wrapped commands.
- language.md: order sound; "Exceptions" and "Floating point" come after "What isn't supported yet", though the
  not-supported table's first row links down to Exceptions: put them before it.  Dense but readable; table cells
  are long lists.
- inside.md: "Building a program" (threads, units compiled again, a default-argument detail) comes before the
  stages it depends on are explained, and uses "lazy" and "compiled again at the end (below)" ahead of their
  sections: move it after "Back ends", before "What gets measured".  Otherwise good.
- testing.md: order Listings, Test suites, Running the Lib65 suites, Profiling: put Profiling beside Listings.
  Its Listings and Profiling duplicate reference/listings.md; keep a paragraph each and link.
- reference/index.md: order sound, but "What the tests cover" sits between "How to read it" and the big table and
  is for maintainers; put it last.  Writing good.
- reference/options.md: order sound (how given, language, ABI, code only, units).  Good writing.
- reference/diagnostics.md: order sound but for the two warnings under the wrong headings (finding 13) and "In
  the IDE and the Analyse command" sitting between Loop counters and Missing override: put it last of the
  Warnings.  Habit that hurts: long paragraphs listing cases in prose.

Navigation order (mkdocs.yml, "HCP65 C++ Compiler"): it serves a reader as far as Supported C++, then puts the
whole Reference before everything else and Libc65, W65C816 Assembler and Linker and Outputs after six pages of
internals.  Proposed: index, Quick Start, Building Programs, Supported C++, Libc65, W65C816 Assembler, Linker and
Outputs, Reference, then Inside the Compiler, Intermediate Representation, Optimiser, Peephole Passes, W65C816
Code, 65C64 Code, Listings Profiling and Testing, Design; index.md's Pages list to follow.  Within Reference the
order (front matter, ABI, language by clause) is workable; Compile Options would sit better before Extensions
only if wanted, no change needed.

C. EDITS MADE

None.

D. FACTS

- int 16 bits W65C816, 32 bits 65C64 | C/index.md:57, C/reference/index.md:45
- size_t unsigned int, 2 bytes W65C816, 4 bytes 65C64 | C/language.md:29, C/reference/index.md:46, 201 (index.md:58 wrong)
- ptrdiff_t long on W65C816, int on 65C64, 4 bytes | C/language.md:30, C/reference/index.md:199
- Pointers 4 bytes, 24 bit address on the W65C816 | C/language.md:28, C/reference/index.md:47
- alignof 1 on W65C816; at most 4 on 65C64; members of 2+ bytes at even offsets on W65C816 | C/language.md:45-50
- long long, double 8 bytes; long double its own type, 8 bytes | C/language.md:22-24
- wchar_t, char16_t 2 bytes unsigned; char signed | C/language.md:18, 26
- __cplusplus 201402L; __cpp_exceptions 199711 | C/language.md:9, C/reference/options.md:67
- Register arguments: W65C816 A, X, Y; 65C64 A, B, Y; register entry `_Add__Fii.ax` | C/index.md:62, C/reference/options.md:136-138
- Constant limits 1,048,576 full-expressions, 512 calls deep; template depth 1024 | C/reference/options.md:27-28, 108
- memcpy in place up to 64 bytes, 8 preferring size | C/language.md:116, C/reference/options.md:164
- #include nesting limit 200 | C/reference/index.md:159
- Whole-program settings: NoFloats, MathTables, PreferSize, Exceptions, KeepUnusedObjects, StubMissing, UseProfile;
  own: Debug, Unoptimised, WarnMissingOverride, WarnStringToPointer, WarnNarrowing, MultiWordCasts, CConversions |
  B/building.md:73-78, C/reference/options.md:49-50
- Defaults: exceptions off, missing override warning on, narrowing and string warnings off, tail calls on (W65C816's off) | C/reference/options.md:19-39
- hcp65build exit codes 0, 1, 2; default target W65C816 | B/building.md:170, 204
- Labels: constructor `__0`, destructor `__1`, vtable `__2`, deleting destructor `_Class__opDeleting`, `R_DynamicCast`, `R_Initialise<n>`, `R_Finalise<n>` | C/inside.md:81-87, 110, 131
- Message form `File (line, column): message [token]`, warnings with `Warning: ` | C/reference/diagnostics.md:41, 78
- 65C64 leaves out five optimiser passes; preferring size both drop two loop passes, the 65C64 two more | C/inside.md:138-140
- Exceptions' cost: 65C64 +3.9 to +6.1% bytes, W65C816 +0.6 to +1.0%; kernal +2.8% | C/language.md:180-188
- Profile file `<project>.<configuration>-<platform>.profile` beside the startup project | B/building.md:142-143
- TEST_PROJECT65_RUNS default 4 workers | C/testing.md:87
- Limit: programs up to 0xFB0000, kernal's programs 0x200000 | B/building.md:112-114 (not checked)

E. WHAT WAS READ

All nine pages were read in full, every line: index.md (85), quick-start.md (173), building.md (331), language.md
(202), inside.md (171), testing.md (108), reference/index.md (230), reference/options.md (289),
reference/diagnostics.md (442).

Checking not reached: building.md's HCP65Link setting names and its "decimal or 0x" numbers (line 111, against
"0x or $" at 204), the 0xFB0000 limit, the threads paragraph and profile messages; quick-start's printed output
(not run); language.md's extension rows and "what isn't supported" rows against their linked sections (anchors
exist, contents unread); inside.md's stage class names, `R_DynamicCast`/thunk claims and the statistics phases;
options.md's Units and include-log sections against code; diagnostics.md's message examples with line numbers
and its "Which programs are refused" cases; linker.md for finding 8; index.md's CppParserLib date.
