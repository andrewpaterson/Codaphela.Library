# Supported C++

The compiler takes C++14 as far as the tables below go.  The preprocessor and tokeniser go
further, most of the way to C++17; the gaps are in the code generation.  How much C++ works is
measured by the project's own libraries: BaseLib, StandardLib, SupportLib and WindowLib compile for
both processors and their test suites run on the emulators, bit for bit against the same tests
built natively.

The preprocessor defines `__cplusplus` as `201402L`.

This page is the summary.  The [reference](reference/index.md) is the whole account, clause by
clause, with the ABI; each row below links to the section that has the detail.

## Types

| Type | W65C816 | 65C64 | Notes |
|---|---|---|---|
| `char` | 1 byte | 1 byte | Signed, as MSVC ([characters](reference/data.md#characters)). |
| `short` | 2 bytes | 2 bytes | |
| `int`, `unsigned` | **2 bytes** | 4 bytes | On the W65C816 `int` and `short` are the same size ([integers](reference/data.md#integers)). |
| `long` | 4 bytes | 4 bytes | As on Windows. |
| `long long` | 8 bytes | 8 bytes | 8 byte aligned in classes on the 65C64, as MSVC ([alignment](reference/data.md#alignment)). |
| `float` | 4 bytes | 4 bytes | IEEE 754 single, in software ([floating point](reference/data.md#floating-point)). |
| `double`, `long double` | 8 bytes | 8 bytes | IEEE 754 double, in software; `long double` is its own type. |
| `bool` | 1 byte | 1 byte | 0 or 1 ([bool](reference/data.md#bool)). |
| `wchar_t`, `char16_t` | 2 bytes | 2 bytes | Unsigned ([characters](reference/data.md#characters)). |
| `char32_t` | 4 bytes | 4 bytes | Unsigned. |
| Pointers, references | 4 bytes | 4 bytes | On the W65C816 a 24 bit address with a zero top byte ([pointers](reference/data.md#pointers-and-references)). |
| [`size_t`] | **2 bytes** | 4 bytes | `unsigned int` on both, `sizeof`'s type.  On the W65C816 the 32 suffixed functions, [`memcpy32`] and the others, take longer counts ([Libc65](libc65.md)). |
| [`ptrdiff_t`] | 4 bytes | 4 bytes | Pointer wide: `int` on the 65C64, `long` on the W65C816 ([integers](reference/data.md#integers)). |
| Pointers to data members | 4 bytes | 4 bytes | The offset plus one ([pointers to members](reference/data.md#pointers-to-members)). |
| Pointers to member functions | 8 bytes | 8 bytes | The function's address, then the adjustment of `this` ([pointers to members](reference/data.md#pointers-to-members)). |
| `std::nullptr_t` | 4 bytes | 4 bytes | A type of its own ([std::nullptr_t](reference/data.md#stdnullptr_t)). |

Each fundamental type is a type of its own, however wide: `int` and `long` on the 65C64; `short`
and `int` on the W65C816; and the three `char` types overload and specialise apart.  The usual
arithmetic conversions go by the standard's ranks
([conversions](reference/conversions.md#integer-conversion-rank-and-the-usual-arithmetic-conversions)).
An enum's underlying type is the first of `int`, `unsigned int`, `long`, `unsigned long` and
`long long` that holds its values, so on the W65C816 it is wider sooner
([enumerations](reference/data.md#enumerations)).

### Alignment and layout

Classes are laid out in the order MSVC lays them out: the bases, then the vtable pointer, then
the fields ([class layout](reference/data.md#class-layout)).  On the 65C64 each member is aligned
as MSVC aligns it, and `alignof` is at most 4.  On the W65C816 `alignof` is 1 for every type, and
in a class a member of 2 bytes or more goes at an even offset, as if every class were under
`#pragma pack(2)`: `struct { char c; long l; }` is 6 bytes there and 8 on the 65C64
([alignment](reference/data.md#alignment)).  `#pragma pack` only lowers an alignment, and
`alignas` is kept whatever the pack ([#pragma pack](reference/data.md#pragma-pack)).  Bytes shared
with a program built by another compiler should be made of members that need no padding anywhere.

### A 16 bit `int`

On the W65C816 `int` is 16 bits; to get 32 bits, declare a `long` or an [`int32_t`].  There is no
option to make `int` 32 bits.  Code written for a 32 bit `int` meets these traps, all silent:

- An `int` passed to an overload set with a 16 bit and a 32 bit member picks the 16 bit one.
- `*(int*)` and `sizeof(int)` used for 4 byte data.
- [`uint16_t`] is `unsigned int`, so `u16 - 1` is 65535, not -1.
- `uint8_t << 16`, and seeds, counts and sizes cast to `int`.
- Multi character literals (`'\0MAN'`) are `long`, and [`NULL`] passed to a variadic function
  must be pointer sized (`0L`).
- An override that takes an `int` where the base class's function takes an [`int32`] is a
  different function; declaring it `override` makes that an error.

The compiler warns of the constant cases: a constant expression whose value doesn't fit its type,
and a constant an implicit conversion cuts short
([constants that don't fit](reference/diagnostics.md#constants-that-dont-fit)).

### `override` and `final`

Both are checked as C++14 has them ([override and final](reference/derived.md#override-and-final)).
A function that overrides one without being declared `override` gets a warning, as G++'s
`-Wsuggest-override` gives, unless the build turns it off
([missing override](reference/diagnostics.md#missing-override)).

### BaseLib's [`size`] and [`lsize`]

BaseLib counts with its own [`size`], for what fits the target's natural count, and [`lsize`], for
what can pass 64KB ([BaseLib](../libraries/baselib/index.md#sizes-on-every-target)).  On the
W65C816 [`memcpy`], [`malloc`], [`fread`] and the others called with an [`lsize`] count (or a
`long`, or a constant made with `KB` or `MB`) are Libc65's [`memcpy32`], [`malloc32`] and
[`fread32`], chosen by overloads in `BaseLib/PrimitiveTypes.h`.

| Type | W65C816 | 65C64 | Notes |
|---|---|---|---|
| [`size`] | **2 bytes** | 4 bytes | [`size_t`] on every target. |
| [`lsize`] | 4 bytes | 4 bytes | [`uint32`] on the W65C816; [`size`] elsewhere. |

## What is supported

| Area | Supported |
|---|---|
| Statements | Everything in C, declarations in conditions, `switch` over an object that converts to an integer, range-based `for`, and `asm("...")` as a routine the statement calls ([Statements](reference/statements.md), [asm](reference/extensions.md#asm)). |
| Functions | Overloading, [default arguments](reference/declarators.md#default-arguments), recursion, [variadic functions](reference/expressions.md#variadic-calls) (not given objects of a class), pointers to functions, functions declared by a typedef of their type ([Declarators](reference/declarators.md#functions)). |
| Classes | Structs, classes and unions, local and anonymous ones; multiple and [virtual](reference/derived.md#virtual-base-classes) inheritance; [virtual functions](reference/derived.md#virtual-functions); [constructors and destructors](reference/special.md#constructors), [delegating](reference/special.md#delegating-constructors) and [inherited](reference/special.md#inheriting-constructors) ones; [`= default` and `= delete`](reference/declarators.md#function-definitions); [static members](reference/classes.md#static-members); [friends](reference/access.md#friends); [nested classes](reference/classes.md#nested-classes); a class's own [`operator new` and `delete`](reference/special.md#a-classs-operator-new-and-delete). |
| Bit-fields | Laid out as MSVC lays them out; signed ones sign extended ([Classes](reference/classes.md#bit-fields), [Data Layout](reference/data.md#bit-fields)). |
| Objects by value | Passed and returned by value; temporaries destroyed at the end of their full expression ([temporary objects](reference/special.md#temporary-objects)); copies of temporaries left out, results made in place ([copy elision](reference/special.md#copy-elision)). |
| Operators | Member and free operator functions, conversion functions, `operator->` chained, pointers to members ([Overloading](reference/overloading.md#overloaded-operators), [Operators](reference/operators.md#pointer-to-member-operators)).  A free `operator&` is never called, nor an `operator&&` or `operator\|\|` of a class that converts to `bool` ([where the compiler differs](reference/overloading.md#where-the-compiler-differs)). |
| Overloads | Conversions ranked as the standard ranks them, with its tie-breaks; a function template's instances compete, the more specialised template chosen ([Overloading](reference/overloading.md#the-best-viable-function)). |
| Templates | Class, function, member, alias and variable templates; explicit and partial specialisation; deduction ([from a call](reference/templates.md#deduction-from-a-call), [from a type](reference/templates.md#deduction-from-a-type)); variadic templates; template template parameters; two-phase lookup; SFINAE ([Templates](reference/templates.md)). |
| Names | Namespaces (named, unnamed, inline), `using` declarations and directives, argument-dependent lookup, alias declarations ([Declarations](reference/declarations.md#namespaces), [lookup](reference/basic.md#argument-dependent-lookup)). |
| C++11 and C++14 | `nullptr`, `enum class`, [`static_assert`](reference/declarations.md#static_assert), [`auto`](reference/declarations.md#auto), [`decltype`](reference/declarations.md#decltype) and `decltype(auto)`, trailing return types; [lambdas](reference/expressions.md#lambda-expressions), generic ones too; [`[[deprecated]]`](reference/extensions.md#attributes); [rvalue references](reference/declarators.md#references) and [moves](reference/special.md#copying-and-moving); [`constexpr`](reference/declarations.md#constexpr); [`typeid`](reference/casts-and-memory.md#typeid); [`thread_local`](reference/declarations.md#thread_local), a copy for each thread; wide, Unicode and [raw](reference/lexical.md#raw-strings) string literals; [list initialisation](reference/declarators.md#list-initialisation) and [brace elision](reference/declarators.md#brace-elision). |
| Casts | C style, `static_cast`, `reinterpret_cast`, `const_cast`, functional casts, and `dynamic_cast` of pointers and references ([Casts, typeid, new and delete](reference/casts-and-memory.md)). |
| Memory | `new`, `new[]`, `delete`, `delete[]` and placement `new`, over Libc65's `operator new`; class and sized `operator delete` ([new](reference/casts-and-memory.md#new), [delete](reference/casts-and-memory.md#delete)). |
| Constants | Constant expressions, `constexpr` functions run by an interpreter as the program is compiled, floating point constants worked out as the processor would; a value that doesn't fit where it is converted is an error ([Constant Expressions](reference/constants.md)). |

### Extensions

| Extension | Meaning |
|---|---|
| `__builtin_clz`, `__builtin_ctz`, `__builtin_popcount` | And their `l` and `ll` forms ([counting bits](reference/extensions.md#counting-bits)). |
| `__builtin_expect`, `__builtin_unreachable`, `__builtin_trap` | The last two stop the processor (`stp`) ([Extensions](reference/extensions.md#__builtin_expect-__builtin_unreachable-and-__builtin_trap)). |
| `__builtin_memcpy` | A constant count of up to 64 bytes (8 preferring size) is copied in place ([Extensions](reference/extensions.md#__builtin_memcpy-and-memcpy-copied-in-place)). |
| `__builtin_huge_val`, `__builtin_inf`, `__builtin_nan`, `__builtin_nans` | Floating point constants, and their `f` forms ([Extensions](reference/extensions.md#floating-point-constants)). |
| `__builtin_bcd_add`, `__builtin_bcd_subtract` | Packed BCD in the W65C816's decimal mode; refused on the 65C64 ([packed BCD](reference/extensions.md#packed-bcd)). |
| `__builtin_alloca` | Refused: memory that lives as long as a call is [`malloc`]'s ([builtin functions](reference/extensions.md#builtin-functions)). |
| `__restrict` | On a global pointer or a pointer parameter: what it points at isn't reached any other way ([`__restrict`](reference/extensions.md#__restrict)). |
| `__attribute__((used))` | Keeps a global the program never names, so its constructor runs ([attributes](reference/extensions.md#attributes)). |
| `__func__`, `__FUNCTION__`, `__PRETTY_FUNCTION__`, `__FUNCSIG__`, `__FUNCDNAME__` | The function's name; `__FUNCTION__`, `__FUNCSIG__` and `__FUNCDNAME__` are string literals ([Extensions](reference/extensions.md#the-functions-name-__func__-and-its-family)). |
| `#pragma pack` | As MSVC; on the W65C816 it can only lower a member's alignment, 2 at most ([`#pragma pack`](reference/extensions.md#pragma-pack)). |

### Predefined macros

| Macro | Defined |
|---|---|
| `__W65C816__` | Compiling for the W65C816. |
| `__65C64__` | Compiling for the 65C64. |
| `__LIBC65__` | Either: the program is built against Libc65. |
| `__HCP65__`, `__SFT65__` | The machine the build is for, the HCP65 or the SFT board, defined by the build from its platform ([Building](building.md#the-projects-hcp65-settings)). |
| `__W65C816_ASSEMBLY__` | The W65C816 build uses the hand written assembly units beside their C++. |
| `__cpp_exceptions` | The program is built with exceptions. |

[Lexical Conventions](reference/lexical.md#predefined-macros) has every predefined macro.

## What isn't supported yet

Most of these give an error that names the construct; one the code generator can't write is
refused as not supported, naming the place in the compiler that stopped it
([ill-formed or not supported](reference/diagnostics.md#ill-formed-or-not-supported)).

| Not supported | Notes |
|---|---|
| Exceptions without the build switch | `try`, `catch` and `throw` are errors without the `Exceptions` setting `true` ([Exceptions](#exceptions)). |
| `(decltype(o.f())::name) + 1` | Read as a cast when `decltype`'s operand is a member call ([qualified names](reference/expressions.md#qualified-names)). |
| A union's inactive member in a constant | Refused only where the bytes read were never written ([unions](reference/constants.md#unions-lifetimes-and-changes)). |
| Some templates | Explicit instantiation of a variable template or a static data member, a parameter after a pack, a parameter's type naming an earlier parameter ([Templates](reference/templates.md#not-supported)).  A partial specialisation of a member class template of a class template is ignored, and so is one on a template template parameter, `S<C<A...>>`, so the primary template is built instead; a member enumeration of a class template defined outside it is refused, and so is `T<A...>` with `T` a template template parameter in an expression in a member of a partial specialisation defined outside it, when `T` has the primary template's parameter's name ([where the compiler differs](reference/templates.md#where-the-compiler-differs)). |
| Some constructors | Inheriting constructor templates, `using T::T;` with `T` a template parameter ([Special Member Functions](reference/special.md#not-supported)); a base named by `decltype` ([Derived Classes](reference/derived.md#not-supported)). |
| Some declarations | An `asm` declaration outside a function, `operator auto()`, C++17's nested namespace definitions ([Declarations](reference/declarations.md#where-the-compiler-differs)); designated initialisers and variable length arrays ([Declarators](reference/declarators.md#not-supported)). |
| Some expressions | A lambda with C's `...`, template arguments named for a generic lambda ([Expressions](reference/expressions.md#where-the-compiler-differs)); `new` of an array of arrays with a list, and `new T[n][m]` of a class makes no element ([arrays](reference/casts-and-memory.md#arrays)). |
| Some range-based `for`s | A range whose expression makes another temporary ([Statements](reference/statements.md#not-supported)), or whose `begin` returns a reference to a pointer ([Diagnostics](reference/diagnostics.md#ill-formed-or-not-supported)). |
| Classes inside unnamed classes | A named class inside a class without a name is labelled as if it weren't nested, so two such classes of one name in a unit share their functions and tables: wrong code, without an error ([Names](reference/names.md#nested-and-local-classes)). |
| Handlers of arrays and functions | `catch (int a[3])` is refused ([Exception Handling](reference/exceptions.md#not-supported)). |
| The preprocessor past C++14 | `__VA_OPT__`, `$` in names, `_Pragma` that does anything ([Lexical Conventions](reference/lexical.md#what-isnt-supported)). |
| The C++ standard library | Libc65 has the C library and every freestanding header, `<cstdlib>`, `<initializer_list>`, `<type_traits>` and `<atomic>` among them, and `<utility>`'s `std::move`, `std::forward`, `std::declval` and `std::swap`; not `<csetjmp>`, strings, containers, algorithms or streams ([Language Support Library](reference/library.md#what-isnt-supported)). |
| Threads | On the 65C64 one thread: a `thread_local` variable is a global ([Basic Concepts](reference/basic.md#where-the-compiler-differs)).  On the W65C816, where each thread has its own, a `thread_local` reference bound to a temporary is refused ([Start-up and Exit](reference/startup.md#each-threads-own)). |

Each reference page also says, under "Where the compiler differs", what the compiler accepts that
C++14 refuses and the reverse.  Where a program is refused (a class in a header is checked by the
first unit that needs it) is on [Diagnostics](reference/diagnostics.md#where-a-program-is-refused).

## Exceptions

`throw`, `try` and `catch` are compiled for a program whose project's `HCP65Compile` has
`Exceptions` `true` (or built with `hcp65build -exceptions`; see [Building](building.md)).  The
option is off by default: without it they are errors, and not a byte of any program pays for them
([built without exceptions](reference/exceptions.md#built-without-exceptions)).  With it, all of
C++14's exceptions are there but a handler of an array or a function
([Exception Handling](reference/exceptions.md)).

A function that throws returns as it always does, with the carry flag set, and its caller tests the
flag after the call: nothing walks the stack and no tables are written, and the cost is a test and
a branch after each call that may throw ([Exception Unwinding](reference/unwinding.md)).  A
function declared `noexcept` costs its callers nothing.

What turning the option on costs, in the Lib65 test suites (the same programs built with it on
against off, and the kernal as a one-off):

| Programs | Processor | Bytes | Cycles |
|---|---|---|---|
| BaseLib's tests | 65C64 | +3.9% | +2.3% |
| BaseLib's tests | W65C816 | +0.6% | +1.1% |
| StandardLib's tests | 65C64 | +5.9% | +2.4% |
| StandardLib's tests | W65C816 | +1.0% | +1.7% |
| SupportLib's tests | 65C64 | +6.1% | +1.9% |
| SupportLib's tests | W65C816 | +1.0% | +0.4% |
| The kernal (`OS.SYS`) | W65C816 | +2.8% | |

A program built with exceptions declares `noexcept` every function written in assembly that C++
calls ([assembly and exceptions](reference/unwinding.md#assembly-and-exceptions)), and doesn't let
an exception leave an interrupt handler or a kernal call, where nothing catches it.
`std::throw_with_nested` doesn't tell a `final` class, or one already a
[`std::nested_exception`], from the others, and `std::rethrow_if_nested` takes a polymorphic class.

## Floating point

Neither processor has floating point instructions, so `float` and `double` are done by Libc65's
soft float routines, bit for bit as a Windows build does them
([Libc65](libc65.md#floating-point), [Runtime Routines](reference/runtime.md#floating-point)).  A
build can refuse floating point altogether, as the HCP65 kernal is built
([no floating point](reference/options.md#no-floating-point)).
