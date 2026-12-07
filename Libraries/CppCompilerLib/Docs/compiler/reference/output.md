# Assembly Output

This page says what the assembly the compiler writes for a unit holds, on each processor: the
sections it puts code and data in and what each is called, the directives it writes, which labels
are public and which stay in the unit's object, how what several units share is written by each of
them and merged by the linker, how globals' values and string literals are written, and the
hand-written assembly that stands in for some C++ functions.  It is what a reader needs to read a
listing, and to write assembly that links with compiled C++.

The assembler's syntax is on its own pages: [Assembler](../../65c64/assembler.md) and
[Objects and Linking](../../65c64/linking.md) for both processors, and
[W65C816 Assembler](../assembler-w65c816.md) for what the W65C816's adds.  How the linker places
sections and what it writes is on [Linker and Outputs](../linker.md).  How a C++ name becomes a
label is on [Names](names.md).

## A unit's assembly

<!-- tests TestCPP65GeneratorAssembly -->

Each unit is compiled to one assembly text, assembled into one object.  The listing a build writes
for the unit ([Listings and Profiles](listings.md)) is that text with the source lines as comments.
In it:

- every function, global, static local, string literal and table is a section of its own, named
  for its kind and its label (`text._Add__Fii`, `data._gTotal`, `rodata.Str0`), so the linker can
  leave out whatever nothing refers to;
- the functions come first, in the order the unit writes them, then the data and the tables, and
  the string literals last;
- there is no `.org`: the linker places everything.

A function starts with its section, its binding and its label.  A function that takes arguments
in registers has two labels: the plain one, for callers that push every argument, and the register
entry, its label and a suffix ([Calling Conventions](calling.md)).  On the 65C64 the plain label
loads the arguments into registers and falls into the register entry
`#!case TestCPP65GeneratorAssembly`:

```text
		.section text._Add__Fii
		.global _Add__Fii
_Add__Fii:
		cpy B, [9 + S]
		cpy A, [5 + S]
		.global _Add__Fii.ab
_Add__Fii.ab:
		cpy X, A
		...
```

The W65C816 writes the same, with `.width` and `.relax` after the plain label:

```text
		.section text._Add__Fii
		.global _Add__Fii
_Add__Fii:
		.width (A, X), 16
		.relax
		lda [S + 6]
		tax
		lda [S + 4]
		.global _Add__Fii.ax
_Add__Fii.ax:
		...
```

A global is its section, its alignment, its binding, its label and its value.  `int gTotal = 5;`
is, on the 65C64:

```text
		.section data._gTotal
		.align 4
		.global _gTotal
_gTotal:
		.long 5
```

and on the W65C816, where `int` is 2 bytes and alignment 1:

```text
		.section data._gTotal
		.global _gTotal
_gTotal:
		.word 5
```

## Sections

<!-- tests TestCPP65GeneratorLazy TestCPPOutputSectionKinds TestCPPOutputStartUpSections -->

A section's name is its kind, a dot and the label of what it holds.  The kinds the compiler uses:

| Kind | Holds |
|---|---|
| `text` | Functions; thunks; the routines that make and destroy globals (`text.R_Initialise0`); runtime routines |
| `rodata` | String literals (`rodata.Str0`); vtables and type infos; the W65C816's tables; `R_Exceptions` |
| `data` | Globals, static data members and static locals with an initialiser; on the 65C64 also without |
| `bss` | W65C816 globals with no initialiser; static locals of a class type, guards, exit nodes |
| `init` | One entry each: the address of a routine that makes a global before `main` (`init.R_Initialise1`) |
| `fini` | The address of a routine that destroys a global after `main` (`fini.R_Finalise0`) |

Vtables here include VTTs and construction vtables, and type infos their names.  A
`const` or `constexpr` global is in `data`, not `rodata`: only what the compiler makes for itself
and string literals are read-only data (`#!case TestCPPOutputSectionKinds`).  This is on purpose.
C++14 says nothing of sections, and a program that writes to a `const` object, through a cast,
breaks [dcl.type.cv] p4 wherever the object is.

The options after a section's name:

| Option | Written for |
|---|---|
| `comdat` | What every unit that uses it writes ([What units share](#what-units-share)) |
| `associated data.label` | A global's `init` and `fini` entries and exit node, kept only with it (or `bss.label`) |
| `keep` | `__attribute__((used))` globals; `init` and `fini` with `KeepUnusedObjects`; `R_Exceptions`; start-ups |
| `resident` | The runtime routines a unit writes but `R_RunExitLists`, and the 65C64's start-up |
| `at address` | Only in the W65C816's own start-up: its reset vector and stub in bank 0 |

Each is in `#!case TestCPPOutputSectionKinds`, and the start-ups' in
`#!case TestCPPOutputStartUpSections`.  A resident section stays in memory when the 65C64 loads
functions lazily: the runtime routines are called with registers wider than the lazy loader keeps.
Programs whose functions are loaded from a drive as they are first called give the results they give
loaded whole, and only the units a run calls are loaded (`#!case TestCPP65GeneratorLazy`).
`KeepUnusedObjects` is on [Compile Options](options.md#unused-objects).  What the start-up does with
`init`, `fini` and `bss` is on [Start-up and Exit](startup.md).

### The two processors

The W65C816's start-up clears the bss, so a global with no initialiser takes no room in the
program: it is `.space`.  The 65C64's start-up clears nothing, so there such a global is in `data`
as zeros.  Only a global with no initialiser at all goes in the bss; `int g = 0;` is in `data` on
both.  `int gz;` is `.section data._gz`, `.align 4`, `.global _gz`, `_gz:` and `.long 0` on the
65C64, and on the W65C816:

```text
		.section bss._gz
		.global _gz
_gz:
		.space 2
```

Static locals of a class type, guards and exit nodes are in the bss on the 65C64 as well, which
there starts as whatever the memory held when the program was loaded.

A global's `.align` is its alignment ([Data Layout](data.md#alignment)): on the 65C64 4 for an
object of 4 bytes or more and for a class, 2 for one of 2 bytes, or what `alignas` asks; on the
W65C816 none, as alignment there is 1.  Every vtable, type info, `init` and `fini` entry and exit
node is aligned to 4 on both, so on the W65C816 none crosses the end of a bank.

## Directives

<!-- tests TestCPPOutputDirectives -->

The compiler writes these directives, and no others:

| Directive | Where |
|---|---|
| `.section name, options` | Before each function, global, table and string |
| `.global label` | A label other objects may use ([Labels](#labels-public-and-local)) |
| `.weak label` | A weak function's labels; a name the unit uses only if the program has it |
| `.align n` | Data of more than one byte's alignment |
| `.byte`, `.word`, `.long`, `.quad` | Data of 1, 2, 4 and 8 bytes |
| `.space n` | A bss item's bytes |
| `.width (A, X), 16` | W65C816 only: after each function's plain label, where A, X and Y are 16 bits |
| `.relax` | W65C816 only: after it, so a branch too far for its byte is made long |
| `.line`, `.fingerprint`, `.dfunction` and the other `.d` records | With debug records ([Debug Records](debug.md)) |

`.extern` is never written: a label a unit uses and doesn't define is an external one
(`#!case TestCPPOutputDirectives`).  A listing
adds comment lines, `; Test.cpp(14): ...`, before the code of each source line.  An `asm` statement
puts its own text in the unit ([Extensions](extensions.md)).

## Labels: public and local

<!-- tests TestCPP816NullPointerLabel TestCPPOutputLabelBindings -->

A label is public (`.global`) when another unit may name what it labels, and local to the object
otherwise:

| Labels | Binding |
|---|---|
| A function with external linkage, both its labels | `.global` |
| A function declared `__attribute__((weak))`, both its labels | `.weak` |
| A `static` function, or one in an unnamed namespace | local |
| A member function of a class without a name or in an unnamed namespace | local |
| A lambda's function, in a function only this unit writes | local |
| A global or static data member | `.global` |
| A `static` global, one in an unnamed namespace, a namespace-scope anonymous union | local |
| A static local of a function only this unit writes (`S0_n`, its guard `G0_n`) | local |
| A static local of an inline function or a template's instance | `.global` |
| A string literal (`Str0`) | local |
| A unit's `R_Initialise` and `R_Finalise` routines | local |
| Everything units share ([below](#what-units-share)) | `.global` |
| A place in a function's code (`L1`) | local |

A reference bound to a temporary has the temporary at a label of its own, `__Bound` after the
reference's (`_r__Bound`), public as the reference is: `.global` for a global reference, local for
a `static` one (`#!case TestCPPOutputLabelBindings`).

A namespace-scope `const` or `constexpr` variable is local, as a `static` one is: C++14 gives it
internal linkage ([basic.link] p3), unless it is `volatile`, `extern` or `inline`, or was declared
`extern` before, when it is `.global`.  So two units that each define `const int kSize = 3;` each
have their own `_kSize`, and one that defines `const int memcpy32 = 5;` links beside Libc65's
`_memcpy32`.  In a C build (C conversions) it is `.global`, as C gives a file scope `const`
external linkage ([Basic Concepts](basic.md#linkage-across-units)).

Each overload of a function has a label of its own, so they live side by side in one program:
`int Take(nullptr_t n, int* p)` is `_Take__FDnPi` and `int Take(void* pv, int* p)` is
`_Take__FPvPi` `#!case TestCPP816NullPointerLabel`.  A `std::nullptr_t` argument is passed as a
pointer is, and is a null one.

A unit names a routine weakly (`.weak _opDelete`) when its code calls the routine only if the
program has one: a deleting destructor's `operator delete`, in a program that may never delete.
Such a name the program doesn't define is 0 (`#!case TestCPPOutputLabelBindings`).

## What units share

<!-- tests TestCPP65GeneratorProject TestCPP65GeneratorSharedInline TestCPP816SharedInline -->

C++14 lets every unit that uses an inline function, a template's instance or a class's vtable
define it, and requires the program to have one of each ([basic.def.odr] p6).  The compiler has
each unit write what it uses, in a COMDAT section with a public label, and the linker keeps the
copy of the first object in the link that has it and drops the others with their labels
([COMDAT](../../65c64/linking.md#comdat)).  Each is then one thing at one address in the whole
program.  These are shared:

- inline functions: those declared `inline` or `constexpr`, and those defined in their class;
- variables declared `inline` (C++17's), with their initialisation
  ([Declarations](declarations.md#inline));
- every function of a template's instance, and its static data members (`data._C__T_i__m,
  comdat`);
- the special members the compiler writes for a class (`_D__0`, `_D__1`, `_D__opDeleting`);
- the static locals of a shared function, with their guards and exit nodes, and the closures of
  the lambdas in it, with their static locals and their conversions to function pointers;
- vtables, VTTs and construction vtables, type infos and their names
  ([Objects at Run Time](objects.md));
- thunks, and the routines the compiler writes (`R_Pure`, `R_BadCast`, `R_RecursiveInit`,
  `R_RunExitLists`, the W65C816's tables) and `R_Exceptions`.

A unit writes each of them once however often it uses it, and only if it uses it: an inline
function or a template nothing in the unit calls isn't written, and a class's vtable is written
by a unit that makes one of its objects.  A class without a name, or one in an unnamed namespace,
has its functions local to the unit; how its tables are labelled is on
[Objects at Run Time](objects.md#labels-and-equality-across-units).

`#!case TestCPP65GeneratorProject` is a project of three units, two of which call
`CArrayTemplateBase<CTestClass, CArrayBlock>::Get`.  Both write it, and the link map lists the
second unit's copy among the dropped sections (one line in the map, wrapped here):

```text
  text._CArrayTemplateBase__T_C10CTestClass_C11CArrayBlock__Get comdat
      text._CArrayTemplateBase__T_C10CTestClass_C11CArrayBlock__Get (TestClass.cpp)
```

`#!case TestCPP65GeneratorSharedInline` (and `#!case TestCPP816SharedInline` on the W65C816) has
two units include the same inline functions: a static local's count goes on across the two, a
lambda's static local too, and the function pointer a lambda converts to is the same from both.

```cpp
typedef int (*FTwice)(int);
inline int Counter(void) { static int s = 0; return ++s; }
inline FTwice Twice(void) { return [](int x) { return x * 2; }; }
```

The labels each unit writes for these are `_Counter__Fv`, `_Counter__Fv__S0_s`, `_Twice__Fv`,
`__Twice__Fv__L0____invoke` and `__Twice__Fv__L0__opConvert_PFiiE`, all global and COMDAT.

The linker keeps the first copy without comparing it with the others.  Two units that define an
inline function differently break [basic.def.odr] p6, which needs no diagnostic: the program has
the first unit's.

An `extern template` declaration stops a unit writing the instance's functions, other than the
inline ones: it uses another unit's, whose explicit instantiation writes them all
(`#!case TestCPP65GeneratorExternTemplates`, [Templates](templates.md)).

## Globals

<!-- tests TestCPP65GeneratorGlobals TestCPP816Globals TestCPPOutputGlobalValues -->

A global's value is written into its data when the unit is compiled, as far as it is a constant
([Start-up and Exit](startup.md#initialising-globals) says which are):

| Value | Written as |
|---|---|
| An integer, `bool`, character, enumeration | `.byte`, `.word`, `.long` or `.quad`, unsigned: `-2` is `.word 65534` |
| A `float` or `double` | its bits: `1.5f` is `.long 1069547520`, `0.5` is `.quad 4602678819172646912` |
| A null pointer | `.long 0` |
| A pointer to a global, function or string | `.long` and a label: `.long _gi`, `.long _Twice__Fi`, `.long Str3+1` |
| An array | each element in turn; what the initialiser leaves out is zeros: `char gac[10] = "ab";` is ten `.byte`s |
| A reference | `.long` and the label of what it is bound to |
| A `constexpr` variable, an object a `constexpr` constructor made | `.byte`s, a pointer in it `.long` and a label |
| Anything that isn't a constant | zeros, and an `init` entry for the routine that works it out |

Pointers are 4 bytes on both processors ([Data Layout](data.md#pointers-and-references)), so a
pointer is a `.long` on the W65C816 too.  A function's address in data is its plain label, the entry
that takes every argument pushed (`#!case TestCPPOutputGlobalValues`).  The W65C816 writes `int`
values as `.word`, as `int` is 2 bytes there.

A global made at start-up (a class object with a constructor, or a scalar whose initialiser isn't
a constant) is zeros in the data, or bss, with an `init` entry associated with it, and if it has a
destructor an exit node.  The routines run before `main` in the order of the definitions, and the
destructors after it, so they can't change what `main` returned `#!case TestCPP816Globals`.  For
`T gt(4);`, `T` with a `constexpr` constructor and a destructor, there is no `init` entry but a
`fini` one, and `gt` is written as `.byte`s (`#!case TestCPPOutputGlobalValues`).

A definition is refused when `#!case TestCPP65GeneratorGlobals`:

- an array is initialised by something other than a list or, for characters, a string;
- a string, with its end, has more characters than the array has elements, or a list more
  elements;
- the variable was declared with another type (`extern int v; long v = 1;`), in a block too;
- it is defined twice;
- an `extern` declaration in a block has an initialiser;
- it is qualified by a namespace that declares no such variable (`int N::w = 1;`);
- a namespace-scope anonymous union holds an anonymous `struct`.

And it may be a reference bound to a temporary (`const long& r = 7;`, `const B& r = D();`, the
temporary destroyed at exit), an array whose bound a later definition
gives (`extern int a[]; int a[3] = { 1, 2, 3 };`), or a `static` anonymous union, whose members are
one object labelled for its first member.

## Extern and unused objects

<!-- tests TestCPPOutputExtern -->

An `extern` declaration writes nothing (`#!case TestCPPOutputExtern`).  A unit that uses the
variable or function names its label, and the linker finds the definition in another object or in a
library; a name no object defines is a link error
([Linker and Outputs](../linker.md#missing-names)).

A unit writes every function and global it defines, used or not, `static` ones too: the linker
removes what nothing refers to
([Removing unused sections](../../65c64/linking.md#removing-unused-sections)).  An inline
function, a template's instance or a vtable is written only by a unit that uses it.  A global's
`init` and `fini` entries and its exit node are associated with its data, so a global the linker
removes isn't made or destroyed either ([Start-up and Exit](startup.md#unused-objects)).

## String literals

<!-- tests TestCPP816MergedStrings TestCPPOutputStringLiterals -->

A string literal is a `rodata` section of its own with a label local to the unit, `Str` and a
number, holding its bytes and its terminating zero as one `.byte` line.  A wide literal's
characters are little-endian and so is its zero: `u"hi"` is `.byte 104, 0, 105, 0, 0, 0` and
`L"w"` (`wchar_t` is 2 bytes) `.byte 119, 0, 0, 0` (`#!case TestCPPOutputStringLiterals`).

A unit writes each string once.  Two literals with the same bytes, in one function, in two, or in
a global's initialiser, are one string at one address, however long
`#!case TestCPP816MergedStrings`:

```text
		.section rodata.Str0
Str0:
		.byte 109, 101, 114, 103, 101, 100, 0
```

Bytes that differ only after a zero are another string: `"a\0b"` and `"a"` are two.  A literal is
never made the tail of another.  Different units have their own strings, local to each and not
COMDAT, so two units' `"merged"` are at two addresses (`#!case TestCPPOutputStringLiterals`):
whether distinct literals are distinct objects is the implementation's to say ([lex.string] p12).  A
string in an inline function is one address from every unit, as the program has one copy of the
function.

A local array initialised by a string is filled by code, and no string literal is written:
`char sz[256] = "x";` stores the `x` and zeroes the rest at once (`#!case TestCPP816SharedTables`).

## The W65C816's tables

<!-- tests TestCPP816SharedTables -->

Some of the W65C816's code reads a table: a byte's leading or trailing zeros, the bits of a shift
by a variable count, a byte divided by a constant.  The tables the runtime has (`R816_Clz8`,
`R816_Ctz8`, in Libc65's runtime) are the runtime's: every 64 bit `__builtin_clzll` and
`__builtin_ctzll` reads them, however many a program has, rather than each having its own
`#!case TestCPP816SharedTables`.  The tables the back end makes (`R816_Bits16`, `R816_Bits32`,
`R816_Bits64`, and `R816_UTable` or `R816_STable` and the divisor) are written into each unit
that reads them, in a `rodata` COMDAT section with a global label, so a program has one of each
([`CIRW65C816Runtime::AppendBitsTable`]).  [Runtime Routines](runtime.md) has the routines.

## Assembly in place of C++

<!-- tests TestCPP816MemSwp -->

Some units have hand-written assembly that stands in for part of their C++, for speed.

On the W65C816 a unit `X.cpp` may have `XW65C816.asm` beside it.  With the assembly units on (the
default, [Compile Options](options.md#assembly-units-and-the-soft-float)) the builder adds it with
the unit, found by its name ([`CCPP65Builder::AddAssemblyUnit`]), and `__W65C816_ASSEMBLY__` is
defined, so the C++ it replaces is left out by `#if`.  BaseLib's FAT units and Libc65's
`softfloat.cpp` (whose assembly also has `math.cpp`'s functions) have one each
(`#!case TestCPP816AssemblyUnitsFound`).

Libc65's `string.cpp` has no C++ on the W65C816 but [`strstr`]: its functions are
`stringW65C816.asm`'s (the 32 bit count ones, [`memcpy32`], and the bit array finders) and
`stringW65C816_16.asm`'s ([`memcpy`] and the others with [`size_t`] counts), always.  On the
65C64 `string.cpp` and `softfloat.cpp` are empty too, and `string.asm` and `softfloat.asm` are units
a project lists.  BaseLib's [`MemSwp`] is left out for the W65C816 as well: `stringW65C816.asm`
has [`MemSwp32`], run for every length from 0 to 40 and 255 to 257, both buffers swapped and the
bytes after them unchanged `#!case TestCPP816MemSwp`.

Assembly that stands in for a C++ function defines what the compiled function would:

- its label, which for a C++ function is the mangled one: `MemSwp32(const void*, const void*,
  unsigned long)` is `_MemSwp32__FPKvPKvm`, and an `extern "C"` function is `_` and its name,
  `_memcpy32`;
- with register arguments, both labels, the plain stack entry (for function pointers, vtables and
  other assembly) and the register entry with the suffix the declaration's arguments give it,
  `_MemSwp32__FPKvPKvm.ax`;
- both `.global`, in sections of its own choosing (not COMDAT), each entry starting with
  `.width (A, X), 16`;
- the arguments, results and registers kept as [Calling Conventions](calling.md) says.

The compiler's tests check this: each label an assembly unit defines is one its C++ would define,
register suffix and all, and each C++ function the assembly calls is one the C++ calls
(`#!case TestCPP816AssemblyReplacesCPlusPlus`); each register entry of the string assembly is the
one a call of its declaration uses (`#!case TestCPP816AssemblyStringEntries`).  A declaration whose
parameters change changes its register suffix, and the assembly's old entry would no longer link.
