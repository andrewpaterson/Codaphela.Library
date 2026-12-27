# Extensions

C++14 reserves every name that has two underscores, or starts with an underscore and a capital, to
the implementation ([global.names] p1).  The compiler uses some of them for what it adds to the
language: builtin functions; type traits; `__restrict`; the names of the function being compiled;
and the keywords of g++ and the Microsoft compiler that the project's headers, and the system
headers the IDE reads, are written with.  It also takes attributes, `asm` and `#pragma pack` in ways
C++14 leaves to it, and has two compile options that let in what C++14 refuses: C's conversions, for
sources written in C, and the Microsoft compiler's casts of more than one word.

What is here is the compiler's: it is the same on both processors unless a section says otherwise.
[Supported C++](../language.md#extensions) has a short table of the most used of these.

## Builtin functions

<!-- tests TestCPPExtensionsRefusedBuiltins -->

A call of a name that starts `__builtin_` is a call of the builtin, whether or not anything
declares the name; a declaration of it (a header's, for g++) changes nothing.  The compiler knows
these:

| Builtin | Result | Arguments | In a constant expression |
|---|---|---|---|
| `__builtin_clz(x)`, `__builtin_clzl(x)`, `__builtin_clzll(x)` | `int` | `unsigned int`, `unsigned long`, `unsigned long long` | On the 65C64 only |
| `__builtin_ctz(x)`, `__builtin_ctzl(x)`, `__builtin_ctzll(x)` | `int` | as `clz` | On the 65C64 only |
| `__builtin_popcount(x)`, `__builtin_popcountl(x)`, `__builtin_popcountll(x)` | `int` | as `clz` | Yes |
| `__builtin_expect(e, c)` | `e`'s type, promoted | any | Yes |
| `__builtin_unreachable()`, `__builtin_trap()` | `void` | none | No |
| `__builtin_ia32_pause()` | `void` | none | No |
| `__builtin_memcpy(d, s, n)` | `void*` | `void*`, `const void*`, [`size_t`] | No |
| `__builtin_bcd_add(d, s, w, c)`, `__builtin_bcd_subtract(d, s, w, c)` | `unsigned int` | two pointers, `unsigned int`, `unsigned int` | No; the W65C816 only |
| `__builtin_huge_val()`, `__builtin_inf()` | `double` | none | Yes |
| `__builtin_huge_valf()`, `__builtin_inff()` | `float` | none | Yes |
| `__builtin_nan(s)`, `__builtin_nans(s)` | `double` | a string | Yes |
| `__builtin_nanf(s)`, `__builtin_nansf(s)` | `float` | a string | Yes |
| `__builtin_alloca(n)` | | | Refused |

The type traits, `__builtin_offsetof` and `__underlying_type` take types, so are not functions:
they have sections of their own [below](#type-traits).

A builtin is given exactly the arguments its row has, each converted to the type the row gives
it; another count is refused.  Any other `__builtin_` name (`__builtin_bswap16`,
`__builtin_va_start` ...) is refused as a builtin the compiler doesn't have, and so is
`__builtin_alloca`: a frame's size is fixed when the function is compiled, and the W65C816's stack
is small, so memory that lives as long as a call is [`malloc`]'s.
`#!case TestCPPExtensionsRefusedBuiltins` has each refusal on both processors.

### Counting bits

<!-- tests TestCPP816Builtins TestCPP816BitTables TestCPP816CountZeros -->

`__builtin_clz` counts the zero bits above the highest set bit of its argument, `__builtin_ctz`
the zero bits below the lowest, and `__builtin_popcount` the set bits.  Each converts its argument
to its operand type first, `unsigned int` for the plain form, `unsigned long` for the `l` form
and `unsigned long long` for the `ll` form, and counts that many bits:

| Form | W65C816 | 65C64 |
|---|---|---|
| plain (`unsigned int`) | 16 bits | 32 bits |
| `l` (`unsigned long`) | 32 bits | 32 bits |
| `ll` (`unsigned long long`) | 64 bits | 64 bits |

So `__builtin_clz(0x4000)` is 1 on the W65C816 and 17 on the 65C64.  Of 0, `clz` and `ctz` are
the operand's width in bits (g++ leaves them undefined): `__builtin_ctzl(0)` is 32 and
`__builtin_clzll(0ULL)` 64 on both processors, `__builtin_clz(0)` 16 on the W65C816 and 32 on the
65C64.  `#!case TestCPP816CountZeros` checks `clz` and `ctz` of every 16 bit value and of thousands
of 32 and 64 bit ones against loops; `#!case TestCPP816BitTables` checks each single bit and its
neighbours.

How they are counted:

- On the W65C816 `clz` and `ctz` of 16 and 32 bits call the runtime routines `#!text R816_Clz16`,
  `#!text R816_Clz32`, `#!text R816_Ctz16` and `#!text R816_Ctz32` ([Runtime Routines](runtime.md)).
  Of 64 bits the value is halved until it is a byte, adding the bits of each half that is all
  zeros, and the byte's count is read from the runtime's 256 byte tables (`#!text R816_Clz8`,
  `#!text R816_Ctz8`).
- On the 65C64 the value is halved in the same way down to 16 bits, then a loop shifts it until a
  set bit comes out (at most 15 times).
- `popcount` is a loop on both, clearing the lowest set bit until none is left.

`popcount` is worked out in a constant expression on both processors, and `clz` and `ctz` on the
65C64.  On the W65C816 a constant expression that calls `clz` or `ctz` is refused, as it calls a
runtime routine the compiler doesn't run.

### `__builtin_expect`, `__builtin_unreachable` and `__builtin_trap`

<!-- tests TestCPPExtensionsTrapAndPause -->

`__builtin_expect(e, c)` is `e`, promoted (an `int` from a `bool`).  `c`, which g++ takes as the
value `e` most likely has, is never evaluated and changes nothing: the compiler doesn't lay code
out by it.  This is on purpose, so a `c` with side effects has none here.  It is a constant
expression when `e` is one.

`__builtin_unreachable()` and `__builtin_trap()` are the same: where either is reached the
processor stops (`stp`, on both processors).  g++ takes `__builtin_unreachable()` as a promise and
writes nothing for it.

`__builtin_ia32_pause()`, which code for x86 spins with, is no code at all.
`#!case TestCPPExtensionsTrapAndPause` shows the three on both processors.

### `__builtin_memcpy` and `#!text memcpy` copied in place

<!-- tests TestCPP65IRMemcpy -->

`__builtin_memcpy(d, s, n)` copies `n` bytes from `s` to `d` and returns `d`, as Libc65's
[`memcpy`] does.  It needs no declaration.  `n` is a [`size_t`]: 16 bits on the W65C816, so a
longer copy there is Libc65's [`memcpy32`].

When `n` is a constant from 1 to 64 (1 to 8 where the build prefers size, `PreferSize`, about the
size of the call's own code), the bytes are copied by loads and stores where the call is, in the
widest pieces that fit, up to the processor's (7 bytes on the 65C64 are 4, 2 and 1; on the W65C816,
whose A holds 16 bits, 2, 2, 2 and 1).  Otherwise it is a call of Libc65's [`memcpy`].
`#!case TestCPP65IRMemcpy` checks both, and that both return `d`.  An object's copy follows the same
rule, but on the W65C816 calls the runtime's `#!text R816_CopyBytes`, which an interrupt handler may
call ([Runtime Routines](runtime.md#object-copies); `#!case Diff03ObjectCopies`,
`#!case Diff03LargeObjectCopies`).  In a constant expression an object's copy is written out
whatever its size, as the IR interpreter that works it out calls nothing
(`#!case Diff03ConstantObjectCopy`).

The same is done for a call of any function named `#!text memcpy` with a constant count in that
range, however it was declared: it is not called.  A program's own global `#!text memcpy` is called
only for other counts; the C library's functions' names and signatures are the implementation's
([extern.names] p4).  The compiler does this for a function of the name in a namespace as well,
which it shouldn't: `N::memcpy(&a, &b, 4)` copies 4 bytes, or is refused if its arguments aren't
pointers.

### Packed BCD

<!-- tests TestCPP816BCDBuiltins -->

`__builtin_bcd_add(d, s, w, c)` adds `w` 16 bit words of packed BCD (four decimal digits a word, the
least significant in the low nibble) at `s` to those at `d`, the least significant word first, with
a carry in `c` of 0 or 1, and returns the carry out.  `__builtin_bcd_subtract(d, s, w, c)` subtracts
them, `c` being the borrow.  Both use the W65C816's decimal mode, through the runtime routines
`#!text R816_BcdAdd` and `#!text R816_BcdSubtract`; with `w` 0 nothing is changed and `c` is
returned.  BaseLib's [`BCDAdd`] and [`BCDSubtract`] ([`BaseLib/IntegerHelper.h`]) are these builtins
on the W65C816 and C++ elsewhere, and `#!case TestCPP816BCDBuiltins` checks the two give the same
words and carries.

The 65C64 has no decimal mode: there either builtin is refused, with a message that names
BaseLib's functions.

### Floating point constants

<!-- tests TestCPPExtensionsFloatConstants -->

`__builtin_huge_val()` and `__builtin_inf()` are `double` infinity, `__builtin_nan("")` a quiet NaN
and `__builtin_nans("")` a signalling one; their `f` forms are `float`.  Each is a constant.  The
NaNs are positive: the quiet one is `0x7FF8000000000000` (`0x7FC00000` as a `float`), and the
signalling one has the quiet bit clear and the bit below it set, `0x7FF4000000000000` (`0x7FA00000`
as a `float`), as g++'s has.  The string, a payload in g++, is ignored: `__builtin_nan("5")` is the
same quiet NaN.  `#!case TestCPPExtensionsFloatConstants` checks each one's bits on both processors.
Libc65's `<math.h>` makes [`HUGE_VAL`], [`HUGE_VALF`], [`INFINITY`] and [`NAN`] of them.

## Type traits

<!-- tests TypeTraits* TestCPP65IRTypeTraits TestCPP816TypeTraits MetaPolymorphicVirtualBase
MetaTraitsAskAccess* -->

The compiler answers g++'s and the Microsoft compiler's type traits, which a library's
`<type_traits>` is written over.  Each is written like a call, its arguments types, and is a `bool`
constant: it can be used anywhere a constant can, in `static_assert`, an array's bound or a template
argument, and in a template with dependent types, a pack expanded in it
(`__is_constructible(T, Args...)`).  A class a trait names must be defined where the trait is
written, except for the category traits (`__is_class`, `__is_union`, `__is_enum`) and for
`__is_base_of`'s base, as in C++14 ([`<type_traits>`](library.md#type-traits-type_traits)).
`#!case TypeTraitsClasses`, `#!case TypeTraitsRelations` and `#!case TypeTraitsTrivial` show most of
them; `#!case TestCPP65IRTypeTraits` asks each of a class, a union, an enum and `int`.

| Trait | True when |
|---|---|
| `__is_class(T)` | `T` is a class or struct, not a union. |
| `__is_union(T)` | `T` is a union. |
| `__is_enum(T)` | `T` is an enumeration, scoped or not. |
| `__is_empty(T)` | `T` is a class or a union with no data members, no virtual functions, no virtual bases and no base that isn't empty.  C++14's `is_empty` is false for a union, and true for a class whose only members are bit-fields of width 0, which this is false for. |
| `__is_polymorphic(T)` | `T` is a class that declares or inherits a virtual function; a virtual base alone doesn't make it so (`#!case MetaPolymorphicVirtualBase`). |
| `__is_abstract(T)` | `T` is a class with a pure virtual function that nothing has overridden: `#!case TestCPP816TypeTraits`'s class that overrides its base's is not. |
| `__is_final(T)`, `__is_sealed(T)` | `T` is a class declared `final`. |
| `__has_virtual_destructor(T)` | `T` is a class whose destructor is virtual. |
| `__is_trivially_copyable(T)`, `__has_trivial_copy(T)` | Copying, moving, assigning and destroying a `T` is only its bytes: not a reference, and a class (or array of one) whose copy and move constructors, assignments and destructor are the compiler's and run nothing, and that has no vtable. |
| `__is_trivially_constructible(T, Args...)` | `T` can be made of `Args` and nothing the program or the compiler writes runs: `T` isn't a class, or `Args` is empty and making a `T` runs no constructor, or `Args` is a `T`, or an object of a class derived from it, and the constructor chosen for it copies its bytes ([Copying and moving](special.md#copying-and-moving)). |
| `__has_trivial_constructor(T)` | `T` isn't a class, or its default constructor is trivial ([Default constructors](special.md#default-constructors)). |
| `__is_trivially_destructible(T)`, `__has_trivial_destructor(T)` | `T` isn't a class, or destroying one runs no destructor. |
| `__is_trivial(T)` | Trivially copyable, and its default constructor is trivial. |
| `__is_standard_layout(T)` | `T` isn't a reference, and if a class has no vtable, no reference member, standard layout members and bases, and its members in only one class of its hierarchy ([class] p7).  C++14 also wants one access for all the data members and no base of the first member's type, which this doesn't check. |
| `__is_pod(T)` | Trivial and standard layout. |
| `__is_literal_type(T)`, `__is_literal(T)` | `T` is a literal type ([basic.types] p10), as `constexpr` needs. |
| `__is_base_of(B, D)` | `B` and `D` are classes and `B` is `D` or a base of it, private or ambiguous ones too ([meta.rel]). |
| `__is_convertible_to(From, To)`, `__is_convertible(From, To)` | A `From` converts to a `To` without a cast, by a constructor or conversion function that may be named where the trait is written. |
| `__is_constructible(T, Args...)` | A `T` can be made of `Args`: `__is_constructible(T)` is whether it can be made with no arguments, from where the trait is written: by a constructor or conversion that may be named there. |
| `__is_assignable(T, U)` | A `U` can be assigned to a `T` (`T` usually a reference: `__is_assignable(B&, B)`), by an `operator=` that may be named where the trait is written. |
| `__is_trivially_assignable(T, U)` | It can, and no `operator=` the program or compiler writes runs: `T` isn't a class, or `U` is the same class and the `operator=` chosen for it assigns only its bytes. |

The three that ask what can be done, `__is_constructible`, `__is_assignable` and
`__is_convertible_to`, choose the function as the statement would and then ask whether it may be
named, so a private or protected one makes them false (`#!case MetaTraitsAskAccess`), and a
specialisation chosen by one is chosen so (`#!case MetaTraitsAskAccessChoose`).  In the class itself, a
class nested in it or a friend of it, its private members count, as in g++, though C++14 asks as from
a place unrelated to the types ([meta.unary.prop] p3, `#!case MetaTraitsAskAccessWhereTheyAre`).

A trait of a type that isn't a class (a fundamental type, a pointer) gives what the type has:
`__has_trivial_constructor(int)` and `__is_trivial(int)` are true, `__is_class(int)` and
`__is_empty(int)` false.  `__is_trivially_destructible(int&)` is true; `__is_trivially_copyable`
and `__is_standard_layout` of a reference are false.

Any other name that starts `__is_` or `__has_` written like a call, `__is_same(T, U)` among them,
and g++'s `__builtin_types_compatible_p`, is refused as a trait the compiler doesn't have.  A name
of that form that the program declares itself is the program's.

### `__underlying_type`

<!-- tests UnderlyingType -->

`__underlying_type(E)` is a type: the underlying type of the enumeration `E` (see
[Supported C++](../language.md#types) for an enum's type when it doesn't fix one).
`#!case UnderlyingType` takes it of `enum E : short` and `enum class F : unsigned char`.  It is
written where a type is, `__underlying_type(T)` in a template too, and naming anything but an
enumeration is refused where it is used.

## [`offsetof`]

<!-- tests OffsetofBuiltin* TestCPPExtensionsOffsetof -->

`__builtin_offsetof(T, m)` is the bytes from the start of a `T` to its member `m`, a [`size_t`]
constant, as g++'s ([support.types] p4).  `T` is a defined class, struct or union, and `m` a data
member's name, or a path further in as g++ takes it: `p.a[2]` is the third element of the array
`a` of the member `p`, each name looked up as a member of the class of the one before it, each
index an integer constant.  `#!case OffsetofBuiltinMember` checks each form, in `static_assert`
too.  Refused:

- a name that is no member of the class (`#!case OffsetofBuiltinNoMember`), a member function, or
  a static data member, which has no place in each object (`#!case OffsetofBuiltinStatic`);
- a bit-field, and a member of a virtual base, whose place differs from object to object;
- an index that isn't a constant (`#!case TestCPPExtensionsOffsetof` has these three).

An offset depends on the processor: for `struct S { char c; long l; short a[3]; }`,
`offsetof(S, l)` is 2 on the W65C816 and 4 on the 65C64, and `offsetof(S, a[2])` 10 and 12
([Data Layout](data.md)).

Libc65's `<stddef.h>` defines `offsetof(type, member)` in C's old way, as the address of the member
of an object at address 0.  The compiler works that out as the same constant, so it too can be
used in a constant expression: `#!case TestCPPExtensionsOffsetof` uses it in `static_assert` and as
an array's bound.

## Attributes

<!-- tests TestCPPExtensionsAttributes TestCPPExtensionsAttributesAnyDeclaration -->

An attribute can be written as C++11's `[[name]]` (or `[[gnu::name]]`), as g++'s
`__attribute__((name))` or as the Microsoft compiler's `__declspec(name)`, and `__name__` is the
same as `name` in each.  On a function or variable it may come before the declaration among its
specifiers, after the declarator, after a function's parameters, or among its qualifiers.  Four
change what the compiler makes:

| Attribute | Meaning |
|---|---|
| `deprecated`, `deprecated("why")` | A warning wherever what it marks is used outside its declaration: a function, a variable, a data member, a class, an enumeration, an enumerator or a typedef.  The warning has the string, if there is one ([dcl.attr.deprecated]; `#!case DclAttributeDeprecated`). |
| `used` | On a global variable: it is linked though nothing names it, so its constructor runs (a global that registers itself).  Without it, and without the `KeepUnusedObjects` option ([Compile Options](options.md#unused-objects)), such a global goes with whatever else nothing refers to. |
| `noinline` | On a function: it is never inlined into its callers, wherever the attribute is written (`#!case TestCPP816NoInline`), and on any of its declarations, as in g++ and Clang. |
| `weak` | On a function, on any of its declarations: its label is weak (`.weak`), so a definition of it in another unit takes its place when the program is linked.  So it is never inlined, and nothing its body does is assumed of a call (that it writes no memory, that it doesn't throw), as in g++.  Libc65's replaceable `operator new` and `operator delete` are defined this way, so a program's own replace them ([replacement.functions]). |

Every other attribute is taken and does nothing ([dcl.attr.grammar] p5).  Among the standard ones
these are `noreturn`, `carries_dependency`, `fallthrough`, `nodiscard` and `maybe_unused`
(`#!case DclAttributeNoreturn`, `#!case DclAttributeUnknownIgnored`).  Among the others they are
g++'s `packed`, `aligned`, `always_inline` and `section`, and the Microsoft compiler's `align`,
`dllexport` and the rest.  So a class's layout is changed only by `alignas` and
[`#pragma pack`](#pragma-pack), never by an attribute.  g++'s asm labels,
`int f(void) __asm__("_f");`, are taken and ignored too: the function keeps its own label.

Two tests check what attributes do and don't do:

- `#!case TestCPPExtensionsAttributes` runs a global marked `used` in each spelling.  It runs a
  weak function replaced by another unit's, called through a pointer and directly, and kept without
  it.  It has classes with `packed` and `aligned` that are the size and alignment they are without.
- `#!case TestCPPExtensionsAttributesAnyDeclaration` says `noinline` and `weak` only on a
  function's definition, or only on a declaration after its first.  It finds the calls kept and the
  label weak.

`__extension__`, which g++'s headers put before declarations and expressions, is ignored.

## `__restrict`

<!-- tests TestCPP816Restrict TestCPP816RestrictParameter TestCPPExtensionsRestrictIgnored -->

`__restrict` (or `__restrict__`) after the `*` of a pointer, `T* __restrict p`, is C's `restrict`:
while the pointer is in use, what is reached through it is reached no other way, by another
pointer, a global's name or a variable.  The optimiser can then keep a value read some other way
in a register across stores through the pointer, and take loads out of loops.  It is a promise the
program makes: if it is broken, the program reads values that are out of date.
`#!case TestCPP816Restrict` breaks it on purpose, and gets `0x303` with `__restrict` and `0x100`
without.

It is taken on:

- a global pointer variable: what it points at is reached through it alone while the program
  runs;
- a function's pointer parameter (one of its first 32): while the function runs
  (`#!case TestCPP816RestrictParameter`).  A function inlined into its caller loses it.

Anywhere else, on a local pointer, a member, a reference or the pointer a pointer points at, it is
taken and ignored: `#!case TestCPPExtensionsRestrictIgnored` breaks the promise through a local and
through a member, and gets `0x100` as without it.  It isn't part of the type: `int* __restrict` is
`int*`, for overloading, templates and `decltype`.  C's own spelling, `restrict`, is not a keyword,
even in [C sources](#c-sources).

## Other compilers' keywords

<!-- tests TestCPPExtensionsKeywords -->

The tokeniser knows these keywords of g++ and the Microsoft compiler:

| Keyword | Is |
|---|---|
| `__inline`, `__inline__`, `_inline`, `__forceinline` | `inline`.  `__forceinline` doesn't make the optimiser inline the function. |
| `__const`, `__const__`, `__volatile`, `__volatile__`, `__signed`, `__signed__` | `const`, `volatile`, `signed`. |
| `__thread` | `thread_local`. |
| `__nullptr`, `__null` | `nullptr`.  `__null` is g++'s [`NULL`]. |
| `__wchar_t` | `wchar_t`. |
| `__int8`, `__int16`, `__int64` | `char`, `short`, `long long`, with `signed` and `unsigned` as those take them. |
| `__int32` | The type of 4 bytes: `int` on the 65C64, `long` on the W65C816. |
| `__typeof__(x)`, `__typeof(x)` | `decltype(x)`, on purpose.  Of an expression in brackets it is a reference, as `decltype` is: `__typeof__((i))` of an `int i` is `int&`, where g++'s is `int`. |
| `__asm`, `__asm__`, `_asm` | `asm` ([below](#asm)). |
| `__attribute__`, `__declspec`, `__extension__` | See [Attributes](#attributes). |
| `__pragma(...)` | The Microsoft compiler's `#pragma` in a macro: [below](#pragma-pack). |
| `__cdecl`, `__stdcall`, `__fastcall`, `__thiscall`, `__vectorcall` (and `_cdecl` ...), `__w64`, `__ptr32`, `__ptr64`, `__unaligned` | Taken and ignored: a call is always the processor's one convention ([Calling Conventions](calling.md)). |

`#!case TestCPPExtensionsKeywords` checks the integer types on both processors, and calls functions
declared `__cdecl`, `__stdcall` and `__fastcall`, one through a `__cdecl` pointer.

`__alignof` and `__alignof__` are known but refused where they are used: write `alignof`.
`__uuidof` is refused.  `__int128` and `__float128` are names of types, so system headers parse,
and a variable of either is refused.

## Function name: `__func__` and its family

Inside a function each of these names is a string of the function's name ([dcl.fct.def.general]
p8 has `__func__`; the others are g++'s and the Microsoft compiler's):

| Name | Is | In `int CName::Get()` |
|---|---|---|
| `__func__`, `__FUNCTION__` | The function's own name | `"Get"` |
| `__PRETTY_FUNCTION__`, `__FUNCSIG__` | Its class's name, `::` and its name; not its parameters | `"CName::Get"` |
| `__FUNCDNAME__` | Its label ([Names](names.md)) | `"_CName__Get"` |

`#!case TestCPP65GeneratorConversions` checks each of them.  A constructor's and a destructor's
name is the class's (`"S"`, without the `~`), an operator function's and a lambda's is
`"operator"`, and a function template's instance's is the template's name, without its arguments.
This is on purpose, and differs from g++, whose `__func__` is `"~S"` in the destructor and
`"operator+"` in `operator+`.
Outside any function each is `""`.

`__FUNCTION__`, `__FUNCSIG__` and `__FUNCDNAME__` are string literals, as the Microsoft compiler
has them: they join the literals beside them (`__FUNCTION__ ".x"` is `"Get.x"`), and `sizeof` is
their length and the zero.  A wide literal can't be joined to them: `L"a" __FUNCTION__` is
refused.  `__func__` and `__PRETTY_FUNCTION__` are not literals but values of type `char*`, which
isn't what C++14 says: `__func__` is a `static const char[]` array, so `sizeof(__func__)` is its
length and the zero, not a pointer's 4 bytes, and `&__func__` is its address, which the compiler
refuses.

## `asm`

<!-- tests TestCPPExtensionsAsm -->

`asm("text");` (or `__asm__`, with `volatile` after it or not) in a function's body is assembly
([dcl.asm] p1 leaves its meaning to the implementation).

The text, its adjacent narrow strings joined, becomes a routine of its own, written after the
unit's functions, which the statement calls.  Its lines are split at each newline and at each `;`.
On the W65C816 the routine starts with A and X 16 bits wide (`.width (A, X), 16`) and ends with
`rtl`; on the 65C64 it ends with `ret`.

The compiler takes the statement as a call of a function it can't see, which doesn't throw.  The
call may change what any call may ([Calling Conventions](calling.md)) and keeps what a call keeps.
The assembly is apart from the function's code, so it can't name the function's locals, and what
it leaves in the registers is lost.

`#!case DclAsmStatements` has statements of joined strings and `asm volatile`.
`#!case TestCPPExtensionsAsm` checks the routine's code and its call on both processors (a line
after a `;` keeps the space that followed it).

```{.cpp .no-check}
void Wait(void)
{
	asm("nop; nop");	//Two nops in a routine Wait calls.
}
```

Refused: an `asm` declaration outside a function, and g++'s extended `asm` with operands after a
`:` (`#!case TestCPPExtensionsAsm`).

## Pragmas

The preprocessor reads `#pragma` lines, `_Pragma("...")` and the Microsoft compiler's
`__pragma(...)` ([Lexical Conventions](lexical.md)).  Two pragmas do anything: `#pragma once`, which
is the preprocessor's, and `#pragma pack`.  Any other is ignored, unknown ones too, as [cpp.pragma]
p1 allows, and so is any pragma written with `_Pragma`, `pack` too.

### `#pragma pack`

<!-- tests TestCPPExtensionsPragmaPack -->

`#pragma pack(n)` limits the alignment of each member of the classes defined after it to `n`
bytes, as the Microsoft compiler does; a member already aligned to less is left as it is.  Its
forms:

| Form | The pack from here |
|---|---|
| `#pragma pack(n)` | `n`. |
| `#pragma pack()` | None: each member is aligned as the processor aligns it. |
| `#pragma pack(push, n)` | `n`, the pack before it saved. |
| `#pragma pack(push)` | Unchanged, and saved. |
| `#pragma pack(pop)` | The last one saved, which is taken off (none if nothing is saved).  A number after `pop` is ignored. |

`__pragma(pack(n))` and the rest are the same.  A class has the pack in force where its body is
written, and keeps it however it is used.  `alignas`, on the class, a member, or a member's or a
base's class, is kept whatever the pack.

What a pack changes depends on the processor ([Data Layout](data.md)).  On the 65C64 a member is
aligned to its size, so `#pragma pack(1)`, `(2)` and `(4)` change classes with wider members:
`struct { char c; long l; }` is 5 bytes with `pack(1)`, 6 with `pack(2)` and 8 without.  On the
W65C816 no member is aligned to more than 2 bytes, so only `#pragma pack(1)` changes anything: the
same class is 5 bytes with it and 6 without, and `pack(4)` or `pack(8)` do nothing.
`#!case TestCPPExtensionsPragmaPack` takes each form, and `_Pragma("pack(1)")`, which changes
nothing, through such a class on both processors.

## C sources

<!-- tests TestCPP816CConversions TestCPPExtensionsCSources -->

A source written in C is compiled by the same compiler, as C++14, with C's conversions added.  Which
sources are C is a project's compile option, `CConversions`
([Compile Options](options.md#casts-and-cs-conversions)), not a file's name: every source of a
project with it is compiled this way, and a `.c` file in a project without it is C++
([`CCPPUnit::IsCSource`]).  `__cplusplus` is still defined.  What it lets in, each refused in C++14:

| C allows | C++14 refuses it in |
|---|---|
| A `void*` converts to a pointer to any object without a cast: `int* pi = malloc(n);`, and as a call's argument.  Not to a pointer to a function, nor dropping a `const`. | [conv.ptr] p2 |
| A number converts to an unscoped enum's type without a cast, by `=`, `+=`, in an initialiser and as a call's argument: `e = 1;`. | [expr.static.cast] p10 |
| An unscoped enum is incremented and decremented: `e++`. | [expr.pre.incr] p1 |
| A pointer is compared with `0` by `<`, `<=`, `>` and `>=`: `p > 0`. | [expr.rel] p2 |
| A value in braces is converted though it narrows: `char ac[] = { 300 };`. | [dcl.init.list] p3 |
| A `char` array initialised by a string one longer than the array drops the string's zero: `char a[3] = "abc";`. | [dcl.init.string] p2 |

`#!case TestCPP816CConversions` checks the first four are refused without the option and taken with
it, and `#!case TestCPPExtensionsCSources` the last two, on both processors.  Everything else is
C++14's: a function must be declared before it is called, C++'s keywords are keywords, and C's own
additions (`restrict`, designated initialisers, variable length arrays) are not there.

C's tentative definitions (C11 6.9.2), a global declared twice without `extern` (`int x; int x;`),
are meant to be one variable.  The compiler takes them, but writes the variable twice, so the unit
then fails to assemble (its label is defined twice).  Without the option the second is refused as a
second definition, as [basic.def.odr] p1 has it.

## Casts of more than one word

<!-- tests TestCPP816MultiWordCasts -->

A cast in function form names its type in one word ([expr.type.conv] p1): `unsigned(i)` and
`long(i)` are casts, `unsigned int(i)` and `unsigned long long(i)` are refused.  The Microsoft
compiler takes them, and a project whose code was written for it can have them taken too, by its
compile option `MultiWordCasts` ([Compile Options](options.md#casts-and-cs-conversions)).
`#!case TestCPP816MultiWordCasts` checks both ways, and that a one-word type and a cast in brackets
(`(unsigned long)i`) are taken either way.

## Asking the preprocessor

`__has_builtin(x)`, `__has_attribute(x)`, `__has_feature(x)` and `__has_extension(x)` are 0 for
every `x`, even for the builtins and attributes the compiler has.  This is on purpose: a header that
asks them takes the compiler to have none, and uses its portable code.  g++'s are 1 for what it has.
`__has_cpp_attribute(x)` is the year and month of a standard attribute.  It, `__has_include`,
`__has_include_next` and the preprocessor's other additions are on
[Lexical Conventions](lexical.md#defined-and-the-__has_-operators).

## Only for the IDE's checks

The IDE checks code that is built by other compilers too, against their system headers, which
use g++'s and the Microsoft compiler's own names.  When it only checks, a call of an intrinsic no
header declares (`__debugbreak()`) or of a `__builtin_` function the compiler doesn't have is
taken without its arguments being checked, `__builtin_va_arg(ap, T)` is a `T`, and
`__builtin_va_list` is a type.  The compiler refuses each of them when it compiles: Libc65's
`<stdarg.h>` is written without them.
