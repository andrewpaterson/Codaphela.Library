# Operators

The operators of C++14's clause 5 from the unary operators ([expr.unary]) to the comma operator
([expr.comma]):

- unary `*`, `&`, `+`, `-`, `!` and `~`;
- prefix `++` and `--`;
- `sizeof`, `alignof` and `noexcept`;
- the pointer to member operators `.*` and `->*`;
- the binary arithmetic, shift, comparison, bitwise and logical operators;
- the conditional operator;
- assignment;
- the comma operator.

Each rule is given with its [N4140](index.md#n4140) section.  What N4140 leaves to the
implementation and where the compiler differs from it are gathered at the end.

The postfix operators (subscripts, calls, member access, postfix `++` and `--`) are on the
[Expressions](expressions.md) page, `new`, `delete`, `typeid` and the casts on [Casts, typeid, new
and delete](casts-and-memory.md), what a constant expression may hold on [Constant
Expressions](constants.md), and operator functions on [Overloading](overloading.md).

The processors differ in one thing that matters here: `int` is 16 bits on the W65C816 and 32 on the
65C64, while `short` is 16 bits and `long` 32 on both.  So the same expression can be done in 16
bits on one and 32 on the other, and an `unsigned short` promotes to `unsigned int` on the W65C816
and to `int` on the 65C64 ([Standard Conversions](conversions.md#integral-promotions)).

What the compiler does with the undefined cases a program may still run into (a divide by zero, a
shift too far, a signed overflow) is said beside each operator.

## Precedence and grouping

The grammar of clause 5 gives each operator its precedence.  From the tightest binding to the
loosest, the operators on this page are:

| Operators | Groups | Section |
|---|---|---|
| `*` `&` `+` `-` `!` `~` `++` `--` (prefix), `sizeof`, `alignof`, `noexcept` | right to left | [expr.unary] |
| `.*` `->*` | left to right | [expr.mptr.oper] |
| `*` `/` `%` | left to right | [expr.mul] |
| `+` `-` | left to right | [expr.add] |
| `<<` `>>` | left to right | [expr.shift] |
| `<` `>` `<=` `>=` | left to right | [expr.rel] |
| `==` `!=` | left to right | [expr.eq] |
| `&` | left to right | [expr.bit.and] |
| `^` | left to right | [expr.xor] |
| `\|` | left to right | [expr.or] |
| `&&` | left to right | [expr.log.and] |
| `\|\|` | left to right | [expr.log.or] |
| `?:`, `=` and the compound assignments, `throw` | right to left | [expr.cond], [expr.ass] |
| `,` | left to right | [expr.comma] |

So `1 << 2 + 1` is 8, `16 >> 1 + 1` is 4 (`#!case ShiftRules`); `1 < 2 < 3` compares `true` with 3,
and `1 < 2 == 2 < 3` is true (`#!case RelationalRules`); `6 & 3 == 3` is `6 & true`, 0, and
`1 | 2 ^ 3 & 4` is 3 (`#!case BitwiseRules`); `0 && 0 || 1` is true (`#!case LogicalRules`).  The
postfix operators bind tighter than all of these, so `*p++` is `*(p++)` and `-a[1]` is `-(a[1])`.

## Arithmetic on each processor

<!-- tests TestCPP65GeneratorOperatorTypes TestCPP65GeneratorOperators
TestCPPOperatorsIntWidthByProcessor -->

The binary operators `*`, `/`, `%`, `+`, `-`, the comparisons, `&`, `^` and `|` bring two arithmetic
operands to one type by the usual arithmetic conversions ([expr] p10): the rules and the table of
what each pair gives on each processor are on [Standard
Conversions](conversions.md#integer-conversion-rank-and-the-usual-arithmetic-conversions).  The
shifts don't: their type is the left operand's, promoted.

[`CCPP65Types::Operation`] gives the type of each, and `#!case TestCPP65GeneratorOperatorTypes`
checks it with a 16 and a 32 bit `int`:

- `char + short` is `int`;
- `unsigned int % bool` is `unsigned int`;
- `unsigned int * long long` is `long long`;
- `char << long long` is `int`;
- `long + unsigned int` is `long` where `int` is 16 bits and `unsigned long` where it is 32;
- `unsigned short + short` is `unsigned int` where `int` is 16 bits and `int` where it is 32.

What follows for a program is that an expression of `int`s, or of anything narrower, is worked out
in 16 bits on the W65C816:

| `a` and `b` | Expression | W65C816 | 65C64 |
|---|---|---|---|
| `int` 300 | `a * a` | 24464 | 90000 |
| `int` 32767 | `a + 1 < 0` | true | false |
| `unsigned short` 65535 | `a * a == 1u` | true | false |
| `long` 1, `unsigned int` 2 | `a - b < 0` | true | false |
| `unsigned short` 65535 | `a + 1` | 0 | 65536 |
| `unsigned short` 1 | `~a < 0` | false | true |

The first four rows are `#!case TestCPPOperatorsIntWidthByProcessor`'s; the last two are in
`#!case AdditiveArithmetic` and `#!case UnaryComplement`.  A signed result that its type can't hold
is undefined in C++14 ([expr] p4); the compiler gives the low bits, two's complement, as the first
two rows show, and an `unsigned short` multiplied on the 65C64 is such a case, as it is done in
`int`.  A multiply or a left shift done narrower than the type its result is stored in is warned of
([Diagnostics](diagnostics.md#widened-arithmetic-and-shifts)).

Floating point operands are done by Libc65's soft float on both processors
([Runtime Routines](runtime.md#floating-point)): `+`, `-`, `*`, `/` and the comparisons take them,
and an integer meeting a `float` is converted to `float` (`#!case MultiplicativeFloating`).

## Operands of class type

<!-- tests UnaryObjectConversions UnaryObjectTwoConversionsRefused UnaryComplementFloatObjectRefused
UnaryMinusPointerObjectRefused UnaryPlusObjectNoConversionRefused
TestCPPOperatorBuiltinAmbiguity -->

When an operand of an operator on this page is an object of a class, or of an enumeration, the
operator may be an operator function's call ([over.match.oper] p2): which one is chosen, and how, is
on the [Overloading](overloading.md) page.  The compiler looks for ([`CCPPBinder::BindOperator`]) a
member operator function of the left operand's class, and an operator function that is no class's
member, the better of the two if both fit.  For an operand of an enumeration, an operator function
is looked for only when one of the operator's name that is no class's member is declared; otherwise
the built-in operator is used, on the enumeration's promoted value.

When no operator function fits, the built-in operator is used on what the object converts to
([over.built]): its conversion function must give a type the operator takes
(`#!case UnaryObjectConversions`):

- `+` of a lambda that captures nothing is its function pointer;
- `*+c` of a class with an `operator int*()` reads through the pointer;
- `-d`, `~d` and `!d` of a class with an `operator int()` are `-5`, `~5` and `false`;
- a class whose only conversion is to `bool` gives an `int` for `+e`.

It is refused when the conversion gives a type the operator doesn't take: `-` of an object that
converts only to a pointer (`#!case UnaryMinusPointerObjectRefused`), `~` of one that converts only
to `double` (`#!case UnaryComplementFloatObjectRefused`), and `+` of a class with no conversion at
all (`#!case UnaryPlusObjectNoConversionRefused`).  It is refused too when the object converts to
two types the operator takes, `int` and `double` for `-x`, which can't be chosen between
(`#!case UnaryObjectTwoConversionsRefused`).

The binary operators take objects the same way (`#!case BuiltinOperatorsOnObjects`, on the
Overloading page).

C++14 puts the built-in operators beside the operator functions as candidates, and chooses the best
of them all ([over.match.oper] p3, p6).  The compiler looks at the built-in operators only when no
operator function fits.  [`CCPPBinder::WarnBuiltinAmbiguity`] warns where that differs from C++14
(`#!case TestCPPOperatorBuiltinAmbiguity`):

- A program that C++14 finds ambiguous between an operator function and a built-in operator takes
  the operator function, with a warning.  With `struct S { operator int() const; };` and
  `int operator+(S, double);`, `s + 1` calls the function, as g++ does with a warning that ISO C++
  calls it ambiguous.
- Where C++14 would choose the built-in operator, the function is called too, with a warning of
  its own: `v * 2` where `v` converts to `int` and to a class `W` that has
  `int operator*(W, double)`.

The warning looks only at the binary arithmetic, bitwise, shift and comparison operators, and
compares the function with the built-in operator on the numbers the operands are or convert to
([`CCPPOverloads::CompareWithBuiltin`]).

`&&` and `||` call an operator function that takes the operands, both of them worked out
([over.match.oper] p2), though they convert to `bool` too
([Overloading](overloading.md#operators-in-expressions)).  Otherwise each is converted to `bool`.
An `explicit operator bool` does work with `&&`, `||` and `!`, as their operands are
contextually converted ([Standard Conversions](conversions.md#conversion-sequences)).

## Indirection

<!-- tests UnaryIndirection UnaryIndirectionVoidRefused UnaryIndirectionNotPointerRefused
UnaryIndirectionConstWriteRefused -->

Unary `*` takes a pointer to an object type or a function type and gives an lvalue of the object or
function it points to: `*p` of an `int*` is an `int&`, of a `const int*` a `const int&`, and `*pp`
of an `int**` an `int*&` ([expr.unary.op] p1).  `*` of a pointer to a function is the function,
which converts back to a pointer, so `(*pf)(1)` and `(*****pf)(1)` call it; `*&i` is `i` and `&*p`
is `p`; `*"abc"` is `'a'` (`#!case UnaryIndirection`).  A pointer to a class only declared can be
dereferenced, as long as nothing reads the object: `&*p` of an incomplete `I*` is accepted.

`*` of a `void*` is refused (`#!case UnaryIndirectionVoidRefused`), and so is `*` of an integer
(`#!case UnaryIndirectionNotPointerRefused`).  The lvalue keeps the pointed-to type's `const`, so
`*p = 2` through a `const int*` is refused (`#!case UnaryIndirectionConstWriteRefused`).  A null
pointer isn't checked: `*` of one reads or writes address 0.

## Address of

<!-- tests UnaryAddressOf UnaryAddressOfRvalueRefused UnaryAddressOfBitFieldRefused
UnaryAddressOfParenthesisedMemberRefused UnaryAddressOfUnqualifiedMemberRefused
UnaryAddressOfOverloadAmbiguousRefused UnaryAddressOfXvalueRefused UnaryAddressOfXvalueFunction -->

Unary `&` gives a pointer to its operand, a prvalue ([expr.unary.op] p2, p3).  The operand is an
lvalue or a qualified name:

- `&` of an lvalue of type `T` is a `T*`, with the lvalue's `const` and `volatile`: `&i` is an
  `int*`, `&ci` a `const int*`, `&a` of an `int[3]` an `int (*)[3]`, `&"ab"` a `const char (*)[3]`,
  `&ri` of a reference the address of what it refers to, `&Ref()` of a function returning `int&` the
  object's address, and `&(i)` the same as `&i`.
- `&C::m` of a non-static member `m` of type `T` is a pointer to member, `T C::*`: `&S::m` is an
  `int S::*`, `&S::a` of an `int a[2]` an `int (S::*)[2]`, and `&S::f` of a member function an
  `int (S::*)()`.  `&` of a static member, `&S::s` or `&S::sf`, is an ordinary pointer, `int*` or
  `int (*)()`.

`#!case UnaryAddressOf` shows each.  A pointer to member is made only by `&` and a qualified name
not in parentheses ([expr.unary.op] p4): `&(S::m)` is refused
(`#!case UnaryAddressOfParenthesisedMemberRefused`).  `&m` in a member function is `&this->m`, an
`int*`, so an `int S::*` initialised from it is refused
(`#!case UnaryAddressOfUnqualifiedMemberRefused`).  A prvalue has no address: `&S()` is refused
(`#!case UnaryAddressOfRvalueRefused`), and so is `&F()` of an `int&& F()`, an xvalue
(`#!case UnaryAddressOfXvalueRefused`); a call that returns a function's `&&` is an lvalue
(`#!case UnaryAddressOfXvalueFunction`).  A bit-field has none either ([expr.unary.op] p5,
[class.bit] p3), so `&s.b` is refused (`#!case UnaryAddressOfBitFieldRefused`), and so is `&` of a
`?:` that picks a bit-field (in [Conditional operator](#conditional-operator)).

`&` of the name of an overloaded function needs a type to choose by ([expr.unary.op] p6,
[over.over]): `int (*pg)(long) = &g;` takes the `long` one (`#!case UnaryAddressOf`), while
`auto p = &g;` has no target and is refused (`#!case UnaryAddressOfOverloadAmbiguousRefused`).  A
class's own `operator&` is on the [Overloading](overloading.md) page.

## Unary plus and minus

<!-- tests UnaryPlusMinus UnaryMinusPointerRefused UnaryPlusClassRefused TestCPPNegateLeast -->

Unary `+` takes an arithmetic value, an unscoped enumeration's or a pointer, and gives its value,
promoted ([expr.unary.op] p7).  Unary `-` takes an arithmetic value or an unscoped enumeration's,
promoted, and gives its negative ([expr.unary.op] p8).  The negative of an unsigned value is
2<sup>n</sup> less the value, for its n bits.  `#!case UnaryPlusMinus` shows the types and values:

- `-u` of an `unsigned int` 1 is `~0u`, an `unsigned int`, so it is greater than 0; `-ul` and `-ull`
  likewise of `unsigned long` and `unsigned long long`.
- `-uc` of an `unsigned char` 1 is the `int` -1, and `-s` of a `short` an `int`, by promotion.
- `-f` of a `float` is a `float`, done in line by flipping the sign bit.
- `+p` of a pointer is the pointer, `+a` of an array the pointer to its first element, and `+E3` of
  an enumerator an `int`.

`-` of a pointer is refused (`#!case UnaryMinusPointerRefused`), and `+` of a class object with no
conversion (`#!case UnaryPlusClassRefused`).

Since an `unsigned short` promotes to `unsigned int` on the W65C816, `-us` is unsigned there and
negative on the 65C64.  The negative of the most negative value of a signed type doesn't fit, which
C++14 leaves undefined; the compiler gives the value itself: `-x` of an `int` -32768 on the W65C816,
and of a `long` -2147483648 and the least `long long` on both, is `x` (`#!case TestCPPNegateLeast`).

## Logical negation

<!-- tests UnaryNot UnaryNotScopedEnumRefused -->

`!` converts its operand to `bool` as a condition does (contextually, so an `explicit operator bool`
is used) and gives the opposite, a `bool` ([expr.unary.op] p9).  So `!` takes any value that
converts to `bool`: an integer, a floating point value, a pointer, a pointer to member, an unscoped
enumeration's value.  `!big` of a `long long` `0x100000000` is false though its low word is 0,
`!0.25f` is false, `!nm` of a null pointer to member is true, and `!i + !z` is an `int`, 1
(`#!case UnaryNot`).  A scoped enumeration doesn't convert to `bool`, so `!E::B` is refused
(`#!case UnaryNotScopedEnumRefused`).

## Complement

<!-- tests UnaryComplement UnaryComplementFloatRefused UnaryComplementPointerRefused -->

`~` takes an integer or an unscoped enumeration's value, promoted, and gives its ones' complement
([expr.unary.op] p10).  `~uc` of an `unsigned char` `0xF0` is the `int` -241, `~l` of a `long` is a
`long`, `~b` of `true` is -2 and `~E1` of an enumerator 1 is -2 (`#!case UnaryComplement`).  The
type is the promoted one, so `~us` of an `unsigned short` 1 is the `int` -2 on the 65C64 and the
`unsigned int` 65534 on the W65C816.  `~` of a floating point value or of a pointer is refused
(`#!case UnaryComplementFloatRefused`, `#!case UnaryComplementPointerRefused`).

`~X(5)` of a class with an `operator~` calls it, and `~~7` is two complements
(`#!case UnaryComplement`).

## Prefix increment and decrement

<!-- tests PreIncrementForms PreIncrementBool PreDecrementBoolRefused PreIncrementConstRefused
PreIncrementRvalueRefused PreIncrementPostResultRefused PreIncrementFunctionPointerTargetRefused
PreIncrementXvalueRefused -->

`++x` adds 1 to `x` and `--x` takes 1 from it; each is `x += 1` or `x -= 1` ([expr.pre.incr] p1,
p2).  The operand is a modifiable lvalue of an arithmetic type, or a pointer to a complete object
type, which moves by one element.  The result is the operand itself, an lvalue, after the change:
`++i = 10` assigns to `i`, `&++i` is `&i`, `++++i` adds 2, `(++i)++` is accepted, and `++i` is an
`int&`; an `unsigned char` 255 becomes 0, a `long long` `0xFFFFFFFF` becomes `0x100000000`, a
`double` 1.5 becomes 2.5, a pointer moves to the next element, a bit-field keeps to its width
(`unsigned a : 3` wraps from 7 to 0, and `--` takes `int b : 4` from 7 to 6), and a `volatile` is
read and written once (`#!case PreIncrementForms`).

`++` of a `bool` makes it `true`, whatever it held (deprecated, [depr.incr.bool])
(`#!case PreIncrementBool`), and `--` of a `bool` is refused (`#!case PreDecrementBoolRefused`).
`++` of an enumeration is refused (`An enum can't be incremented`), as an enumeration has no `+=`
with an `int`.  The operand must be modifiable: a `const` (`#!case PreIncrementConstRefused`), a
prvalue `++(i + 1)` (`#!case PreIncrementRvalueRefused`), the prvalue of `i++`, so `++i++`
(`#!case PreIncrementPostResultRefused`), and an xvalue, `++F()` of an `int&& F()`
(`#!case PreIncrementXvalueRefused`), are refused.  A pointer to a function doesn't move
(`#!case PreIncrementFunctionPointerTargetRefused`), nor one to a class only declared
(`The class has not been defined`).  The postfix forms are on the [Expressions](expressions.md)
page.

`#!case PreIncrementForms` reads `int k = ++j + j;`, where the increment of `j` and the read of `j`
aren't sequenced, which C++14 leaves undefined ([intro.execution] p15).  The compiler does the
increment first (`k` is 8); a program shouldn't count on it.

## sizeof

<!-- tests SizeofRules SizeofMember SizeofFunctionRefused SizeofIncompleteRefused
SizeofIncompleteArrayRefused SizeofVoidRefused SizeofBitFieldRefused SizeofDefinesTypeRefused
ExprSizeofOperandsKept ExprSizeofUndeclaredRefused -->

`sizeof` gives the number of bytes an object of its operand's type takes, a constant of type
[`size_t`] ([expr.sizeof] p1, p6).  Its operand is a type in parentheses or an expression, which
isn't evaluated: `sizeof(i++)` leaves `i` as it was, and `sizeof(Undefined(1.5))` of a function that
is declared and never defined is the size of its return type, without a call ([expr] p8).  No
standard conversion is made of the operand ([expr.sizeof] p4), so:

- `sizeof` of a reference, or of a reference type, is the size of what it refers to: `sizeof(rc)` of
  a `char&` is 1, `sizeof(S&)` is `sizeof(S)` ([expr.sizeof] p2).
- `sizeof` of an array is the whole array's, `n` times its element's: `sizeof a / sizeof a[0]` is
  its length, `sizeof("abc")` is 4, `sizeof(L"ab")` is 3 `wchar_t`s.  An array parameter is a
  pointer, so `sizeof(a)` of an `int a[10]` parameter is a pointer's.
- `sizeof` of a class counts its padding and its bases: an empty class is 1 or more, a derived class
  at least its base and members.
- `sizeof` of a member named by its class, `sizeof(S::a)`, is the member's, outside a member
  function too ([expr.prim.general] p13, `#!case SizeofMember`).
- `sizeof(s.m)`, `sizeof(S::T)` of a member type, `sizeof(s.F())` of a call of a member function,
  and `sizeof` of a static member are of the type named (`#!case ExprSizeofOperandsKept`).

`#!case SizeofRules` shows these, with `sizeof 'a'` 1 (a `char` in C++), `sizeof('a' + 1)` an
`int`'s, `sizeof -i` and `sizeof i + 1` parsed as `sizeof(-i)` and `(sizeof i) + 1`, and a `sizeof`
as an array's bound.  The operand's names must still be declared: `sizeof(missing + 1)` is refused
(`#!case ExprSizeofUndeclaredRefused`).

Refused: `sizeof` of a function (`#!case SizeofFunctionRefused`), of an incomplete class
(`#!case SizeofIncompleteRefused`), of an array whose bound isn't known
(`#!case SizeofIncompleteArrayRefused`), of `void` (`#!case SizeofVoidRefused`), of a bit-field
(`#!case SizeofBitFieldRefused`), and a class defined in its operand, `sizeof(struct N { int a; })`
([dcl.type] p3, `#!case SizeofDefinesTypeRefused`).

The size of every type but the three `char`s, which are 1, is the implementation's ([expr.sizeof]
p1).  The compiler's are on [Data Layout](data.md#fundamental-types): `bool` 1; `wchar_t` and
`char16_t` 2; `char32_t` 4; `short` 2; `int` 2 on the W65C816 and 4 on the 65C64; `long` and `float`
4; `long long`, `double` and `long double` 8; and every pointer 4.  [`size_t`] is `unsigned int`, so
16 bits on the W65C816: the size of an object of 65536 bytes or more doesn't fit, and is given
modulo 65536 without a word: `sizeof` of a `char ga[70000]` is 4464 on the W65C816 and 70000 on the
65C64 (`#!case TestCPPDclLargestArray` has another size).

## alignof

<!-- tests AlignofRules AlignofIncompleteRefused AlignofVoidRefused AlignofFunctionRefused
AlignofExpressionRefused -->

`alignof(T)` gives the alignment of a complete object type, a constant of type [`size_t`]
([expr.alignof] p1, p2).  Of a reference it gives the alignment of the type referred to, and of an
array its element's: `alignof(int&)` is `alignof(int)`, `alignof(S[2][3])` is `alignof(S)`
([expr.alignof] p3).  The `char`s are 1, a class's alignment is at least each member's, a class's
size is a multiple of it, an `alignas(8)` class's is 8, and each is a power of 2
(`#!case AlignofRules`).

Its operand is a type only: `alignof(i)` of a variable is refused
(`#!case AlignofExpressionRefused`) (g++ takes it as an extension; `__alignof__` is refused here,
[Extensions](extensions.md)).  An incomplete class (`#!case AlignofIncompleteRefused`), `void`
(`#!case AlignofVoidRefused`) and a function type `#!case AlignofFunctionRefused` have no alignment
and are refused.

The values are the implementation's, and are on [Data Layout](data.md#alignment): on the W65C816
`alignof` is 1 for every type, as nothing there needs more than a byte; on the 65C64 it is the
type's size up to 4, and at most 4 for a class, so `alignof(double)` and `alignof(long long)` are
4.  `alignas` asks for more, and gets it, on both.

## noexcept

<!-- tests NoexceptOperatorRules NoexceptOperatorMove NoexceptOperator NoexceptConstantContexts
NoexceptOperandUndeclaredRefused NoexceptOperandTemplateArgumentRefused ExprNoexceptPackExpansion
NoexceptOfNewDeleteAndCast TestCPPNoexceptOfFunctions -->

`noexcept(e)` says whether `e` can throw, a constant of type `bool` ([expr.unary.noexcept] p1, p2).
Its operand isn't evaluated.  It is `false` when `e` contains, where it would be evaluated
([expr.unary.noexcept] p3):

- a call of a function, a member function, an operator function, a constructor or a destructor that
  isn't declared `noexcept` (or `noexcept(true)`, or `throw()`); a destructor declared with no
  specification is `noexcept`, as is one made by the compiler, unless a member's or base's isn't;
- a call through a pointer to a function whose type isn't `noexcept`;
- a `throw`, a `dynamic_cast` to a reference that needs a check at run time, or a `typeid` of an
  lvalue of a polymorphic class.

Otherwise it is `true` (`#!case NoexceptOperatorRules`): `noexcept(Never())`, `noexcept(1 + 2)`,
`noexcept(i = 7)`, `noexcept(May)` of a function's name, `noexcept(S())` with a `noexcept`
constructor and a destructor declared without a specification, and `noexcept(*ps += 1)` with a
`noexcept` `operator+=`.

A temporary made from an object of its own class asks of the constructor that makes it:
`S(std::move(s))` of the move constructor; `S(s)`, and `S` of a `const` rvalue, of the copy
constructor (`#!case NoexceptOperatorMove`).

An expression made of several parts is `false` if any part may throw: `noexcept(Never(), May())`,
`noexcept(i ? Value() : Other())`, `noexcept(T())` whose temporary's destructor is
`noexcept(false)`, and `noexcept(*ps + 1)` whose `operator+` isn't `noexcept`.

A function template's `noexcept(sizeof(U) == 1)` is worked out for each instance
(`#!case NoexceptOperatorRules`), and so is an operand with a pack expansion:
`noexcept(T(Make<A>()...))` asks of the constructor the pack chooses
(`#!case ExprNoexceptPackExpansion`).

`#!case NoexceptOperator` checks the plain cases; `#!case NoexceptConstantContexts` uses the value
as a template argument, in a `static_assert`, as an array's bound and in a function's own
`noexcept(...)` specification, which may name its parameters.  The operand is an expression all the
same, so a name in it must be declared (`#!case NoexceptOperandUndeclaredRefused`), and a call in it
must match a function (`#!case NoexceptOperandTemplateArgumentRefused`).

The answer is the same with exceptions on or off ([Compile Options](options.md#exceptions)):
`noexcept(May())` is `false` in a program built without exceptions too, and `noexcept(new int)` is
`false`, as `operator new` may throw [`std::bad_alloc`], while `noexcept(delete p)` and a
`dynamic_cast` to a pointer are `true` (`#!case NoexceptOfNewDeleteAndCast`).

C++14 makes a call that is itself a constant expression `true` as well ([expr.unary.noexcept] p3),
so `noexcept(C())` of a `constexpr int C()` that isn't declared `noexcept` is `true` there.  The
compiler asks only for the declaration, and gives `false`, as g++ does, with exceptions on or off
(`#!case TestCPPNoexceptOfFunctions`).

## Pointer to member operators

<!-- tests MemberPointerOperators MemberPointerSecondBase MemberPointerData MemberPointerFunction
MemberPointerConstWriteRefused MemberPointerMutableConstRefused MemberPointerNotCalledRefused
MemberPointerConstObjectRefused MemberPointerVolatileObjectRefused MemberPointerOnPointerRefused
MemberPointerArrowOnObjectRefused MemberPointerUnrelatedClassRefused
MemberPointerBaseObjectDerivedMemberRefused TestCPP65GeneratorMemberPointers
TestCPPMemberPointerDifferences -->

`object.*pm` gives the member of `object` that a pointer to member `pm` names, and `pointer->*pm` is
`(*pointer).*pm` ([expr.mptr.oper] p2, p3).  `pm` is a pointer to a member of a class `T`, and
`object` an object of `T` or of a class with `T` as a base, which must be in it once and reachable
(`pointer` a pointer to one):

- For a data member, the result is the member: an lvalue when `object` is one, with `object`'s
  `const` and `volatile` added to the member's.  So `s.*pa = 10` and `p->*pb += 5` change the
  member, `&(s.*pa)` is `&s.a`, `cp->*pa` of a `const S*` is a `const int&`, and the result can be
  an array to index or a pointer to follow (`#!case MemberPointerOperators`).
- For a member function, the result can only be called, at once: `(s.*pf)()`, `(p->*padd)(1, 2)`
  ([expr.mptr.oper] p6).  A pointer to a virtual function calls the object's override: `(d.*pv)()`
  and `(static_cast<S*>(&d)->*pv)()` call `D`'s (`#!case MemberPointerOperators`,
  `#!case MemberPointerFunction`).

The parentheses in `(s.*pf)()` are needed: a call binds tighter than `.*`.  `.*` and `->*` bind
tighter than `*`, so `2 * s.*pa - s.*pb` multiplies the member.  A pointer to a member of a second
base used on the derived class reaches the member in that base, not at the derived object's start
(`#!case MemberPointerSecondBase`).  `#!case MemberPointerData` is the plain data case, and
`#!case TestCPP65GeneratorMemberPointers` a member function pointer cast to one of another class and
called through a cast object pointer, as BaseLib's file writers do, and checks that a pointer to a
data member is 4 bytes.  How the pointers are laid out and called is on
[Data Layout](data.md#pointers-to-members) and
[Objects at Run Time](objects.md#calling-a-pointer-to-a-member-function).

Refused:

| | |
|---|---|
| A `const` object's member written through a pointer to member | `#!case MemberPointerConstWriteRefused` |
| The same of a `mutable` member ([expr.mptr.oper] p5) | `#!case MemberPointerMutableConstRefused` |
| A member function that isn't `const` called on a `const` object | `#!case MemberPointerConstObjectRefused` |
| One that isn't `volatile` called on a `volatile` object | `#!case MemberPointerVolatileObjectRefused` |
| A pointer to member function not called: `auto x = s.*pf;` | `#!case MemberPointerNotCalledRefused` |
| `.*` of a pointer | `#!case MemberPointerOnPointerRefused` |
| `->*` of an object | `#!case MemberPointerArrowOnObjectRefused` |
| An object of a class that isn't `T` or derived from it | `#!case MemberPointerUnrelatedClassRefused` |
| A pointer to a derived class's member used on a base object | `#!case MemberPointerBaseObjectDerivedMemberRefused` |

Three things differ from C++14 (`#!case TestCPPMemberPointerDifferences`):

- `.*` of a prvalue is a prvalue, where C++14 makes it an xvalue ([expr.mptr.oper] p6):
  `decltype((Make().*pm))` is `int`, not `int&&`.  The value read is the same.
- The address of a member function overloaded only by its ref-qualifiers is refused, whatever the
  pointer's type, `int (S::*pf)() && = &S::f;`: "The address of an overloaded function needs the
  type of the function it is for" ([over.over] p1).
- A ref-qualifier isn't checked: calling a `&` member function through `.*` of a prvalue, or a `&&`
  one through `.*` of an lvalue, is accepted and makes the call, where C++14 refuses both
  ([expr.mptr.oper] p6).

A null pointer to member isn't checked: a null pointer to a data member reads at the object's
address less 1, and a null pointer to a member function calls address 0.

## Multiplicative operators

<!-- tests MultiplicativeIntegers MultiplicativeFloating MultiplicativeFloatRemainderRefused
MultiplicativePointerRefused MultiplicativeConstantDivideByZeroRefused -->

`*`, `/` and `%` group left to right.  `*` and `/` take arithmetic or unscoped enumeration operands,
`%` integers or unscoped enumerations only, each brought to one type by the usual arithmetic
conversions ([expr.mul] p1, p2).  `*` multiplies, `/` divides and `%` gives the remainder
([expr.mul] p3, p4).  An integer quotient drops its fraction, towards zero, and the remainder is
what makes `(a / b) * b + a % b` equal `a`, so it has the dividend's sign:

| | 7 | -7 |
|---|---|---|
| `/ 2` | 3 | -3 |
| `% 2` | 1 | -1 |
| `/ -2` | -3 | 3 |
| `% -2` | 1 | -1 |

`#!case MultiplicativeIntegers` checks these for `int`, `long` and `long long`, unsigned divides of
`~0u` and of `unsigned long long`'s largest value, and that an `unsigned char` and a `short`
multiply and divide as `int`s.  A floating point `/` is the soft float's, rounded to the nearest:
`1 / 2` is 0 and `1 / 2.0` 0.5, and `float * int` is a `float` (`#!case MultiplicativeFloating`).

`%` of a floating point value is refused (`#!case MultiplicativeFloatRemainderRefused`), as is `*`
of a pointer (`#!case MultiplicativePointerRefused`).  A divide by zero is undefined ([expr.mul]
p4), so in a constant expression it is refused, `constexpr int z = 1 / 0;`
(`#!case MultiplicativeConstantDivideByZeroRefused`) (and `1.0 / 0.0` too).

### Division by zero and overflow at run time

<!-- tests TestCPPDivisionByZero -->

The compiler neither refuses nor warns of a divide by zero outside a constant expression, and the
code doesn't stop or trap.  What it gives (`#!case TestCPPDivisionByZero`):

| | 65C64, every width; W65C816, 16 bits | W65C816, 32 and 64 bits |
|---|---|---|
| unsigned `x / 0` | all ones | depends on `x` |
| signed `x / 0` | -1 for `x` of 0 or more, 1 for `x` below 0 | depends on `x` |
| `x % 0` | `x` | depends on `x` |

On the W65C816 the 32 and 64 bit divide routines ([Runtime
Routines](runtime.md#divides-and-remainders)) give a quotient and remainder that follow from their
loop: `7L / 0` is `0xFFFF`, `100000L / 0` is `0xFFFFFFFF` and `100000L % 0` is 160.  `return 1 / 0;`
outside a constant expression is accepted and gives -1 on both.  A floating point divide by zero
gives an infinity of the quotient's sign, and `0.0 / 0.0` a NaN, as IEEE 754 has it.

The most negative value divided by -1 overflows; the compiler gives the value itself and a remainder
of 0, on both processors ([Runtime Routines](runtime.md#divides-and-remainders)), so on the W65C816
`-32768 / -1` of `int`s is -32768, where the 65C64's 32 bit `int` holds the answer, 32768.  A
product that its signed type can't hold gives the low bits ([Arithmetic on each
processor](#arithmetic-on-each-processor)).

## Additive operators

<!-- tests AdditiveArithmetic AdditivePointers AdditiveVoidPointerRefused
AdditiveFunctionPointerRefused AdditiveIncompletePointerRefused AdditiveTwoPointersRefused
AdditiveDifferentPointersRefused AdditiveIntegerMinusPointerRefused AdditivePointerPlusFloatRefused
NullPointerArithmetic -->

`+` and `-` group left to right.  Arithmetic and unscoped enumeration operands are brought to one
type by the usual arithmetic conversions and added or subtracted ([expr.add] p1, p3): unsigned
arithmetic wraps, so `u - 1` of an `unsigned int` 0 is `~0u`, and `uc2 - uc` of two `unsigned char`s
is the `int` -100 (`#!case AdditiveArithmetic`).  The same case shows `us + 1` of an
`unsigned short` 65535: 65536, an `int`, on the 65C64, and 0, an `unsigned int`, on the W65C816.

### Pointer arithmetic

A pointer to a complete object type and an integer (or unscoped enumeration's value) may be added,
either way round, and the integer subtracted from the pointer ([expr.add] p1, p2).  The result
points that many elements on or back, in the array the pointer points into; a pointer to an object
that isn't in an array is taken as one to an array of one element ([expr.add] p4, p5).  Two pointers
to the same type, `const` and `volatile` apart, may be subtracted, giving how many elements apart
they are ([expr.add] p6).  `#!case AdditivePointers` shows:

- `p + 1`, `1 + p`, `p - 2`, `p + idx` with a `long` index, `small + p` with an `unsigned char`,
  `p + negative` with a `short` of -2; `p + 1` has `p`'s type, `cp + 1` of a `const int*` is a
  `const int*`, and `a + 1` of an array is an `int*`.
- `q - p` is 3 and `p - q` -3; `q - cp` mixes `int*` and `const int*`; elements of 7 bytes, `long`s
  and rows of a 2D array count as elements; `&a + 1` steps over the whole array.
- One past the end may be made and compared: `a + 6 > a + 5` for an array of 6.
- `null + 0` is null and `null - null` is 0 ([expr.add] p8).
- `p += 2` and `p -= idx` move `p` (as `p = p + 2`), and `"abc" + 1` points at `'b'`.

A pointer's arithmetic is done on all its bits, so on the W65C816 it carries into the bank byte: a
`long*` at `0xFFFC` plus 1 is `0x10000` (`#!case TestCPPPointerComparisons`).  An index narrower
than a pointer is extended by its sign, or by zeros if it is unsigned, before it is multiplied by
the element's size.  A result outside the array, one past the end apart, is undefined in C++14
([expr.add] p5); the compiler works it out all the same, and nothing checks it.

The difference is a [`ptrdiff_t`], whose type C++14 leaves to the implementation ([expr.add] p6):
`long` on the W65C816, where a 16 bit `int` can't hold the distance between two addresses, and `int`
on the 65C64; 32 bits on both `#!case TestCPP65GeneratorOperatorTypes`.

Refused:

| | |
|---|---|
| `+` of a `void*` | `#!case AdditiveVoidPointerRefused` |
| `+` of a pointer to a function | `#!case AdditiveFunctionPointerRefused` |
| `+` of a pointer to a class only declared | `#!case AdditiveIncompletePointerRefused` |
| Two pointers added | `#!case AdditiveTwoPointersRefused` |
| Pointers to different types subtracted, `&i - &l` | `#!case AdditiveDifferentPointersRefused` |
| A pointer subtracted from an integer, `1 - p` | `#!case AdditiveIntegerMinusPointerRefused` |
| A pointer and a floating point value, `p + 1.0` | `#!case AdditivePointerPlusFloatRefused` |
| A `std::nullptr_t` and an integer, `n + 1` | `#!case NullPointerArithmetic` |

## Shift operators

<!-- tests ShiftRules ShiftFloatRefused ShiftByFloatRefused ShiftPointerRefused
TestCPPShiftsTooFar -->

`<<` and `>>` group left to right, and take integer or unscoped enumeration operands, each promoted
on its own ([expr.shift] p1).  The result's type is the promoted left operand's, whatever the right
operand's: `c << l` of a `char` and a `long` is an `int`, `1 << 2ull` an `int`, `l << 1` a `long`,
`u << 1ll` an `unsigned int` (`#!case ShiftRules`).  So `uc << 4` of an `unsigned char` `0xFF` is
`0xFF0`, as it is shifted as an `int`, and `c << 9` of a `char` 1 is 512.

`x << n` moves `x`'s bits n places up, filling with zeros ([expr.shift] p2); for an unsigned `x` it
is `x` times 2<sup>n</sup> modulo 2 to the width.  `x >> n` moves them down ([expr.shift] p3): for
an unsigned or not negative `x` it is `x` divided by 2<sup>n</sup>, the fraction dropped.  For a
negative `x` C++14 leaves `>>` to the implementation: the compiler shifts arithmetically, copying
the sign bit in, so `-8 >> 1` is -4, `-8 >> 3` and `-8 >> 10` are -1, and `-1L >> 5` stays -1, which
rounds towards minus infinity where `/` rounds towards zero (`#!case ShiftRules`).

C++14 leaves undefined a shift by a negative count or by one not less than the promoted left
operand's width, and a left shift of a negative value or one whose result the type's unsigned form
can't hold ([expr.shift] p1, p2).  The compiler shifts the bits all the same: `-8 << 1` is -16, and
`(-1) << 31` is the most negative `int` on the 65C64.  A shift too far gives:

| Count | W65C816 | 65C64 |
|---|---|---|
| width to 63 | 0, or all sign bits for `>>` of a negative | the same |
| 64 or more | the count's low 6 bits: `1 << 64` is 1, `1 << 65` is 2 | 0, or all sign bits |
| negative, not constant | its low 6 bits: `a << -1` of a 16 bit `int` is `a << 63`, 0 | 0, or all sign bits |
| negative, constant | the same | refused by the assembler (`A shift amount cannot be negative`) |

The width is the promoted left operand's, so on the W65C816 `1 << 16` of an `int` is 0 and on the
65C64 65536 (`#!case TestCPPShiftsTooFar`).  A constant count too far is warned of
([Diagnostics](diagnostics.md#widened-arithmetic-and-shifts)), and in a constant expression either
kind of shift is refused ([Constant Expressions](constants.md)).  How the W65C816's routines shift
by a count not known until the program runs is on [Runtime Routines](runtime.md#shifts).

A floating point value is refused on either side (`#!case ShiftFloatRefused`,
`#!case ShiftByFloatRefused`), and so is a pointer (`#!case ShiftPointerRefused`).

## Relational operators

<!-- tests RelationalRules RelationalPointerIntegerRefused RelationalUnrelatedPointersRefused
RelationalMemberPointersRefused RelationalClassRefused RelationalNullPointerRefused
TestCPPPointerComparisons -->

`<`, `>`, `<=` and `>=` group left to right and give a `bool` ([expr.rel] p1).  Their operands are
arithmetic, enumerations' values or pointers.  Arithmetic operands are brought to one type by the
usual arithmetic conversions, and pointers to their composite pointer type: an `int*` and a
`const int*` compare as `const int*`, an `int*` and a `void*` as `void*` ([expr.rel] p2).  So
`-1 < 1u` is false, as the `int` becomes `unsigned`, and `-1L < 1u` is true only on the W65C816
(`#!case ConvRankValues`, on Standard Conversions).

`#!case RelationalRules` shows the comparisons of integers, of `-0.0` and `0.0` (equal, so neither
is less), of 64 bit values, of `char`s, enumerators and `bool`s, and of pointers:

- Pointers into one array order as their indexes do, one past the end too, and members of one object
  order as they are declared, a member's address after its object's start ([expr.rel] p3).
- Any two pointers to objects compare by their addresses, as unsigned numbers of 32 bits on both
  processors (on the W65C816 the bank byte the highest): `(int*)0x10 < (int*)0x10000` and
  `(int*)0x10000 < (int*)0xFF0000` on both, and `(int*)0x10 < (int*)0x80000000` on the 65C64.
  The W65C816 keeps 24 bits of an address, so there `(int*)0x80000000` is null
  ([Pointers and integers](casts-and-memory.md#pointers-and-integers),
  `#!case TestCPPPointerComparisons`).
  C++14 leaves the order of pointers to unrelated objects unspecified ([expr.rel] p4); this is the
  compiler's answer, and two pointers to functions order the same way.

Refused: a pointer compared with an integer (`#!case RelationalPointerIntegerRefused`) (`p > 0` too,
`A pointer is compared with a null pointer only for equality`) or with `nullptr`, which isn't a
pointer (`#!case RelationalNullPointerRefused`); pointers to unrelated types
(`#!case RelationalUnrelatedPointersRefused`); pointers to members, which have no order
(`#!case RelationalMemberPointersRefused`); and objects of a class with no `operator<`
(`#!case RelationalClassRefused`).

## Equality operators

<!-- tests EqualityRules EqualityPointerIntegerRefused EqualityUnrelatedPointersRefused
EqualityMemberAndObjectPointerRefused EqualityUnrelatedMemberPointersRefused EqualityClassRefused
EqualityFunctionAndObjectPointerRefused -->

`==` and `!=` are as the relational operators but bind more loosely, and also take pointers to
members and `std::nullptr_t` ([expr.eq] p1).  Arithmetic operands are brought to one type by the
usual arithmetic conversions ([expr.eq] p6); pointers to their composite pointer type, a null
pointer constant converting to the other's type ([expr.eq] p2).  Two pointers are equal when both
are null, both point to the same function, or both hold the same address.  `#!case EqualityRules`
shows:

- A `D*` compared with a `B*` of its second base converts to `B*` first, so `pb == pd` though their
  addresses differ; a null `D*` and a null `B*` are equal, and so is each with 0 and `nullptr`.
- A `void*` and a `const int*` compare with an `int*`; two `std::nullptr_t`s are equal
  ([expr.eq] p4).
- A function's name and `&F` are the same pointer, unequal to another function's and to null.
- Pointers to members are converted to one type ([expr.eq] p3): `&B::b` as an `int D::*` equals
  `&B::b`; a null one equals 0 and `nullptr` and no other.  Pointers to member functions are equal
  when they name the same function.
- `1.0 == 1`, `0.5f == 0.5`, `'a' == 97`, `0.1f != 0.1`; `1 == 1 == 1` is true and `2 == 2 == 2`
  false.

C++14 leaves unspecified whether two pointers to virtual member functions are equal ([expr.eq] p3).
Such a pointer holds a thunk named for the vtable slot it calls through
([Objects at Run Time](objects.md#pointers-to-virtual-member-functions)), so two pointers to the
same virtual function are equal, and pointers to two virtual functions of one class aren't
(`#!case TestCPPPointerComparisons`).  A null pointer to a data member is 0, and no member's pointer
is ([Data Layout](data.md#pointers-to-members)).

Refused: a pointer and an integer that isn't a null pointer constant
(`#!case EqualityPointerIntegerRefused`); pointers to unrelated types
(`#!case EqualityUnrelatedPointersRefused`); a pointer to an object and a pointer to a function
(`#!case EqualityFunctionAndObjectPointerRefused`); a pointer to member and a pointer
(`#!case EqualityMemberAndObjectPointerRefused`); pointers to members of unrelated classes
(`#!case EqualityUnrelatedMemberPointersRefused`); objects of a class with no `operator==`
(`#!case EqualityClassRefused`).

## Bitwise operators

<!-- tests BitwiseRules BitwiseFloatRefused BitwiseXorFloatRefused BitwisePointerRefused -->

`&`, `^` and `|` (in that order of binding, each grouping left to right) take integers or unscoped
enumerations' values, bring them to one type by the usual arithmetic conversions, and give the
bitwise and, exclusive or and inclusive or ([expr.bit.and] p1, [expr.xor] p1, [expr.or] p1).
`#!case BitwiseRules` shows `uc | 0x100` of an `unsigned char` as an `int` `0x1FF`, `t & f` of two
`bool`s as an `int`, `minusOne & u` as an `unsigned int`, `minusOne ^ l` as a `long`, 64 bit
operands, and `E1 | E4` of enumerators as an `int`, which doesn't convert back to the enumeration
without a cast.  A floating point operand (`#!case BitwiseFloatRefused`,
`#!case BitwiseXorFloatRefused`) and a pointer `#!case BitwisePointerRefused` are refused.

## Logical operators

<!-- tests LogicalRules LogicalClassRefused LogicalScopedEnumRefused LogicalVoidRefused -->

`&&` and `||` group left to right.  Each operand is converted to `bool` as a condition is
(contextually), and the result is a `bool`: `&&` is true when both are, `||` when either is
([expr.log.and] p1, [expr.log.or] p1).  The left operand is worked out first, with all its side
effects, and the right one only if it decides the answer: not after a false left operand of `&&` or
a true one of `||` ([expr.log.and] p2, [expr.log.or] p2).  `#!case LogicalRules` counts the calls
made, checks `j++ || j == 1` and `++j && j++ == 2` in order, and takes integers, `double`s, pointers
and pointers to members as operands; `(5 && 7) + (0 || 3)` is 2.

An operand that doesn't convert to `bool` is refused: an object of a class with no conversion
(`#!case LogicalClassRefused`), a scoped enumeration's value (`#!case LogicalScopedEnumRefused`),
and a call of a `void` function (`#!case LogicalVoidRefused`).  An object an `operator&&` or
`operator||` takes is its operand instead ([Operands of class type](#operands-of-class-type)).

## Conditional operator

<!-- tests ConditionalTypes ConditionalEvaluation ConditionalLvalues ConditionalBitFields
ConditionalBitFieldAddressRefused ConditionalKeepsSmallTypes ConditionalClassConversions
ConditionalOnClasses ExprConditionalOfLvaluesCopiesOnce ExprConditionalOfLvaluesIsLvalue
ConditionalMismatchRefused ConditionalUnrelatedClassesRefused ConditionalVoidAndValueRefused
ConditionalPrvalueAssignedRefused ConditionalMixedTypesAssignedRefused
ConditionalUnrelatedPointersRefused ConditionalBothWaysRefused ConditionalAmbiguousConversionRefused
ConditionalBothConvertRefused -->

`c ? a : b` groups right to left.  `c` is converted to `bool` as a condition is and worked out
first, with all its side effects; then `a` is worked out if it was true, and `b` if not, never both
([expr.cond] p1).  So `(c ? One() : Two())` calls one function, `c ? Nothing() : NothingElse()`
calls one `void` function, `c ? n ? 1 : 2 : 3` nests in the middle, `(c ? Plus : Minus)(5)` calls
the function chosen, and `c ? a : b = 20` is `c ? a : (b = 20)` (`#!case ConditionalEvaluation`).

### void and throw operands

<!-- tests ConditionalThrowBesideValue -->

When `a` or `b` is `void`, either both are, and the result is a `void` prvalue, or one is a `throw`,
and the result is the other's value ([expr.cond] p2).  A `void` call beside a value is refused
(`#!case ConditionalVoidAndValueRefused`).  With exceptions on, `return c ? throw 5 : 2;` throws or
gives 2, and `c ? throw 1 : throw 2` is a `void` (`#!case ConditionalThrowBesideValue`).  The result
beside a `throw` is always a prvalue, so `(c ? a : throw 5) = 7` is refused,
`This is not an lvalue`; C++14 gives it the other operand's value category, as g++ does, and takes
it.

### Class operands

When `a` and `b` have different types and one is a class, each is tried as converted to the other's
type ([expr.cond] p3): to an lvalue reference to the other's type, if the other is an lvalue and the
reference binds directly; else to a prvalue of the other's type, by a base conversion or an implicit
conversion.  If exactly one converts, it is converted; if both do, or the one conversion is
ambiguous, the program is refused.

`#!case ConditionalClassConversions` shows:

- `c ? f : 9` making a `FromInt` from 9;
- `c ? t : 2` converting a `ToInt` to `int`;
- `c ? d : cb` of a `D` and a `const B` giving a `const B` lvalue;
- `c ? B() : d` slicing `d` to a `B` prvalue.

`c ? D() : d` is a `D` prvalue (`#!case ConditionalTypes`).

Refused: unrelated classes with no conversion (`#!case ConditionalUnrelatedClassesRefused`), two
classes that each convert to the other (`#!case ConditionalBothWaysRefused`), and a class that
converts to `int` and is made from an `int` beside an `int`
(`#!case ConditionalAmbiguousConversionRefused`, `#!case ConditionalBothConvertRefused`).

### Operands of one type

When `a` and `b` are glvalues of the same type and value category, the result is that too
([expr.cond] p4, `#!case ConditionalLvalues`):

- `(c ? a : b) = 10` assigns to the one chosen, and `&(c ? a : b)` is its address;
- `++` and `+=` work on it, and so does `=` of a class;
- `c ? a1 : a2` of two arrays is an array whose `sizeof` is the array's, and `c ? "ab" : "cd"` a
  `const char (&)[3]`;
- `int& ref = n ? a : b;` binds to `b` when `n` is 0.

A `D` lvalue and a `B` lvalue, `B` a base of `D`, give a `B` lvalue: the `D` converts to `B&`
(`#!case ConditionalLvalues`).  Two lvalues of one class bind an `S&` parameter, not `S&&`
(`#!case ExprConditionalOfLvaluesIsLvalue`), and initialise a variable by one call of the copy
constructor (`#!case ExprConditionalOfLvaluesCopiesOnce`).  `A r = (c ? a : b)` with a `B` derived
from `A` copies the `A` part (`#!case ConditionalOnClasses`).  Two `int&&` xvalues give an `int&&`
(`#!case ConditionalTypes`).

A bit-field and a bit-field, or a bit-field and a variable of its type, give a bit-field lvalue: it
can be assigned, incremented and read, and stores in the chosen one's width, so 0x7F assigned to a 5
bit `y` reads back 31 (`#!case ConditionalBitFields`).  Its address can't be taken, as no
bit-field's can (`#!case ConditionalBitFieldAddressRefused`).  When `a` and `b` aren't lvalues of
one type, the result is a prvalue that can't be assigned: an `int` lvalue and a literal
(`#!case ConditionalPrvalueAssignedRefused`), an `int` and a `long` lvalue
(`#!case ConditionalMixedTypesAssignedRefused`).

### Result's type

When neither of the above gives the result, it is a prvalue: the array to pointer, function to
pointer and lvalue to rvalue conversions are made of `a` and `b`, and then ([expr.cond] p5, p6):

- Of one type, it is that type, not promoted: two `char`s give a `char`, two `bool`s a `bool`, two
  `short`s a `short`, which `f(char)`, `f(bool)` and `f(short)` tell apart
  (`#!case ConditionalKeepsSmallTypes`).
- Arithmetic or enumerations' values are brought to one type by the usual arithmetic conversions:
  `c ? 1 : 2.0` is a `double`, `c ? ch : 1` and `c ? a : s` of a `char` and a `short` are `int`s,
  `c ? 1u : -1` an `unsigned int`, `c ? l : i` a `long`, `c ? E1 : F1` of two enumerations an `int`,
  while `c ? E1 : E2` keeps the enumeration.
- Pointers are brought to their composite pointer type: `c ? p : 0` and `c ? nullptr : p` are
  `int*`, `c ? p : cp` a `const int*`, `c ? p : v` a `void*`, `c ? pd : pb` a `B*` (adjusted to the
  base, a null one staying null), and `c ? nullptr : nullptr` a `std::nullptr_t`.
- Two arrays of different sizes become pointers: `c ? "ab" : "cde"` is a `const char*`.

`#!case ConditionalTypes` shows each.  Refused: a pointer beside an integer that isn't a null
pointer constant (`#!case ConditionalMismatchRefused`), and pointers to unrelated types
(`#!case ConditionalUnrelatedPointersRefused`).

## Assignment and compound assignment

<!-- tests AssignmentRules CompoundAssignment AssignmentBraced AssignToLiteralRefused
AssignToSumRefused AssignToConstRefused AssignArrayRefused AssignFunctionRefused
AssignEnumFromIntRefused AssignEnumCompoundRefused AssignNarrowingBracedRefused
AssignTwoInBracesRefused AssignPointerPlusFloatRefused AssignPointerTimesRefused
AssignFloatRemainderRefused AssignClassFromIntRefused AssignConstMemberClassRefused
AssignXvalueCallRefused AssignXvalueCompoundRefused AssignXvalueCastRefused
AssignXvalueOperatorRefused AssignXvalueMemberRefused AssignPrvalueMemberRefused
AssignXvalueBitFieldRefused AssignXvalueMemberPointerRefused AssignXvalueCommaRefused
AssignXvalueConditionalRefused AssignXvalueEnumRefused AssignXvaluePointerRefused
AssignXvalueTemplateRefused AssignXvalueClass AssignThroughXvalue AssignThroughXvaluePointer
AssignNamedRvalueReference AssignForwardedLvalue AssignXvalueNotViable -->

`=` and the compound assignments `*=`, `/=`, `%=`, `+=`, `-=`, `<<=`, `>>=`, `&=`, `^=` and `|=`
group right to left.  The left operand is a modifiable lvalue; the result is that lvalue, after the
store, and a bit-field if it is one ([expr.ass] p1).  The store comes after both operands are worked
out.  For a left operand that isn't a class, the right one is converted to its type ([expr.ass] p2,
p3).  `#!case AssignmentRules` shows:

- `a = b = c` assigns right to left; `(a = 5) = 6` assigns twice; `&(a = 7)` is `&a`; `a = b` is an
  `int&` and `uc = 1` an `unsigned char&`.
- The value of an assignment is what was stored: `(uc = 300)` is 44, `(a = 2.9)` 2, `(flag = 5)`
  `true`, `(bits.x = 9)` of a 3 bit field 1.
- A class is assigned by its `operator=`, by default member by member ([expr.ass] p4, [Special
  Member Functions](special.md)).

`x op= y` is `x = x op y` with `x` worked out once ([expr.ass] p7): `a[i++] += 10` and
`*Next() += 1` step and call once.  The operation is done in the type the usual arithmetic
conversions give, then converted back: `uc += 100` of an `unsigned char` 200 is 44, `sc >>= 1` of a
`signed char` -128 is -64, `us += 1` of an `unsigned short` 65535 is 0 (on both processors),
`n *= 1.5` of an `int` 3 is 4, and `flag |= 4` of a `bool` is `true` (`#!case CompoundAssignment`).
`+=` and `-=` take a pointer on the left and an integer on the right.  The same case covers the
bit-fields, `double`s and `float`s, and the results: `(n += 1) += 1` is an lvalue, `n += 1` an
`int&` and `p += 1` an `int*&`.

A list in braces may be on the right ([expr.ass] p9).  For a left operand that isn't a class,
`x = { v }` is `x = T{ v }` and `x = { }` is `x = T{ }`, a zero; for a class, it is the argument of
its `operator=`, so `s = { 1, 2 }` makes an `S` from the list and `k = { 3, 4 }` calls a two
parameter constructor (`#!case AssignmentBraced`).  A narrowing conversion in the braces is refused,
`i = { 1.5 }` (`#!case AssignNarrowingBracedRefused`), and so is a list of two for an `int`
(`#!case AssignTwoInBracesRefused`).

These are refused:

| Program | Case |
|---|---|
| A literal on the left, `5 = i` | `#!case AssignToLiteralRefused` |
| A prvalue on the left, `i + 1 = 2` | `#!case AssignToSumRefused` |
| A `const` on the left | `#!case AssignToConstRefused` |
| An array assigned | `#!case AssignArrayRefused` |
| A function assigned, `f = g` | `#!case AssignFunctionRefused` |
| An `int` assigned to an enumeration, `e = 1` | `#!case AssignEnumFromIntRefused` |
| `e += 1`, which converts an `int` back to the enumeration | `#!case AssignEnumCompoundRefused` |
| `p += 1.0`, `p *= 2` of a pointer | `#!case AssignPointerPlusFloatRefused`, `#!case AssignPointerTimesRefused` |
| `d %= 2` of a `double` | `#!case AssignFloatRemainderRefused` |
| An `int` assigned to a class with no conversion from it | `#!case AssignClassFromIntRefused` |
| A class with a `const` member assigned: its `operator=` is deleted | `#!case AssignConstMemberClassRefused` |

An xvalue that isn't a class's is no left operand either, of `=` or of a compound assignment
([`CCPP65TypeChecker::IsAssignable`]).  So these are refused:

- a call that returns `int&&` (`#!case AssignXvalueCallRefused`,
  `#!case AssignXvalueCompoundRefused`), a template's (`#!case AssignXvalueTemplateRefused`) or an
  operator function's (`#!case AssignXvalueOperatorRefused`), and a cast to one
  (`#!case AssignXvalueCastRefused`);
- a member of an xvalue (`#!case AssignXvalueMemberRefused`), `S().v` of a temporary
  (`#!case AssignPrvalueMemberRefused`), a bit-field (`#!case AssignXvalueBitFieldRefused`) and `.*`
  (`#!case AssignXvalueMemberPointerRefused`);
- a comma whose right operand is one (`#!case AssignXvalueCommaRefused`), and `?:` of two
  (`#!case AssignXvalueConditionalRefused`);
- an enumeration's value (`#!case AssignXvalueEnumRefused`) and a pointer
  (`#!case AssignXvaluePointerRefused`).

In a template's return type such an assignment takes the template out of the overloads
(`#!case AssignXvalueNotViable`).  Accepted are a class's own `=`, `+=` and `++`, which are
functions called on any object (`#!case AssignXvalueClass`); what a pointer or a reference member of
an xvalue leads to (`#!case AssignThroughXvalue`, `#!case AssignThroughXvaluePointer`); an `int&&`
by its name (`#!case AssignNamedRvalueReference`); and a `T&&` that is an `int&`
(`#!case AssignForwardedLvalue`).

## Comma operator

<!-- tests CommaRules CommaValueCategory -->

`a, b` works out `a`, throwing its value away, then `b`; `a`'s side effects are complete before `b`
is begun ([expr.comma] p1).  The result is `b`: its type, its value and its value category, and a
bit-field if `b` is one.  `#!case CommaRules` shows `(a = 5, a + 1)` as 6, calls made in order,
`(a, b) = 9` assigning to `b`, `(a, 1.5)` a `double` and `(a, Nothing())` a `void`, `(0, arr)` an
array (its `sizeof` the array's), the comma of a `for` statement, and temporaries made in the
operands destroyed at the end of the whole expression.  `(0, a)` is an lvalue that binds `S&`, and
`(0, Make())` a prvalue that binds `S&&` (`#!case CommaValueCategory`).

Where a comma separates things (arguments, initialisers, template arguments), it is the comma
operator only in parentheses ([expr.comma] p2): `Twice((1, 2))` passes 2.  A class's own `operator,`
is on the [Overloading](overloading.md) page.

## Left to the implementation

What C++14 leaves to the implementation in this part of clause 5, or leaves unspecified, and the
compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [expr.sizeof] p1 | The size of each type but the `char`s | [Data Layout](data.md#fundamental-types) |
| [expr.sizeof] p6 | The type of `sizeof`'s result, [`size_t`] | `unsigned int`, 16 bits on the W65C816 |
| [basic.align] p1 | Each type's alignment | [Data Layout](data.md#alignment) |
| [expr.add] p6 | The type of a pointer difference, [`ptrdiff_t`] | [Additive operators](#additive-operators) |
| [expr.shift] p3 | `>>` of a negative value | It shifts the sign bit in ([Shift operators](#shift-operators)) |
| [expr.rel] p4 | How pointers to unrelated objects order | [Relational operators](#relational-operators) |
| [expr.eq] p3 | Whether pointers to virtual member functions are equal | [Equality operators](#equality-operators) |

## Where the compiler differs

- The built-in operators are looked at only when no operator function fits, with a warning where
  that changes the choice ([Operands of class type](#operands-of-class-type)).
- `noexcept` of a call that is itself a constant expression asks only for the function's declaration
  ([noexcept](#noexcept)).
- `.*` of a prvalue is a prvalue, and ref-qualifiers are neither told apart nor checked through a
  pointer to a member function ([Pointer to member operators](#pointer-to-member-operators)).
- `?:` beside a `throw` is always a prvalue ([void and throw operands](#void-and-throw-operands)).
