# Front End Design

The front end is everything between a `.cpp` file and the IR: the preprocessor, the tokeniser, the parser and its
syntax tree, and the semantic layer that decides what the C++ means (classes, templates, overloads, constants, types)
for the [IR front end](ir.md) to write.  [Inside the Compiler](../inside.md) lists the stages and
[Supported C++](../language.md) says what is and isn't supported; this page is how the front end is built and why, for
someone who will change it.

The library started on 2026-10-21 as CppParserLib, a parser for the IDE's syntax highlighting, and grew into the
compiler.  It replaced the old parser, which worked on the raw text, and kept its tokeniser.  Its first design still
shapes it: a hand-written recursive descent parser that looks names up as it parses, a semantic pass kept apart from
the parser, a syntax tree that keeps where each node came from in the tokens, and the IDE as the first consumer.  The
same code runs in a build and in the IDE's check of a file ([`CCPPSemanticPass`]), so anything the front end gets
wrong shows in both.

## Stages and their errors

<!-- tests TestCppErrorsAdd TestCppErrorsAppend -->

| Stage | Classes | Gives |
|---|---|---|
| Preprocess | [`CCPPPreprocessor`], [`CPPHeaderCache`] | [`CPreprocessedTokens`]: tokens with their file, line, column and the macro expansion they came from. |
| Tokenise | [`CCPPTokeniser`] | C++ tokens: keywords, punctuators, identifiers by ID, literals with their values. |
| Parse | [`CCPPParser`], [`CCPPHeaderIndex`] | A [`CCPPSyntaxTree`] whose names are already resolved to scopes and symbols. |
| Mean | [`CCPPUnit`] and its parts, [`CCPPBinder`], [`CCPP65TypeChecker`] | Classes laid out, templates instantiated, calls bound, each expression typed. |

Each stage keeps its own [`CCPPErrors`]: a list of "File (line, column): message [token]" lines with the file, line,
column and token of each.  One error class is shared by the stages, with an instance each, not one list for all.  The
preprocessor's tokens are its own (an entry's token is -1); the tokeniser's are preprocessed token indices; the
parser's and the unit's, C++ token indices.  The unit's list belongs to [`CCPPDiagnostics`], which also decides when
an error is said at all (below).  [`gcUserError`] is left for the compiler's own sanity checks, not for errors in the
source.

An entry's line and column are kept from 0 and shown from 1.  One with no column is shown "File (line): message", one
with no line "File: message", and one with no file only its message; one given no token's text has no `[token]`.
[`CCPPErrors::Truncate`] keeps the first entries, so the errors of silent code are taken away
([`CCPPDiagnostics::EndSilent`]), and [`CCPPErrors::Clear`] empties the list `#!case TestCppErrorsAdd`.  [`CCPPErrors::AppendTo`] adds a list's entries to another's, each with
its file and token, and leaves the list it was asked of as it was `#!case TestCppErrorsAppend`.

## Preprocessor

<!-- tests TestPreprocessorLocations TestPreprocessorDirectiveMap TestDefineMapAddRemove TestFNVHash
TestPreprocessorHeaderCacheReplayed TestPreprocessorHeaderCacheRawStrings TestPreprocessorHeaderCacheNotKept
TestPreprocessorHeaderCacheIncludeNext TestPreprocessorHeaderCacheIncludersDirectories
TestPreprocessorHeaderCacheForget TestCPP65HeaderCacheProject TestCPP65HeaderCacheNamespaces
TestCPP65HeaderCacheBaseLib TestPreprocessorMacroPlaces -->

[`CCPPPreprocessor`] works a line at a time, as a C preprocessor does, but its macro expansion was rewritten on
2026-10-21 (rather than mending the old one, which had no rescanning or hide sets and crashed on the C standard's
6.10.3.5 examples).  The rest of the old preprocessor was kept: the project, the library, the header maps, directive
tokenising and the conditional stack.

It reads from a stack of sources, [`SPPSource`]: a file, a macro's replacement or an argument, so a macro's
expansion is read before the rest of the line that invoked it and rescanning crosses lines.
A macro being expanded is disabled while its source is read, and a token that named a disabled macro is marked
[`PTF_NO_EXPAND`] so it is never expanded later, as clang does, rather than carrying hide sets.  Placemarkers, GNU's
`, ## __VA_ARGS__`, `_Pragma` and `__LINE__` as g++ gives it are all there.  `#if` is
[`CPreprocessorExpression`], with [`intmax_t`] arithmetic and the alternative spellings (`and`, `not`, `bitand`:
[`CCPPPreprocessor::AlternativeOperator`]).

It is five classes (since 2026-11-29):

- [`CPreprocessorLexer`] reads a file into its lines and directives, and each line into the tokeniser's tokens, with
  one place in the text.
- [`CPPSourceStack`] is what is read from, innermost last: the files, the macros being expanded and their arguments,
  and the tokens put back.
- [`CPPMacroExpander`] replaces the macros in what is read.  It does so through functions of the preprocessor's
  ([`CCPPPreprocessor::NextRaw`], [`CCPPPreprocessor::GetDefine`], [`CCPPPreprocessor::Error`] and a few others),
  not as its friend.
- [`CPPIncludes`] finds what an `#include` names.
- [`CCPPPreprocessor`] keeps the directives, and a table of handlers by type
  ([`CCPPPreprocessor::GetDirectiveHandler`]), each given the directive's preprocessed tokens.

A macro's replacement list is kept as the preprocessed tokens of its `#define`.  A macro name written against one of
its literals (`"%"PRId64`) is parted from the literal when the macro is first expanded.  `#if` is evaluated from its
tokens too ([`SPPExpressionToken`]).

The directives are found by name in a [`CDirectiveMap`], from which one can be taken without the others
`#!case TestPreprocessorDirectiveMap`.  The macros are a [`CDefineMap`], a hash table of their names (FNV-1a,
[`FNVHash32`] `#!case TestFNVHash`).  A name defined already isn't added again, and one `#undef`'d and defined again
is a new macro with a new ID `#!case TestDefineMapAddRemove`.

Its output keeps what the IDE needs beside the tokens: [`SMacroExpansion`] for each expansion, [`SInactiveRegion`] for
skipped groups, [`SDirectiveLine`] for directives, and the comments in [`CSourceFile::GetComments`].  The highlighter
([`CCPPHighlighter`]) is built from those side tables and the tokens; what it makes of them is on
[the IDE's editing page](../../ide/design/editing.md#colours).

Each token keeps where it came from `#!case TestPreprocessorLocations`.  A token from the source is where it was
written.  One from a macro's replacement is where the `#define` wrote it, and names the expansion that made it.  An
argument's tokens keep the places they had in the call.

[`SMacroPlace`] is each place a macro's name is written in active code:

- its `#define`;
- an `#undef`;
- an `#ifdef`, `#ifndef` or `defined()` test;
- an expansion;
- a name in a `#define`'s replacement list that is a macro there (whether or not it is ever expanded).

A name that `##` pasting makes is placed at the outermost use of the macro whose expansion made it, and marked pasted
`#!case TestPreprocessorMacroPlaces`.  The index makes each macro one symbol from its places
([`CCPPIndex::GatherMacros`], on [the IDE's code model page](../../ide/design/code-model.md#macros)).

Phase 1's trigraphs are replaced in the file before it is tokenised ([`CSourceFile::ReplaceTrigraphs`]), skipping raw
strings; a column after a trigraph on its line is two less than the source's.  `%:` and `%:%:` are `#` and `##`, spelt
as written when stringified ([`CPPHashes::mbDigraph`]).  The clause 16 sweep (2026-11-22) made the preprocessor stricter
than it had been: [`CCPPPreprocessor::CheckReplacementList`] checks a definition, a redefinition must be spelt the same,
a variadic macro's call needs an argument for its `...`, and a `##` that doesn't make one token is an error.  The
libraries and HCP65 relied on neither of the last two.

A unit's headers are mostly the same as the last unit's, so [`CPPHeaderCache`] keeps a header's preprocessed output
for every unit the builder compiles.  It is keyed by what the header saw: a recorder ([`SPPRecorder`]) notes each
name the header looks up or defines, and only a name's first lookup depends on who included it.  A header is made
whole before it is published to the cache and never changes after, so threads share it under a lock.

Built with the cache, a program is the same as without it (its map, errors, warnings and bytes), on both processors,
compiled a unit at a time or by four threads `#!case TestCPP65HeaderCacheProject`
`#!case TestCPP65HeaderCacheNamespaces` `#!case TestCPP65HeaderCacheBaseLib`.  A kept header replays what it did,
whatever it did with macros `#!case TestPreprocessorHeaderCacheReplayed`:

- an include guard and the macro it defines;
- an `#undef` and `#define` of a macro of the unit's (a header that undefines a name before it reads it doesn't
  depend on it);
- a nested header's `#if` on a macro of the unit's.

A raw string over several lines, in a macro's replacement too, is replayed as it was preprocessed, and the lines after
it are counted `#!case TestPreprocessorHeaderCacheRawStrings`.  `#include_next` goes on from the directory the header
was found in `#!case TestPreprocessorHeaderCacheIncludeNext`.  A quoted `#include` in a header looks in its includers'
directories, so a unit in another directory doesn't replay what one in the first kept
`#!case TestPreprocessorHeaderCacheIncludersDirectories`.

A header that uses `__COUNTER__`, or ends in a function-like macro's name whose arguments are in the unit after it,
is never kept `#!case TestPreprocessorHeaderCacheNotKept`.  A header whose text changes is forgotten with the headers
that depend on it ([`CPPHeaderCache::Forget`]), and the others are kept `#!case TestPreprocessorHeaderCacheForget`.

How it was proved, 2026-10-21: every one of the 1,573 units of the libraries preprocessed and compared token by token
with `i686-w64-mingw32-g++ -E`.  The differences left were expected ones: `__has_builtin` answering 0, g++ dropping
statements with Latin-1 bytes, and includes that match only ignoring case.  On Linux the MinGW headers stand in for
the Windows SDK's; Windows system headers are only skimmed (below), never compiled.

## Tokeniser

[`CCPPTokeniser`] turns preprocessed tokens into C++ tokens: each keyword and punctuator its own kind (digraphs,
alternative tokens, and the MSVC and GNU keywords too), identifiers given IDs, and literals parsed.  Literal reading
is shared with `#if` and the code ([`ParseNumberLiteral`], [`RawStringLength`] in `LiteralHelper`), so the three can't
disagree.  Any identifier after a number that isn't one of the language's suffixes is a user-defined literal's
suffix ([`CCTUserLiteral`]), and the semantic layer says whether there is an operator for it.

Identifiers are UTF-8 inside the compiler: a universal character name in one becomes its UTF-8 when the line
tokeniser makes the token, so both spellings are one name.  Which characters a name may have is checked once, where an
identifier is made ([`InvalidCPPNameCharacter`]); a byte of 0x80 or more is a letter to [`IsCPPNameStart`], so a
stray Latin-1 byte in code is that error.  Names aren't encoded when they become labels: the assembler takes UTF-8 in
labels.

## Parser and syntax tree

<!-- tests TestCppParserTreeWalk TestCppParserTentativeMemory TestCppParserTentativeClassDefinition
TestCPP65IRDeferredBodies -->

[`CCPPParser`] is hand-written recursive descent with precedence climbing for binary operators
([`CCPPParser::ParseBinaryExpression`]).  It looks every name up as it parses, in [`CCPPScope`]s owned by the unit's
[`CCPPSymbolTable`], because C++ can't be parsed without knowing which names are types.  The first `>` of a `>>`
closes a template argument list and the second is left.

Where the standard's ambiguity rules need it ([stmt.ambig], [dcl.ambig.res]) the parser parses tentatively
([`CCPPParser::BeginTentative`]), recording nothing until it knows.  What a lookahead parsed is taken back, so no
node is left out of the tree however many lookaheads the code needs `#!case TestCppParserTentativeMemory`.  A class
that a lookahead defines (`sizeof(struct N::S { int a; })`) doesn't change the class declared before it
`#!case TestCppParserTentativeClassDefinition`.

A member function's body is skipped where it is written and parsed once its class is complete, and a member
function's default argument is parsed again then, so that it finds the members declared after it
([`CCPPParser::ParseDeferredBodies`]).  The bodies wait in the order they were found.  A class in one of them
finishes those waiting, and its own, at its end, and the classes after it still have theirs parsed
`#!case TestCPP65IRDeferredBodies`.

Some ambiguities need types the parser hasn't got.  `(decltype(d)::k) + 1` is a cast or an addition depending on what
`k` is: [`CCPPParser::IsCastAhead`] asks [`CCPPParser::IsDecltypeMemberCast`], which looks the member up where it can
(`d` a variable declared with a class's name, or `f()` whose declarations all return one:
[`CCPPParser::DeclaredClassMemberIsType`]) and otherwise guesses from what follows the `)`.

Two kinds of name aren't looked up in scopes.  A `goto` label's scope is its function ([stmt.label] 1), and it may be
used before it is declared: the labelled statement makes a symbol of kind [`CPPSK_Label`] that no scope holds, and each
`goto` is resolved to it as the body ends ([`CCPPParser::EndLabels`]).  `__builtin_offsetof`'s member (MinGW's and
g++'s [`offsetof`]) is an expression to the parser; the type checker looks its names up in the class, a path (`a.b`,
`a[2]`) as g++ takes it ([`CCPP65TypeChecker::OffsetofMember`]), and the constant folder gives its offset.  So the
IDE's index has a `goto`'s label and an [`offsetof`]'s member as uses, as it has any other name's.

The tree's nodes are one class for each construct ([`CCPPSyntax`] and its `CCPPSyntax...` subclasses), each knowing its
first and last token ([`CCPPSyntax::miFirstToken`]), so the IDE can map any node back to the text: a function's
definition, its declaration specifiers, declarator and body, down to each name and literal
`#!case TestCppParserTreeWalk`.  They are allocated in an arena ([`CCPPSyntaxMemory`]) and freed together, not made
as BaseLib objects.  Types are not syntax: they are
[`SCPP65Type`]s, made unique by [`CCPP65Types`].  Every node prints itself back as source ([`CCPPSyntax::PrettyPrint`]):
the parser's acceptance test on 2026-10-21 was every library unit parsed with no errors and printed back token for
token.  The node classes were first generated by a script that was never committed; they are kept by hand now.

### Headers: skimmed, lazy and read back

<!-- tests TestCppParserSkimmedErrors TestCPP65LazyHeadersSame TestCPP65LazyHeadersFriends TestCPP65LazyHeadersMembers
TestCPP65LazyHeadersNamespaces TestCPP65LazyHeadersAssociated TestCPP65LazyHeadersIndex TestCppLazyHeadersModes
TestCppLazyHeadersWhole TestCppLazyHeadersNames TestCppLazyHeadersOwnCode TestCppLazyHeadersInCheck TestCppLazyHeadersTypes
TestCppLazyHeadersWrong TestCppLazyHeadersNearerName TestCppParserWorkspace TestCPPSyntaxBlockRoundTrip
TestCPPSyntaxBlockEveryKind TestCPPSyntaxBlockWrong -->

A unit includes far more than it uses, so the parser avoids most of it:

- **System headers are skimmed** ([`CCPPParser::IsSkimming`]): declarations are read, function bodies skipped and parse
  errors ignored.  The bodies of templates are parsed even there ([`CCPPParser::miTemplates`]): an instance of a
  skipped body was an empty function (`std::make_exception_ptr` returned null).  A unit that is compiled parses every
  body in its system headers ([`CCPPParser::SetSystemBodies`]), so an inline function in Libc65's headers is written
  as one anywhere else is; the IDE's checks and index still skip them.  A skimmed header's parse errors aren't
  counted; asked for, they are said marked `(skimmed)` `#!case TestCppParserSkimmedErrors`.
- **Lazy declarations.**  [`CCPPHeaderIndex`] remembers, for every header declaration a unit has parsed, where it
  starts.  A later unit whose tokens there are the same skips it and declares its names as lazy symbols
  ([`CCPPSyntaxLazyDeclaration`]); the first lookup of one parses it ([`CCPPParser::LoadLazy`]).  So a unit parses only
  the header code it uses.  Lazy or not, the program is the same, map and bytes `#!case TestCPP65LazyHeadersSame`:
  with a class that others declare forward and befriend `#!case TestCPP65LazyHeadersFriends`; members defined outside
  their classes and a header included twice with other macros `#!case TestCPP65LazyHeadersMembers`; and namespaces
  whose members other units define `#!case TestCPP65LazyHeadersNamespaces`.  A class declared forward and by a friend
  declaration, whose members are defined outside it, stays parsed, and an enumerator named before its enum is a name
  of the enum's declaration in the index.  A unit that names nothing of a header parses none of it.  The index finds a
  declaration only at its own file, line and column (the file's name as it was given); the same tokens published there
  again are the one declaration, and other tokens there a second beside it `#!case TestCPP65LazyHeadersIndex`.
- **Who records and who reads.**  [`CCPPParser::SetHeaderIndex`] says whether a unit reads the index, adds to it, or
  does both, as a build's units do.  A unit that only adds leaves nothing unparsed, and one that only reads adds
  nothing `#!case TestCppLazyHeadersModes`.  [`CWorkspaceIndex`] has the first units of a project add and the others
  read, so what a unit leaves unparsed doesn't depend on which thread was first.  A header the unit is parsed for
  itself, as one being edited is, is never left unparsed ([`CCPPParser::SetWholeHeaders`])
  `#!case TestCppLazyHeadersWhole`.
- **A declaration with an error in it** is recorded as one that isn't lazy, so every unit that includes it parses it
  and says the error, whether or not it uses it `#!case TestCppLazyHeadersWrong`.
- **Syntax blocks.**  A declaration already parsed by another unit is read back as bytes rather than parsed again
  ([`CCPPSyntaxBlockWriter`], [`CCPPSyntaxBlockReader`]; the format is in [`CPPSyntaxBlock.h`]): nodes,
  scopes and symbols by 16 bit indices, tokens relative to the declaration's first, so a block fits any tree with the
  same tokens.  A declaration written, read into another tree and written again is the same block, and prints the
  same `#!case TestCPPSyntaxBlockRoundTrip`.  Every kind of node is written and read again the same: what the parser
  makes of a text that is right, but for the tree's root, a namespace and a linkage specification, which are looked
  into and not written; what the parser makes of a text it can't parse ([`CCPPSyntaxSkippedDeclaration`],
  [`CCPPSyntaxSkippedStatement`]); a declaration left in its header ([`CCPPSyntaxLazyDeclaration`]); and what the
  semantic layer adds to a tree ([`CCPPSyntaxImplicitArgument`]) `#!case TestCPPSyntaxBlockEveryKind`.  A block cut
  short, or that isn't a block, isn't read ([`CCPPSyntaxBlockReader::Read`] gives nothing)
  `#!case TestCPPSyntaxBlockWrong`.
- **A block's outside names.**  A block names what it uses outside itself by scope, name and place.  The unit reading
  it can have a nearer declaration of the same name, from its own text or from a header only it includes.  So the
  reader looks each such name up from where the declaration stands, and if that finds something else, the
  declaration is parsed there instead `#!case TestCppLazyHeadersNearerName`.

A lazy declaration can be loaded late, while the unit is being checked, and must mean what it would have if it had
been parsed at the start:

- [`CCPPUnit::DeclareLoaded`] declares what has been loaded since, with the bindings and the function being worked on
  put aside, since the declaration is outside them.
- A call written with a bare name also looks in its arguments' namespaces.  [`CCPPUnit::DeclareNamed`] loads the
  declarations of that name there first.  Without it the call missed them, and could silently be given a function
  that took the arguments less well `#!case TestCPP65LazyHeadersAssociated`.
- [`CCPPCheck::CheckLoaded`] checks what was loaded during the check, until nothing more is loaded
  `#!case TestCppLazyHeadersInCheck`.

So a unit names the same things as one that parses all of its headers `#!case TestCppLazyHeadersNames`, and a kept
check gives its expressions the same types `#!case TestCppLazyHeadersTypes`.  What it doesn't have is the names inside
header code it never uses: a header's own code is checked only in the units that use it
`#!case TestCppLazyHeadersOwnCode`.

Each thread that compiles units keeps one [`CCPP65UnitWorkspace`], an arena and allocators emptied for each unit, so a
unit's memory isn't allocated afresh and threads don't wait for each other's allocations.  A unit parsed with one gives
the same tree as without, and parsing the same unit again needs no more memory `#!case TestCppParserWorkspace`.

### What the parser checks

A rule that needs only the syntax is the parser's, so it is checked in every declaration whether or not anything
uses it: [`CCPPParser::CheckDeclSpecifiers`], [`CCPPParser::CheckClassMembers`], [`CCPPParser::CheckSpecialMember`],
[`CCPPParser::CheckAnonymousUnion`], [`CCPPParser::CheckTemplateDeclaration`] and [`CCPPParser::CheckDefaulted`].  A rule
that needs types is the semantic layer's, and is checked where the thing is first used (next section).  This split
came from the clause sweeps (2026-11-20 and 21): several invalid programs were accepted only because nothing used
the class or function that was wrong.

## Semantic layer

<!-- tests TestCPPContextFunction TestCPPContextWorking -->

[`CCPPUnit`] is one translation unit's meaning.  It was one class of a dozen jobs (605 functions on 2026-11-22); the
semantic layer plan moved each job into a part of its own that the unit holds and hands out:

| Part | Does |
|---|---|
| [`CCPPContext`] | Where the compiler is: template bindings, namespace, linkage, the function being written, whether there is a `this`, whether the operand is evaluated, what is being worked out.  Entered and left, never saved and restored by hand. |
| [`CCPPDiagnostics`] | Errors and warnings, quiet code, trials, kept and deferred errors. |
| [`CCPPBinder`] | What a call, a name, a member, a conversion or a construction means, decided once for the type checker and the IR front end; owns [`CCPPOverloads`] and asks [`CCPPAccess`]. |
| [`CCPPNames`] | Which class a name or its qualifiers mean, and whether lookup in a class finds a name more than once. |
| [`CCPPDeclarators`], [`CCPPFunctionDeclarer`] | Declarations to types; functions declared, their returns deduced, their declarations checked. |
| [`CCPPClasses`] | Classes made, their bases resolved, laid out ([`CCPPClassLayout`]) when first needed whole, `final` and `override` checked. |
| [`CCPPInstantiator`] | Templates: instances, specialisations, outside definitions, explicit instantiation; deduction is [`CCPPDeduction`] and [`CCPPPatternMatch`]. |
| [`CCPPArgumentBinder`] | The arguments of a template: each written, deduced or default one checked against its parameter and bound to it. |
| [`CCPPPacks`] | Parameter packs: the lists bound to them, their elements, and the patterns and argument lists that expand them. |
| [`CCPPClosures`] | Lambdas: each closure ([`SCPPLambda`]), its captures, its `operator()` and conversion, generic lambdas' instances. |
| [`CCPPConstantFolder`], [`CCPPConstants`] | Constant expressions (below). |
| [`CCPPExceptions`] | Exception specifications and what an expression may throw. |
| [`CCPPEnums`], [`CCPPStrings`], [`CCPPAttributes`], [`CCPPBuiltins`], [`CCPPDesugarings`] | Enums; string literals; attributes and `[[deprecated]]`; `__builtin_`s; and what the compiler makes once to stand for what was written (a range-for's variables, a literal's call, braces put back). |
| [`CCPPGlobals`], [`CCPPClassData`], [`CCPPMangler`], [`CCPPUnitData`] | Static data, start-up and exit lists; vtables, VTTs and type infos; labels; the unit's assembly other than code. |
| [`CCPPCheck`], [`CCPPWarnings`] | The checks of a unit as written (for the IDE, and the source file's unused code); the W65C816's 16 bit `int` warnings. |

A function entered in [`CCPPContext`] inside another gives the first back when it is left, with whether it has a
`this`; code written with no `this` inside a member function gets it back only when that is left, whatever is entered
and left inside it `#!case TestCPPContextFunction`.  What is being worked out is known by its kind, what it is of and
the template arguments there are: entering the same again is refused, and the same with other template arguments is
another thing.  A warning's check is one at a time, whatever the arguments `#!case TestCPPContextWorking`.

The plan finished on 2026-12-06 ([`SemanticLayerPlan.txt`], kept as the record its stages are cited by).  The unit
is now about 130 functions: the walk of the declarations, the queue of functions, the options, its tables of
variables and functions, the names it makes, and the getters of the parts it holds.  No part is its friend: each
keeps the pieces it works with (the diagnostics, the context, the types, the tokeniser), given in its `Init`, and
asks the unit only through its public functions.  Its source, the code review of 2026-11-21, is
[`SmellCheckFindings.txt`], which also fed [`ConsolidationPlan.txt`].

### Quiet code, trials and when an error is said

<!-- tests TestCPPContextUnevaluatedAndQuiet -->

Much of the semantic layer asks questions that may fail without the program being wrong: does this overload take
these arguments, is this a constant, can this template be instantiated (SFINAE).  So errors depend on where the
compiler is ([`CCPPContext::BeginQuiet`], [`CCPPDiagnostics`]):

- In **quiet** code an error is only noted: what is done there is judged by what it returns.  A declaration the
  compiler can't do yet is only an error where it is used.
- A **trial** is quiet code whose failing is its own ([`CCPPContext::EndTrial`] says if it failed).  Overload
  resolution and SFINAE are trials.  [`CCPPCompileStatistics`] counts them: their number is how the declarations
  phase's speed is measured (below).
- A **loud** part is said whatever is quiet around it: access errors, for example, are errors where they are and are
  said once for each place ([`CCPPDiagnostics::ReportOnce`]), even inside a trial, since they never change what a
  name means.
- What is worked out once and remembered keeps its errors with it ([`CCPPDiagnostics::BeginKeeping`]) and says them
  when the answer is wanted for good.  What is worked out once where errors are dropped (a class laid out, an
  instance made) **defers** them to the end of the unit ([`CCPPDiagnostics::Defer`]).

Quiet code begun inside quiet code is the same quiet code, failed when anything in it fails; a trial inside it fails
on its own.  An unevaluated operand inside another is the same operand.  Each is left in the order it was entered: one
left that wasn't the last thing entered breaks the context, which the unit reports
`#!case TestCPPContextUnevaluatedAndQuiet`.

### Type checker and IR front end

[`CCPP65TypeChecker`] works out the type of an expression, and what is wrong with it, without writing code; it walks an
expression the way [`CCPP65IRFrontEnd`] writes it, and its functions have the front end's names (`Value`, `Place`,
`Construct` ...), so a type and its code are found in the same place in both.  Both decide what a program means, and
where they disagree the IDE shows an error the build doesn't, or the other way round.  The rule since the clause
sweeps: a rule of the language goes in the binder ([`CCPPBinder`]) or a part of the unit, where both ask it, not in
one of them.  [`CCPPBinder::Bind`] is the one cascade that says what a call is.

The IDE's check ([`CCPPSemanticPass`], driving [`CCPPCheck`]) checks every function of the source files, called or
not, statements included (jumps, switches, returns); a build is the IR front end asking the checker for each
expression's type.  So a rule about declarations or copies that only the checker's statement walk asked was missed
in a build: such rules are asked from the front end's own construction paths too, or put in the binder.  The checker
gives the IDE what it needs to refactor: the type of each expression and how its place can be changed
([`CCPPUnitObserver`] is the hook; a build's observer hears nothing).  What the check does for the IDE, and its
tests, are on [the IDE's code model page](../../ide/design/code-model.md#semantic-pass).

What the check is known to get wrong of the conformance cases is listed in
`HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPConformanceChecked.h`: three cases, one of clause 11's
access rules and two of clause 20's type traits on incomplete classes.

What an expression is (its type, whether it is an object, an rvalue, a place) is worked out once in the type checker
([`CCPP65TypeChecker::Facts`]), for the function and template bindings it is worked out in, and everything else asks
it.  The check and a build agree on these too ("findings" are those of
[differential testing](differential.md#findings)):

- A template's instance that a checked call evaluates is checked aloud, as a build instantiates it ([temp.inst] 3).
  One only made quietly (in an unevaluated operand, or in a trial) is checked quietly.
- A class template's static member and a variable template's instance are defined by the check where an expression it
  evaluates names them ([`CCPPCheck::Evaluated`], [`CCPPCheck::CheckInstanceData`]), as a build defines those whose
  labels its code asks for ([temp.inst] 2).
- A `constexpr` local's value is worked out by the check as by a build ([`CCPP65TypeChecker::CheckConstexprLocal`],
  called from [`CCPPCheck::CheckLocal`]).
- A cast between pointers (or references) to two classes, where neither is the other's base or one is only
  declared, is a `reinterpret_cast` in both ([`CCPP65TypeChecker::CastReachesBase`],
  [`CCPP65IRFrontEnd::ReferenceCastPlace`]).
- A copy left out (a temporary of the class that initialises an object, is returned or is thrown) must be one that
  could be made: its constructor is looked for, and must be accessible and not deleted
  ([`CCPP65TypeChecker::ElidedCopy`], called from `Construct`, [`CCPPCheck::CheckReturn`] and
  [`CCPP65IRFrontEnd::ThrowExpression`]; [class.copy] 31, [except.throw] 5).
- Built without exceptions, the check refuses `try` as the build does.
- A statement's condition that is a class object is checked as a condition, by its conversion to `bool`
  ([`CCPP65TypeChecker::Condition`]), as the IR front end works it out.
- `K4 k = o`, where `o`'s conversion function makes the `K4`, has no constructor of `K4`'s to look for
  ([`CCPPBinder::CopyInitialises`]; finding 26).
- `k = o`, for a class with no `operator=` of its own, binds `o` to the parameter of the compiler's `operator=`
  ([`CCPPBinder::AssignedReference`], checked by [`CCPP65TypeChecker::AssignedThrough`]; finding 27).  The parameter
  is `const K4&` if `o`'s conversion function returns a `K4&`.  Otherwise it is `K4&&`, bound to what an
  `operator K4&&` of `o`'s returns, or to a temporary made from `o`.
- `k = n`, where a constructor of `K4`'s takes `n`, is `k = K4(n)`, moved from whatever `n` is
  ([`CCPP65IRFrontEnd::AssignedObject`]; finding 30).
- `noexcept` of either assignment asks the same parts: the parts' copy or move assignment, the conversion and the
  temporary's constructor ([`CCPPExceptions::ImplicitAssignmentMayThrow`]; finding 29).
- A conversion function used without being named must still be one that may be named where it is used, with its
  object's class naming it, as a call's function must ([`CCPPBinder::CheckConversionAccess`]; finding 28).  This is
  checked where the choice is used, not where it is made, as the binder also chooses in quiet trials.

## Declarations, and what is checked where

<!-- tests TestCPP65DeclarationsCounts TestCPP65DeclarationsHeaderClass TestCPP65DeclarationsHeaderAssignment
TestCPP65GeneratorQueueOrder TestCPP65DeclarationsThreadRole -->

The front end works as a C++ compiler on a large program must: it does only what is used.

- A class is laid out the first time it is needed whole (an object, `sizeof`, a member, a base); one used only
  through pointers never is.  Laying out declares every member function, which is the costly part
  ([`CCPPFunctionDeclarer`]).
- A function defined in a class, an inline function or a template is generated when first called.  They wait in the
  order they were first called, the functions each calls after everything already waiting
  `#!case TestCPP65GeneratorQueueOrder`.
- A class written in the unit's own source file is laid out where it is defined, so its `final` and `override` are
  checked even if nothing uses it ([`CCPPClasses::CheckVirtSpecifiers`], [`CCPPCheck::IsInSourceFile`]); a class in a
  header is checked by the first unit that needs it whole.  The same goes for function bodies:
  [`CCPPCheck::CheckUncalledFunctions`] checks the source file's uncalled definitions, never a header's, so a library's
  unused inline functions cost nothing.  A header's class that a unit only names isn't laid out there, so its wrong
  `override` is refused by the unit that makes one `#!case TestCPP65DeclarationsHeaderClass`.  Whatever asks a class
  about its members lays it out first: an assignment from its base, with the base's `operator=` taken by a `using`
  declaration, can be the first thing a unit does with the class `#!case TestCPP65DeclarationsHeaderAssignment`.
- BaseLib's thread marks ([`BaseLib/ThreadRole.h`], read by the IDE's ThreadRole check) compile to nothing, in a
  class, a namespace or a function's body; one naming a thread nothing declares is refused at the mark, as an
  expression the compiler can't read `#!case TestCPP65DeclarationsThreadRole`.
- A unit the builder compiles a second time (to inline across units) has already said everything it will say, so it
  skips the checks that only report ([`CCPPUnit::SetCompiledBefore`]).
- [`CCPPCheck::ReportNamedInstances`], the warning about classes that only name a template's instance, walks only the
  parts of the tree that hold a class key or a base's name ([`CCPPTokenMarks`]: for each token, how many marked
  tokens are before it, so "is one in this node" is two reads).

These are the result of the declarations speed work of 2026-11-21.  From 18 to 21 November the phase had grown from
about 6 s to 28 s, all of it two new checks: the named-instance walk over every node, and laying out every class a
header mentioned to check `override`.  Measured compiling TestSupportLib65's project for the W65C816 a unit at a time
(Release x64, `CompilerMeasure.py --compile --serial`):

| | Before | After |
|---|---|---|
| Declarations phase | 28.2 s | 6.4 s |
| Quiet trials | 6,265,360 | 1,728,988 |
| Class layouts | 246,098 | 90,472 |
| Named-instance nodes visited | 484,627,079 | 1,842,970 |
| The IDE's phases (preprocess to front end) | 70.2 s | 49.5 s |
| Whole compile | 149 s | 127 s |

The code written was the same byte for byte (4,201 listings compared), and every warning was still given, by fewer
units.  `TestCPP65Declarations` compiles a small project on both processors and asserts the layouts, nodes and quiet
trials as exact numbers, so a change that lays classes out early or walks the tree again fails a test
`#!case TestCPP65DeclarationsCounts`.  The plan,
[`DeclarationsSpeedPlan.txt`], is finished; it is kept only as the record code cites by step.

## Types

<!-- tests TestCPP65GeneratorTypesFoundAgain -->

Each fundamental type is a type of its own however wide ([`SCPP65Type`] has its integer kind): `int` and `long` are
different on the 65C64 though both are 32 bits, as are `short` and `int` on the W65C816.  Until 2026-11-18 the
compiler's types were its sizes.  Now each has its own identity, so they overload, specialise templates, are caught
and named apart, and labels use the Itanium codes ([Names](../inside.md#names)).  Promotions and the usual arithmetic
conversions go by rank ([`CCPP65Types::Promote`], [`CCPP65Types::Arithmetic`]).  Libc65's fixed width types are `int`
where `int` is that wide; the W65C816's 16 bit [`size_t`] is in
[W65C816 Back End Design](w65c816.md#widths-int-size-and-lsize).

A member function's `const` is part of its type.

`std::nullptr_t` is a type of its own too ([`CPP65TK_NullPointer`]).  It converts to any pointer or pointer to a
member, and to `bool` only where it directly initialises one or is tested
([`CCPP65TypeChecker::KeepsNullPointer`]).

[`CCPPTypeWriter`] is the one writer of a type as C++ text, for messages, `typeid` names and the IDE.  A type asked
for again is the one made first, not a copy: a class, an enum, a pointer to a member, a function type and the
`volatile` of each.  Function types that differ only in a parameter's `volatile` are one type
`#!case TestCPP65GeneratorTypesFoundAgain`.

A string literal is an array of `const` characters.  Its conversion to `char*` is still accepted, since the libraries'
g++ builds use `-Wno-write-strings`; the warning is a build switch, off by default.

## Templates, overloads and lambdas

<!-- tests TestCPP65IRTemplateInstances -->

Overloads are [`CCPPOverloads`]:

- Candidates are compared argument by argument ([`CCPPOverloads::CompareCandidates`]), and conversions of one rank by
  [over.ics.rank]'s tie-breaks.
- A template's instance competes with the declared functions and wins only where it is better.
  [`CCPPOverloads::FindConstructor`] does the same for constructors and constructor templates.
- Function templates are ordered by [`CCPPOverloads::MostSpecialised`].

Deduction is [`CCPPDeduction`].  Matching a partial specialisation's or an alias template's pattern against a type is
[`CCPPPatternMatch`], which defers what can't be deduced (`typename T::Type`) until the parameters are known.  SFINAE
is an instance declared on trial.

Two-phase lookup in an instance limits the overloads a name finds to those declared before the call, where the
template is written ([`CCPPOverloadScopes::LimitTo`]); a function found through the arguments' namespaces may be
declared anywhere.  A name that isn't qualified isn't looked for in a base that depends on a template parameter
([`CCPPScope::IsDependentBase`]), and a data member found only there is refused ([`CCPPBinder::InDependentBase`]).

A function template's instances are kept by the template: the same arguments are the one instance however often it
is called, and an explicit specialisation stands for its arguments `#!case TestCPP65IRTemplateInstances`.

A closure is an unnamed class made the first time its lambda is typed ([`CCPPClosures::GetLambda`]): a field for each
capture, an `operator()` that is `const` unless the lambda is `mutable`, and for a lambda that captures nothing a
conversion to a function pointer through a static invoker.  A closure in an inline function or a template is one type
in every unit: its functions and static locals are COMDAT, named for the function and the lambda's number in it.

### What each instance has of its own

An instance's members are the template's own symbols, worked out with the instance's bindings.  So what is each
instance's own is kept by the instance:

- A member class is kept by its enclosing instance ([`CCPPClasses::GetClass`]).
- An unnamed class is kept by the bindings.
- An enum in a template is a type for each instance ([`CCPPEnums::EnumType`], [`CCPPEnums::InstanceOf`]).  A class
  template's member enum, or a member class's, is its instance's; an enum local to a function in a template is that
  function instance's.

[`SCPP65Type`] keeps an enum's instance bindings, and the class or function that the mangler and [`CCPPTypeWriter`]
name it through (`S<long>::E`), so the functions and template arguments of different instances differ.  An enum named
through an instance (`S<long>::E`, `S<long>::E::A`, `s.A`, `decltype(s.e)::A`) is worked out with that instance's
bindings ([`CCPPDeclarators::NamedEnumType`], [`CCPPNames::QualifiedEnumerator`]).

A local class in a template is a class for each instance of its function, kept by the function's bindings
([`CCPPClosures::LocalBindings`]).  So are the classes nested in it, and the static locals its member functions name
([`CCPPClosures::EnclosingStatic`]).

Every local class and local enum, in a template or not, is named through the function it is in, as a closure is
([`CCPPMangler::AppendLocalScope`]): the function's label, then, after the first of its name in the function, its
number among the function's local types of that name.  So two functions' `struct L` have their own member functions
and vtables.

## Constant expressions

A constant is worked out two ways, the quick one first ([`CCPPConstantFolder`]):

1. The syntax tree is folded ([`CCPPConstantFolder::Fold`]): literals, enumerators, `sizeof`, `const` integers with
   constant initialisers and the operators on them.  The common case stays fast.
2. What the tree can't give (a `constexpr` call, a member of a constant object, a float) is run
   ([`CCPPConstantFolder::RunConstant`]): [`CCPPConstants`] writes the expression as the body of a function of no
   arguments, in IR, with front ends of its own that generate no code, and [`CIRInterpreter`] runs it, writing each
   `constexpr` function it calls the same way when asked and keeping it.

A constant is worked out by running the IR rather than by teaching the tree folder C++14's statements one at a time:
the IR already says loops, locals, assignments and returns, and the front end already writes it.  The interpreter
keeps memory as objects and pointers as an object and an offset, so it catches a read of what was never written or a
store outside its object.  Its integer arithmetic is the optimiser's folding, so the two can't disagree.

- Signed overflow is not a constant: the front end marks signed arithmetic ([`IRF_NoSignedWrap`]) for the interpreter.
- The limits are [implimits]': 512 nested calls and 1,048,576 full-expressions, counted at full-expression marks
  ([`IRF_FullExpression`]), both options ([`CCPPCompileOptions::muiConstantDepth`],
  [`CCPPCompileOptions::muiConstantSteps`]).
- A failure says why, with the `constexpr` calls it failed in ([`CCPPConstantFolder::ConstantError`]); a definition is
  checked as [dcl.constexpr] asks when it is defined ([`CCPPConstants::CheckDefinition`]).
- A `constexpr` global is its bytes as data ([`CCPPConstants::AppendData`]), so it has its value before any dynamic
  initialisation runs.
- Floats are worked out on the host; the conformance case ConstexprFloatAgrees runs awkward values on both targets
  with Libc65's soft float linked, and they agree.

[`ConstexprPlan.txt`] was built in full on 2026-11-16; it is kept only as the record code cites by
step.

## Classes, vtables, `typeid` and `dynamic_cast`

<!-- tests TestCPP65IRClassMembers -->

Classes without virtual bases are laid out as MSVC lays them out ([`CCPPClassLayout`]), because BaseLib reads and writes
its classes as raw bytes.  Virtual bases (2026-11-16) are laid out the Itanium ABI's way, offsets in the
vtable and not a pointer in the object, which is usually smaller: after the class's own part, once each, with
complete and base versions of constructors and destructors and a cut-down VTT, so a base being made or destroyed sees
its own virtual functions.  One difference from Itanium was kept: a nearly empty virtual base isn't made a primary base
sharing the vtable pointer, which would complicate construction vtables and thunks to save 4 bytes in rare classes.
Layouts were compared with `g++ -m32`'s and kept in `TestCPP65GeneratorVirtualBaseLayouts`.

A function that overrides a base class's virtual function without `override` or `final` is warned about, as g++'s
`-Wsuggest-override` does; a destructor isn't.  The warning is on by default (`mbWarnMissingOverride` in
[`CCPPCompileOptions`]).

A class keeps its own member functions ([`CCPPClass::mapcMembers`]), so another class's declared between them doesn't
hide its copy or converting constructor, an `explicit` constructor isn't a conversion, and its virtual functions
override in its vtable and a secondary base's.  Constructors inherited with `using B::B;` are the base's, but for those
whose parameters the class declares a constructor of its own `#!case TestCPP65IRClassMembers`.

Every vtable part ([`CCPPVtable`]) has two words before it: the distance from that vtable pointer to the object's start,
and the class's type info; before those, the distances to the part's virtual bases.  The vtable pointer still points at
the first function, so virtual calls don't change.  A type info starts with the type's C++ name and its kind's word
([`ECPP65TypeInfoKind`]); a class's has an entry of three words for itself and each base subobject (its type info, its
offset, and flags: reached publicly, virtual).  All of it is written by [`CCPPClassData`] as COMDAT, the same in every
unit, so a type info's address is its identity across units.  It costs 8 bytes a vtable part and a type info per
polymorphic class whether or not any `dynamic_cast` is used; the names cost the kernal 1,021 bytes (2026-11-18).

`dynamic_cast` (first to make BaseLib's [`Ptr::IsInstanceOfTemplateClass`] cheap) is a conversion when it casts to a
base, and `dynamic_cast<void*>` reads the distance to the top in place.  Otherwise it calls `R_DynamicCast`, a routine
written once into each unit that casts ([`CCPP65IRFrontEnd::DynamicCastRoutine`], [`CCPPGlobals::WriteDynamicCast`])
in a section the linker keeps one of, so no library has to be linked.  It searches the object's class's entries for
the target, refusing a base reached through a private one or found twice.  The first version wrote the search inline
at every cast; the routine is smaller: a function with one cast went from 423 to 451 bytes to 59 on the W65C816, and
from 188 to 202 to 34 on the 65C64.  A failed `dynamic_cast<T&>` traps without exceptions and throws [`std::bad_cast`]
with them.

A class whose destructor is virtual has one more virtual function, its deleting destructor
([`CCPP65IRFrontEnd::DeletingDestructor`], [`CCPPClass::mpcDeleting`]), so `delete` through a base frees with the
right class's `operator delete` and size (rather than by type info at run time).  Its call of the global
`operator delete` is a weak reference, so a program with virtual destructors and no heap still links.

## Exceptions

Exceptions were built 2026-11-18 to 20, behind a build option that is off by default
([`CCPPCompileOptions::mbExceptions`]): off, `throw` and `try` are errors and no program's bytes or cycles change, and
a program that wants them opts in.  What the option does and costs for a program is in
[Supported C++](../language.md#exceptions).  The IDE checks a file with its build configuration's options, made by the
build's own code.

The scheme is a second way out of each call.  A function that throws returns as it always does, with the carry flag
set; the caller tests the carry after any call that may throw and branches to code that destroys what it made and
then handles the exception or returns in the same way.  Nothing walks the stack, there are no tables and nothing is
saved when a `try` is entered.  Tables were rejected because the frames are irregular (the W65C816's frameless
functions, short exits and register stubs), and `setjmp` chaining because every scope with an object to destroy would
have to register, not only every `try`.  As ordinary branches in the IR, every exceptional edge is one the optimiser
already understands: `thrown` after a call and a fifth way for a block to end, `throw` (the IR side is
[Intermediate Representation](ir.md)).  A function declared `noexcept` costs its callers nothing, and the
interprocedural pass marks functions that can't throw so their calls aren't tested.

In the front end ([`CPP65IRFrontEndExceptions.cpp`]) what an exception must undo is a cleanup stack:
each entry (an object to destroy, the elements of an array made so far, a constructor's bases and members made so far,
memory from `new` whose constructor may throw, a handler being run, a static local's guard, a `try`'s mark) gets a
block, made only when asked for, that undoes it and jumps to the block of the entry below
([`CCPP65IRFrontEnd::Landing`]).  An entry is pushed only when its object's construction has finished: that rule had
to become true everywhere before any of it worked.  Exception specifications are [`CCPPExceptionSpec`], worked out by
[`CCPPExceptions`] (an implicit member's from its parts', [`CCPPExceptions::ImplicitExceptions`]).

The runtime is Libc65's ([`Libc65/exception.cpp`]): C functions the front end calls by name ([`__Throw`], [`__Match`],
[`__BeginCatch`], [`__EndCatch`], [`__Rethrow`], [`__Terminate`] and the rest), and `<exception>`, `<new>` and `<typeinfo>`.
Matching a handler reads the same type infos as `dynamic_cast`.  Assembly called from C++ in a program with exceptions
must be declared `noexcept`, as it leaves the carry as it falls; the build says which isn't.

- A function that returns without throwing returns with the carry clear.
- No exception crosses an interrupt or a kernal call.
- Dynamic exception specifications, `throw(...)` lists, are built.
- The scheme was made faster only where a change saved more than 5% in size or 2% in time, and no further once the
  65C64's stubs were shared.

[`ExceptionsPlan.txt`] was built in full (its stage 10 being the IDE's refactorings); it is kept only
as the record code cites by step.

## C++14 compliance

The aim (2026-11-19) is a freestanding C++14 implementation first and the standard library after.  No project uses the
C++ standard libraries or includes their source, and Libc65 stays the C library.  Compliance is measured by
`HCP65/Tests/TestCppCompiler65Lib/TestCppCompiler65Lib/TestCPPConformance.cpp`: groups of small programs, each
returning a number made of bits or required to be refused, run on both processors.  The clause groups were written
paragraph by paragraph from N4140, every case checked against `g++ -std=c++14 -pedantic-errors` first
(`HCP65/Tests/TestCppCompiler65Lib/Conformance/clauses.py`), the older stage groups against the Microsoft compiler.
The way a clause was done: measure, list the failures worst first (wrong code, valid code refused, invalid code
accepted), and fix those chosen from the list.  Where g++ and the standard's text disagree, g++ was followed and the
case left out.

Access control is enforced; what it broke in BaseLib and HCP65 was fixed with it (2026-11-15).

| Groups | State on 2026-12-25 |
|---|---|
| Clauses 2, 3, 4, 6 to 10, 12 to 14 and 16 | Every case passes on both processors. |
| Clause 11 | All but AccessFriendByNameOnlyRefused ([Access Control](../reference/access.md)). |
| Clause 5 | All but ConstantInactiveUnionMemberRefused on the 65C64 (the interpreter keeps bytes, not which union member is active; it is left unfixed). |
| Clause 15 (the Exceptions group, built with the option on) | All 180 pass. |
| Stage1 to Stage10, Works | The hand-written cases of the first C++11 and C++14 work: all pass. |

The gaps found since the sweeps, the checks owed on Windows and the freestanding headers are done:
[`Cpp14CompliancePlan.txt`] is the record the sources cite by item, and lists what was found since.  The
record of the first compliance work, its numbered questions and how each stage was built,
[`CppParserTodo.txt`], is kept only as the record the sources cite by number; its questions' answers
are on this page and in the reference, under their subjects.

Where the standard leaves the compiler a choice, it takes the answer most correct for the standard, whatever it
costs in speed:

- A static local's guard has three states, and reaching it while it is being made traps (`R_RecursiveInit`; [Objects
  at Run Time](../reference/objects.md#static-local-guards)).
- `thread_local` is static storage on its own exit list, run first.
- `typeid(x).name()` is the type's C++ name.
- A `const` integer of the enclosing scope may be used in a lambda without capturing it where it isn't odr-used.
- Static objects are destroyed at exit in reverse order of construction, interleaved with [`atexit`] functions.

The linker may drop an unused global that has a constructor, which is probably fine in most programs; the
`KeepUnusedObjects` build option keeps them ([Start-up and Exit](../reference/startup.md#unused-objects)).

Two of the Microsoft compiler's and C's leniencies are build options, off unless a project turns them on: `unsigned
int(3)`, a cast of more than one word, and C's conversions, which are a project's option, not decided by a file's
name ([Compile Options](../reference/options.md#casts-and-cs-conversions)).

Deliberately not as the standard says:

- Access control allows a little more: a class template's instances are one class, and a friend function is known
  by its name alone.
- As MSVC: `T&` takes an object with no name, and a forwarding `T&&` deduces an array or a function as a `const`
  pointer.
- Without the exceptions option there is no exception handling at all, and `new` that fails gives null.
- `delete[]` of elements with no destructor, and `::delete` of a polymorphic object, call the `operator delete` without
  a size, as [expr.delete] 10 allows.
- A nearly empty virtual base isn't a primary base (above).
- On the W65C816 `alignof` is 1 for every type `alignas` doesn't align ([W65C816 Code](w65c816.md)).

## Reference

The [reference](../reference/index.md) (2026-12-05 to 2026-12-06, finished at 2edee582b) states every rule a test
shows.  It has one page for each clause of N4140 and one for each part of the ABI.  Each page gives each rule in its
own words with its section, what N4140 leaves to the implementation and this compiler's answer, and the cases that
show it.  [Supported C++](../language.md) is the summary that links into it.

Every one of the compiler's tests (3,174 on 2026-12-22: the clause cases, the hand-written cases and the test
functions; the IDE's own parts are left out) is named under the section that states it.  The site build fails on a test with no home
(`Website/tools/check_test_coverage.py`), so a new test needs its section written.  Every citation of the tests and
pages was checked against N4140's text, and the wrong ones corrected.

The plan the reference was built from, [`CompilerDocsPlan.txt`], is kept as the record the site's
tools cite by step and decision, and for the bugs and questions found while the pages were written.

## Not done

- What the semantic layer plan left: the parts still ask each other through the unit's getters, not given their
  neighbours in `Init`; [`CCPPNames`]' `GetNameClass` keeps its own rules for a name's last component; the error list
  is still counted to learn whether a trial failed, where a resolver could return "none, and why"; and the expression
  record's cost in the types phase isn't won back.
- The C++ standard library beyond the freestanding headers: it stays a freestanding implementation.
- The semantic pass's list in `TestCPPConformanceChecked.h` (above).
- `__cplusplus` was to have a setting for `201703L` (2026-11-15); there is none.
- The declarations phase, after 2026-11-21's work, has only small costs left, none chased since:
  [`CCPPFunctionDeclarer`] walking every function of a name rather than its class's (0.6% of a compile at most), the
  named-instance finder's two passes over the tokens, and the IDE check's [`CCPPUndeclaredTypeFinder`] walk, never
  measured.  Not explained: `FindMemberTemplate` asked 93,730 times where it was 64,822 on 14 November, and 576
  quiet trials failing where 20 did.
- The look-ups' cost when the IDE checks many units (measured 2026-12-12; nothing done about it).  The HCP65 IDE's
  reference build loading nine solutions (2,321 files, Release x64, eight indexing threads, 340 s) spent 2,445 s of
  processor time under VTune, and about 28% of it in four functions: [`CCPPOverloads::FindFunction`] 275 s,
  [`CCPPOverloads::GetMemberTemplates`] 208 s, [`CCPPFunctionDeclarer::FindDeclared`] 146 s and
  [`CCPPFunctionDeclarer::CheckOverloads`] 48 s (each its own time, not its callees').  The host's `#!text malloc`
  and `#!text free` were 155 s and 116 s beside them, and [`CCPPSyntaxChildVisitor::NodesField`] 89 s.  These are
  the walks over every function of a name that the item above calls small in one compile; over a whole workspace's
  units they are the largest single cost of making the index.
- Exceptions: `std::throw_with_nested` doesn't tell a `final` class or one already a [`std::nested_exception`] from
  the others, and `std::rethrow_if_nested` needs a polymorphic class; a call that only passes an exception on isn't a
  jump (stage 9d's rest), and `nothrow` isn't worked out across the whole program (9e).
- The bugs found while the reference was written, and the questions they raised, listed in
  [`CompilerDocsPlan.txt`] and not yet fixed or answered.
- Some comments are older than the code: [`CCPPAccess`]'s says the protected rule ([class.protected]) isn't checked,
  but [`CCPPAccess::CheckProtectedObject`] checks it; [`CCPPErrors`]'s names a "65C64 generator" stage that is gone.
