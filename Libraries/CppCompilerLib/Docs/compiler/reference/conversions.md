# Standard Conversions

The standard conversions of C++14's clause 4: the conversions the compiler makes of a value with no
cast and no conversion function, from an lvalue to its value, between the arithmetic types, between
pointers, and to `bool`.  Each rule is given with its N4140 section.  What N4140 leaves to the
implementation and where the compiler differs from it are gathered at the end.  The sizes and bits
of the types converted are on the [Data Layout](data.md) page; how an overloaded call ranks the
conversions is on the [Overloading](overloading.md) page, and the casts, which make conversions that
no implicit conversion makes, are on the [Casts, typeid, new and delete](casts-and-memory.md) page.

The processors differ in one thing that matters here: `int` is 16 bits on the W65C816 and 32 on
the 65C64, while `short` is 16 bits and `long` 32 on both.  So on the W65C816 an `unsigned short`
promotes to `unsigned int`, `long` is wider than `int`, and a conversion to `int` cuts a value
to 16 bits.

## Conversion sequences

<!-- tests ConvContextualBool* ConvContextualSwitch* ConvExplicitDirectInitialisation
ConvExplicitCopyListInitialisationRefused -->

A standard conversion sequence is made of up to three steps, in this order: an lvalue to rvalue,
array to pointer or function to pointer conversion; a promotion or one of the numeric, pointer,
pointer to member or boolean conversions; a qualification conversion ([conv] p1).  Each step may be
left out.  An expression converts to a type `T` implicitly when `T t = e;` would be well formed
([conv] p3).

An expression *contextually converted to `bool`* is converted as `bool t(e);` would be: as a direct
initialisation, so a class's `explicit operator bool` is used ([conv] p4).  The conditions of `if`,
`while`, `do` and `for`, the operands of `!`, `&&` and `||`, and the first operand of `?:` are
converted so (`#!case ConvContextualBool`).  Anywhere else such a class doesn't convert to `bool`:
as a copy initialiser (`#!case ConvContextualBoolInitRefused`), as an argument
(`#!case ConvContextualBoolArgumentRefused`), or as an operand of `+`
(`#!case ConvContextualBoolArithmeticRefused`).

Written as a declaration, `bool t(e);` with a class that has only an `explicit operator bool` is
taken, and so is `int i(e);` with only an `explicit operator int`: a direct initialisation of a
non-class type may use an explicit conversion function ([over.match.conv] p1).  So may these direct
initialisations (`#!case ConvExplicitDirectInitialisation`, [`CCPPBinder::IsDirectInitialiser`]):

- `T x{e}`;
- a global and a static local, initialised so;
- a member in a constructor's initialiser list, `m(e)` or `m{e}`;
- `new T(e)`.

`int i = {e};` copy initialises and is refused (`#!case ConvExplicitCopyListInitialisationRefused`).
A cast (`static_cast<bool>(e)`) uses the function too.

A `switch`'s condition is *contextually implicitly converted* to an integer ([conv] p5): an object
of a class converts when its conversion functions that aren't explicit give exactly one integer or
enumeration type (`#!case ConvContextualSwitch`).  The compiler takes an unscoped enumeration only.
A class with two (to `int` and to `long`) is refused, as is one whose only function is explicit
(`#!case ConvContextualSwitchTwoRefused`, `#!case ConvContextualSwitchExplicitRefused`).

## Lvalue to rvalue

<!-- tests ConvPrvalueCvStripped ConvLvalueToRvalueIncompleteRefused ConvLvalueNotReadInSizeof -->

An lvalue (a glvalue) of a type that isn't a function or an array is converted to a prvalue where
its value is needed: the object is read ([conv.lval] p1).  The value's type, where it isn't a class,
loses `const` and `volatile`: `static_cast<const int>(c)`, a call of a function returning
`const int`, and `+v` of a `volatile int` are all `int`, while a function returning `const S` gives
a `const S` (`#!case ConvPrvalueCvStripped`).  An object whose type is incomplete can't be read, so
an lvalue of an incomplete class passed to `...` is refused
(`#!case ConvLvalueToRvalueIncompleteRefused`).

In an unevaluated operand (of `sizeof`, `decltype`, `noexcept`, or `typeid` of anything but an
lvalue of a polymorphic class) nothing is read and nothing is called: `sizeof(*Null())` is
`sizeof(int)`, and the function isn't called ([conv.lval] p2, `#!case ConvLvalueNotReadInSizeof`).
The value of an lvalue of type `std::nullptr_t` is a null pointer constant: a global `nullptr_t`
passed by value compares equal to `nullptr` (`#!case NullPointerConversions`).

## Array to pointer

<!-- tests ConvArrayToPointer ConvArrayToPointerMulti ConvArrayReturned* ConvArrayCast -->

An lvalue or rvalue of type "array of `N` `T`", or of an array of unknown bound, converts to a
pointer to its first element ([conv.array] p1).  So an array given to a `T*` parameter, `ga + 2`,
`*"xyz"`, a string literal given to a `const char*`, an array declared `extern int gu[];` before its
bound is known, and an array member of a class returned by value all give pointers
(`#!case ConvArrayToPointer`).  The conversion isn't made under `sizeof` or `&`: `sizeof(ga)` is the
whole array's size, and `&ga` is a pointer to the array.  An array of arrays converts to a pointer
to its first row: `+gm` of an `int[2][3]` is an `int (*)[3]`, while `*gm` is an `int (&)[3]`, a
whole row (`#!case ConvArrayToPointerMulti`).

An array a function returns by reference converts too ([`CCPP65TypeChecker::Load`]).  For
`int (&F())[3]`, `F()[1]`, `2[F()]`, `*F()` and `int* p = F()` reach the array
(`#!case ConvArrayReturned`), while `sizeof(F())`, `&F()`, `auto& r = F()` and a `T (&)[N]` take the
array itself (`#!case ConvArrayReturnedDeduced`, `#!case ConvArrayReturnedRows`):

- The function may be a member (`#!case ConvArrayReturnedMembers`), an operator
  (`#!case ConvArrayReturnedOperators`), a conversion function
  (`#!case ConvArrayReturnedConversion`), a template (`#!case ConvArrayReturnedTemplates`) or
  `constexpr` (`#!case ConvArrayReturnedConstant`), and the array picked by `?:`, a comma or a
  lambda (`#!case ConvArrayReturnedChoices`).  A cast to a reference to an array gives one as well
  (`#!case ConvArrayCast`), and an `A&&` an xvalue (`#!case ConvArrayReturnedXvalue`).
- Its elements may be characters (`#!case ConvArrayReturnedText`), objects
  (`#!case ConvArrayReturnedObjects`, `#!case ConvArrayReturnedConstObjects`), `long`s or pointers
  (`#!case ConvArrayReturnedElements`).
- The pointer is a prvalue.  It may be a condition, a `void*` or an argument for `...`
  (`#!case ConvArrayReturnedConditions`), chooses overloads (`#!case ConvArrayReturnedOverloads`),
  and binds to an `int*&&` or an `int* const&` (`#!case ConvArrayReturnedBinds`) and not to an
  `int*&` (`#!case ConvArrayReturnedPointerBoundRefused`).  `F() = g` and `++F()` are refused
  (`#!case ConvArrayReturnedAssignedRefused`, `#!case ConvArrayReturnedIncrementRefused`).

A string literal converts to `char*` as well as to `const char*`, which C++14 doesn't allow
([Diagnostics](diagnostics.md#string-literals-as-char-pointers) has the warning that can be asked
for).

## Function to pointer

<!-- tests ConvFunctionToPointer ConvMemberFunctionNoAmpersandRefused ConvFunctionReturned
OverAddressSameType OverAddressOther* -->

An lvalue of a function type converts to a pointer to the function ([conv.func] p1).  So `f` and
`&f` give the same pointer, a function or a reference to one can be passed for a pointer parameter,
and `*f` and `**f` are the function again, which converts again (`#!case ConvFunctionToPointer`).
`decltype(f)` is the function type, `int(int)`, and `decltype(+f)` the pointer, `int (*)(int)`.  A
function that a call returns by reference is one too: `R()(1)` calls it, and `int (*p)(int) = R()`
points to it (`#!case ConvFunctionReturned`).

The pointer is to the function's own type, however it is written, `int(const int)` and `int(int)`
being one (`#!case OverAddressSameType`).  There is no conversion to a pointer to another function
type, so with `int g(int)`, `int (*p)(long) = &g` is refused, as it is for an overloaded name
([over.over] p7, `#!case OverAddressOtherTypeRefused`).  So is it for:

- another result (`#!case OverAddressOtherResultRefused`) or a `...` more
  (`#!case OverAddressOtherTypeEllipsisRefused`);
- a global (`#!case OverAddressOtherTypeGlobalRefused`), an assignment
  (`#!case OverAddressOtherTypeAssignedRefused`), a result
  (`#!case OverAddressOtherTypeReturnedRefused`), a default argument
  (`#!case OverAddressOtherTypeDefaultArgumentRefused`), and a member by its initialiser
  (`#!case OverAddressOtherTypeFieldRefused`), a constructor's list
  (`#!case OverAddressOtherTypeMemberInitialiserRefused`) or in an array
  (`#!case OverAddressOtherTypeElementRefused`);
- a static member function (`#!case OverAddressOtherTypeStaticMemberRefused`) and a template's
  instance (`#!case OverAddressOtherTypeInstanceRefused`);
- a `static_cast` (`#!case OverAddressOtherTypeStaticCastRefused`).  A `reinterpret_cast` or the
  cast notation makes one.

A non-static member function has no such conversion: a pointer to it is made only by `&` and its
qualified name, so `int (S::*p)() = S::f;` is refused
(`#!case ConvMemberFunctionNoAmpersandRefused`).

## Qualification conversions

<!-- tests ConvQualification* -->

A pointer converts to a pointer to the same type with more `const` or `volatile` added ([conv.qual]
p1), and a pointer to a member to one whose member type has more ([conv.qual] p2): `int*` to
`const int*`, `const volatile int*` or `volatile int*`, and `int S::*` to `const int S::*`
(`#!case ConvQualification`).  A conversion never takes one away: `const int*` to `int*`,
`volatile int*` to `const int*` and `const int S::*` to `int S::*` are refused
(`#!case ConvQualificationDropConstRefused`, `#!case ConvQualificationDropVolatileRefused`,
`#!case ConvQualificationMemberDropRefused`).

A pointer to a pointer may gain `const` or `volatile` at a deeper level only when every level
between it and the outermost is `const` in the type converted to ([conv.qual] p4), so that the
conversion can't be used to store a pointer to a `const` object in an `int*`.  So `int**` converts
to `const int* const*`, while `int**` to `const int**` is refused
(`#!case ConvQualificationMultiLevelRefused`), and so is `int***` to `const int** const*`, whose
middle level isn't `const` (`#!case ConvQualificationMiddleConstRefused`).  The same rule holds for
a type made of pointers and pointers to members ([conv.qual] p5 to p7): `int* S::*` converts to
`const int* const S::*`, and a pointer to that to `const int* const S::* const*`
(`#!case ConvQualificationMixedMember`).

## Integral promotions

<!-- tests ConvPromotion* ConvScopedEnumToIntRefused -->

A promotion converts a small integer type to `int`, or to a type at least as wide, without
changing its value.  The operands of the arithmetic and bitwise operators, unary `+`, `-` and `~`,
and an argument passed to `...`, are promoted.

- `bool` promotes to `int`, 0 or 1 ([conv.prom] p6).
- `char`, `signed char`, `unsigned char`, `short` and `unsigned short` promote to `int` if
  `int` holds all their values, and otherwise to `unsigned int` ([conv.prom] p1).
- `wchar_t`, `char16_t` and `char32_t` promote to the first of `int`, `unsigned int`, `long`,
  `unsigned long`, `long long` and `unsigned long long` that holds all their values
  ([conv.prom] p2).
- An unscoped enumeration with no fixed underlying type promotes to the first of the same list
  that holds all its values ([conv.prom] p3).  The compiler takes the list from its underlying
  type, which is already the smallest of that list holding its enumerators
  ([Data Layout](data.md#enumerations)), so the enumeration promotes to its underlying type.
- An unscoped enumeration with a fixed underlying type promotes to that type, and on to what the
  type promotes to ([conv.prom] p4): `enum Fixed : unsigned char` gives an `int`,
  `enum FixedLong : long` a `long`.
- A bit-field promotes to `int` if `int` holds all the values its width gives it, else to
  `unsigned int` if that does, and otherwise isn't promoted beyond what its declared type
  promotes to.  A bit-field of an enumeration promotes as the enumeration does ([conv.prom] p5).

A scoped enumeration (`enum class`) has no promotion: `+E::B` and `int i = E::B;` are refused
(`#!case ConvPromotionScopedEnumRefused`, `#!case ConvScopedEnumToIntRefused`).

Since `int` is 16 bits on the W65C816, the types that promote to `unsigned int` or wider differ:

| Type | W65C816 | 65C64 |
|---|---|---|
| `bool`, `char`, `signed char`, `unsigned char`, `short` | `int` | `int` |
| `unsigned short` | `unsigned int` | `int` |
| `wchar_t`, `char16_t` | `unsigned int` | `int` |
| `char32_t` | `unsigned long` | `unsigned int` |
| `enum { B0 = 0xFFFF }` | `unsigned int` | `int` |
| `enum { B0, B1 = 0xFFFFFFFFu }` | `unsigned long` | `unsigned int` |
| `enum { H0 = -1, H1 = 0x7FFFFFFFFFLL }` | `long long` | `long long` |
| `unsigned b : 15`, `int c : 4`, `bool d : 1`, `long e : 16` | `int` | `int` |
| `unsigned long c : 16` | `unsigned int` | `int` |
| `unsigned long d : 17`, `long b : 20` | `unsigned long`, `long` | `int` |

(`#!case ConvPromotionSmallTypes`, `#!case ConvPromotionCharTypes`, `#!case ConvPromotionEnum`,
`#!case ConvPromotionBitField`; `#!case ConvPromotionWidths` has the `0xFFFF` enumeration,
`long e : 16` and the last two rows, comparing with `sizeof(int)`.)

What a promotion to `unsigned int` does to arithmetic is the reason to know it: with
`unsigned short us = 1`, `us - 2 < 0` is true on the 65C64, where the subtraction is in `int`, and
false on the W65C816, where it is in `unsigned int` and gives 65535
(`#!case ConvPromotionUnsignedShortValue`).  An `unsigned char` always promotes to `int`, so `-uc`
is -1 and `~uc` is -2 for an `uc` of 1 on both.

A promotion is a better conversion than any but an exact match in overload resolution
([Overloading](overloading.md)), so `f(short)` calls `f(int)` over `f(long)`, a `bool` and an
enumerator call `f(int)`, and an `unsigned short` or a `char16_t` calls `f(int)` on the 65C64 and
`f(unsigned int)` on the W65C816 (`#!case ConvPromotionOverload`).

## Floating point promotion

<!-- tests ConvFloatPromotionVariadic -->

A `float` promotes to `double`, and that is the only floating point promotion ([conv.fpprom] p1,
p2).  It is made of an argument passed to `...`, so `va_arg(ap, double)` reads a `float` that was
passed, as `va_arg(ap, int)` reads a `short` (`#!case ConvFloatPromotionVariadic`), and it is
preferred over the conversion to `long double` in overload resolution
(`#!case ConvPromotionOverload`).  Arithmetic on two `float`s is done as `float`: `f + f` is a
`float` ([Integer conversion rank](#integer-conversion-rank-and-the-usual-arithmetic-conversions)).

## Integral conversions

<!-- tests ConvIntegral* TestCPP65GeneratorConversions TestCPPConvIntegralByProcessor -->

An integer or an unscoped enumeration's value converts to any integer type ([conv.integral] p1).
Nothing converts to an enumeration without a cast (`#!case DclEnumFromIntRefused`), except in a C
source or a build with C's conversions ([Compile Options](options.md#casts-and-cs-conversions)).

- To an unsigned type of n bits the value is the one congruent to it modulo 2<sup>n</sup>: its low n
  bits ([conv.integral] p2).  `-1` becomes all ones in any unsigned type, 300 becomes 44 in an
  `unsigned char`, `0x12345678L` becomes `0x5678` in an `unsigned short`
  (`#!case ConvIntegralUnsigned`).
- To a signed type that holds the value, the value is unchanged: a narrower type, signed or not,
  extends to a wider signed one, so `(long)(signed char)-2` is -2 and `(long long)60000u` is 60000
  (`#!case ConvIntegralSigned`).
- To a signed type that doesn't hold the value, the result is implementation-defined
  ([conv.integral] p3).  The compiler keeps the low n bits as two's complement: `(signed char)200`
  is -56, `(short)0x12348765L` is -30875 (`0x8765`), and `(long)0xFFFFFFFEul` is -2
  (`#!case ConvIntegralNarrowSigned`).
- A `bool` converts to 0 or 1 ([conv.integral] p4); a conversion to `bool` is a boolean
  conversion ([below](#boolean-conversions)).

No conversion, then, does more than drop high bits or extend by the sign (of a signed source) or
by zeros (of an unsigned one): a `char` of -1 converted to `unsigned long long` is all ones, an
`unsigned` of `0xFFFFFFFF` converted to `long long` has a zero high word, and a `long long`
converted to `int` keeps its low word.  `#!case TestCPP65GeneratorConversions` checks these on the
65C64, with the compound assignments that convert back to a narrow type
(`unsigned char u = 250; u += 10;` leaves 4, `++` of a `char` 127 gives -128) and the comparisons
the usual arithmetic conversions decide (an `unsigned` 200 isn't greater than an `int` -56).

Where `int` is 16 bits the same rules cut more, as constants and at run time
(`#!case TestCPPConvIntegralByProcessor`):

| | W65C816 | 65C64 |
|---|---|---|
| `unsigned int u = -1;` | 65535 | 4294967295 |
| `int i = 70000L;` | 4464 | 70000 |
| `int i = 0x12345L;` | `0x2345` | `0x12345` |
| `(signed char)200`, `(short)0x12348765L` | -56, -30875 | -56, -30875 |

A constant that an implicit conversion cuts short is warned of
([Diagnostics](diagnostics.md#constants-that-dont-fit)), and a narrowing conversion in braces is
refused ([Declarators](declarators.md)).

## Floating point conversions

<!-- tests ConvFloating TestCPPConvFloatRounding -->

A `float`, `double` or `long double` converts to another of them ([conv.double] p1).  A value the
type holds is unchanged: `0.5f` to `double` and `long double` and back is 0.5.  `long double` is
`double` here ([Data Layout](data.md#floating-point)), so a conversion between them changes no
bits.  A value between two `float`s, converting a `double` to `float`, is either of them as the
implementation chooses ([conv.double] p1, `#!case ConvFloating` takes either); the soft float
rounds to the nearest, ties to even, so `(float)16777217.0` is 16777216 and `(float)16777219.0` is
16777220 on both processors (`#!case TestCPPConvFloatRounding`).

A `double` too large for a `float`, which C++14 leaves undefined, gives an infinity of its sign,
one too small gives a subnormal or zero, and a NaN stays a NaN, quietened: `(float)1e300` is
infinity, `(float)-1e300` minus infinity and `(float)1e-300` 0, on both processors
(`#!case TestCPPConvFloatRounding`).

## Floating-integral conversions

<!-- tests ConvFloatToInt ConvIntToFloat TestCPP816SignedToFloat TestCPPConvFloatToIntOutOfRange -->

### Floating to integer

A floating point value converts to an integer type by dropping its fraction, towards zero
([conv.fpint] p1): `(int)3.99` is 3, `(int)-3.99` is -3, `(int)0.9` and `(int)-0.9` are 0, and
values beyond 32 bits convert to `long long` and `unsigned long long` exactly
(`#!case ConvFloatToInt`).  C++14 leaves the conversion undefined when the truncated value doesn't
fit the type.  In a `constexpr` variable's initialiser it is then refused:
`constexpr long x = (long)1e30;` is
`A constexpr variable's initialiser must be a constant: It converts a floating point number to an integer that can't hold it`.

At run time the conversion is a call of Libc65's soft float ([Runtime Routines](runtime.md#names)),
which converts to a 32 bit signed integer, a 32 bit unsigned one, or a 64 bit one of either sign.
A value out of that integer's range, an infinity or a NaN, gives the *indefinite* value, as SSE's
conversion does: the top bit alone (`0x80000000`, or `0x8000000000000000` for 64 bits).  For an
unsigned type a negative value is out of range, except one above -1, which truncates to 0.  A type
narrower than 32 bits, signed or not, is converted to as a 32 bit signed integer, which is then
cut to the type's width by the integral conversion.  So on the W65C816, where `int` is 16 bits,
an `int` takes the low 16 bits of the 32 bit result:

| Conversion | W65C816 | 65C64 |
|---|---|---|
| `(int)3.99`, `(int)-3.99` | 3, -3 | 3, -3 |
| `(int)-40000.0` | 25536 | -40000 |
| `(int)1e30`, `(int)` of a NaN | 0 | `0x80000000` |
| `(unsigned int)-1.0` | 65535 | `0x80000000` |
| `(unsigned int)70000.0` | 4464 | 70000 |
| `(long)1e30`, `(long)-1e30`, `(long)3e9f`, `(long)` of a NaN | `0x80000000` | `0x80000000` |
| `(unsigned long)-1.0`, `(unsigned long)5e9` | `0x80000000` | `0x80000000` |
| `(unsigned long)-0.5` | 0 | 0 |
| `(short)70000.0`, `(unsigned char)300.0`, `(unsigned short)-1.0` | 4464, 44, 65535 | 4464, 44, 65535 |
| `(long long)1e30`, `(unsigned long long)-1.0` | `0x8000000000000000` | `0x8000000000000000` |

`#!case TestCPPConvFloatToIntOutOfRange` checks every row on each processor, with the conversions
done at run time.  A conversion the compiler works out as an integral constant (an enumerator's
value, an array's bound) gives another answer for such a value: `enum E : long { X = (long)1e30 };`
makes `X` 0, not `0x80000000`, and isn't refused.

### Integer to floating

An integer or an unscoped enumeration's value converts to a floating point type exactly when the
type can hold it; between two values it gets one of them as the implementation chooses ([conv.fpint]
p2), and the soft float rounds to the nearest, ties to even.  A `float` holds every integer up to
2<sup>24</sup> and a `double` every one up to 2<sup>53</sup>, so every 32 bit integer converts to
`double` exactly, and `(double)` of the `unsigned long long` `0x8000000000000000` is 2<sup>63</sup>
(`#!case ConvIntToFloat`).  `(float)16777217L`, which the case lets be either neighbour, is
16777216, and `(float)16777219L` is 16777220 (`#!case TestCPPConvFloatRounding`).  A `bool` gives 0
or 1.

An integer narrower than 32 bits is extended to 32 bits, by its sign if it is signed, and converted
as a 32 bit one: an `int` of -1000 on the W65C816 is the `float` -1000
(`#!case TestCPP816SignedToFloat`).

## Pointer conversions

<!-- tests ConvUnrelatedPointerRefused ConvUnrelatedClassPointerRefused
ConvPointerToIntegerRefused -->

A pointer converts without a cast only as the three paragraphs of [conv.ptr] allow: from a null
pointer constant, to `void*`, and from a derived class to a base, with the qualification conversions
added ([above](#qualification-conversions)).  Every other conversion of a pointer needs a cast
([Casts, typeid, new and delete](casts-and-memory.md)): `int*` to `long*`
(`#!case ConvUnrelatedPointerRefused`), a pointer to one class to a pointer to an unrelated one
(`#!case ConvUnrelatedClassPointerRefused`), and a pointer to an integer
(`#!case ConvPointerToIntegerRefused`).  A pointer does convert to `bool`
([Boolean conversions](#boolean-conversions)).

### Null pointer constants

<!-- tests ConvNullPointerConstant ConvNullPointerConstVariableRefused
ConvNullPointerExpressionRefused ConvIntegerToPointer*Refused ConvFalseToPointerRefused NullPointer
NullPointerConversions NullPointerFromPointer NullPointerNotInteger ConvNullPointerCharacterRefused
ConvNullPointerEnumeratorRefused ConvNullPointerFloatingRefused ConvNullPointerParenthesised -->

A null pointer constant is an integer literal whose value is zero, or a prvalue of type
`std::nullptr_t` ([conv.ptr] p1).  It converts to any pointer type, giving that type's null pointer,
which compares unequal to every pointer to an object or function and equal to every other null
pointer of the type.  `0`, `0L`, `0u`, `0x0`, `00`, `0LL`, `(0)` and `nullptr` are all null pointer
constants, for pointers to objects, to functions and to `void` alike
(`#!case ConvNullPointerConstant`, `#!case ConvNullPointerParenthesised`), and a function returning
`S*` can `return nullptr;` (`#!case NullPointer`).  Libc65's [`NULL`] is `0L`.  The null pointer is
all zero bits on both processors ([Data Layout](data.md#pointers-and-references)).

Nothing else that is zero is a null pointer constant, as C++14 has it since it took CWG 903:

| Refused | |
|---|---|
| `int* p = z;`, `z` a `const int` of 0 | `#!case ConvNullPointerConstVariableRefused` |
| `int* p = (1 - 1);` | `#!case ConvNullPointerExpressionRefused` |
| `int* p = false;` | `#!case ConvFalseToPointerRefused` |
| `int* p = '\0';` | `#!case ConvNullPointerCharacterRefused` |
| `int* p = Z;`, `Z` an enumerator of 0 | `#!case ConvNullPointerEnumeratorRefused` |
| `int* p = 0.0;` | `#!case ConvNullPointerFloatingRefused` |

And an integer that isn't one converts to no pointer: `int* p = 1;`, `p = i;` and `f(i)` for a
pointer parameter are refused (`#!case ConvIntegerToPointerRefused`,
`#!case ConvIntegerToPointerAssignRefused`, `#!case ConvIntegerToPointerArgumentRefused`).

`std::nullptr_t` is a type of its own, of which `nullptr` is a value
([Data Layout](data.md#stdnullptr_t) has its bits).  Its value converts to any pointer or pointer to
a member, null; an integer literal 0 converts to it; and a variable of it compares equal to
`nullptr` and to a pointer that is null.  `c ? q : nullptr` has `q`'s pointer type, and a
`nullptr_t` can be passed and returned (`#!case NullPointerConversions`).  It converts to `bool`
only as a direct initialisation or a condition ([Boolean conversions](#boolean-conversions)), and to
nothing else: a pointer doesn't convert to it, though it may be null
(`#!case NullPointerFromPointer`), and it doesn't convert to an integer
(`#!case NullPointerNotInteger`) (a cast makes one, on the casts page).

### Pointers to void

<!-- tests ConvPointerToVoid ConvPointerToVoidDropConstRefused ConvFunctionPointerToVoidRefused
ConvVoidToObjectPointerRefused -->

A pointer to an object type converts to a pointer to `void` with the same `const` and `volatile`, or
more, and points to the start of the object ([conv.ptr] p2).  So `void*` of an `int*` gives the
`int*` back by a cast, a `D*` to `void*` is the address of the whole `D`, and a pointer to its
second base converted to `void*` is that base's address, not the `D`'s (`#!case ConvPointerToVoid`).
The conversion keeps `const`: a `const int*` doesn't convert to `void*`
(`#!case ConvPointerToVoidDropConstRefused`).  A pointer to a function isn't a pointer to an object
and doesn't convert to `void*` (`#!case ConvFunctionPointerToVoidRefused`).

A `void*` doesn't convert to a pointer to an object without a cast
(`#!case ConvVoidToObjectPointerRefused`), though C allows it.  A C source, or a build with C's
conversions ([Compile Options](options.md#casts-and-cs-conversions)), does convert it.

### Derived to base

<!-- tests ConvPointerDerivedToBase ConvPointerDerivedToVirtualBase ConvPointerAmbiguousBaseRefused
ConvPointerInaccessibleBaseRefused ConvPointerBaseToDerivedRefused
ConvPointerIncompleteDerivedRefused -->

A pointer to a class `D` converts to a pointer to a base `B` of `D`, pointing to the `B` part of the
object ([conv.ptr] p3).  The base must be reached from where the conversion is written, so a private
base can be converted to only in `D`'s members and friends, and it must be in `D` once: a base `A`
that `D` has twice, through `B` and `C`, is refused (`#!case ConvPointerInaccessibleBaseRefused`,
`#!case ConvPointerAmbiguousBaseRefused`).  The class converted from must be complete, so that it is
known to be derived (`#!case ConvPointerIncompleteDerivedRefused`).  A pointer to a base doesn't
convert to a pointer to a derived class without a cast (`#!case ConvPointerBaseToDerivedRefused`).

The base's place in the object is added to the address, so a pointer to `D`'s second base points
past the first ([Data Layout](data.md#class-layout)).  A null pointer stays null: the offset is
added only to a pointer that isn't, so a null `D*` passed to a `const B*` parameter arrives as a
null pointer, and one converted through two levels of derivation too
(`#!case ConvPointerDerivedToBase`).  A virtual base's place depends on the complete object, and is
read from the object's vtable at run time ([Data Layout](data.md#virtual-bases)); every path to the
virtual base gives the same pointer, and a null pointer again stays null
(`#!case ConvPointerDerivedToVirtualBase`).

## Pointer to member conversions

<!-- tests ConvMemberPointer* MemberPointerNull -->

A null pointer constant converts to any pointer to member type, giving its null member pointer,
which is unequal to the pointer to every member ([conv.mem] p1).  A null pointer to a data member is
0, and the pointer to the first member isn't, as a member pointer holds the member's offset plus 1
([Data Layout](data.md#pointers-to-members)): `&B::b` at offset 0 tests true, converts to a `bool`
that is `true`, and compares unequal to 0, to `nullptr` and to a null one
(`#!case MemberPointerNull`).  An integer that isn't a null pointer constant doesn't convert to a
member pointer (`#!case ConvMemberPointerFromIntegerRefused`).

A pointer to a member of a class `B`, data or function, converts to a pointer to the same member of
a class `D` derived from `B` ([conv.mem] p2), the opposite direction to pointers to objects:
`int A::*` to `int D::*`, `int (A::*)()` to `int (D::*)()`.  Used with a `D`, it reaches the member
in `D`'s `A` part, which isn't at `D`'s start when `A` is the second base; a null one stays null
(`#!case ConvMemberPointer`).  The conversion is refused:

- From derived to base: `int D::*` to `int A::*` (`#!case ConvMemberPointerDerivedToBaseRefused`).
- When `B` is a virtual base of `D`, or a base of one: the member has no fixed offset in `D`
  (`#!case ConvMemberPointerVirtualBaseRefused`,
  `#!case ConvMemberPointerBaseOfVirtualBaseRefused`).
- When `B` is in `D` more than once (`#!case ConvMemberPointerAmbiguousRefused`), or is a private or
  protected base that can't be reached where the conversion is written
  (`#!case ConvMemberPointerPrivateBaseRefused`,
  `#!case ConvMemberPointerProtectedBaseOutsideRefused`).  In a member function of `D` its protected
  base is reached, and the conversion is made (`#!case ConvMemberPointerProtectedBaseInMember`).
- Between classes that aren't related (`#!case ConvMemberPointerUnrelatedRefused`).

## Boolean conversions

<!-- tests ConvBoolean ConvBooleanAssign ConvBoolFrom*Refused NullPointerNotBool ConvBooleanNaN -->

A value of an arithmetic type, an unscoped enumeration, a pointer or a pointer to member converts to
`bool`: zero, a null pointer and a null member pointer give `false`, anything else `true`
([conv.bool] p1).  The `bool` holds 0 or 1 whatever was converted: 256, `0x10000L` and
`0x100000000LL` are `true` though their low byte or word is zero, `0.5` and `0.25f` are `true`,
`0.0` and `-0.0f` `false`, an enumerator of 2 `true`, a pointer to the first member or to a member
function `true` (`#!case ConvBoolean`).  The same holds for an assignment, an argument and a
`return` (`#!case ConvBooleanAssign`).  A NaN is not zero and gives `true`, a `float` or a `double`,
a constant or a value read at run time (`#!case ConvBooleanNaN`).

A `std::nullptr_t` converts to `bool`, as `false`, only in a direct initialisation:
`bool b(nullptr);` is accepted (`#!case ConvBoolean`), and so is a `nullptr_t` as a condition
(`#!case NullPointerConversions`), while `bool b = nullptr;` is refused
(`#!case ConvBoolFromNullptrCopyRefused`, `#!case NullPointerNotBool`).  A scoped enumeration
doesn't convert to `bool` (`#!case ConvBoolFromScopedEnumRefused`).

## Integer conversion rank and the usual arithmetic conversions

<!-- tests ConvRank ConvRankValues -->

Each integer type has a rank ([conv.rank] p1): `long long` above `long`, above `int`, above
`short`, above `signed char`, each unsigned type with its signed one's, `char` with
`signed char`, and `bool` below them all; `wchar_t`, `char16_t` and `char32_t` rank with their
underlying types: `unsigned short` for the first two, and for `char32_t` `unsigned long` on the
W65C816 and `unsigned int` on the 65C64.  Ranks go by name, not width, so `int` and `long` have
different ranks on the 65C64, where both are 32 bits, and `short` and `int` on the W65C816.

The rank decides the type of an operation on two arithmetic operands, the *usual arithmetic
conversions* ([expr] p10, [`CCPP65Types::Arithmetic`]):

1. If either operand is `long double`, the other is converted to `long double`; else if either is
   `double`, to `double`; else if either is `float`, to `float`.  So an integer of any size and a
   `float` are added as `float`s.
2. Otherwise both are promoted ([Integral promotions](#integral-promotions)), and if the promoted
   types are the same, that is the type.
3. If both are signed or both unsigned, the one of lower rank converts to the other's type.
4. If the unsigned one's rank is at least the signed one's, the signed one converts to the
   unsigned type.
5. If the signed type holds every value of the unsigned one, the unsigned one converts to the
   signed type.
6. Otherwise both convert to the unsigned type of the signed one's rank.

Steps 2 and 5 are where the processors differ: whether `long` holds every `unsigned int` depends on
`int`'s width.

| Operands | W65C816 | 65C64 |
|---|---|---|
| `char + char`, `short + char` | `int` | `int` |
| `int + unsigned int` | `unsigned int` | `unsigned int` |
| `long + unsigned int` | **`long`** | `unsigned long` |
| `int + unsigned short` | `unsigned int` | `int` |
| `long + unsigned long` | `unsigned long` | `unsigned long` |
| `long long + unsigned long` | `long long` | `long long` |
| `long long + unsigned long long` | `unsigned long long` | `unsigned long long` |
| `float + unsigned long long`, `float + int` | `float` | `float` |
| `long double + long long` | `long double` | `long double` |

`#!case ConvRank` checks the types, and `#!case ConvRankValues` what they do to comparisons:
`-1 < 1u` is false on both, as the `int` becomes `unsigned int`; `-1L < 1u` is true on the W65C816,
where it compares `long`s, and false on the 65C64, where the `-1L` becomes `0xFFFFFFFF`; and an
`int` of -1 is less than an `unsigned short` of 1 only on the 65C64.  The type of a shift is its
left operand's promoted type alone ([Operators](operators.md)).

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [conv.lval] p2 | Reading an invalid pointer's value | Its bits are read as any pointer's |
| [conv.integral] p3 | An integer converted to a signed type that can't hold it | The low bits, two's complement |
| [conv.double] p1, [conv.fpint] p2 | Which of the two nearest values a floating point conversion gives | The nearest, ties to even |
| [conv.rank] p1 | The rank of an extended signed integer type | There are none |

What a floating point value out of an integer type's range gives, which N4140 leaves undefined, is
under [Floating to integer](#floating-to-integer).

## Where the compiler differs

- A string literal converts to `char*`, which C++14 refuses ([Array to pointer](#array-to-pointer)).
- An enumerator's value or an array's bound that is an integer worked out from a floating point
  value out of range is 0, where C++14 refuses it ([Floating to integer](#floating-to-integer)).
- An object whose class converts to a scoped enumeration can't be a `switch`'s condition, where
  C++14 takes it ([Conversion sequences](#conversion-sequences)).
