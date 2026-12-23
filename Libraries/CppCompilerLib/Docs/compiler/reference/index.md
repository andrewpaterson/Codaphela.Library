# Reference

The reference says what the compiler does with a program: which programs it accepts and which it
refuses, what each one gives on each processor, and how the code it writes is laid out and called.
[Supported C++](../language.md) is the short version; these pages are the whole of it.

Every rule the compiler's tests show is written down, each with the tests that show it cited
beside it.  The language pages restate C++14's rules in their own words, with what this compiler
does where C++14 leaves the choice to it; where it differs from C++14; and what it adds.  The ABI
pages say, for both processors, what a program's data looks like in memory; how its functions are
called and named; what the generated code calls; and what the compiler writes for the assembler,
the linker and the IDE's debugger.  A reader can then tell what the compiler does with a program,
read its listings, write assembly that calls it or is called by it, and debug its code.

## Pages

| Group | Pages |
|---|---|
| Front matter | [Diagnostics](diagnostics.md): errors, warnings and the programs that are refused.  [Extensions](extensions.md): builtins, type traits, attributes, pragmas and C sources.  [Compile options](options.md). |
| The ABI | [Data layout](data.md), [calling conventions](calling.md), [names](names.md), [objects at run time](objects.md), [exception unwinding](unwinding.md), [runtime routines](runtime.md), [start-up and exit](startup.md), [assembly output](output.md), [debug records](debug.md), [listings and profiles](listings.md). |
| The language, a clause of C++14 a page | [Lexical conventions and the preprocessor](lexical.md) (clauses 2 and 16), [basic concepts](basic.md) (3), [standard conversions](conversions.md) (4), [expressions](expressions.md), [operators](operators.md), [casts, typeid, new and delete](casts-and-memory.md) and [constant expressions](constants.md) (5), [statements](statements.md) (6), [declarations](declarations.md) (7), [declarators](declarators.md) (8), [classes](classes.md) (9), [derived classes](derived.md) (10), [member access control](access.md) (11), [special member functions](special.md) (12), [overloading](overloading.md) (13), [templates](templates.md) (14), [exception handling](exceptions.md) (15) and the [language support library](library.md) (18, 20 and 29). |

How the compiler does its work (the IR, the optimiser and the back ends) is in the pages beside
the reference: [Inside the Compiler](../inside.md) and the ones after it.  Those pages aren't
needed to use the compiler.

## How to read it

C++14 is ISO/IEC 14882:2014.  The pages cite it by its free draft, [N4140](#n4140), and by its
sections' stable names and paragraphs: `[dcl.init] p7` is paragraph 7 of the section on
initialisers, 8.5.  N4140's text isn't repeated: each rule is said again, plainly, and its
examples are the tests' programs.

A test is cited as a link to its source: `DclConstexprVariable` is a conformance case, a small
program with the value its `main` must return on both processors, or one the compiler must refuse;
`TestCPP65IRMangledNames` is a test function, which compiles programs and checks what the compiler
made of them.  The conformance cases are run on both processors' simulators by
TestCppCompiler65Lib, and each is checked with g++ and on the host, so a case's value is C++14's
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

### N4140

ISO sells C++14 itself; N4140 is free.  It is the C++ committee's (WG21's) working draft of
2014-10-07, edited by Richard Smith: C++14's text with editorial fixes, since no change was voted
into the draft after the one approved as C++14 (N3936).  It can be read a section a page at
[timsong-cpp.github.io/cppwp/n4140](https://timsong-cpp.github.io/cppwp/n4140/).

| Part | What it has |
|---|---|
| Clause 1 | Terms, and what a conforming compiler must do |
| Clauses 2 to 16 | The language, from lexical conventions (2) to the preprocessor (16); [the pages](#pages) say which page has each clause |
| Clauses 17 to 30 | The library; the compiler needs only its language support parts: clause 18 and pieces of 20 and 29, on [the language support library](library.md) |
| Annexes A to E | The grammar, implementation quantities (limits), changes from C and C++03, deprecated features and the characters an identifier may use |
| Index of implementation-defined behavior | What each compiler must decide and document; this compiler's answers are [below](#implementation-defined-behaviour) |

A section has a number and a stable name: 8.5 is `[dcl.init]`.  The numbers move between
drafts and standards but the names don't, so the pages cite the names.  Each section's paragraphs
are numbered from 1.

N4140's terms for what a program does, from clause 1, are the ones these pages use:

| Term | Meaning |
|---|---|
| Ill-formed | The program breaks a rule.  The compiler must give at least one diagnostic for it, unless the rule says "no diagnostic required" ([intro.compliance] p1, p2). |
| Undefined behaviour | N4140 sets no requirements: whatever the program does then is allowed ([defns.undefined]). |
| Unspecified behaviour | One of the outcomes N4140 allows, and the compiler needn't say which ([defns.unspecified]). |
| Implementation-defined behaviour | The compiler's choice, which it must document ([defns.impl.defined]). |

## What the tests cover

Every test of the compiler has one home in these pages or in the pages on how the compiler works:
each conformance case, clause by clause and hand written, and each test function of
TestCppCompilerLib, TestCppCompiler65Lib and Libc65's tests.  A section names the tests it states in a hidden comment
under its heading, and the site's build checks that each test is named exactly once and that every
name is a test's.  A rule no test shows is written as the compiler does it.

The parts of the compiler only the IDE uses (its index of a solution's symbols, the highlighter,
the syntax blocks, the error list and the parser's recovery from errors) are described in the
[IDE's pages](../../ide/index.md), not here.

## Implementation-defined behaviour

N4140 indexes what C++14 leaves each implementation to define and say.  The table has every entry
of that index, in its order, with this compiler's answer and the page that gives it.  Libc65 has
only the language support library, so the entries on streams, locales, containers, threads and
the other headers it lacks are not provided.

| Entry | N4140 | The answer |
|---|---|---|
| `#pragma` | `[cpp.pragma]` | `once` and `pack` are acted on, any other ignored ([lexical conventions](lexical.md#pragmas)) |
| More date formats for `time_get::do_get_date` | `[locale.time.get.virtuals]` | Not provided: Libc65 has no `<locale>` |
| Alignment | `[basic.align]` | 1 on the W65C816; the type's size, at most 4, on the 65C64 ([data layout](data.md#alignment)) |
| Alignments past the fundamental types' | `[basic.align]` | Every power of two, given by `alignas` ([basic concepts](basic.md#alignment)) |
| Alignment of bit-fields in a class | `[class.bit]` | As MSVC's: a unit of the type's size, at its member alignment ([data layout](data.md#bit-fields)) |
| Allocation of bit-fields in a class | `[class.bit]` | As MSVC's: the lowest bits first, none straddling two units ([data layout](data.md#bit-fields)) |
| The arguments `basic_ios::failure` is made with | `[iostate.flags]` | Not provided: Libc65 has no `<ios>` |
| Whether `bind`'s placeholders can be assigned | `[func.bind.place]` | Not provided: Libc65 has no `<functional>` |
| An attribute with a namespace | `[dcl.attr.grammar]` | A `gnu::` one is the attribute without it; any other namespace's is ignored (tried) |
| Streams whose `pos_type` isn't `streampos` or `off_type` isn't `streamoff` | `[iostreams.limits.pos]` | Not provided: Libc65 has no iostreams |
| Attributes C++14 doesn't define | `[dcl.attr.grammar]` | Ignored, but for `used`, `noinline` and `weak` ([extensions](extensions.md#attributes)) |
| Bits in a byte | `[intro.memory]` | 8 ([data layout](data.md#fundamental-types)) |
| The value of a floating literal between two values | `[lex.fcon]` | The nearest, ties to even ([lexical conventions](lexical.md#floating-literals)) |
| Joining string literals of different prefixes | `[lex.string]` | Refused, but one with no prefix takes the other's ([lexical conventions](lexical.md#joining-strings)) |
| Conversions between pointers and integers | `[expr.reinterpret.cast]` | The pointer's 4 bytes as an unsigned number ([casts](casts-and-memory.md#pointers-and-integers)) |
| Source characters into the execution character set | `[lex.phases]` | Narrow: their UTF-8 bytes; wide: their code points ([lexical conventions](lexical.md#string-literals)) |
| Function pointers to object pointers and back | `[expr.reinterpret.cast]` | Converted, the address unchanged ([casts](casts-and-memory.md#reinterpret_cast)) |
| The default number of buckets of `unordered_map` | `[unord.map.cnstr]` | Not provided: Libc65 has no `<unordered_map>` |
| The default number of buckets of `unordered_multimap` | `[unord.multimap.cnstr]` | Not provided: Libc65 has no `<unordered_map>` |
| The default number of buckets of `unordered_multiset` | `[unord.multiset.cnstr]` | Not provided: Libc65 has no `<unordered_set>` |
| The default number of buckets of `unordered_set` | `[unord.set.cnstr]` | Not provided: Libc65 has no `<unordered_set>` |
| Defining `main` in a freestanding implementation | `[basic.start.main]` | Required: the start-up calls `_main` ([start-up and exit](startup.md#main)) |
| `__STDC__` | `[cpp.predefined]` | `1`, as g++ and clang have it ([lexical conventions](lexical.md#predefined-macros)) |
| `__STDC_VERSION__` | `[cpp.predefined]` | Not defined ([lexical conventions](lexical.md#predefined-macros)) |
| The class of the object `typeid` refers to | `[expr.typeid]` | [`std::type_info`] itself, a table of the type's ([objects at run time](objects.md#type-information)) |
| A diagnostic message | `[defns.diagnostic]` | A line, `File (line, column): message [token]` ([diagnostics](diagnostics.md#form-of-a-message)) |
| Whether equal string literals are one object | `[lex.string]` | One in a unit, two in two units, but one in all of them where they are in functions that units share ([assembly output](output.md#string-literals)) |
| Dynamic initialisation of static objects before `main` | `[basic.start.init]` | All of it is done before `main` ([basic concepts](basic.md#start-and-termination)) |
| Dynamic initialisation of `thread_local` objects before their first use | `[basic.start.init]` | The first thread's are done before `main`, with the globals; another thread's as it starts ([declarations](declarations.md#thread_local)) |
| `basic_filebuf::setbuf` with arguments that aren't zero | `[filebuf.virtuals]` | Not provided: Libc65 has no `<fstream>` |
| `basic_filebuf::sync` when there is a get area | `[filebuf.virtuals]` | Not provided: Libc65 has no `<fstream>` |
| `basic_stringbuf::setbuf` with arguments that aren't zero | `[stringbuf.virtuals]` | Not provided: Libc65 has no `<sstream>` |
| `ios_base::sync_with_stdio` after input or output | `[ios.members.static]` | Not provided: Libc65 has no `<ios>` |
| What `locale::global` does to the C locale | `[locale.statics]` | Not provided: Libc65 has no `<locale>` |
| A universal character name the execution set lacks | `[lex.ccon]` | None in a narrow literal; in a wide one, past `0xFFFF`, refused ([lexical conventions](lexical.md#character-literals)) |
| The `error_category` of errors from outside the operating system | `[value.error.codes]` | Not provided: Libc65 has no `<system_error>` |
| The exception a `shared_ptr` constructor throws | `[util.smartptr.shared.const]` | Not provided: Libc65 has no `<memory>` |
| Exceptions from library functions with no exception specification | `[res.on.exception.handling]` | None but those C++14 names; the C functions are `noexcept` (from the code) |
| The execution character sets | `[lex.charset]` | UTF-8, and UTF-16 for `wchar_t` ([lexical conventions](lexical.md#string-literals)) |
| The exit status | `[support.start.term]` | The value given, as it is ([start-up and exit](startup.md#returning-from-main)) |
| Extended signed integer types | `[basic.fundamental]` | None ([basic concepts](basic.md#fundamental-types)) |
| `time_put::do_put`'s text in the C locale | `[locale.time.put.virtuals]` | Not provided: Libc65 has no `<locale>` |
| A freestanding implementation's headers | `[compliance]` | Table 16's, and C's `.h` headers ([language support library](library.md#freestanding-and-hosted)) |
| What an interactive device is | `[intro.execution]` | The console, which [`stdin`], [`stdout`] and [`stderr`] use ([Libc65](../libc65.md#input-and-output)) |
| `main`'s linkage | `[basic.start.main]` | External: the public label `_main`, not mangled ([start-up and exit](startup.md#main)) |
| The linkage of the C library's names | `[using.linkage]` | C's, but [`signal`], [`raise`] and [`errno`] have C++'s (from the code) |
| Locale names | `[locale.cons]` | Not provided: Libc65 has no `<locale>` |
| How an included file is looked for | `[cpp.include]` | Beside the including files, then in the include directories ([lexical conventions](lexical.md#where-a-file-is-looked-for)) |
| The catalogue `messages::do_open` maps a name to | `[locale.messages.virtuals]` | Not provided: Libc65 has no `<locale>` |
| A header name to a header or a file | `[lex.header]` | A path from an include directory, its `.` and `..` taken out ([lexical conventions](lexical.md#where-a-file-is-looked-for)) |
| Source file characters to the basic source character set | `[lex.phases]` | Read as UTF-8; any of four line ends is a new-line ([lexical conventions](lexical.md#source-file)) |
| The message `messages::do_get` maps to | `[locale.messages.virtuals]` | Not provided: Libc65 has no `<locale>` |
| What an `asm` declaration means | `[dcl.asm]` | In a function's body, a routine of its own; refused outside one ([extensions](extensions.md#asm)) |
| What an attribute declaration means | `[dcl.dcl]` | Nothing: it is ignored ([declarations](declarations.md#left-to-the-implementation)) |
| Whether a character literal in `#if` may be negative | `[cpp.cond]` | It may: `'\xFF'` is -1 ([lexical conventions](lexical.md#what-if-works-out)) |
| The nesting limit of `#include` | `[cpp.include]` | 200 ([lexical conventions](lexical.md#implementation-limits)) |
| Threads in a freestanding program | `[intro.multithread]` | Several in a W65C816 program with the HCP65 kernal's threads; one otherwise ([atomics](library.md#atomics-atomic)) |
| Character literals' values in `#if` | `[cpp.cond]` | Their values in code ([lexical conventions](lexical.md#what-if-works-out)) |
| `main`'s parameters | `[basic.start.main]` | C++14's two forms; a program the HCP65 kernal runs gets its command line, and the compiler's own start-ups give no arguments ([start-up and exit](startup.md#its-arguments)) |
| A class object passed through `...` | `[expr.call]` | Refused, whatever its class ([expressions](expressions.md#variadic-calls)) |
| The physical source file characters | `[lex.phases]` | UTF-8 ([lexical conventions](lexical.md#source-file)) |
| `native_handle_type` and `native_handle` | `[thread.req.native]` | Not provided: Libc65 has no `<thread>` |
| The rank of an extended signed integer type | `[conv.rank]` | There are none ([basic concepts](basic.md#fundamental-types)) |
| The representation of `char` | `[basic.fundamental]` | 8 bits, signed, two's complement ([data layout](data.md#characters)) |
| The libraries a freestanding implementation needs | `[intro.compliance]` | Table 16's headers ([language support library](library.md#freestanding-and-hosted)) |
| `exception::what()` | `[exception]` | `"std::exception"` ([language support library](library.md#exception-handling-exception)) |
| A floating conversion between two values | `[conv.double]` | The nearest, ties to even ([standard conversions](conversions.md#floating-point-conversions)) |
| `>>` of a negative value | `[expr.shift]` | Arithmetic: `-8 >> 1` is -4 ([operators](operators.md#shift-operators)) |
| `bad_alloc::what()` | `[bad.alloc]` | `"std::bad_alloc"` ([language support library](library.md#when-there-is-no-memory)) |
| `bad_cast::what()` | `[bad.cast]` | `"std::bad_cast"` ([language support library](library.md#type-identification-typeinfo)) |
| `bad_exception::what()` | `[bad.exception]` | `"std::bad_exception"` ([language support library](library.md#exception-handling-exception)) |
| `bad_typeid::what()` | `[bad.typeid]` | `"std::bad_typeid"` ([language support library](library.md#type-identification-typeinfo)) |
| `char_traits<char16_t>::eof()` | `[char.traits.specializations.char16_t]` | Not provided: Libc65 has no `<string>` |
| `char_traits<char32_t>::eof()` | `[char.traits.specializations.char32_t]` | Not provided: Libc65 has no `<string>` |
| `type_info::name()` | `[type.info]` | The type as a program writes it, `N::Box<double>` ([objects at run time](objects.md#names)) |
| Where a `""` header is looked for | `[cpp.include]` | Beside the files that include it, then as a `<>` one ([lexical conventions](lexical.md#where-a-file-is-looked-for)) |
| Where a `<>` header is looked for | `[cpp.include]` | In each include directory in turn ([lexical conventions](lexical.md#where-a-file-is-looked-for)) |
| A linkage specification on a template | `[temp]` | Refused: every string but `"C++"` is C linkage, which no template has (tried) |
| Linkage specifications | `[dcl.link]` | Every string but `"C++"` is C linkage ([declarations](declarations.md#linkage-specifications)) |
| Escape sequences C++14 doesn't define | `[lex.ccon]` | Refused ([lexical conventions](lexical.md#escape-sequences)) |
| The order of the places a header is looked for | `[cpp.include]` | Libc65's directory, then the projects' include directories ([lexical conventions](lexical.md#where-a-file-is-looked-for)) |
| Whether `char` is signed | `[basic.fundamental]` | It is: -128 to 127 ([data layout](data.md#characters)) |
| `sizeof` of the fundamental types but the narrow characters | `[expr.sizeof]` | `int` is 2 on the W65C816 and 4 on the 65C64; the rest agree ([data layout](data.md#fundamental-types)) |
| Unwinding before [`std::terminate`] with no handler | `[except.handle]`, `[except.terminate]` | All of it, `main`'s locals too ([exception handling](exceptions.md#when-nothing-handles-it)) |
| Start-up and termination when freestanding | `[basic.start.main]` | The start-up initialises, calls `main` and ends as [`exit`] does ([start-up and exit](startup.md#start-up-code)) |
| `__func__`'s string | `[dcl.fct.def.general]` | The function's own name, as a `char*` ([extensions](extensions.md#function-name-__func__-and-its-family)) |
| Extended alignments in `aligned_storage` | `[meta.trans.other]` | Every power of two: `aligned_storage<4, 32>` is aligned to 32 (tried) |
| Over-aligned types | `[expr.new]`, `[allocator.members]`, `[temporary.buffer]` | `new` aligns to 8 only ([casts](casts-and-memory.md#alignment)); Libc65 has no `<memory>` |
| The multibyte encodings `char_traits` supports | `[char.traits.specializations.char]`, `[char.traits.specializations.wchar.t]` | Not provided: Libc65 has no `<string>` |
| `__DATE__` when the date isn't known | `[cpp.predefined]` | It always is: the local clock is read ([lexical conventions](lexical.md#predefined-macros)) |
| `__TIME__` when the time isn't known | `[cpp.predefined]` | It always is: the local clock is read ([lexical conventions](lexical.md#predefined-macros)) |
| The type of `array::const_iterator` | `[array.overview]` | Not provided: Libc65 has no `<array>` |
| The type of `array::iterator` | `[array.overview]` | Not provided: Libc65 has no `<array>` |
| The type of `ios_base::streamoff` | `[depr.ios.members]` | Not provided: Libc65 has no `<ios>` |
| The type of `ios_base::streampos` | `[depr.ios.members]` | Not provided: Libc65 has no `<ios>` |
| The type of [`ptrdiff_t`] | `[expr.add]`, `[support.types]` | `long` on the W65C816, `int` on the 65C64 ([language support library](library.md#types-cstddef)) |
| The type of `regex_constants::error_type` | `[re.err]` | Not provided: Libc65 has no `<regex>` |
| The type of [`size_t`] | `[support.types]` | `unsigned int`: 2 bytes on the W65C816, 4 on the 65C64 ([language support library](library.md#types-cstddef)) |
| The type of `streamoff` | `[char.traits.specializations.char]` | Not provided: Libc65 has no `<string>` or `<ios>` |
| The type of `streampos` | `[char.traits.specializations.char]` | Not provided: Libc65 has no `<string>` or `<ios>` |
| The type of `u16streampos` | `[char.traits.specializations.char16_t]` | Not provided: Libc65 has no `<string>` or `<ios>` |
| The type of `u32streampos` | `[char.traits.specializations.char32_t]` | Not provided: Libc65 has no `<string>` or `<ios>` |
| The type of `wstreampos` | `[char.traits.specializations.wchar.t]` | Not provided: Libc65 has no `<string>` or `<ios>` |
| The random numbers `random_shuffle` uses | `[depr.alg.random.shuffle]` | Not provided: Libc65 has no `<algorithm>` |
| An enumeration's underlying type | `[dcl.enum]` | The first of `int`, `unsigned int`, `long`, `unsigned long` and `long long` that holds it ([data layout](data.md#enumerations)) |
| A signal handler that isn't a plain function | `[support.runtime]` | Called as any function is ([language support library](library.md#signals-and-non-local-jumps)) |
| A character literal's value outside its type's range | `[lex.ccon]` | Refused: `'\x100'` ([lexical conventions](lexical.md#escape-sequences)) |
| `ctype<char>::table_size` | `[facet.ctype.special]` | Not provided: Libc65 has no `<locale>` |
| A literal of more than one character | `[lex.ccon]` | Its last four bytes, the first highest: `'AB'` is `0x4142` ([lexical conventions](lexical.md#character-literals)) |
| An integer converted to a floating value between two | `[conv.fpint]` | The nearest, ties to even ([standard conversions](conversions.md#integer-to-floating)) |
| A value too big for the signed type it converts to | `[conv.integral]` | Its low bits, two's complement: `(signed char)200` is -56 ([standard conversions](conversions.md#integral-conversions)) |
| A wide literal of more than one character | `[lex.ccon]` | As the narrow one, an `int`: `L'ab'` is `0x6162` ([lexical conventions](lexical.md#character-literals)) |
| A wide literal of a character the wide set lacks | `[lex.ccon]` | Refused, for one past `0xFFFF` ([lexical conventions](lexical.md#character-literals)) |
| The floating types' representations | `[basic.fundamental]` | IEEE 754 single and double; `long double` is a double ([data layout](data.md#floating-point)) |
| A pointer's representation | `[basic.compound]` | 4 bytes; on the W65C816 a 24 bit address, the top byte zero ([data layout](data.md#pointers-and-references)) |
| The values of a trivially copyable type | `[basic.types]` | Every bit of an integer is a value bit ([basic concepts](basic.md#object-and-value-representation)) |
| The `ATOMIC_..._LOCK_FREE` macros | `[atomics.lockfree]` | 2 for every type ([language support library](library.md#left-to-the-implementation)) |
| Relaxed or strict pointer safety | `[basic.stc.dynamic.safety]` | Relaxed ([basic concepts](basic.md#safely-derived-pointers)) |
| What `get_pointer_safety` returns under relaxed safety | `[util.dynamic.safety]` | Not provided: Libc65 has no `<memory>` |
| Whether a locale object is global or a thread's | `[locale]` | Not provided: Libc65 has no `<locale>` |
| Whether `basic_filebuf`'s move constructor copies the sequence pointers | `[filebuf.cons]` | Not provided: Libc65 has no `<fstream>` |
| Whether `basic_stringbuf`'s move constructor copies the sequence pointers | `[stringbuf.cons]` | Not provided: Libc65 has no `<sstream>` |
| Whether templates' definitions are needed as source | `[lex.phases]` | In the instantiating unit, but for an `extern template` ([templates](templates.md#explicit-instantiation)) |
| Unwinding when a `noexcept` is broken | `[except.terminate]` | The functions the exception left, not the `noexcept` one ([exception handling](exceptions.md#left-to-the-implementation)) |
| Whether `time_get::do_get_year` takes two-digit years | `[locale.time.get.virtuals]` | Not provided: Libc65 has no `<locale>` |
| Rounding between [`time_t`] and `time_point` | `[time.clock.system]` | Not provided: Libc65 has no `<chrono>` |
| Which library functions may be reentered | `[reentrancy]` | Those [Libc65](../libc65.md#reentrancy) lists: none that keeps memory of its own (the heap, [`rand`], files, [`gmtime`]) |
