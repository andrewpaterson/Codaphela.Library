# Expressions

The first part of clause 5 of C++14 as the compiler takes it: the rules every expression follows
(the type and value category of a result, the usual arithmetic conversions, discarded values,
undefined behaviour, and the order the compiler works operands out in); the primary expressions
(literals, `this`, parentheses and names); lambda expressions; and the postfix expressions:
subscripts, calls, explicit type conversion in functional notation, pseudo destructor calls, member
access, and `x++` and `x--`.  Each rule is said in the page's own words with its N4140 section, and
beside it the cases that show it.

The rest of clause 5 is on three other pages: the unary and binary operators, `sizeof`, `alignof`
and `noexcept` on [Operators](operators.md); `dynamic_cast`, `typeid`, the named casts, the cast
notation, `new` and `delete` on [Casts, typeid, new and delete](casts-and-memory.md); and constant
expressions on [Constant Expressions](constants.md).  The conversions the rules here apply are on
[Standard Conversions](conversions.md), and the value categories themselves on
[Basic Concepts](basic.md).

The two processors differ in this part of the language only where `int` does: it is 16 bits on the
W65C816 and 32 on the 65C64 ([Data Layout](data.md#fundamental-types)), which changes what some
conversions give and some sizes.  Each such answer below gives both.  What C++14 leaves to the
implementation is gathered at the end in [Left to the implementation](#left-to-the-implementation),
and where the compiler differs from C++14 in
[Where the compiler differs](#where-the-compiler-differs).

## Type and category of a result

<!-- tests ExprReferenceAdjusted ExprConstResultIsPlain ExprConstClassResultIsConst
ExprConstResultAssignedRefused -->

An expression never has a reference type: one whose type would be `T&` or `T&&` has the type `T`
before anything else is done with it, and is an lvalue or an xvalue ([expr] p5).  So `ri + 0`, with
`int& ri`, is an `int`, and `sizeof(ri)` is `sizeof(int)`.  `decltype` keeps the reference where it
is given a call or a parenthesised name: `decltype(Ref())` is `int&` for a function returning
`int&`, `decltype((ri))` is `int&`, and a call of a function returning `int&&` is an xvalue,
`int&&` with or without the parentheses (`#!case ExprReferenceAdjusted`).

An expression is an xvalue where it is a call of a function returning an rvalue reference to an
object, a cast to an rvalue reference, a member of an xvalue or prvalue of a class (`Make().m`), an
element of an array that is an xvalue (`Make().a[1]`), or `.*` of an xvalue with a pointer to a data
member ([expr] p7).  A named rvalue reference is an lvalue.  Where an operator needs a prvalue and
is given a glvalue, the value is read, and an array or a function becomes a pointer ([expr] p9; the
conversions are on [Standard Conversions](conversions.md)).  The sections below give each
expression's category.

A prvalue of a type that is no class or array has no `const` or `volatile` ([expr] p6), whatever it
was written with ([`SCPP65Type::AsPrvalue`]).  With `const int Num();`, `Num()` is an `int`: it binds
to `int&&`, `F(T&&)` is called and not `F(const T&&)`, `auto&& r = Num();` may be changed, and
`decltype(Num())` is `int`.  So are a member function's result, one through a pointer, a lambda's and
a cast's, `(const int)g` (`#!case ExprConstResultIsPlain`).  It is still no lvalue, and `Num() = 4`
is refused (`#!case ExprConstResultAssignedRefused`).  A class's keeps its `const`: with
`const A Make();`, `Make()` binds to `const A&&` and not to `A&&` (`#!case ExprConstClassResultIsConst`).

## Usual arithmetic conversions

<!-- tests ExprScopedEnumNoConversion ExprScopedEnumArithmeticRefused
ExprScopedEnumMixedCompareRefused ExprScopedEnumBitwiseRefused ExprUnscopedEnumArithmetic
ExprArithmeticConversionsByWidth TestCPPExprFloatPrecision -->

A binary operator on two numbers first brings them to one type by the *usual arithmetic
conversions* ([expr] p10):

1. Two scoped enumerations of the same type are compared as they are; a scoped enumeration takes
   no other part in arithmetic.
2. If either is `long double`, both become `long double`; else if either is `double`, `double`;
   else if either is `float`, `float`.
3. Otherwise both are promoted ([Integral promotions](conversions.md#integral-promotions)): a type
   of lower rank than `int` becomes `int` or `unsigned int`, and an enumeration or a `char32_t` the
   first type that holds it.  Then: with the same type, nothing more; both signed or both unsigned,
   the lesser rank becomes the greater; the unsigned one of greater or equal rank wins; a signed
   type that holds every value of the unsigned one wins; otherwise both become the unsigned type of
   the signed one's rank.

So a scoped enumeration's values can be compared with `<` and `==`, and chosen by `?:`, with others
of their own type (`#!case ExprScopedEnumNoConversion`), but `e + 1`, `E::A | E::B` and a comparison
of two different scoped enumerations are refused (`#!case ExprScopedEnumArithmeticRefused`,
`#!case ExprScopedEnumBitwiseRefused`, `#!case ExprScopedEnumMixedCompareRefused`).  An unscoped
enumeration takes part as its promoted type: `e + e` and `e | F4` are `int`, and `e + 1.5` is
`double` (`#!case ExprUnscopedEnumArithmetic`).

Where the processors differ is in rule 3, because `int` is 16 bits on the W65C816 and as wide as
`long` on the 65C64 (`#!case ExprArithmeticConversionsByWidth` checks the table on each, comparing
with the types' sizes):

| Operands | W65C816 | 65C64 |
|---|---|---|
| `unsigned short` and `int` | `unsigned int`: `int` can't hold 65535 | `int` |
| `unsigned int` and `long` | `long`: it holds every `unsigned int` | `unsigned long`: `long` can't |
| `unsigned int` and `int` | `unsigned int` | `unsigned int` |
| `long` and `long long` | `long long` | `long long` |
| `float` and `int` | `float` | `float` |

`float` arithmetic is done as `float`, never with more range or precision than the type has ([expr]
p12): `(a + 1e-8f) - a` is 0 for `float a = 1.0f`, and `3e38f * 10.0f / 10.0f` is infinity, on both
processors (`#!case TestCPPExprFloatPrecision`).  The soft float routines are on
[Runtime Routines](runtime.md).

## Discarded values

<!-- tests ExprDiscardedValue TestCPPExprDiscardedVolatileReads -->

An expression written only for its effects, a statement of its own or the left of a comma, is a
*discarded-value expression*: its value is worked out and dropped ([expr] p11).  A temporary made
for it is destroyed at its end: `S(1);` runs the constructor and the destructor, and
`S(2), S(3), Call();` both of each, then the call.  A name, an array or a function on its own does
nothing, nor does `(void)` of one (`#!case ExprDiscardedValue`).

A discarded `volatile` glvalue of a scalar type is read: `v;` with `volatile int v` loads `v`, so a
device's register can be read for its side effect.  An expression cast to `void` is the same, and so
is the left of a comma: `v;`, `(void)v;`, `p[1];` and `(void)gv, 0;` each read once, on both
processors (`#!case TestCPPExprDiscardedVolatileReads`, `#!case TestCPP816VolatileAccesses`).

## Undefined behaviour

<!-- tests TestCPPExprOverflowWraps -->

C++14 leaves the behaviour undefined where a result isn't mathematically defined or doesn't fit its
type ([expr] p4), and in other places it names.  The compiler checks none of them at run time, and
does what the processor's arithmetic gives:

- Signed `+`, `-`, `*`, unary `-`, `<<`, and `/` of the least value by -1 wrap, modulo 2<sup>n</sup>
  for the type's n bits, as unsigned arithmetic does: `INT_MAX + 1` is [`INT_MIN`], `-INT_MIN` is
  [`INT_MIN`], and `INT_MIN / -1` is [`INT_MIN`]; `LONG_MAX + 1` and `LLONG_MAX + 1` wrap the same.
  Nothing traps (`#!case TestCPPExprOverflowWraps`).
- The compiler doesn't use an overflow to drop a test: `x + 1 > x` is worked out, and is false for
  [`INT_MAX`] (`#!case TestCPPExprOverflowWraps`).  The optimiser takes one liberty: a loop's signed
  counter, or an address worked out from it, may be stepped in a wider type on the assumption that
  the counter never wraps ([Optimiser](../optimiser.md)).  A loop whose signed counter overflows can
  then run differently than wrapping would; an `unsigned` counter is never treated so.
- A subscript past an array's end, a null or dangling pointer read through, and a call through a
  pointer of the wrong function type are done as written, with no check.

In a constant expression an overflow is no constant: where a constant is needed the program is
refused, and elsewhere the expression is worked out at run time and wraps
(`#!case SignedOverflowAtRunTimeCompiles`, on [Constant Expressions](constants.md)).  What each
operator gives for a division by zero, a shift too far and the like is on [Operators](operators.md).

## Order of evaluation

<!-- tests TestCPPExprEvaluationOrder -->

C++14 leaves unsequenced most of the order in which the operands of an operator and the arguments of
a call are worked out ([intro.execution] p15, [expr.call] p8).  A program that relies on it is
wrong, and one whose two changes of a scalar, or a change and a read of it, are unsequenced has
undefined behaviour.  The compiler does this on both processors (`#!case TestCPPExprEvaluationOrder`
checks all but the braced lists):

| Expression | Order |
|---|---|
| `a + b`, `a < b`, `a << b` and the other built-in binary operators | `a`, then `b` |
| `a[b]`, built in | `a`, then `b` |
| `a = b`, `a += b` and the other assignments, built in or a class's | `b`, then `a`, then the store |
| `f(a, b, c)` | `f` (a function, a pointer, or an object and its member), then `c`, `b`, `a` |
| A parameter given no argument | its default argument, the last first, before the arguments given |
| `x.f(a)`, `p->f(a)`, and `x(a)`, `x[a]` and a member operator's `x + a` of a class | `x` or `p`, then the arguments, the last first |
| `a + b` with `operator+(A, B)` not a member | `b`, then `a`: it is a call |
| `T(a, b)` calling a constructor | `b`, then `a`: it is a call |
| `T{a, b}` and `T t{a, b}` calling a constructor | `a`, then `b`, as C++14 requires |
| `{a, b}` initialising an aggregate | `a`, then `b` |
| `a && b`, `a \|\| b`, `a ? b : c`, `a, b` | the left first, as C++14 requires |

The last arguments are worked out first because they are pushed first
([Calling Conventions](calling.md#arguments)).  A call's arguments are all worked out, with their
side effects, before the function is entered ([expr.call] p8): `Sum(Next(), Next(), Next())` sees
the count after all three calls (`#!case CallEvaluatedOnce`).

The side effect of `x++` and `x--` is done when the operand is worked out, so `i++ + i` is
`2 * i + 1` of the first `i`, `j + j++` is `2 * j`, and `i = i++ + 1` leaves `i` one more than it
was (`#!case TestCPPExprEvaluationOrder`).  C++14 makes all three undefined, and a program shouldn't
lean on the answer.

The elements of every braced list are worked out in order, the first first, also where they are a
constructor's arguments ([dcl.init.list] p4, [Declarators](declarators.md#order-of-initialisers)).

## Literals

<!-- tests PrimLiteralCategories PrimAddressOfLiteralRefused -->

A literal is a primary expression.  A string literal is an lvalue, an array of `const char` (or of
the wide character type) with room for the terminating zero: `decltype("abc")` is
`const char (&)[4]` and `&"abc"` is a `const char (*)[4]`.  Every other literal is a prvalue of the
literal's type: `5` is `int`, `'a'` is `char`, `true` is `bool`, `1.5f` is `float`, `L'a'` is
`wchar_t` and `nullptr` is `std::nullptr_t` ([expr.prim.general] p1,
`#!case PrimLiteralCategories`).  So `&5` is refused (`#!case PrimAddressOfLiteralRefused`).  Which
type a literal has, and its value, is on [Lexical Conventions](lexical.md).

## this

<!-- tests PrimThisType PrimThisVolatile PrimThisOutsideRefused PrimThisInStaticRefused
PrimThisAssignRefused PrimThisInConstWritesRefused -->

`this` is a prvalue pointer to the object a non-static member function was called on
([expr.prim.general] p3).  Its type is a pointer to the class qualified as the function is:
`S*` in a plain member function, `const S*` in a `const` one, `volatile S*` and
`const volatile S*` in the others.  It may be used in a non-static member function's body, in its
trailing return type (`auto Trailing() const -> decltype(this->m)`), and in a non-static data
member's initialiser (`int b = this->a + 5;`), where it is the object being made
(`#!case PrimThisType`).  In a `volatile` member function a member named through `this` is
`volatile`, and an object calls the overload qualified as it is (`#!case PrimThisVolatile`; how
the overload is chosen is on [Overloading](overloading.md)).

`this` is refused outside a non-static member function, in a function at namespace scope
(`#!case PrimThisOutsideRefused`) and in a static member function
(`#!case PrimThisInStaticRefused`).  Being a prvalue, it can't be assigned to
(`#!case PrimThisAssignRefused`), and in a `const` member function the members it reaches can't be
written (`#!case PrimThisInConstWritesRefused`).  Where `this` is kept in a call is on
[Calling Conventions](calling.md#this).

## Parentheses

<!-- tests PrimParentheses -->

An expression in parentheses is the expression: the same type, value and category
([expr.prim.general] p6).  `(x) = 3` and `((x)) += 1` assign `x`, `&(x)` is `&x`, `(f)(1)` calls
`f`, `(a)[1]` subscripts the array and `sizeof((a))` is the array's size.  The parentheses matter
only to `decltype`, for which `(x)` is an lvalue expression, `int&`, where `x` is the variable,
`int` (`#!case PrimParentheses`).

## Names

<!-- tests PrimEnumeratorIsPrvalueRefused PrimDestructorName -->

A name used as an expression, an *id-expression*, is a variable, a function, a data member, an
enumerator, or one of the special names: `operator+`, `operator int`, `~S` and a template's
instance `f<int>` ([expr.prim.general] p8).  A variable, a function and a data member are lvalues;
an enumerator is a prvalue, so `&E1` is refused (`#!case PrimEnumeratorIsPrvalueRefused`).  The
type is the entity's, without the reference where it has one.

A destructor is named by `~` and its class's name, or a typedef of it: `p->~S()`, `p->S::~S()` and
`(*p).~Alias()` each call `S`'s destructor, and `q->~T()` a derived class's, which then calls the
base's (`#!case PrimDestructorName`).  An operator function or a conversion function named in full
is called as any function is (`#!case CallOperatorFunctionByName`, under
[Calls](#how-a-function-is-named)).

An operator function's name is an expression without a call too, as is a literal operator's:
`&operator+`, `operator"" _k(4)` and `&operator"" _k` ([Address of an overloaded
function](overloading.md#address-of-an-overloaded-function), [User-defined
literals](overloading.md#user-defined-literals)).

## Qualified names

<!-- tests PrimQualifiedNames PrimDecltypeQualifier PrimDecltypeQualifierOfCall
PrimDecltypeQualifierNotClassRefused PrimDecltypeQualifierReferenceRefused
DecltypeQualifiesMemberOrEnumerator -->

A name may be qualified by `::` alone, for the global namespace, or by a namespace, a class, an
enumeration or `decltype(e)` and `::` ([expr.prim.general] p8-p10).  The name is then looked up in
that scope only, as [Basic Concepts](basic.md) says:

- `::v` is the global `v`, though a local `v` hides it; `N::v`, `N::M::v` and `::N::M::v` are the
  namespaces' (`#!case PrimQualifiedNames`).
- `B::m` and `B::f()` in a member function of a class derived from `B` are `B`'s, hiding the
  derived class's own, and `B::f()` so named isn't a virtual call ([Calls](#member-functions)).
- A static member, an enumerator and a typedef of a class are named through the class or a class
  derived from it: `B::s`, `D::s`, `D::E`, `D::T`.  An unscoped enumeration's enumerators are named
  through it as well as without it: `U::U1` and `::U1`.
- `decltype(e)::` names a member of the class or enumeration `e` has: a static member, a member
  function, an enumerator, a typedef, a nested class, or a data member where it is written as an
  operand of `sizeof` or after `d.` (`d.decltype(d)::m`) (`#!case PrimDecltypeQualifier`,
  `#!case DecltypeQualifiesMemberOrEnumerator`).  `decltype(t)(7)` is a functional cast to `t`'s
  type.

The qualified expression is an lvalue for a variable, a function or a static member, and a prvalue
for an enumerator ([expr.prim.general] p9, p10).  `decltype(e)::` of a type that isn't a class or an
enumeration is refused (`#!case PrimDecltypeQualifierNotClassRefused`), and so is one where
`decltype` gives a reference, as `decltype((b))` does: a reference has no members
(`#!case PrimDecltypeQualifierReferenceRefused`).

In parentheses, `(decltype(f())::k)` is a cast where `k` is a type, as `(decltype(f())::T)c`, and
`k`'s value in parentheses where it isn't, as `(decltype(f())::k) + 1`
(`#!case PrimDecltypeQualifierOfCall`).

## Members named without an object

<!-- tests PrimMemberOutsideClassRefused PrimMemberFunctionOutsideClassRefused PrimMemberUnevaluated
PrimMemberUnevaluatedOperands PrimMemberInStaticRefused -->

A non-static member's name, qualified or not, is used for its value only in a member function of
its class (or one derived from it), where it is `this->m`, or after an object and `.` or `->`
([expr.prim.general] p13).  `S::m` read in `main` and `S::f()` called in `main` are refused
(`#!case PrimMemberOutsideClassRefused`, `#!case PrimMemberFunctionOutsideClassRefused`), and so is
`m` in a static member function (`#!case PrimMemberInStaticRefused`).

Where the expression isn't worked out, the operand of `sizeof`, `decltype` or `noexcept`, the name
needs no object: `sizeof(S::m)` is the member's size, `sizeof(S::c)` its array's,
`decltype(S::c)` is `char[5]`, and `noexcept(S::m + 1)` is `true`, in `main` and in a static member
function alike (`#!case PrimMemberUnevaluated`, `#!case PrimMemberUnevaluatedOperands`).

## Lambda expressions

<!-- tests LambdaPlain LambdaClosureType LambdaInUnevaluatedRefused TestCppParserLambdas -->

A lambda expression is a prvalue whose type, the *closure type*, is a class without a name made for
that one lambda ([expr.prim.lambda] p2, p3).  It is written as a capture list in brackets, then
the parameters in parentheses (which may be left out with nothing after them), then `mutable`, an
exception specification and a return type after `->`, each if wanted, and the body
(`#!case TestCppParserLambdas`).  The body is the closure's `operator()`: calling the closure calls
it, with the lambda's parameters, at once (`[](int a, int b) { return a - b; }(5, 2)`) or later
through a variable (`#!case LambdaPlain`).

Every lambda's closure is a type of its own: two lambdas written the same have different types,
and a copy of a closure has the first's type (`#!case LambdaClosureType`).  A lambda can't be
written in an operand that isn't worked out, the operand of `sizeof`, `decltype`, `noexcept` or
`typeid` (`#!case LambdaInUnevaluatedRefused`), as C++14 says ([expr.prim.lambda] p2).

How the closure is laid out, what its functions are called and how the conversion to a pointer to a
function is made are on [Objects at Run Time](objects.md#closures).  A closure holding one `int`
is the size of an `int`, 2 bytes on the W65C816 and 4 on the 65C64, and one that captures nothing
is 1 byte.

Not supported, though C++14 allows them:

- A lambda with C's `...` among its parameters: `[](int n, ...) { }` is refused when it is called.
- Template arguments given to a generic lambda's `operator()` by name:
  `f.operator()<int>(3)` is refused.  `f.operator()(3)` is accepted.

C++17's forms are refused: `constexpr` after the parameters, and `*this` in the captures.

### Return type

<!-- tests LambdaReturnDeduction LambdaReturnDeductionMismatchRefused LambdaReturnType
LambdaTrailingDeducedReturn -->

A lambda given no return type has the type its `return` statements give, deduced as for a function
declared `auto` ([expr.prim.lambda] p4, [dcl.spec.auto] p7, p9): the type of the expression without
its reference, `const` and `volatile`, or `void` with no `return` or one with no value.  Several
`return`s must give the same type: `return 1;` and `return 2.5;` in one lambda are refused
(`#!case LambdaReturnDeduction`, `#!case LambdaReturnDeductionMismatchRefused`).  A list in braces
gives no type to deduce, and is refused.

A return type written after `->` is the type: `-> long` returns a `long`, and `-> double` converts
an `int` returned (`#!case LambdaReturnType`); `-> int&` returns a reference.  `-> decltype(auto)`
returns what `decltype` of the returned expression gives, a reference where that is one:
`static_cast<int&&>(v)` returned so is an `int&&` (`#!case LambdaTrailingDeducedReturn`).

### Captures

<!-- tests LambdaCaptureForms LambdaCaptures LambdaDefaultCaptures LambdaInitCapture
LambdaCaptureEqualThenCopyRefused LambdaCaptureAndThenReferenceRefused LambdaCaptureTwiceRefused
LambdaCaptureGlobalRefused LambdaUncapturedLocalRefused LambdaUsesUncaptured -->

A lambda's body can use the local variables and parameters of the functions it is in only through
its captures ([expr.prim.lambda] p8-p15):

| Capture | Takes |
|---|---|
| `x` | a copy of `x`, made when the lambda is |
| `&x` | `x` itself, by reference |
| `this` | the object of the member function it is in, by its pointer |
| `n = e` | a variable `n` of its own, of the type `auto n = e;` gives, initialised by `e` |
| `&r = e` | a reference `r` of its own, bound to `e` |
| `=` first | a copy of each local the body uses that isn't named, and `this` for a member |
| `&` first | each local the body uses that isn't named, by reference, and `this` |
| `x...`, `&x...` | each element of a function parameter pack ([Packs](#parameter-packs)) |

A copy is taken when the lambda is made, so a later change to the variable isn't seen, while a
capture by reference sees the variable as it is when the body runs (`#!case LambdaCaptures`,
`#!case LambdaCaptureForms`).  After a default capture, the captures named are the exceptions:
`[=, &c]` takes `c` by reference and the rest by copy, `[&, a]` `a` by copy and the rest by
reference (`#!case LambdaDefaultCaptures`).  An init-capture declares a variable of the lambda's
own, which the body uses as it uses its parameters; its initialiser is worked out where the lambda
is, in the enclosing function's scope (`#!case LambdaInitCapture`).  It may move what it is given:
`[n = static_cast<M&&>(m)]` takes `m` by its move constructor.

These are refused ([expr.prim.lambda] p8, p10, p13):

- After `=`, a capture by copy, as in `[=, a]`; after `&`, one by reference, as in `[&, &a]`
  (`#!case LambdaCaptureEqualThenCopyRefused`, `#!case LambdaCaptureAndThenReferenceRefused`).
- A name captured twice, `[a, a]` (`#!case LambdaCaptureTwiceRefused`).
- A capture of what isn't an automatic variable of an enclosing function: a global, `[g]`, needs no
  capture and can't have one (`#!case LambdaCaptureGlobalRefused`).
- A local that isn't a constant, used in the body with no capture that takes it: `[] { return a; }`
  (`#!case LambdaUncapturedLocalRefused`, `#!case LambdaUsesUncaptured`).  A constant may be used
  without one ([below](#constants-a-lambda-neednt-capture)).

A lambda at namespace scope captures nothing, and needs nothing: a global is used as it is.  It may
have init-captures.  The compiler accepts `[&]` and `[=]` on one there as well, where C++14 refuses
a default capture on a lambda that isn't in a block ([expr.prim.lambda] p9).

The parser takes a capture's name as the enclosing function's variable, and an init-capture's as
the lambda's own, in scope in the body (`#!case TestCppParserLambdas`).

### Constants a lambda needn't capture

<!-- tests LambdaUncapturedConstant LambdaUncapturedConstantNested LambdaAddressOfUncapturedConstant
LambdaUncapturedConstArgumentByReference LambdaUncapturedConstNotConstant LambdaConstantDecltype -->

A use of a variable that only reads a value known when the program is compiled isn't an *odr-use*
([basic.def.odr] p3), and a lambda needn't capture what it doesn't odr-use ([expr.prim.lambda] p12,
p13).  So a `const` or `constexpr` local of an integer type, `bool` or an enumeration, initialised
with a constant, can be read in a lambda with no capture, and in a lambda inside that one:
`[](int x) { return x * n; }` with `const int n = 5` (`#!case LambdaUncapturedConstant`,
`#!case LambdaUncapturedConstantNested`).  A `[=]` lambda that only reads such a constant doesn't
capture it.

What uses the object itself odr-uses it, and needs a capture: its address, `*&n`
(`#!case LambdaAddressOfUncapturedConstant`), or a reference bound to it, as a `const int&`
parameter given `n` (`#!case LambdaUncapturedConstArgumentByReference`).  A `const` local
initialised with what isn't a constant is a variable like any other
(`#!case LambdaUncapturedConstNotConstant`).

`decltype(cx)` in a lambda is the constant's declared type, `const int`, whether it is captured or
not, and `decltype((cx))` is `const int&` (`#!case LambdaConstantDecltype`).

The compiler takes only integers, `bool` and enumerations so.  A `constexpr double` read in a lambda
that doesn't capture it is refused, though C++14 allows it: its value is a constant too.

### Captures by copy

<!-- tests LambdaCaptureTypes LambdaArrayCapture LambdaCapturesObject -->

A variable captured by copy is a member of the closure, of the variable's type without its
reference: `[rx]`, with `int& rx = x`, copies `x`, and changing the copy leaves `x` as it was
([expr.prim.lambda] p15, `#!case LambdaCaptureTypes`).  In the body the name is the member:
`decltype(x)` is the variable's declared type, and `decltype((x))` is `const int&` in a lambda that
isn't `mutable` and `int&` in one that is ([expr.prim.lambda] p19).

An array captured by copy is copied whole, each element by its copy constructor: `[a]` of an
`int a[3]` sees the array as it was, `sizeof(a)` is the array's, and a `mutable` lambda changes its
own copy (`#!case LambdaArrayCapture`).  An object captured by copy is made by its copy
constructor, and destroyed with the closure (`#!case LambdaCapturesObject`).  A variable captured
by reference is used as the variable: `[&a]` of an array changes the array.

### mutable

<!-- tests LambdaMutable LambdaCopyIsConstRefused LambdaChangesCopy -->

The closure's `operator()` is `const` unless the lambda is `mutable` ([expr.prim.lambda] p5).  So
the body of a lambda that isn't `mutable` can't change what it captured by copy: `[a] { a = 2; }`
is refused (`#!case LambdaCopyIsConstRefused`, `#!case LambdaChangesCopy`).  A `mutable` lambda
changes its own copies, which keep their values from one call to the next and leave the variables
they were copied from as they were (`#!case LambdaMutable`).  What a lambda captured by reference
it may change either way.

### this

<!-- tests LambdaThis LambdaThisCapture LambdaThisOutsideClassRefused -->

A lambda in a non-static member function captures `this` by naming it, or by a default capture of
either kind when its body uses a member ([expr.prim.lambda] p10, p12, p18).  The body then names the
members as the member function does, with or without `this->`, and changes the object itself: `this`
is captured as a pointer, so even `[=]` changes the object's members, not a copy's
(`#!case LambdaThis`, `#!case LambdaThisCapture`).  A lambda inside it captures `this` again to use
it.  `[this]` outside a member function is refused (`#!case LambdaThisOutsideClassRefused`).  A
lambda in a non-static data member's initialiser may capture `this`, the object being made; C++14
refuses it there, as the lambda isn't in a block ([expr.prim.lambda] p9), and g++ takes it.

### Nested lambdas

<!-- tests LambdaNested LambdaNestedCaptures -->

A lambda inside a lambda captures from the one around it: a copy captured by the outer one is what
the inner one copies or refers to, as it is when the inner lambda is made ([expr.prim.lambda] p17).
`[=]` inside a `mutable` `[=]` lambda sees the outer copy as changed, and `[&]` inside `[&]` refers
to the enclosing function's variable (`#!case LambdaNested`, `#!case LambdaNestedCaptures`).  An
inner lambda that uses a variable the outer one doesn't name makes the outer one capture it too,
where the outer one has a default capture.  A lambda may return a lambda, which keeps its copies
(`maker(5)(6)`).

### Generic lambdas

<!-- tests LambdaGeneric LambdaGenericForms LambdaGenericPack -->

A lambda with `auto` in a parameter's type is *generic*: its `operator()` is a template with a
template parameter for each `auto`, and each call deduces them from its arguments as a function
template's call does ([expr.prim.lambda] p5).  `auto`, `auto&`, `const auto&`, `auto&&` and `auto*`
are taken: `twice(2)` is an `int` and `twice(1.5f)` a `float`; `auto&` changes its argument;
`auto&&` with `-> decltype(auto)` forwards it (`#!case LambdaGeneric`,
`#!case LambdaGenericForms`).  `auto...` makes the last template parameter a pack, which may be
empty: `[](auto... a) { return Sum(a...); }` and `[](int x, auto... a)`
(`#!case LambdaGenericPack`).

How the template's instances are made, and when they are refused, is on
[Template Instantiation](templates-instantiation.md).

### Parameter packs

<!-- tests LambdaCapturesPack ExprLambdaCapturesPackBesideOwn -->

In a function template, `[a...]` captures each element of the function parameter pack `a` by
copy, and `[&a...]` by reference; `[=]` and `[&]` capture the elements a body's expansion uses
([expr.prim.lambda] p24).  The body expands the captured pack as the function would:
`Sum(a...)`, `sizeof...(a)`, and `(a *= 2)...` in a `mutable` lambda, which changes the copies
only (`#!case LambdaCapturesPack`).  An empty pack captures nothing.

A generic lambda with a pack of its own can expand both: `Sum(a...) * 100 + Sum(b...)`,
`Sum((a * b)...)` where the two are the same length, and a lambda inside it can capture both packs
(`#!case ExprLambdaCapturesPackBesideOwn`).

### Conversion to a pointer to a function

<!-- tests LambdaToFunctionPointer LambdaCapturingNotFunctionPointerRefused LambdaGenericConversion
LambdaGenericConversionReturnRefused LambdaGenericConversionCaptureRefused
LambdaGenericConversionReferenceRefused ExprLambdaGenericPackToPointer -->

A lambda that captures nothing converts to a pointer to a function with its parameters and return
type, implicitly: it initialises `int (*p)(int)` or is passed to a parameter of that type, and
unary `+` gives the pointer (`#!case LambdaToFunctionPointer`, `#!case LambdaClosureType`).
Calling the pointer runs the lambda's body ([expr.prim.lambda] p6).  A lambda that captures
anything has no such conversion, and the initialisation is refused
(`#!case LambdaCapturingNotFunctionPointerRefused`).  A different return type is no match:
`long (*)(int)` isn't initialised by a lambda returning `int`.

A generic lambda that captures nothing converts to a pointer to each function type its
`operator()` can be instantiated for: the `auto` parameters are deduced from the pointer's
parameter types, and the instance's return type must be the pointer's.  So `twice` initialises
`int (*)(int)` and `long (*)(long)` (`#!case LambdaGenericConversion`).  An `auto...` pack takes
each of the remaining parameters, none too (`#!case ExprLambdaGenericPackToPointer`).  Refused:
a return type the instance doesn't give, `int (*)(double)` for `v + v`
(`#!case LambdaGenericConversionReturnRefused`); a capture
(`#!case LambdaGenericConversionCaptureRefused`); and an `auto&` parameter for a pointer whose
parameter isn't a reference (`#!case LambdaGenericConversionReferenceRefused`).

### Default arguments

<!-- tests LambdaDefaultArguments LambdaInDefaultArgument LambdaDefaultArgumentCaptureRefused
LambdaDefaultArgumentDefaultCaptureRefused -->

A lambda's parameters may have default arguments, which are its `operator()`'s
([expr.prim.lambda] p5, [dcl.fct.default]): each is worked out at each call that leaves it out,
`Next()` once per call (`#!case LambdaDefaultArguments`).  A generic lambda's parameters that
aren't `auto` may have them too.

A lambda in a default argument captures nothing, neither by name nor by a default capture
([expr.prim.lambda] p14): `[a]` and `[=]` there are refused
(`#!case LambdaDefaultArgumentCaptureRefused`, `#!case LambdaDefaultArgumentDefaultCaptureRefused`).
A lambda that captures nothing may be one, and a lambda inside it may capture that lambda's own
locals (`#!case LambdaInDefaultArgument`).

### Closure's members

<!-- tests LambdaCopyAndDestroy LambdaCopiedAndStored LambdaNotDefaultConstructibleRefused
LambdaNotAssignableRefused LambdaAsTemplateArgument LambdaCombined ExprLambdaMoveOnlyCaptureMoved
ExprLambdaMoveOnlyCaptureCopyRefused -->

A closure has a copy constructor and a move constructor, each copying or moving the captured copies
member by member.  It has a destructor that destroys them.  It has no default constructor, and its
copy assignment is deleted ([expr.prim.lambda] p20, p21).

So a closure is copied, `auto g = f`, and the copy has its own captured copies, made by their copy
constructors.  Both are destroyed at the end of their scope with the objects they hold
(`#!case LambdaCopyAndDestroy`, `#!case LambdaCopiedAndStored`).  A closure that holds an object
that can only be moved can be moved, `static_cast<decltype(f)&&>(f)`, which moves the object
(`#!case ExprLambdaMoveOnlyCaptureMoved`), but not copied
(`#!case ExprLambdaMoveOnlyCaptureCopyRefused`).  `decltype(f) g;` and `g = f;` are refused
(`#!case LambdaNotDefaultConstructibleRefused`, `#!case LambdaNotAssignableRefused`).

A closure is passed to a template by value or by a forwarding reference like any object, and its
`operator()` called there (`#!case LambdaAsTemplateArgument`).  The rules above work together:
`#!case LambdaCombined` has a nested lambda capturing `this` and a parameter, a closure passed to a
template, one made in a template, a copied closure of an object, and a generic lambda with an
`auto&` parameter.

## Subscripts

<!-- tests SubscriptForms SubscriptEnumIndex SubscriptNotPointerRefused SubscriptFloatIndexRefused
SubscriptVoidPointerRefused SubscriptBracedOperator SubscriptBracedBuiltInRefused
SubscriptOperatorReturnsObject ExprSubscriptByValueIsPrvalue SubscriptXvalueArrayAssignedRefused
SubscriptXvalueArrayRowAssignedRefused SubscriptXvalueArrayBoundRefused
SubscriptXvalueArrayAddressRefused SubscriptXvalueArrayOverload SubscriptTemporaryArray
SubscriptXvaluePointer -->

`a[i]` is `*((a) + (i))`: one operand is a pointer to a complete object type, or an array, which
becomes a pointer to its first element, and the other an unscoped enumeration or an integer
([expr.sub] p1).  So `2[a]` is `a[2]`, `p[-1]` is the element before `p`, `1[m][2]` subscripts a
two dimensional array, and `"abc"[1]` is `'b'`.  The result is an lvalue of the element's type:
`a[0]` is `int&`, `m[0]` is `int (&)[3]`, and `"ab"[0]` is `const char&` (`#!case SubscriptForms`).
An element of an array that is an xvalue, a temporary's or an `S&&`'s member, is an xvalue:

- It is read, and bound to a `const int&`, as any value is (`#!case SubscriptTemporaryArray`), and
  chooses `f(int&&)` (`#!case SubscriptXvalueArrayOverload`).
- It isn't assigned (`#!case SubscriptXvalueArrayAssignedRefused`,
  `#!case SubscriptXvalueArrayRowAssignedRefused`), bound to an `int&`
  (`#!case SubscriptXvalueArrayBoundRefused`) or pointed to
  (`#!case SubscriptXvalueArrayAddressRefused`).
- An element by a pointer is an lvalue, whatever the pointer is (`#!case SubscriptXvaluePointer`).

The index may be any integer type, signed or not, or `bool`, or an unscoped enumeration; a scoped
enumeration must be cast to one (`#!case SubscriptEnumIndex`).  The index is widened to an address
as its type's value: an `unsigned int` index of 65535 is 65535 elements on, and a `short` -1 one
back, on both processors.

Refused: two integers (`#!case SubscriptNotPointerRefused`), a floating index
(`#!case SubscriptFloatIndexRefused`), and a `void*` (`#!case SubscriptVoidPointerRefused`).  A
braced list as the index is refused for the built-in subscript
(`#!case SubscriptBracedBuiltInRefused`), and taken by a class's `operator[]`, which it initialises
the parameter of: `s[{1, 2}]` ([expr.sub] p2, `#!case SubscriptBracedOperator`).

`x[i]` of a class is a call of its `operator[]` ([over.sub]), so its result is what the function
returns.  An object returned by value is a prvalue, which binds an rvalue reference: `f(b[3])`
chooses `f(R&&)` over `f(R&)` (`#!case ExprSubscriptByValueIsPrvalue`), and such an object, a proxy
for a bit or a cell, can be assigned to and have its members called
(`#!case SubscriptOperatorReturnsObject`).

## Function calls

How a call is made on each processor, where its arguments and result go, and what it keeps, is on
[Calling Conventions](calling.md).

### How a function is named

<!-- tests CallForms CallNotAFunctionRefused CallOperatorFunctionByName
CallStaticFunctionPointerMember CallStaticFunctionPointerDerived CallStaticFunctionReferenceMember
CallStaticFunctionPointerInstance CallStaticFunctionPointerArray CallObjectStaticMember
CallObjectMember CallObjectMemberForms CallObjectMemberReference CallObjectMemberSurrogate
CallObjectMemberTemplate CallObjectMemberAnonymousUnion CallScalarMemberRefused
CallScalarStaticMemberRefused CallObjectMemberNoOperatorRefused -->

A call is a postfix expression followed by the arguments in parentheses ([expr.call] p1).  The
expression before them is a function's name, an lvalue of function type, or a pointer to a
function; a member function named after an object and `.` or `->`, or a pointer to a member
function after `.*` or `->*`; or an object of a class with an `operator()`.  So `f(1, 2)`, `p(1, 2)`
and `(*p)(2, 2)` with a pointer, `rf(3, 3)` with a reference, `GetF()(4, 4)` of a function that
returns a pointer, `(s.*pm)()` and `(ps->*pm)()`, `S::Stat(1)` and `s.Stat(2)` of a static member,
and `s(1)` of an object are all calls.  A function's name becomes a pointer as often as wanted:
`(&f)(1, 1)`, `(***f)(1, 1)` and `(true ? f : f)(2, 1)` call `f` (`#!case CallForms`).  Calling what
is none of these, `i(2)` of an `int`, is refused (`#!case CallNotAFunctionRefused`).

What is called may be a data member, `a.m(1)`, `p->m(1)`, `A::m(1)` or `m(1)` in the class
([`CCPPBinder::ResolveMember`]):

- A static pointer to a function (`#!case CallStaticFunctionPointerMember`), a base's
  (`#!case CallStaticFunctionPointerDerived`), a template instance's
  (`#!case CallStaticFunctionPointerInstance`), an element of an array of them
  (`#!case CallStaticFunctionPointerArray`), or a static reference to one
  (`#!case CallStaticFunctionReferenceMember`).
- An object, whose `operator()` is called (`#!case CallObjectMember`), a static one
  (`#!case CallObjectStaticMember`), an unnamed union's (`#!case CallObjectMemberAnonymousUnion`) or
  one of a template parameter's type (`#!case CallObjectMemberTemplate`).  The overload is chosen as
  for any object, `const` where the object it is in is (`#!case CallObjectMemberForms`).  A
  reference's `operator()` may be virtual (`#!case CallObjectMemberReference`), and an object that
  converts to a pointer to a function is called through that (`#!case CallObjectMemberSurrogate`).
- A member that is neither is refused (`#!case CallScalarMemberRefused`,
  `#!case CallScalarStaticMemberRefused`, `#!case CallObjectMemberNoOperatorRefused`).

An operator function is called by its name as any function is: `operator+(a, b)`,
`operator==(a, a)`, `a.operator-()`, `a.operator[](2)`, the global `operator new(8)` and
`operator delete(p)`, and a template's instance `operator*(a, 5L)` with its arguments deduced
(`#!case CallOperatorFunctionByName`).  A qualified name, `N::operator+(a, b)`, is the namespace's
only (`#!case OverOperatorNameQualified`,
[Overloaded operators](overloading.md#overloaded-operators)).

### Arguments and parameters

<!-- tests CallArgumentInitialisation CallArgumentCountRefused CallTooManyArgumentsRefused
CallArgumentTypeRefused CallIncompleteParameterRefused CallEvaluatedOnce -->

Each parameter is initialised from its argument as a variable is by `T param = argument;`
([expr.call] p4): converted to the parameter's type (`Widen(-3)`, `Narrow(300)` is 44,
`ToDouble(3)`), a reference bound to the argument (`ByRef(s)` changes `s`), a `const` reference
bound to a temporary where the argument is of another type (`ByConstRef(5)`), and an object copied
by its copy constructor or made by a converting constructor (`ByValue(9)` makes the parameter from
9, with no copy).  A derived object passed as its base is sliced
(`#!case CallArgumentInitialisation`).  The copy is destroyed as the called function returns, or for
some classes when the call's full expression ends, where C++14 always destroys it as the function
returns ([expr.call] p4).  [Calling Conventions](calling.md#objects-passed-by-value) says which is
done for each kind of class.

A parameter not given an argument takes its default argument, worked out at the call, in the
caller, with the names it uses bound where the function was declared.  Too few arguments for the
parameters without defaults are refused, and so are too many for a function that isn't variadic
(`#!case CallArgumentCountRefused`, `#!case CallTooManyArgumentsRefused`).  So is an argument the
parameter can't be initialised from, an `int` for a `struct` with no constructor
(`#!case CallArgumentTypeRefused`), and a call of a function with a parameter of a class that isn't
complete where the call is (`#!case CallIncompleteParameterRefused`).

Every argument is worked out, with its side effects, before the function is entered
([expr.call] p8, `#!case CallEvaluatedOnce`).  The order among them is the last first
([Order of evaluation](#order-of-evaluation)).  Which function an overloaded name calls is on
[Overloading](overloading.md).

### Member functions

<!-- tests CallThisAdjusted CallConstObjectNonConstMemberRefused CallVirtualAndQualified
CallVirtualThroughReference CallVirtualOperatorThroughReference -->

A member function is called on an object, which `this` points to in the call ([expr.call] p4).
A base class's member function called on a derived object is given the base subobject: `this` is
adjusted to where the base is, so `d.ThisB()` is `static_cast<B*>(&d)`, not `&d`, for a second
base `B` (`#!case CallThisAdjusted`).  A non-`const` member function can't be called on a `const`
object (`#!case CallConstObjectNonConstMemberRefused`).

A call of a virtual function named without qualification, through a pointer, a reference or
`this`, calls the final overrider of the object's dynamic type ([expr.call] p1).  So `f()` calls
the most derived class's through a reference to a base, a `const` reference, an rvalue reference,
a reference member and a reference made from a pointer (`#!case CallVirtualThroughReference`).  A
virtual operator called through a reference is as virtual: `rb + 10`, `-rb` and `rb[5]`
(`#!case CallVirtualOperatorThroughReference`).

A qualified name, `pb->B::f()` or `B::f()` in a derived class's member function, calls that
class's function and isn't virtual.  An object, as opposed to a pointer or reference, is its own
class however it was made: `B b = e; b.f()` and `static_cast<B>(e).f()` call `B::f`
(`#!case CallVirtualAndQualified`).  How a virtual call finds its function is on
[Objects at Run Time](objects.md#virtual-calls).

### Results

<!-- tests CallResultCategories CallAssignToValueRefused CallAddressOfValueRefused
CallIncompleteReturnInDecltype CallIncompleteReturnDecltypeForms CallIncompleteReturnRefused -->

A call's type is its function's return type, and its category follows the return type
([expr.call] p10): a call of a function returning `T&` is an lvalue, one returning `T&&` an
xvalue, and one returning `T` a prvalue.  So `Lvalue() = 5`, `Lvalue()++` and `&Lvalue()` reach the
object returned, and `int&& rr = Xvalue()` binds the object (`#!case CallResultCategories`), while
`f() = 2` and `&f()` of a function returning `int` are refused (`#!case CallAssignToValueRefused`,
`#!case CallAddressOfValueRefused`).  A call returning a class by value can still have its members
read, `ObjectValue().v`.

A call's return type must be complete where it is called, unless the call is the operand of
`decltype`, in parentheses or not, or the right of a comma that is: `decltype(Make())`,
`decltype((Make()))` and `decltype(0, Make())` are the incomplete `I`, and `Holder<I>` isn't
instantiated for `decltype(MakeHolder())` ([expr.call] p11, [dcl.type.simple] p5,
`#!case CallIncompleteReturnInDecltype`, `#!case CallIncompleteReturnDecltypeForms`).  `Make();`
as a statement is refused (`#!case CallIncompleteReturnRefused`).

### Variadic calls

<!-- tests CallVariadicPromotions CallVariadicUnsignedShort -->

An argument with no parameter, past a variadic function's named ones, is promoted
([expr.call] p7): `char`, `short` and `bool` become `int`, an unscoped enumeration its promoted
type, `float` becomes `double`, `std::nullptr_t` becomes `void*`, and an array or a function a
pointer.  So [`va_arg`] must be given the promoted type (`#!case CallVariadicPromotions`).  An
`unsigned short` becomes `unsigned int` on the W65C816, where `int` can't hold 65535, and `int` on
the 65C64; an `unsigned char` becomes `int` on both (`#!case CallVariadicUnsignedShort`).

C++14 leaves it to the implementation whether a class object with a non-trivial copy constructor,
move constructor or destructor can be passed so: the compiler refuses every object as a variadic
argument.  How the arguments lie on the stack, and the refusals, are on
[Calling Conventions](calling.md#variadic-functions).

## Functional notation

<!-- tests FunctionalCastForms FunctionalCastFloating FunctionalCastVoid
FunctionalCastNarrowingRefused FunctionalCastNarrowingCharRefused FunctionalCastTwoWordTypeRefused
FunctionalCastNoConversionRefused ExprBracedPointer ExprBracedPointerOtherTypeRefused
ExprBracedPointerOtherFunctionRefused -->

A type's name followed by an expression in parentheses or a list in braces makes a value of the
type ([expr.type.conv]):

- `T(x)`, one expression, is the cast `(T)x` ([expr.type.conv] p1): `int(3.7)` is 3, `Byte(i)` of
  300 is 44, `IntPtr(&i)` is the pointer, `C(7)` calls an `explicit` constructor, and
  `double(i) / 2` divides as `double` (`#!case FunctionalCastForms`,
  `#!case FunctionalCastFloating`).  Being a cast, it is as strong as one: a `static_cast`, then a
  `reinterpret_cast`, as the cast notation tries them
  ([Casts, typeid, new and delete](casts-and-memory.md)).  Where no cast converts, as between two
  unrelated classes, it is refused (`#!case FunctionalCastNoConversionRefused`).
- `T(x, y)`, more than one, calls a constructor of the class `T`: `C(1, 2)`.
- `T()` is a value-initialised prvalue ([expr.type.conv] p2): `int()`, `double()`, `bool()`,
  `char()` and `IntPtr()` are zero, `S()` of an aggregate zeroes its members, and `C()` calls the
  default constructor.  `void()` is a prvalue of type `void`, and a template's `T()` works for
  `void` too: `return void();` and `return T();` with `T` `void` (`#!case FunctionalCastVoid`).
- `T{...}` is a prvalue list-initialised from the list ([expr.type.conv] p3): `int{}` is 0,
  `int{5}` 5, `S{1, 2}` an aggregate, `C{3, 4}` a constructor's.  A narrowing conversion is
  refused, as it is in every list: `int{3.5}` and `char{300}`, but `Byte{200}` is taken, a constant
  that fits (`#!case FunctionalCastNarrowingRefused`, `#!case FunctionalCastNarrowingCharRefused`).
  A list isn't a cast, so a pointer's `P{&i}` takes what a `P` is initialised from
  (`#!case ExprBracedPointer`) and neither a pointer to another type
  (`#!case ExprBracedPointerOtherTypeRefused`) nor another type's function
  (`#!case ExprBracedPointerOtherFunctionRefused`), which `P(q)` converts.

Each is a prvalue of type `T`.  The type is one word: a name, a typedef, a template's parameter or
instance, or a single keyword (`int`, `char`, `bool`).  `unsigned int(3)` is refused
(`#!case FunctionalCastTwoWordTypeRefused`); a build with the `MultiWordCasts` option takes it
([Extensions](extensions.md)).  `unsigned(3)` is one word.  A constructor's arguments, in
parentheses are worked out the last first, and in braces the first first
([Order of evaluation](#order-of-evaluation)).

## Pseudo destructor calls

<!-- tests PseudoDestructor PseudoDestructorWrongTypeRefused PseudoDestructorNotCalledRefused -->

A destructor's name after `.` or `->` of a scalar, `i.~I()` and `p->~I()` with `typedef int I`,
calls nothing and does nothing ([expr.pseudo]).  The name is a typedef or a template's parameter,
since `~int` isn't a name; it may be qualified, `pi->I::~I()`.  This is what lets a template
destroy any type: `p->~T()`, `t.~T()` and `p->T::~T()` call a class's destructor and do nothing for
an `int`, a pointer, a `double` or an enumeration (`#!case PseudoDestructor`).  The value stays: an
`int` "destroyed" so still holds its value.  The result is a `void` prvalue.

The type named must be the object's type: `i.~L()` with `L` a `long` is refused
(`#!case PseudoDestructorWrongTypeRefused`).  The destructor's name must be called: `i.~I;` is
refused (`#!case PseudoDestructorNotCalledRefused`).

## Member access

<!-- tests MemberAccessForms MemberAccessObjectEvaluated MemberAccessCategories
MemberAccessConstWriteRefused MemberAccessConstPointerWriteRefused MemberAccessDotOnPointerRefused
MemberAccessArrowOnObjectRefused MemberAccessIncompleteRefused MemberAccessNoSuchMemberRefused
MemberAccessNestedTypeRefused ExprMemberVariableTemplate ExprStaticMemberFunctionValue* -->

`x.m` names a member of the object `x`, and `p->m` is `(*p).m` for a pointer `p` ([expr.ref] p2).
The member may be a data member, a member function to be called, a static member, an enumerator,
or a member variable template's instance: `s.in.x`, `p->Inner()->x`, `*p->a`, `s.s`, `p->E`,
`s.Stat()` (`#!case MemberAccessForms`), and `s.size<char>`, where `<` after a member template's
name begins its arguments (`#!case ExprMemberVariableTemplate`).  The object before `.` or `->` is
always worked out, even for a static member or an enumerator: `Next()->s` and `Global().E` call
the function ([expr.ref] p1, `#!case MemberAccessObjectEvaluated`).

A static member function named so is the function, called or not ([expr.ref] p4): `auto p = s.k;`,
`int (*p)(int) = &s.k;`, `this->k` returned, `decltype(s.k)` and an argument `Go(s.k)`
(`#!case ExprStaticMemberFunctionValue`), the object worked out first
(`#!case ExprStaticMemberFunctionValueObject`).  Of an overloaded one, or a template, it is the one
whose type is wanted (`#!case ExprStaticMemberFunctionValueOverload`), and refused where nothing says
which (`#!case ExprStaticMemberFunctionValueOverloadRefused`), as is a private one
(`#!case ExprStaticMemberFunctionValuePrivateRefused`).

The result's type and category ([expr.ref] p4):

| Member | `x.m` of an lvalue `x` | `x.m` of a prvalue or xvalue `x` |
|---|---|---|
| A data member of type `T` | an lvalue `T`, qualified as `x` is | an xvalue: `Make().m`, `int&&` |
| A `mutable` member | an lvalue `T`, not `const` | an xvalue |
| A reference member `T&` | an lvalue `T`: the object referred to | the same |
| A static data member | an lvalue: the member | the same |
| A static member function | an lvalue: the function | the same |
| An enumerator | a prvalue | the same |

So `cs.m` of a `const S cs` is `const int`, `pv->m` through a `volatile S*` is `volatile int`,
`cs.mut` and `cs.ref` can be written, and `cs.a` is `const int (&)[2]`.  `decltype(s.m)` without
the parentheses is the member's declared type: `int` for `cs.m`, `int&` for `s.ref`, `const int`
for `cs.c` (`#!case MemberAccessCategories`).  A `const` object's member, or one reached through a
pointer to `const`, can't be written (`#!case MemberAccessConstWriteRefused`,
`#!case MemberAccessConstPointerWriteRefused`).

Refused ([expr.ref] p2, p4): `.` on a pointer (`#!case MemberAccessDotOnPointerRefused`), `->` on
an object that isn't a pointer and has no `operator->` (`#!case MemberAccessArrowOnObjectRefused`),
a class that isn't complete (`#!case MemberAccessIncompleteRefused`), a name that isn't a member
(`#!case MemberAccessNoSuchMemberRefused`), and a member type, `s.T`, which isn't a value
(`#!case MemberAccessNestedTypeRefused`).  How a name after `.` and `->` is looked up is on
[Basic Concepts](basic.md).

### Members of bases

<!-- tests MemberAccessQualifiedBases MemberAccessRepeatedBase MemberAccessAmbiguousBaseRefused
MemberAccessAmbiguousBaseOnThisRefused MemberCallAmbiguousBaseRefused
MemberCallAmbiguousBaseOnThisRefused -->

A member found in a base class is the member of the object's base subobject.

A name may be found in two subobjects, as a non-static member of a base the class has twice through
two paths.  Then the access is ambiguous and refused ([expr.ref] p5): `d.a`, `d.f()`, and `a` and
`f()` inside `D`'s member function (`#!case MemberAccessAmbiguousBaseRefused`,
`#!case MemberAccessAmbiguousBaseOnThisRefused`, `#!case MemberCallAmbiguousBaseRefused`,
`#!case MemberCallAmbiguousBaseOnThisRefused`).  Qualifying the name by the path picks the
subobject: `d.B::a` and `d.C::a` are two members, and `p->C::f()` calls `f` on the `C` path's `A`
(`#!case MemberAccessQualifiedBases`).

A member of a virtual base is one member however many paths reach it, and a static member is never
ambiguous: `e.a` through two virtual bases and `d.s()` through two non-virtual ones are taken
(`#!case MemberAccessRepeatedBase`).  How the name is looked up in the bases is on
[Derived Classes](derived.md).

## Increment and decrement

<!-- tests PostIncrementForms PostIncrementBool PostIncrementPointerSizes PostDecrementBoolRefused
PostIncrementAssignedRefused PostIncrementConstRefused PostIncrementRvalueRefused
PostIncrementEnumRefused PostIncrementVoidPointerRefused PostIncrementXvalueRefused -->

`x++` gives `x`'s value and then adds 1 to `x`; `x--` subtracts 1 ([expr.post.incr] p1, p2).  The
operand is a modifiable lvalue of an arithmetic type or a pointer to a complete object type, and
the result is a prvalue of its type, without `const` or `volatile`: `uc++` is an `unsigned char`,
not promoted (`#!case PostIncrementForms`).  The new value is the operand's type's: an `unsigned
char` 255 becomes 0, a `long long` crosses 2<sup>32</sup>, a `double` steps by 1.0, and a bit-field
wraps in its width (an `unsigned : 3` of 7 becomes 0, an `int : 4` of -8 decremented becomes 7).  A
pointer moves by the size of what it points to: 7 bytes for a `struct` of `char[7]`, 4 for a
`long`, and a row for a pointer to an array (`#!case PostIncrementPointerSizes`).

`b++` of a `bool` makes it `true` whatever it was, and gives its old value; C++14 deprecates it, and
the compiler takes it with no warning, on purpose, where g++ warns that it is deprecated
(`#!case PostIncrementBool`).  `b--` is refused
(`#!case PostDecrementBoolRefused`).

Refused: assigning to the result, `i++ = 5` (`#!case PostIncrementAssignedRefused`); a `const`
operand (`#!case PostIncrementConstRefused`); a prvalue, `(i + 1)++`
(`#!case PostIncrementRvalueRefused`), or an xvalue, `F()--` of an `int&& F()`
(`#!case PostIncrementXvalueRefused`); an enumeration, which has no value past its own
(`#!case PostIncrementEnumRefused`); and a `void*` (`#!case PostIncrementVoidPointerRefused`).  A
class's `x++` is a call of its `operator++(int)` ([Overloading](overloading.md)).  The prefix forms
are on [Operators](operators.md).

## Left to the implementation

What C++14 leaves to the implementation in this part of clause 5, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [expr] p4 | A result not defined or not in range (undefined) | [It wraps](#undefined-behaviour) |
| [expr] p12 | Floating values kept with more precision than their type | Never |
| [intro.execution] p15, [expr.call] p8 | The order operands are worked out in | [Above](#order-of-evaluation) |
| [expr.call] p7 | A class with a non-trivial copy, move or destructor passed to `...` | Refused, as every object is ([Calling Conventions](calling.md#variadic-functions)) |
| [expr.prim.lambda] p3 | The closure's size, alignment, and properties | [Closures](objects.md#closures) |
| [expr.prim.lambda] p16 | Whether a capture by reference is a member of the closure | Yes, 4 bytes ([Closures](objects.md#closures)) |
| [expr.prim.lambda] p3, p15 | The order of the closure's members | The order captured ([Closures](objects.md#closures)) |
| [conv.integral] p3 | A signed type or bit-field given a value it can't hold, by `x++` | The low bits |

The closure's size and alignment, and whether it is trivially copyable, standard-layout or a POD
class, follow from its members' layout ([Objects at Run Time](objects.md#closures)).  It is never a
literal type.

## Where the compiler differs

The compiler differs from C++14 in this part of the clause in these places, each said in its
section:

- It accepts what C++14 refuses: a default capture, `[&]` or `[=]`, on a lambda at namespace scope
  ([Captures](#captures)), and `[this]` on one in a data member's initialiser ([this](#this)).
- It refuses what C++14 takes: a `constexpr` local of a floating type read in a lambda that doesn't
  capture it ([Constants a lambda needn't capture](#constants-a-lambda-neednt-capture)); and
  `decltype(&k)` of a static member function in a member function's trailing return type (tried).
- A parameter of some classes is destroyed when the call's full expression ends, not as the function
  returns ([Calling Conventions](calling.md#objects-passed-by-value)).
- It gives another result: `d.k` where `D` declares a static `k` and its base a field `k` is the
  base's field (tried).

## Not supported

- A lambda with C's `...` among its parameters.
- Template arguments given to a generic lambda's `operator()` by name
  ([Lambda expressions](#lambda-expressions)).
