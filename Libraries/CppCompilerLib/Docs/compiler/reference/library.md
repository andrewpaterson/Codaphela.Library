# Language Support Library

The parts of C++14's library that the language leans on: clause 18, the language support library
(the types of `<cstddef>`; the limits of `<limits>`, `<climits>` and `<cfloat>`; `<cstdint>`;
starting and ending a program; `<new>`'s allocation functions; `<typeinfo>`; `<exception>`;
`<initializer_list>`; and `<cstdarg>` and the other runtime headers); the parts of clause 20 a
program writes beside the language (`<utility>`'s `std::move`, `std::forward`, `std::declval` and
`std::swap`, and `<type_traits>`); and clause 29, `<atomic>`.  Each rule is given with its N4140
section.  What N4140 leaves to the implementation, where the compiler and Libc65 differ from C++14,
and what isn't supported are at the end.

The library is [Libc65](../libc65.md), the C library both processors' programs are built with: its
headers are the system headers the compiler searches, and its units are linked as a library, so a
program has only the functions it uses.  How its C library is written, its memory, its input and
output, and its floating point are on [its own page](../libc65.md).  The machinery under these
headers is on the ABI pages: type information and `std::initializer_list` on
[Objects at Run Time](objects.md), the exception runtime on [Exception Unwinding](unwinding.md),
[`exit`] and its relatives on [Start-up and Exit](startup.md), and the routines the code calls on
[Runtime Routines](runtime.md).

The two processors differ here only where a type's size does: `int` and [`size_t`] are 16 bits on
the W65C816 and 32 on the 65C64, so the limits and types built on them differ.  Every case on this
page returns the same value on both.

## Freestanding and hosted

<!-- tests TestLibc65FreestandingHeaders TestCPPLibraryMissingRefused -->

C++14 has two kinds of implementation ([intro.compliance] p7).  A *hosted* one has the whole
library.  A *freestanding* one may run with no operating system, and has a set of headers of its own
choosing that includes at least the language support headers of [compliance] Table 16; its
`<cstdlib>` need declare only [`abort`], [`atexit`], [`at_quick_exit`], [`exit`] and [`quick_exit`],
and the other headers of the table are as a hosted implementation's ([compliance] p2, p3).

The compiler with Libc65 is a freestanding implementation.  A program runs on the 65C64 or the
W65C816 with nothing under it, or under the HCP65 kernal, and Libc65 has every header of Table 16,
and `<utility>` beside them, each as a hosted implementation has it, with the exceptions given
below:

| Header | Section | Has |
|---|---|---|
| `<cstddef>` | [Types](#types-cstddef) | [`size_t`], [`ptrdiff_t`], [`max_align_t`], `nullptr_t`, [`NULL`], [`offsetof`] |
| `<limits>` | [Numeric limits](#numeric-limits-limits) | `numeric_limits` for every arithmetic type |
| `<climits>`, `<cfloat>` | [C limits](#c-limits-climits-and-cfloat) | the integer and floating point limits |
| `<cstdint>` | [Integer types](#integer-types-cstdint) | the fixed width integers and most of their macros |
| `<cstdlib>` | [Start and termination](#start-and-termination-cstdlib) | Libc65's `stdlib.h` in `std`, but [`getenv`] and the `32` functions |
| `<new>` | [Dynamic memory](#dynamic-memory-management-new) | the allocation functions, `nothrow`, the new handler |
| `<typeinfo>` | [Type identification](#type-identification-typeinfo) | `type_info`, `bad_cast`, `bad_typeid` |
| `<exception>` | [Exception handling](#exception-handling-exception) | `exception`, `terminate`, `exception_ptr`, nested exceptions |
| `<initializer_list>` | [Initializer lists](#initializer-lists-initializer_list) | `initializer_list`, `begin`, `end` |
| `<cstdarg>`, `<cstdbool>`, `<cstdalign>`, `<ciso646>` | [Other runtime support](#other-runtime-support) | [`va_list`] and its macros; two macros; nothing |
| `<type_traits>` | [Type traits](#type-traits-type_traits) | every trait of C++14 |
| `<utility>` | [Moving and forwarding](#moving-and-forwarding-utility) | `move`, `forward`, `move_if_noexcept`, `declval`, `swap` |
| `<atomic>` | [Atomics](#atomics-atomic) | `atomic`, `atomic_flag`, the free functions |

Each of these headers is checked by a program of its own, compiled with Libc65's headers for each
processor, linked with the Libc65 units it needs, and run: each returns the value it returns when
compiled by g++ against the host's own headers (`#!case TestLibc65FreestandingHeaders`).  Most of
the clause cases cited below are the same programs, or shorter ones, run by the compiler's own
tests.

Beside them Libc65 has C's headers `assert.h`, `ctype.h`, `errno.h`, `float.h`, `inttypes.h`,
`iso646.h`, `limits.h`, `math.h`, `signal.h`, `stdalign.h`, `stdarg.h`, `stdbool.h`, `stddef.h`,
`stdint.h`, `stdio.h`, `stdlib.h`, `string.h` and `time.h`, and its own `malloc.h`, `memory.h`,
`host.h` and `libc65lock.h` (the locks Libc65 holds in a program with threads).  It has no other C++
header: not `<memory>`, `<string>`, the containers, the algorithms or the streams, and not the
`<c...>` forms of the C headers past Table 16 (`<cstring>`, `<cstdio>`, `<cmath>`, `<csignal>`,
`<csetjmp>`, `<ctime>` and the rest).  A program includes the `.h` form instead, whose names are
global.  `#include <memory>` and `#include <csetjmp>` are refused as files that can't be found
(`#!case TestCPPLibraryMissingRefused`).

`__STDC_HOSTED__` is 1 ([Lexical Conventions](lexical.md#predefined-macros)), which says the
implementation is hosted ([cpp.predefined] p1).  It is a freestanding one: a program that tests
the macro to choose the library it may use is told wrong.

## What the compiler needs of the library

<!-- tests DclInitListWithoutHeaderRefused -->

Most of the library is ordinary C++ the compiler knows nothing special about.  A few names it
looks for, and a few routines its code calls:

| The language's | Needs | Where it comes from |
|---|---|---|
| `typeid` | [`std::type_info`] | `<typeinfo>`, included before the `typeid`: without it `typeid` is refused ([expr.typeid] p6, `#!case TypeidWithoutHeaderRefused`) |
| a list in braces made into a `std::initializer_list<E>` | the class template `std::initializer_list` | `<initializer_list>`: without it the list is refused ([dcl.init.list] p2, `#!case DclInitListWithoutHeaderRefused`) |
| `new` and `delete` | the global allocation and deallocation functions | known without a header; naming them needs `<new>` ([Basic Concepts](basic.md#dynamic-allocation-and-deallocation-functions)) |
| `throw`, handlers, a failed `dynamic_cast` to a reference, `typeid` of a null pointer's object | the exception runtime, [`std::bad_cast`], [`std::bad_typeid`], [`std::bad_exception`], [`std::bad_array_new_length`] | Libc65's `exception.cpp` and `new.cpp` ([Exception Unwinding](unwinding.md#runtimes-routines)) |
| leaving `main`, static objects' destructors | the exit lists, [`_Exit`] | the start-up and Libc65's `stdlib.cpp` ([Start-up and Exit](startup.md)) |
| arithmetic the processor can't do in line | the runtime routines | [Runtime Routines](runtime.md) |

[`std::type_info`] is found by name, a class `type_info` declared in `std`
([`CCPP65TypeChecker::TypeInfoClass`]), and its members that nothing defines are worked out where
they are called ([Type identification](#type-identification-typeinfo)).  `std::initializer_list`
is found by name too, and must be laid out as the compiler fills it
([Objects at Run Time](objects.md#stdinitializer_list)).  The global `operator new`,
`operator new[]`, `operator delete` and `operator delete[]` are called by their labels, `_opNew`,
`_opNewArray`, `_opDelete` and `_opDeleteArray` ([Names](names.md)), whoever defines them.

Nothing else is known by name: `std::move`, `std::forward`, `std::declval`, the traits and
`<atomic>` are templates and functions like any a program writes.

## Types: `<cstddef>`

<!-- tests SupportCstddef TestCPPLibraryAlignAndVaList -->

`<cstddef>` has `stddef.h`'s types and macros, with [`size_t`], [`ptrdiff_t`] and [`max_align_t`] in
`std` too, and adds `std::nullptr_t` ([support.types] p1, p2).  On each processor:

| Name | W65C816 | 65C64 | C++14 asks |
|---|---|---|---|
| [`size_t`] | `unsigned int`, 2 bytes | `unsigned int`, 4 bytes | the type of `sizeof`, big enough for any object's size ([support.types] p6) |
| [`ptrdiff_t`] | `long`, 4 bytes | `int`, 4 bytes | the type of a pointer minus a pointer ([support.types] p5) |
| [`max_align_t`] | `long long`: 8 bytes, aligned to 1 | `long long`: 8 bytes, aligned to 4 | a type aligned as strictly as every scalar type ([support.types] p8) |
| `nullptr_t` | `decltype(nullptr)`, 4 bytes | `decltype(nullptr)`, 4 bytes | the type of `nullptr` ([support.types] p9) |
| [`NULL`] | `0L` | `0L` | a null pointer constant ([support.types] p3) |

`std::size_t` is the type `sizeof` gives, and the global [`size_t`] too.  `std::ptrdiff_t` is the
type of the difference of two pointers.  `std::nullptr_t` is `decltype(nullptr)`, a type of its own
that overloading tells apart from every pointer (`#!case SupportCstddef`).  [`max_align_t`] is 8
bytes on both processors, aligned to 1 on the W65C816 and 4 on the 65C64
(`#!case TestCPPLibraryAlignAndVaList`).

[`size_t`] is 16 bits on the W65C816 because no object there is bigger than a 64KB bank.  Libc65's
[`malloc`] never gives a block that crosses one, and the `32` functions take the larger sizes
([Libc65](../libc65.md#memory)).  [`ptrdiff_t`] is as wide as a pointer on both, so the difference
of two pointers into a block of more than 32KB is right.  [`NULL`] is a `long` so that it is a whole
pointer when passed to a variadic function.

`offsetof(type, member)` is the bytes from the start of a `type` to its `member`, a [`size_t`]
constant ([support.types] p4).  Libc65 writes it as the address of the member of an object at
address 0, which the compiler works out as a constant ([Extensions](extensions.md#offsetof)), so it
can be used in a constant expression and throws nothing.  A class that overloads unary `&` doesn't
change it, since no `&` of a class object is written.  [Data Layout](data.md) has the offsets on
each processor.

## Numeric limits: `<limits>`

<!-- tests SupportNumericLimits SupportFloatBuiltins -->

`std::numeric_limits<T>` says what the arithmetic type `T` can hold ([limits.numeric] p1).  It is
specialised for every arithmetic type, `bool` and the character types included, with
`is_specialized` true; every member is a constant expression ([limits.numeric] p2, p3).  The
primary template, for any other type, has every member 0 or `false` ([numeric.limits] p1):
`numeric_limits<S>` of a class and `numeric_limits<int*>` are so.  `numeric_limits` of a `const`,
`volatile` or `const volatile` type has the same members as the type's own ([numeric.limits] p2).
`#!case SupportNumericLimits` checks each member of each type against what the type's size gives,
and against `<climits>` and `<cfloat>`.

Every member is a `static constexpr` data member or function, defined in the header, so a program
may take a member's address (`&std::numeric_limits<int>::digits`) and needs no library unit for
it.

### Integers

For every integer type `is_integer`, `is_exact` and `is_bounded` are true; `radix` is 2;
`is_iec559` false; the floating point members 0, `false` or `denorm_absent`; `round_style`
`round_toward_zero`; and `lowest()` is `min()`.  `digits` is the bits that aren't a sign, and
`digits10` the decimal digits every value of that many bits holds
([numeric.limits.members] p8, p9, p11):

| Type | `digits`, W65C816 | `digits10`, W65C816 | `digits`, 65C64 | `digits10`, 65C64 |
|---|---|---|---|---|
| `bool` | 1 | 0 | 1 | 0 |
| `char`, `signed char` | 7 | 2 | 7 | 2 |
| `unsigned char` | 8 | 2 | 8 | 2 |
| `short` | 15 | 4 | 15 | 4 |
| `unsigned short`, `wchar_t`, `char16_t` | 16 | 4 | 16 | 4 |
| `int` | **15** | **4** | 31 | 9 |
| `unsigned int` | **16** | **4** | 32 | 9 |
| `long` | 31 | 9 | 31 | 9 |
| `unsigned long`, `char32_t` | 32 | 9 | 32 | 9 |
| `long long` | 63 | 18 | 63 | 18 |
| `unsigned long long` | 64 | 19 | 64 | 19 |

`min()` and `max()` are the type's range, as [Data Layout](data.md#fundamental-types) has it:
`char` is signed, and `wchar_t`, `char16_t` and `char32_t` unsigned.  The unsigned types are
modulo and the signed ones aren't ([numeric.limits.members] p60): signed overflow is undefined,
though it wraps.  `bool`'s `digits` is 1, its range `false` to `true`, and it isn't modulo.
`traps` is false for every type ([numeric.limits.members] p63): no arithmetic traps on either
processor, and an integer divided by zero gives all ones.

### Floating point

`float` is IEEE 754 single precision, and `double` and `long double` are both double precision
([Data Layout](data.md#floating-point)).  For each, `is_iec559`, `is_signed`, `is_bounded`,
`has_infinity`, `has_quiet_NaN` and `has_signaling_NaN` are true; `has_denorm` is
`denorm_present`; `round_style` `round_to_nearest`; `round_error()` 0.5; and `lowest()` is
`-max()`.  The values are `<cfloat>`'s ([below](#c-limits-climits-and-cfloat)), and:

| Member | `float` | `double`, `long double` |
|---|---|---|
| `max_digits10` | 9 | 17 |
| `infinity()` | `0x7F800000` | `0x7FF0000000000000` |
| `quiet_NaN()` | `0x7FC00000` | `0x7FF8000000000000` |
| `signaling_NaN()` | `0x7FA00000` | `0x7FF4000000000000` |
| `denorm_min()` | `0x00000001`, about 1.4e-45 | `0x0000000000000001`, about 4.9e-324 |

([numeric.limits.members] p13, p47, p49, p51, p53.)  Each is a constant: the NaNs and the
infinity are made of g++'s builtins `__builtin_nansf("")`, `__builtin_nan("")` and
`__builtin_huge_val()` ([Extensions](extensions.md#floating-point-constants)), which give these
bits in a global, a local and a `constexpr` function's result alike, and a signalling NaN
compares unequal to itself (`#!case SupportFloatBuiltins`).  A signalling NaN passed to or
returned from a function keeps its bits; an operation on it gives a quiet one.

The soft float raises no floating point exceptions and so detects no tininess: `tinyness_before`
and `has_denorm_loss` are false, and `traps` is false ([numeric.limits.members] p46, p65).

## C limits: `<climits>` and `<cfloat>`

<!-- tests SupportClimits TestLibc65LimitsValues SupportCfloat -->

`<climits>` and `<cfloat>` are C's `limits.h` and `float.h` ([c.limits] p1 to p4).  The integer
limits are the types' own: [`CHAR_BIT`] is 8, [`SCHAR_MIN`] is `-SCHAR_MAX - 1`, [`INT_MAX`] is half
of [`UINT_MAX`], `UINT_MAX + 1` wraps to 0, and so on for every type (`#!case SupportClimits`).
Their values, and that the types wrap at them, are checked on each processor by
`#!case TestLibc65LimitsValues`:

| Macro | W65C816 | 65C64 |
|---|---|---|
| [`CHAR_BIT`] | 8 | 8 |
| [`SCHAR_MIN`], [`SCHAR_MAX`], [`UCHAR_MAX`] | -128, 127, 255 | -128, 127, 255 |
| [`CHAR_MIN`], [`CHAR_MAX`] | -128, 127 | -128, 127 |
| [`SHRT_MIN`], [`SHRT_MAX`], [`USHRT_MAX`] | -32768, 32767, 65535 | -32768, 32767, 65535 |
| [`INT_MIN`], [`INT_MAX`], [`UINT_MAX`] | **-32768, 32767, 65535** | -2<sup>31</sup>, 2<sup>31</sup>-1, 2<sup>32</sup>-1 |
| [`LONG_MIN`], [`LONG_MAX`], [`ULONG_MAX`] | -2<sup>31</sup>, 2<sup>31</sup>-1, 2<sup>32</sup>-1 | as the W65C816 |
| [`LLONG_MIN`], [`LLONG_MAX`], [`ULLONG_MAX`] | -2<sup>63</sup>, 2<sup>63</sup>-1, 2<sup>64</sup>-1 | as the W65C816 |
| [`MB_LEN_MAX`] | 1 | 1 |

Each macro has the type that the type it limits is promoted to: [`CHAR_MAX`] is an `int`,
[`UINT_MAX`] an `unsigned int` (`0xffffU` on the W65C816), [`LONG_MAX`] a `long`.

The floating point limits are IEEE 754's, bit for bit: [`FLT_MAX`] is `0x7F7FFFFF`, [`FLT_MIN`]
`0x00800000`, [`FLT_EPSILON`] `0x34000000`, and `1.0f + FLT_EPSILON` is the next `float` above 1
while `1.0f + FLT_EPSILON / 2` rounds back to 1; the same for `double` (`#!case SupportCfloat`).
`long double` has `double`'s.

| Macro | `float` (`FLT_`) | `double` (`DBL_`) and `long double` (`LDBL_`) |
|---|---|---|
| `_MANT_DIG` | 24 | 53 |
| `_DIG` | 6 | 15 |
| `_MIN_EXP`, `_MAX_EXP` | -125, 128 | -1021, 1024 |
| `_MIN_10_EXP`, `_MAX_10_EXP` | -37, 38 | -307, 308 |
| `_MAX` | 3.40282347e+38 | 1.7976931348623157e+308 |
| `_MIN` | 1.17549435e-38 | 2.2250738585072014e-308 |
| `_EPSILON` | 1.19209290e-07 | 2.2204460492503131e-16 |

[`FLT_RADIX`] is 2, [`DECIMAL_DIG`] 17, [`FLT_ROUNDS`] 1 (to nearest) and [`FLT_EVAL_METHOD`] 0:
each operation is worked out in its own type.  C11's `FLT_TRUE_MIN`, `FLT_DECIMAL_DIG` and
`FLT_HAS_SUBNORM` aren't there, as C++14 takes C99's `float.h`.

## Integer types: `<cstdint>`

<!-- tests SupportCstdint TestLibc65LimitsSizes TestLibc65StdioFormatMacros -->

`<cstdint>` has `stdint.h`'s types in `std` and its macros, all of them whatever a program defines
first ([cstdint.syn] p1, p2).  `std::int32_t` and the global [`int32_t`] are one type
(`#!case SupportCstdint`).  Each exact width type is the standard type of that width, `int` where
`int` is that wide; `int`, `short` and `long` are different types however wide, so which one a
name is matters to overloading:

| Type | W65C816 | 65C64 |
|---|---|---|
| [`int8_t`], [`uint8_t`] | `signed char`, `unsigned char` | as the W65C816 |
| [`int16_t`], [`uint16_t`] | **`int`, `unsigned int`** | `short`, `unsigned short` |
| [`int32_t`], [`uint32_t`] | `long`, `unsigned long` | **`int`, `unsigned int`** |
| [`int64_t`], [`uint64_t`] | `long long`, `unsigned long long` | as the W65C816 |
| `int_leastN_t`, `uint_leastN_t` | `intN_t`, `uintN_t` | as the W65C816 |
| [`int_fast8_t`], [`int_fast16_t`] | `int`, 2 bytes | `int`, 4 bytes |
| [`int_fast32_t`], [`int_fast64_t`] | [`int32_t`], `long long` | as the W65C816 |
| [`intptr_t`], [`uintptr_t`] | [`int32_t`], [`uint32_t`]: `long` | [`int32_t`], [`uint32_t`]: `int` |
| [`intmax_t`], [`uintmax_t`] | `long long`, `unsigned long long` | as the W65C816 |

The unsigned fast types are the signed ones' unsigned types.  Every exact width type exists, so
none of C++14's optional ones is missing.  `#!case TestLibc65LimitsSizes` checks each size on both
processors, with [`size_t`], [`ptrdiff_t`] and the fundamental types.

The limits `INTN_MIN`, `INTN_MAX` and `UINTN_MAX` for 8, 16, 32 and 64; `INTPTR_`, `UINTPTR_`,
`INTMAX_` and `UINTMAX_`; [`PTRDIFF_MIN`] and [`PTRDIFF_MAX`]; and [`SIZE_MAX`] (65535 on the
W65C816, 2<sup>32</sup>-1 on the 65C64) are there.  The constant macros `INTN_C` and `UINTN_C` add a
suffix: `INT64_C(5)` is `5LL`, 8 bytes, and `INT32_C(7)` and `UINT32_C(7)` are `7L` and `7UL`, a
`long` on both processors, though [`int32_t`] is an `int` on the 65C64; the 8 and 16 bit ones add
none.
The limits of the least and fast types (`INT_LEAST8_MIN`, `INT_FAST32_MAX` ...), and `WCHAR_MIN`,
`WCHAR_MAX`, `WINT_MIN`, `WINT_MAX`, `SIG_ATOMIC_MIN` and `SIG_ATOMIC_MAX` aren't defined: a
program that uses one is refused, the name not declared.

`<inttypes.h>` has `stdint.h`'s types, the format macros for [`printf`] and [`sscanf`] ([`PRId8`] to
[`PRIX64`], [`SCNd8`] to [`SCNx64`], and their `LEAST`, `FAST`, `MAX` and `PTR` forms),
[`imaxdiv_t`], [`imaxabs`], [`imaxdiv`], [`strtoimax`] and [`strtoumax`].  The macros follow each
processor's types: [`PRId32`] is `"ld"` on the W65C816, where [`int32_t`] is `long`, and `"d"` on
the 65C64; the 64 bit and `MAX` ones are `"lld"` on both.  Of the `scanf` functions Libc65 has only
[`sscanf`] and [`vsscanf`], which read from a string, and it has no wide character functions, so no
`wcstoimax` or `wcstoumax` (`#!case TestLibc65StdioFormatMacros`).

## Start and termination: `<cstdlib>`

<!-- tests SupportCstdlib -->

`<cstdlib>` has `stdlib.h`'s types and functions in `std` ([support.start.term] p1, p2): the memory
functions; [`abs`], [`labs`], [`llabs`], [`div`], [`ldiv`] and [`lldiv`]; the conversions ([`atoi`]
to [`strtold`]); [`rand`] and [`srand`]; [`qsort`] and [`bsearch`]; and the functions that end a
program, [`abort`], [`atexit`], [`exit`], [`_Exit`], [`at_quick_exit`] and [`quick_exit`].  It adds
the overloads [`std::abs(long)`], [`std::abs(long long)`], [`std::div(long, long)`] and
[`std::div(long long, long long)`] ([c.math] p7).  [`div`] truncates towards zero, so `div(-7, 2)`
is a quotient of -3 and a remainder of -1; [`bsearch`] gives the element found or a null pointer, an
empty array included (`#!case SupportCstdlib`).

How a program ends is on [Start-up and Exit](startup.md#ending-the-program): what [`exit`],
[`quick_exit`], [`_Exit`] and [`abort`] each run, the order of destruction, and the status.  In
short:

- [`atexit`] registers a function for [`exit`] and the return from `main`, and returns 0; it takes
  32, the fewest C++14 allows, and the 33rd returns -1 ([support.start.term] p5 to p7).  Its
  functions and the static objects' destructors run together, last registered or made first.
- [`at_quick_exit`] registers a function for [`quick_exit`] on a list of its own, which holds 32,
  and returns 0, or -1 when the list is full ([support.start.term] p9 to p11).
- [`quick_exit`] calls those functions, last registered first, then `_Exit(status)`: no static
  object is destroyed and no [`atexit`] function is called ([support.start.term] p12).  In
  `#!case SupportCstdlib` the 32 [`at_quick_exit`] functions run last first, and the first
  registered ends the program with what the others left; neither the [`atexit`] function nor a
  global's destructor runs.
- [`_Exit`] and [`abort`] end the program at once, destroying nothing ([support.start.term] p3,
  p4); [`abort`] is `_Exit(EXIT_FAILURE)`.

[`EXIT_SUCCESS`] is 0 and [`EXIT_FAILURE`] 1.  C++14 has [`atexit`] and [`at_quick_exit`] declared
with both C and C++ linkage, so a function with either may be registered.  Libc65 declares only the
C one, and the compiler doesn't make linkage part of a function's type, so it takes either: the
functions (`#!case SupportCstdlib`) registers have C++ linkage.

On the W65C816, `stdlib.h` also has [`malloc32`], [`calloc32`] and [`realloc32`], which take 32 bit
sizes for blocks of more than 64KB; they are global, not in `std`.  So is [`getenv`]: there is no
environment, so it returns a null pointer for every name, and `<cstdlib>` doesn't bring it into
`std`.  There is no `system`, which has nothing to talk to, and none of the multibyte functions
(`mblen`, `mbtowc`, `wctomb`, `mbstowcs`, `wcstombs`).

## Dynamic memory management: `<new>`

`<new>` declares the global allocation and deallocation functions; [`std::nothrow_t`] and
[`std::nothrow`]; the new handler; and [`std::bad_alloc`] and [`std::bad_array_new_length`]
([support.dynamic] p1).  A `new` or `delete` expression calls the global functions without the
header; a program that names them, `::operator new(4)`, or uses [`std::nothrow`], includes
it.  Which function an expression calls, its arguments and its alignment are on
[Casts, typeid, new and delete](casts-and-memory.md#new).

### Functions Libc65 has

| Function | Libc65's |
|---|---|
| `operator new(size_t)`, `operator new[](size_t)` | [`malloc`]'s memory, the new handler called while there is none ([below](#when-there-is-no-memory)) |
| `operator new(size_t, const nothrow_t&)`, `operator new[](size_t, const nothrow_t&)` | the same, but a null pointer where the others throw |
| `operator delete(void*)`, `operator delete[](void*)` | [`free`] |
| `operator delete(void*, size_t)`, `operator delete[](void*, size_t)` | the unsized form: the size is ignored |
| `operator delete(void*, const nothrow_t&)`, `operator delete[](void*, const nothrow_t&)` | [`free`] |
| `operator new(size_t, void*)`, `operator new[](size_t, void*)` | the pointer, inline |
| `operator delete(void*, void*)`, `operator delete[](void*, void*)` | nothing, inline |

The memory comes from [`malloc`] ([new.delete.single] p4 leaves that open): aligned to 8 on both
processors, and a request of 0 bytes gives a pointer of its own
([Basic Concepts](basic.md#dynamic-allocation-and-deallocation-functions)).  A null pointer given
to a deallocation function does nothing ([new.delete.single] p17).  The two sized forms with
`nothrow`, `operator delete(void*, size_t, const nothrow_t&)` and its array form, aren't declared.

### When there is no memory

<!-- tests TestCPPLibraryNewHandler -->

`operator new` tries [`malloc`]; when it gives nothing, `operator new` calls the new handler and
tries again, until [`malloc`] gives memory or there is no handler ([new.delete.single] p4).  Then:

- in a program built with exceptions it throws [`std::bad_alloc`];
- in a program built without them it returns a null pointer, which C++14 doesn't allow
  ([new.delete.single] p3).  `new T` then makes nothing and gives null: without exceptions the
  compiler tests the pointer
  ([Casts, typeid, new and delete](casts-and-memory.md#when-there-is-no-memory)).

The `nothrow` forms do the same but return a null pointer instead of throwing ([new.delete.single]
p5, p7).  [`std::set_new_handler`] sets the handler and returns the one before; it starts null
([set.new.handler] p1 to p3), and [`std::get_new_handler`] gives it ([get.new.handler] p1).  A
handler makes memory free and returns, throws [`std::bad_alloc`], or ends the program ([new.handler]
p2); one that sets the handler to null makes the next failure the last: a handler that sets itself
to null on its third call is called three times, and `operator new` then returns null in a program
without exceptions, on both processors.  Setting the handler at first returns null, as none was set
before, and [`std::get_new_handler`] then gives the handler set (`#!case TestCPPLibraryNewHandler`).

[`std::bad_alloc`] derives from [`std::exception`], and [`std::bad_array_new_length`] from
[`std::bad_alloc`]; their `what()` is `"std::bad_alloc"` and `"std::bad_array_new_length"`
([bad.alloc] p5, [new.badlength] p3, `#!case TestCPPLibraryWhatStrings`).
[`std::bad_array_new_length`] is thrown by `new T[n]` whose bytes are more than a [`size_t`] holds
([new.badlength] p1; [arrays](casts-and-memory.md#arrays) gives the limit).

### Replacing them

<!-- tests TestCPPLibrarySizedDeleteReplaced -->

A program may define any of the allocation and deallocation functions above but the placement
ones, and its definition is used instead of Libc65's ([replacement.functions] p2, p3).  Libc65's
are weak ([Assembly Output](output.md)), so a program's definition replaces them in the link; the
program needn't include `<new>` to define one.  A placement form, `operator new(size_t, void*)`,
can't be replaced: the compiler makes the object at the pointer without calling it
([placement](casts-and-memory.md#placement)).

C++14 has the library's forms call each other, so that replacing one changes the others
([new.delete.single] p8, p16, p24, [new.delete.array] p4, p8, p15, p21):

- the array forms call `operator new(size)` and `operator delete(ptr)`;
- the `nothrow` forms call the ordinary ones;
- the sized forms call the unsized ones.

Libc65's don't, but for the sized `operator delete` forms: each of the others calls [`malloc`] or
[`free`] itself.  So a program that replaces only `operator new(size_t)` has its function called by
`new T` alone, not by `new T[n]` or `new (std::nothrow) T`.  One that replaces only
`operator delete(void*)` has its function called by `delete p`, through the sized form, but not by
`delete[] p`.

Libc65's sized forms call the unsized ones: the sized `operator delete` calls `operator delete`, and
the sized `operator delete[]` calls `operator delete[]`.  A weak function is never inlined
([attributes](extensions.md#attributes)).  So a program's own unsized `operator delete` is called by
`delete p`, which calls the sized form
([deallocation functions and sizes](casts-and-memory.md#deallocation-functions-and-sizes)).  It is
called by `::operator delete(p, sizeof(int))` too (`#!case TestCPPLibrarySizedDeleteReplaced`).  A
program that replaces one of the others replaces every form it uses.

## Type identification: `<typeinfo>`

`<typeinfo>` declares [`std::type_info`], the class of the object `typeid` refers to, and
[`std::bad_cast`] and [`std::bad_typeid`] ([support.rtti] p1).  A `typeid` before the header is
included is refused ([expr.typeid] p6).

[`std::type_info`] can't be copied or assigned ([type.info]).  Its members are declared in Libc65's
header and defined nowhere: the compiler works each out where it is called, from the type info it
writes for each type ([`CCPP65IRFrontEnd::TypeInfoCall`]):

- `==` and `!=` compare the two type infos' addresses: a type has one type info in the whole
  program, so they compare equal when they describe the same type ([type.info] p2 to p4);
- `before` compares the addresses as unsigned numbers, an order that depends on the link
  ([type.info] p5, p6);
- `name()` is the type as a program writes it, `int` or `N::Box<double>` ([type.info] p9);
- `hash_code()` would be the address ([type.info] p7), but Libc65's header doesn't declare it, so a
  call of it is refused as a member the class doesn't have (`#!case TestCPPLibraryMissingRefused`).

[Objects at Run Time](objects.md#type-information) has the type info's words, labels and names.
C++14's `type_info` has a virtual destructor; Libc65's has none, so it isn't polymorphic
(`std::is_polymorphic<std::type_info>` is false), which a program sees only through such a trait:
the object is never destroyed.

[`std::bad_cast`] is thrown by a `dynamic_cast` to a reference that fails ([bad.cast] p1), and
[`std::bad_typeid`] by `typeid` of the object a null pointer points to ([bad.typeid] p1), in a
program built with exceptions; without them each stops the program
([Objects at Run Time](objects.md#routines-the-compiler-writes)).  Both derive from
[`std::exception`], and their `what()` is `"std::bad_cast"` and `"std::bad_typeid"`
(`#!case TestCPPLibraryWhatStrings`).

## Exception handling: `<exception>`

<!-- tests TestCPPLibraryWhatStrings SupportExceptionWithoutThrowing -->

`<exception>` has [`std::exception`], the base of the library's exceptions, with a virtual
destructor and a virtual `what()` ([exception] p1); [`std::bad_exception`]; the terminate and
unexpected handlers and [`std::terminate`], [`std::unexpected`] and [`std::uncaught_exception`];
[`std::exception_ptr`], [`std::current_exception`], [`std::rethrow_exception`] and
`std::make_exception_ptr`; and [`std::nested_exception`], `std::throw_with_nested` and
`std::rethrow_if_nested` ([support.exception] p1).  How each works at run time is on
[Exception Unwinding](unwinding.md#stdterminate-and-stdunexpected) and
[Rethrowing and std::exception_ptr](unwinding.md#rethrowing-and-stdexception_ptr); the rules on
[Exception Handling](exceptions.md).  In short:

- `what()` is `"std::exception"` for a [`std::exception`] and `"std::bad_exception"` for a
  [`std::bad_exception`] ([exception] p7, [bad.exception] p5, `#!case TestCPPLibraryWhatStrings`).
- [`std::terminate`] calls the handler [`std::set_terminate`] set, once, and [`abort`] if it returns
  or there is none ([terminate] p2, [terminate.handler] p3).  A null handler is the same as none
  ([set.terminate] p2).
- [`std::exception_ptr`] is one pointer, 4 bytes, the exception object it holds or 0, which
  compares equal to `nullptr` when it holds none ([propagation] p2, p4).
- `std::make_exception_ptr`, `std::throw_with_nested` and `std::rethrow_if_nested` throw, so are
  there only in a program built with exceptions.

The functions that don't throw, [`std::terminate`] and the handlers among them, are compiled in a
program built without exceptions too: Libc65's `exception.cpp` leaves out only what throws, and
every build links it, whatever the option: [`std::set_terminate`], [`std::get_terminate`],
[`std::uncaught_exception`] and [`std::exception`]'s `what()` work in a program that throws nothing
(`#!case SupportExceptionWithoutThrowing`).

## Initializer lists: `<initializer_list>`

<!-- tests SupportInitializerList -->

`std::initializer_list<E>` gives access to an array of `const E` that a list in braces makes
([support.initlist] p1, p2).  It has the types `value_type` (`E`), `reference` and
`const_reference` (`const E&`), `size_type` ([`size_t`]), and `iterator` and `const_iterator`
(`const E*`); `size()`, `begin()` and `end()`, `end()` being `begin() + size()`; and a default
constructor that makes an empty list, whose `begin()` and `end()` are both null
([support.initlist.cons] p1, p2, [support.initlist.access] p1 to p3).  `std::begin` and `std::end`
of a list are its `begin()` and `end()` ([support.initlist.range] p1, p2).  Every member is
`constexpr`, so an empty list can be a `constexpr` variable and its `size()` used in a
`static_assert` (`#!case SupportInitializerList`).

A list in braces that initialises a `std::initializer_list<E>`, a parameter of one or a class's
constructor that takes one, makes an array of its elements, each copy initialised, and the list
refers to it ([dcl.init.list] p5).  A range `for` walks it, and `{}` is an empty one
(`#!case SupportInitializerList`).  Copying a list copies the pointer and the count, not the
elements.

Libc65's class is a pointer to the first element and a [`size_t`] count, which is how the compiler
fills it: 6 bytes on the W65C816 and 8 on the 65C64.
[Objects at Run Time](objects.md#stdinitializer_list) has the layout, where the array lives, and
two places where it differs from C++14.

## Other runtime support

<!-- tests SupportCstdargCstdboolCstdalignCiso646 -->

C++14's other runtime headers are C's, with a few changes ([support.runtime] p1, p2).  Libc65 has
`<cstdarg>`, `<cstdbool>` and `<cstdalign>`, and `<ciso646>`; it has `signal.h` but not
`<csignal>`, and neither `<csetjmp>` nor `setjmp.h` (`#!case TestCPPLibraryMissingRefused`).

| Header | Has |
|---|---|
| `<cstdarg>` | `std::va_list`, and the macros [`va_start`], [`va_arg`], [`va_copy`] and [`va_end`] |
| `<cstdbool>` | [`__bool_true_false_are_defined`], 1; `bool`, `true` and `false` are the language's ([support.runtime] p8) |
| `<cstdalign>` | [`__alignas_is_defined`], 1; `alignas` and `alignof` are the language's ([support.runtime] p7) |
| `<ciso646>` | nothing: `and`, `or`, `not` and the other alternative tokens are the language's, and no header defines them as macros ([headers] p7, [Lexical Conventions](lexical.md#alternative-tokens)) |

`#!case SupportCstdargCstdboolCstdalignCiso646` sums `int` and `long` variadic arguments, copies a
[`va_list`] with [`va_copy`], and uses each macro and token.

### Variable arguments

A function with `...` reads its arguments past the last named one with the `<cstdarg>` macros.
`va_start(ap, last)` names the last parameter before the `...` ([support.runtime] p3).  A
reference, or a type that an argument for `...` wouldn't have (a `char`, a `float`), as that
parameter is undefined.

Libc65's [`va_list`] is a `char*`, 4 bytes on both processors
(`#!case TestCPPLibraryAlignAndVaList`).  It walks the stack from the last named parameter
upwards.  The arguments are pushed last first, each at its own size, and on the W65C816 in 16 bit
units, so a promoted `char` takes 2 bytes there.  `va_arg(ap, T)` reads a `T` and steps past it;
[`va_copy`] copies the pointer, and [`va_end`] clears it.  The argument passing it relies on is on
[Calling Conventions](calling.md).

An object of a class can't be passed through `...`, or be the last named parameter of a variadic
function; C++14 takes a trivially copyable one.

### Signals and non-local jumps

`signal.h` has [`signal`] and [`raise`] and the six signals [`SIGABRT`], [`SIGFPE`], [`SIGILL`],
[`SIGINT`], [`SIGSEGV`] and [`SIGTERM`].  Nothing raises a signal but [`raise`]: no interrupt, fault
or [`abort`] does.  [`raise`] calls the handler [`signal`] set, resetting it to [`SIG_DFL`] first,
does nothing for [`SIG_IGN`], and ends the program with [`EXIT_FAILURE`] for [`SIG_DFL`].  A handler
may be any function ([support.runtime] p10 leaves a handler that isn't a plain C function to the
implementation): [`raise`] calls it as any call is made.  [`signal`] and [`raise`] are declared with
C++ linkage, not C's.

There is no `setjmp` and `longjmp`: a program built with exceptions uses `throw` instead.

## Moving and forwarding: `<utility>`

Libc65's `<utility>` has the parts of clause 20 the language leans on, as C++14 defines them
([utility]): `std::move(t)`, `t` as an rvalue, and `std::forward<T>(t)`, `t` as `T` was deduced,
both `constexpr` and `noexcept` ([forward] p2, p6); `std::move_if_noexcept(t)`, an rvalue unless
moving may throw and copying can be done instead ([forward] p9); `std::declval<T>()`, declared and
never defined, for where nothing is evaluated ([declval] p1); and `std::swap` of two objects and of
two arrays, `noexcept` when moving is ([utility.swap]).  Forwarding an rvalue as an lvalue is
refused by a `static_assert` ([forward] p3).  Its program in `#!case TestLibc65FreestandingHeaders`
uses each, and returns what g++ gives with the host's headers.

`std::exchange`, `std::pair`, `std::make_pair`, `std::integer_sequence` and the `rel_ops`
operators aren't there.  Libc65's `<type_traits>` keeps a `declval` of its own, `__declval`, for its
traits, so it needn't include `<utility>`.

## Type traits: `<type_traits>`

<!-- tests MetaBuiltinTrivialTraits MetaConstructibleImplicitCopy MetaTraitPackArguments
MetaCategoryIncomplete MetaBaseOfIncompleteBase MetaPolymorphicIncompleteRefused
MetaBaseOfIncompleteDerivedRefused TestCPPLibraryAlignedStorage MetaConvertibleAsksAccess
MetaAddReferenceToVoid -->

Libc65's `<type_traits>` has every trait of C++14 ([meta.type.synop]): `integral_constant`,
`true_type` and `false_type`; the primary and composite type categories; the type properties and
their queries (`alignment_of`, `rank`, `extent`); the relations `is_same`, `is_base_of` and
`is_convertible`; the transformations, `decay`, `common_type`, `enable_if`, `conditional`,
`underlying_type`, `result_of`, `aligned_storage` and `aligned_union` among them; and the `_t`
aliases.  `aligned_storage` takes any power of two as its alignment
(`#!case TestCPPLibraryAlignedStorage`).  `#!case TestLibc65FreestandingHeaders` runs one program
over a few of each group.

What C++ alone can't tell, the header asks the compiler with its type traits
([Extensions](extensions.md#type-traits)): `is_union`, `is_enum`, `is_class`, `is_empty`,
`is_polymorphic`, `is_abstract`, `is_final`, `is_trivial`, `is_trivially_copyable`,
`is_standard_layout`, `is_pod`, `is_literal_type`, `is_constructible`, `is_assignable`, their
trivial forms, `has_virtual_destructor`, `is_base_of`, `is_convertible` and `underlying_type`.
The rest are templates over them, `is_destructible` and the `nothrow` traits a `noexcept` or a
SFINAE test of the operation.  So each answers as the compiler does:

- `is_trivially_constructible<T, Args...>` is true when making a `T` from `Args` runs nothing the
  program or the compiler writes: from nothing for a class without a constructor of its own, from
  an object of a class whose constructor for it is trivial, and from any argument a fundamental type
  converts from.  A class with a constructor of the program's, a copy of its own or a vtable isn't
  trivially made so ([meta.unary.prop] Table 49, `#!case MetaBuiltinTrivialTraits`).
- `is_trivially_assignable<T, U>` is true when assigning runs no `operator=` the program writes,
  and needs `T` to be an lvalue reference to something that isn't `const`
  (`#!case MetaBuiltinTrivialTraits`).
- `has_virtual_destructor<T>` is true when `T`'s destructor is virtual, its own or a base's
  (`#!case MetaBuiltinTrivialTraits`).
- A class with constructors of its own still has the copy and move constructors the compiler
  writes, from an lvalue or an rvalue of it, and they are trivial ([class.copy] p7,
  `#!case MetaConstructibleImplicitCopy`).
- `is_constructible<T, Args...>` is whether `T t(create<Args>()...);` would compile, `create` giving
  an rvalue reference to each argument ([meta.unary.prop] p7); the compiler's trait takes a pack
  expansion as its arguments, `Args...` and `Args&&...`, so the template is written with it
  ([temp.variadic] p4, `#!case MetaTraitPackArguments`).  It is written in the library, so a private
  or protected constructor makes it false wherever it is used, `is_assignable` and `is_convertible`
  alike (`#!case MetaConvertibleAsksAccess`).
- `add_lvalue_reference<void>` and `add_rvalue_reference<void>` are `void`, which has no reference
  to it ([meta.trans.ref], `#!case MetaAddReferenceToVoid`).
- `is_class`, `is_union` and `is_enum` take a class that is only declared, or one inside its own
  definition, and answer as it is declared; a class template's instance isn't made for them
  ([meta.unary.prop] p3, `#!case MetaCategoryIncomplete`).  `is_base_of<B, D>` needs `D` complete
  only when the two are different classes, not unions: an incomplete `B` gives false, and an
  incomplete class is its own base (`#!case MetaBaseOfIncompleteBase`).  The other traits need
  the class complete, and refuse one that isn't (`#!case MetaPolymorphicIncompleteRefused`,
  `#!case MetaBaseOfIncompleteDerivedRefused`).

Where a trait asks the compiler, the compiler's differences are the trait's: `is_empty` is true for
an empty union and false for a class whose only members are bit-fields of width 0
([Extensions](extensions.md#type-traits)).  `alignment_of<T>` is `alignof(T)`, so 1 for every type
on the W65C816 ([Data Layout](data.md#alignment)).

## Atomics: `<atomic>`

<!-- tests AtomicsOperations AtomicsCopyRefused AtomicsFloatFetchAddRefused
TestLibc65FreestandingAtomicInterrupts TestLibc65FreestandingAtomicWords -->

C++14's atomics are for threads: an operation on an atomic object is one that no other thread
sees half done, and memory orders say what other memory a thread sees with it ([atomics.general]
p1, [atomics.order] p1).  What can come between two instructions is an interrupt, and, in a
W65C816 program with the HCP65 kernal's threads, a switch to another of the program's threads.
Libc65's `<atomic>` is for an object an interrupt handler and the code it interrupts both use, or
two threads use: each operation on it is done or not started as the handler or the other thread
sees it, because it holds the interrupts off while it works, and the kernal doesn't switch threads
while they are off ([how each is done](#how-each-is-done)).

### What there is

`std::atomic<T>` is there for any trivially copyable `T` of 1, 2, 4 or 8 bytes.  It has `store`,
`load`, conversion to `T`, assignment from a `T`, `exchange`, `compare_exchange_weak` and
`compare_exchange_strong` ([atomics.types.generic] p1, [atomics.types.operations.req]).  The
arithmetic it adds depends on `T` ([atomics.types.generic] p4, p6):

- For the integer types but `bool`: `fetch_add`, `fetch_sub`, `fetch_and`, `fetch_or`,
  `fetch_xor`, `++`, `--` and the compound assignments.  Signed arithmetic wraps
  ([atomics.types.operations.req] p30).
- For pointers: `fetch_add` and `fetch_sub` in elements, `++`, `--`, `+=` and `-=`.
- For `double`: none.  `d.fetch_add(1.0)` is refused (`#!case AtomicsFloatFetchAddRefused`).

An atomic object can't be copied or assigned from another: its copy constructor and assignment are
deleted ([atomics.types.generic] p3, `#!case AtomicsCopyRefused`).

Beside the class there are the named types `atomic_int`, `atomic_llong`, `atomic_size_t` and the
rest ([atomics.types.generic] p7, p8); `std::atomic_flag` with `test_and_set` and `clear`, and
`ATOMIC_FLAG_INIT` ([atomics.flag] p1 to p4); the free functions `atomic_load`, `atomic_exchange`,
`atomic_fetch_add`, `atomic_flag_test_and_set` and the rest with their `_explicit` forms;
`ATOMIC_VAR_INIT`; `kill_dependency`; and the fences.  `#!case AtomicsOperations` uses an `int`, a
`long long` across its 32 bit halves, a `char`, a pointer, an `atomic_flag` and the free functions.

An `atomic<T>` is a `T`, the same size, and is made as a `T` is: a global
`std::atomic<long long> g(5);` is constant initialised.  A `T` of any other size, `atomic` of a 3
byte class, is refused where it is used, as its `load()` is (`#!case TestCPPLibraryMissingRefused`).

### How each is done

Every `ATOMIC_..._LOCK_FREE` macro is 2, and `is_lock_free()` is true for every object
([atomics.lockfree] p1, p2): nothing takes a lock.  A load or a store of 1 or 2 bytes is one
instruction, which an interrupt can't come into.  Every other operation is a routine of Libc65's for
the object's size (`atomic65C64.asm` on the 65C64, `atomicW65C816.asm` on the W65C816) that holds
the interrupts off only while it reads and writes the object, then puts them back as they were: so a
routine called with interrupts off leaves them off, and a handler may call one.  A routine takes one
argument, a pointer to a block of four pointers: the object, the expected value, the value to store
or apply, and where the value before goes; compare and exchange returns 1 if it stored.

On the W65C816 a load or a store of 4 bytes, a pointer's or a `long`'s, has routines of its own,
`__AtomicLoad32Word` and `__AtomicStore32Word` (`atomicW65C816.asm`): the object's address comes in
A and X, and the interrupts are held off only between its two words.  A program built with the
HCP65's threads loads one at every StandardLib [`Ptr`] it follows, and these take a few tens of
cycles where the general routine, with its block of arguments, takes hundreds.  The 65C64 has none:
its 4 byte loads and stores use the general routine.

`#!case TestLibc65FreestandingAtomicInterrupts` adds to a `long long`, a `long`, a `short` and a
`signed char` in a loop while an interrupt handler written in assembly adds to the same objects,
raised as often as the program lets it in: not one add of either is lost on either processor.
`#!case TestLibc65FreestandingAtomicWords`, on the W65C816, stores values with two equal halves
in an `atomic<long>` while a handler adds up the halves it finds there, and loads another that the
handler adds 1 to each half of: the handler's two sums are equal and no load sees the halves
differ, where a plain `long` the handler adds to the same way is seen torn.

Every memory order acts as `memory_order_seq_cst`: a program's threads all run on its own
processor, and a call of a function the compiler can't see into is as far as it moves a memory
access, so `atomic_thread_fence` and `atomic_signal_fence` do nothing.

The atomics are atomic on one processor only.  On Mainboard Full, programs on different processors
can share a [block of memory](../../hcp65/memory.md#shared-memory), and holding the interrupts off
doesn't stop another processor: nothing locks main memory for a read-modify-write, so an atomic in a
shared block may be seen half done from another processor.  Data shared between processors needs a
structure only one side writes, or one built from single byte reads and writes.
`compare_exchange_weak` never fails when the values are equal, which [atomics.types.operations.req]
p25 allows it to.

Code that loads an atomic object in a loop, waiting for a handler to change it, reads it each
time round: a load is a routine call, or a read through a `volatile` pointer, which the optimiser
keeps.

## Left to the implementation

What C++14 leaves to the implementation in these clauses, and the answer here:

| N4140 | Left open | The answer |
|---|---|---|
| [intro.compliance] p7, [compliance] p2 | A freestanding implementation's headers | Table 16's, `<utility>`, and C's of [above](#freestanding-and-hosted) |
| [support.types] p3 | [`NULL`] | `0L` |
| [support.types] p5 | [`ptrdiff_t`] | `long` on the W65C816, `int` on the 65C64: 4 bytes on both |
| [support.types] p6 | [`size_t`] | `unsigned int`: 2 bytes on the W65C816, 4 on the 65C64 |
| [numeric.limits.members] p63 | Which types trap | None |
| [support.start.term] p8 | The status a program ends with | The value given, as it is ([Start-up and Exit](startup.md#returning-from-main)) |
| [new.delete.single] p4 | Whether `operator new` calls [`malloc`] | It does |
| [new.badlength] p1 | The largest array `new` makes | One whose bytes, with its count, a [`size_t`] holds |
| [bad.alloc] p5, [new.badlength] p3, [bad.cast] p3, [bad.typeid] p3, [exception] p7, [bad.exception] p5 | `what()` | `"std::"` and the class's name: `"std::bad_alloc"` |
| [type.info] p1, p6 | The order `before` gives | The type infos' addresses, which the link chooses |
| [type.info] p9 | `name()` | The type as a program writes it ([Objects at Run Time](objects.md#names)) |
| [set.terminate] p2 | Whether a null handler is the default one | It is: both call [`abort`] |
| [support.initlist.access] p1 | `begin()` and `end()` of an empty list | Both null |
| [support.runtime] p10 | A signal handler that isn't a plain C function | Called as any function is |
| [atomics.lockfree] p1 | The `ATOMIC_..._LOCK_FREE` values | 2 for every type |

## Where the compiler and Libc65 differ

They differ from C++14 in these places, each said in its section:

- `__STDC_HOSTED__` is 1, though the implementation is freestanding
  ([freestanding and hosted](#freestanding-and-hosted)).
- Built without exceptions, `operator new` returns a null pointer when there is no memory
  ([when there is no memory](#when-there-is-no-memory)).
- Libc65's allocation and deallocation functions each call [`malloc`] or [`free`] themselves, so
  replacing one doesn't change the others, but for the sized `operator delete`, which calls the
  unsized one ([replacing them](#replacing-them)).
- [`std::type_info`] has no `hash_code()` and no virtual destructor
  ([type identification](#type-identification-typeinfo)).
- `<cstdint>` lacks the limits of the least and fast types, of `wchar_t`, `wint_t` and
  [`sig_atomic_t`]; [`INT32_C`] and [`UINT32_C`] give a `long` and an `unsigned long` on the 65C64,
  where [`int32_t`] is an `int` ([integer types](#integer-types-cstdint)).
- `std::atomic<T>` takes only a `T` of 1, 2, 4 or 8 bytes ([atomics](#atomics-atomic)).
- An object of a class can't be passed through `...` ([variable arguments](#variable-arguments)).
- [`signal`] and [`raise`] have C++ linkage ([signals](#signals-and-non-local-jumps)).

## What isn't supported

Of clause 18: `<csetjmp>` (`setjmp` and `longjmp`), the `<c...>` forms `<csignal>` and `<ctime>`
(their `.h` forms are there), and `<cstdlib>`'s `std::getenv` (`stdlib.h`'s [`getenv`] finds
nothing), `system` and multibyte functions.  Of clause 20: all of `<utility>` but `std::move`,
`std::forward`, `std::move_if_noexcept`, `std::declval` and `std::swap`, and the rest of the
general utilities.  Of clause 29: atomic objects of other sizes than 1, 2, 4 and 8 bytes.  The rest
of the library past these clauses (the strings, containers, algorithms, streams, `<memory>` and
`<thread>`) isn't there.
