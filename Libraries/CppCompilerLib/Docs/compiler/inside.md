# Inside the Compiler

A unit (one `.cpp` file) goes through these stages.  Everything up to the back end is the same
for both processors.

| Stage | Classes | Does |
|---|---|---|
| Preprocess | [`CCPPPreprocessor`], [`CPPHeaderCache`] | Includes, macros and conditional compilation, to a token stream. |
| Tokenise and parse | [`CCPPTokeniser`], [`CCPPParser`] | C++ tokens to a syntax tree ([`CCPPSyntaxTree`]), with names resolved to scopes and symbols. |
| Declarations and types | [`CCPPUnit`], [`CCPP65TypeChecker`] | Classes laid out, templates instantiated, overloads chosen, each expression's type worked out. |
| IR front end | [`CCPP65IRFrontEnd`] | Each function body written as [IR](ir.md), every local a frame slot. |
| Inline and optimise | [`CIRInliner`], [`CIROptimiser`], [`CIRInterprocedural`] | Slots whose address doesn't escape promoted to SSA temporaries; the IR made smaller and faster, the same for both processors. |
| Back end | [`CIRW65C816Backend`], [`CIR65Backend`] | IR to the processor's assembly text, with its own passes over the code. |
| Assemble | [`CAsmW65C816Assembler`], [`CAsm65C64Assembler`] | Assembly text to an object. |
| Link | [`CAsm65Linker`] | Every unit's object, Libc65 and the runtime, to the output file. |

[`CCPP65Builder`] runs these for every unit of a program, on several threads (one unit a thread),
then links them.

## Preprocessor

The preprocessor works on lines, as a C preprocessor does, and takes C++14's literals, digit
separators and binary ones among them.  It also takes C++17's `__has_include` and hexadecimal
floats, and `__VA_ARGS__` with the `, ##` rule.  `_Pragma` is read and ignored.  Raw string literals
are preprocessed as one token however many lines they take (`#!case LexRawStrings`).

Two things make compiling a whole library quick:

- **The header cache.**  A header's preprocessed tokens are kept, keyed by the macros it reads,
  so the next unit that includes it with the same macros doesn't preprocess it again.
- **Lazy headers.**  A header's declarations are indexed but only parsed when a unit first
  uses them, so a unit only parses the header code it needs.

The target's macros (`__W65C816__` or `__65C64__`, and `__LIBC65__`) come from the target; Libc65
is a system include directory.

## Parser

The parser builds a syntax tree of the whole unit, with each name looked up in the scope it is
used in.  The same parser drives the HCP65 IDE's syntax highlighting, Go to Declaration and
rename; the IDE checks a file by running the stages up to the type checker without writing any
code.

## Generator and type checker

[`CCPPUnit`] does the C++: it lays out classes, writes vtables and their thunks, instantiates
templates, chooses overloads and conversions, and decides which temporaries need destroying.  It
works the way a C++ compiler does, doing only what is used:

- A class is laid out the first time it is needed whole: an object, `sizeof`, a member or a base.
  A class used only through pointers is never laid out.
- Functions defined outside classes and not `inline` are written where they are defined.  Inline
  functions, functions defined in classes and template functions are written when they are first
  called.
- A class's vtable, and so its virtual functions, is written when an object of the class is first
  made.
- A `dynamic_cast` that has to look for its answer calls `R_DynamicCast`, a routine the compiler
  writes once into a program that casts, with the two classes' type infos; nothing from Libc65 is
  needed for it.  A cast to a base is a conversion, and `dynamic_cast<void*>` reads the vtable in
  place.
- A class whose destructor is virtual has one more virtual function, which the compiler writes: its
  deleting destructor (`_Class__opDeleting`), which destroys the object and frees it with the
  class's own `operator delete` and size.  `delete p` calls it through the vtable, so an object
  deleted through a pointer to a base is freed as its own class frees.  Its call of the global
  `operator delete` is a weak reference: a program that never deletes needn't have one.

So a header like `BaseLib/ArrayTemplate.h`, with all it includes, compiles as long as what the
program uses is supported.

[`CCPP65TypeChecker`] works out each expression's type for overload resolution and the IR front
end, and reports the errors in expressions.

### Names

C++ names become labels with their types in them, so units can declare different overloads of a
function and the linker still joins the right ones.

| C++ | Label |
|---|---|
| `int Add(int, int)` | `_Add__Fii` |
| `size_t Length(const char*)` | `_Length__FPKc` |
| `int32_t Sum(const int16_t*, uint16_t)` | `_Sum__FPKij` on the W65C816, `_Sum__FPKst` on the 65C64 |
| `main`, `extern "C"` functions | `_main`, `_name` |
| `void Reset()`, `N::Reset()` | `_Reset__Fv` at global scope, `_N__Reset` in a namespace |
| `CPoint::Move`, a member that isn't overloaded | `_CPoint__Move` |
| A constructor, destructor, vtable | `_Class__0`, `_Class__1`, `_Class__2` |
| `CArrayTemplate<int>::Add` | `_CArrayTemplate__T_i__Add` |
| `operator[]`, `operator+=` | `_Class__opIndex`, `_Class__opAddAssign` |
| A static function or global | As one that isn't static, but local to the unit's object |

Each type has a code of its own, however wide it is; the fundamental types' are the Itanium C++
ABI's: `v` void, `b` bool, `c` char, `a` signed char, `h` unsigned char, `w` wchar_t, `Ds` char16_t,
`Di` char32_t, `s` short, `t` unsigned short, `i` int, `j` unsigned int, `l` long, `m` unsigned
long, `x` long long, `y` unsigned long long, `f` float, `d` double, `e` long double, `P` pointer,
`R` reference, `K` const, `C` length and name for a class, `N` for an enum.  C++ keeps names with
`__` in them for the implementation, so no name of a program's looks like the parts the compiler
adds (`__F`, `__0`, `__T`); and every C++ name's label starts with `_`, which the labels the
compiler makes up don't: `L5` for a label in a function, `Str0` for a string literal, `R_` and
`R816_` for runtime routines.

On the W65C816 a function that takes arguments in registers has a second label with a suffix
naming where each argument word is (`_Sum__FPKij.axy`): see
[Calling Conventions](reference/calling.md#register-arguments).

## IR front end

[`CCPP65IRFrontEnd`] writes each function body as IR: every local as a stack slot, every
expression's value as a temporary, objects' constructors and destructors as calls.  It writes
global constructors (`R_Initialise<n>`) and destructors (`R_Finalise<n>`) the same way.  A function
using C++ it can't write is an error that names the compiler's own source line, which shows which
construct it was.

## Optimiser and inliner

The optimiser works on one function at a time, in rounds, until a round changes nothing.  The
target chooses the passes: the W65C816 runs every one and the 65C64 leaves out five that don't pay
on it.  Preferring size, both leave out the two that copy loops, and the 65C64 two more that make
code bigger to make it faster.  The
[Optimiser](optimiser.md) page describes each one.

The inliner puts small functions into their callers.  On both processors small functions are also
inlined *across units*: each unit's small functions are kept after it is compiled, and a unit that
called one before it was kept is compiled again at the end.  Functions that name a unit's own
symbols (its string literals, static globals and static functions) aren't shared.

## Back ends

Each back end turns IR into assembly text:

- [W65C816 Code](w65c816.md): places each value in the direct page frame, A, X or Y, splits
  32 and 64 bit operations into 16 bit pieces, and calls the runtime for most multiplies and
  divides (an 8 or 16 bit multiply reads a table of products in place:
  [the maths tables](reference/options.md#maths-tables)).
- [65C64 Code](65c64.md): allocates registers and pseudo registers, then passes over the text for
  the flags, register widths and a last peephole.

Both back ends then tidy their assembly: [Peephole Passes](peephole.md) describes each pass.

The assembly goes to the processor's assembler a line at a time, out of the store the compiler keeps
it in ([Files between the stages](#files-between-the-stages)).  With a listing directory set, it is
also written out as a `.lst` file with each C++ line as a comment, in a folder with the unit's
library's name.

## Building a program

<!-- tests TestCPP65JobsProject TestCPP65JobsBaseLib TestCPP65JobsUnitReports TestCPP65JobsFullPathSources
TestCPP65JobsNoTarget TestCPP65JobsAgainDefaultArguments TestCPP65JobsUnitsDirectory
TestCPP65JobsLibraryDirectory TestCPP65JobsLinkFromFiles TestCPP65JobsSameNames -->

A program compiled a unit at a time and one compiled by four threads are the same: the same map,
errors, warnings and bytes, on both processors (`#!case TestCPP65JobsProject`,
`#!case TestCPP65JobsBaseLib`).  Units parsed at the same time find fewer of their headers'
declarations already parsed by another unit, so they leave fewer of them [lazy](#preprocessor), but
write the same code.  A unit that called another's small function before that function was kept is
compiled again at the end ([the inliner](#optimiser-and-inliner)), however the units were shared out
between the threads.  It is generated again from the syntax tree it was parsed into, which its first
pass has added to: a member template defined outside its class has by then its declaration's default
arguments on its definition, marked as the declaration's so that they aren't taken for ones written
there ([`CCPPInstantiator::DeclaredDefaultArguments`], `#!case TestCPP65JobsAgainDefaultArguments`).

With a units directory ([`CCPP65Builder::SetUnitsDirectory`]), each unit's object is kept for the next
build, which compiles only the units that changed and those that inlined something that changed.  The
program, the listings and the warnings are the same as without the directory, whatever has changed since.
An object or a listing that is damaged or gone is made again (`#!case TestCPP65JobsUnitsDirectory`).
A library's units can be kept for every program that has it ([`CCPP65Builder::SetLibraryDirectory`]): a
program's first build takes those another program's build left, and is the same as if it had compiled them
(`#!case TestCPP65JobsLibraryDirectory`).  The objects are linked from the directory's files, which takes
less memory than holding them all, and may be linked again with another source
(`#!case TestCPP65JobsLinkFromFiles`).  Two libraries' units of one name, and two in one library's folders, are
kept apart, their listings too (`#!case TestCPP65JobsSameNames`).

Asked for, the builder reports each unit once as it finishes, by name, and again if it is compiled
again (`#!case TestCPP65JobsUnitReports`).  A project's sources may be named relative to its
directory, by their full paths, or by a path out of the directory and back: each is the same unit
([`CCPP65Builder::AddProjectSources`], `#!case TestCPP65JobsFullPathSources`).  A builder has no
target until its caller gives it one ([`CCPP65Builder::SetTarget`]): until then it adds and builds
nothing, and says so in its errors; so too with a target that has no linker, as the host's has none
(`#!case TestCPP65JobsNoTarget`).

## Files between the stages

Compiling, assembling and linking are stages of one program, [`CCPP65Builder`], which `hcp65build`
and the IDE both drive.  What one stage gives the next is partly in memory and partly in files:

| From | To | What | Where it is |
|---|---|---|---|
| Back end | Assembler | A unit's assembly | The spill store ([`CCPP65Assembly`]): in memory, or in the directory [`CCPP65Builder::SetSpillDirectory`] names |
| Back end | A person, the IDE | The same assembly with the C++ lines as comments | The listing, `BaseLib/Chars.lst`.  A build never assembles it |
| A `.asm` file, and the files it includes | Assembler | Hand-written assembly | The files themselves, a block at a time ([`CAsmFileSource`]) |
| Assembler | Linker | A unit's [object](reference/object-format.md) | With a units directory, a file, of which the linker reads what it needs.  Without one, memory |
| Assembler | Linker | The objects of assembly and of sources given as text | Memory |
| A unit | The units after it | Its small functions, to inline | Memory ([`CIRImports`]), and a record beside its object for the next build |

So the linker doesn't read listings: it joins objects, and each object was assembled from the text its
listing shows.  Assembling a listing gives the same object.  How the three stages could be three
programs is on [Self-Hosting](design/self-hosting.md#separate-programs).

## What gets measured

[`CCPPCompileStatistics`] counts and times each unit's compile: the phases (preprocess, tokenise,
parse, declarations, types, front end, inline, optimise, back end, code passes, assemble, link),
each optimiser pass's runs and changes, and how often the front end does its costlier work (an
expression's type worked out, a function chosen, a constant run, a class's bases walked).
The test suites print them with `TEST_PROJECT65_COMPILE_STATS`, and
`HCP65/Tests/CompilerMeasure.py` makes tables of them.
