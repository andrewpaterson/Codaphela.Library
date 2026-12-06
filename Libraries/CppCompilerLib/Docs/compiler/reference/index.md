# Reference

The reference says what the compiler does with a program: which programs it accepts and which it
refuses, what each one gives on each processor, and how the code it writes is laid out and called.
[Supported C++](../language.md) is the short version; these pages are the whole of it.

Every rule is written down that the compiler's tests show, each with the tests that show it cited
beside it.  The language pages restate C++14's rules in their own words, with what this compiler
does where C++14 leaves the choice to it, where it differs from C++14, and what it adds.  The ABI
pages say, for both processors, what a program's data looks like in memory, how its functions are
called and named, what the generated code calls, and what the compiler writes for the assembler,
the linker and the IDE's debugger.  A reader can then tell what the compiler does with a program,
read its listings, write assembly that calls it or is called by it, and debug its code.

## The pages

| Group | Pages |
|---|---|
| Front matter | [Diagnostics](diagnostics.md): errors, warnings and the programs that are refused.  [Extensions](extensions.md): builtins, type traits, attributes, pragmas and C sources.  [Compile options](options.md). |
| The ABI | [Data layout](data.md), [calling conventions](calling.md), [names](names.md), [objects at run time](objects.md), [exception unwinding](unwinding.md), [runtime routines](runtime.md), [start-up and exit](startup.md), [assembly output](output.md), [debug records](debug.md), [listings and profiles](listings.md). |
| The language, a clause of C++14 a page | [Lexical conventions and the preprocessor](lexical.md) (clauses 2 and 16), [basic concepts](basic.md) (3), [standard conversions](conversions.md) (4), [expressions](expressions.md), [operators](operators.md), [casts, typeid, new and delete](casts-and-memory.md) and [constant expressions](constants.md) (5), [statements](statements.md) (6), [declarations](declarations.md) (7), [declarators](declarators.md) (8), [classes](classes.md) (9), [derived classes](derived.md) (10), [member access control](access.md) (11), [special member functions](special.md) (12), [overloading](overloading.md) (13), [templates](templates.md) (14), [exception handling](exceptions.md) (15) and the [language support library](library.md) (18, 20 and 29). |

How the compiler does its work, the IR, the optimiser and the back ends, is in the pages beside
the reference: [Inside the Compiler](../inside.md) and the ones after it.  Those pages aren't
needed to use the compiler.

## How to read it

C++14 is ISO/IEC 14882:2014.  The pages cite it by the draft that became it, N4140, and by its
sections' stable names and paragraphs: `[dcl.init] p7` is paragraph 7 of the section on
initialisers, 8.5.  N4140's text isn't repeated: each rule is said again, plainly, and its
examples are the tests' programs.

A test is cited as a link to its source: `DclConstexprVariable` is a conformance case, a small
program with the value its `main` must return on both processors, or one the compiler must refuse;
`TestCPP65IRMangledNames` is a test function, which compiles programs and checks what the compiler
made of them.  The conformance cases are run on both processors' simulators by
TestCppCompilerLib, and each is checked with g++ and on the host, so a case's value is C++14's
answer and not only this compiler's.

An answer that differs between the processors gives both.  The two differ most in their sizes:

| | W65C816 | 65C64 |
|---|---|---|
| `int` | 16 bits | 32 bits |
| [`size_t`] | 16 bits | 32 bits |
| Pointers | 4 bytes, a 24 bit address | 4 bytes |
| `alignof` | 1 for every type | the type's size, at most 4 |

[Data layout](data.md) has the rest.  Some compile options change the language or the ABI: whether
exceptions are compiled, whether C's conversions are taken, how arguments are passed.  Unless a
page says otherwise it describes the default options; [compile options](options.md) says what each
option changes.

## What the tests cover

Every test of the compiler has one home in these pages or in the pages on how the compiler works:
each conformance case, clause by clause and hand written, and each test function of
TestCppCompilerLib and of Libc65's tests.  A section names the tests it states in a hidden comment
under its heading, and the site's build checks that each test is named exactly once and that every
name is a test's.  A rule no test shows is written as the compiler does it.

The parts of the compiler only the IDE uses, its index of a solution's symbols, the highlighter,
the syntax blocks, the error list and the parser's recovery from errors, are described in the
[IDE's pages](../../ide/index.md), not here.
