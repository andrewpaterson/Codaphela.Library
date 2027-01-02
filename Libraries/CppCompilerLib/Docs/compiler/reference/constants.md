# Constant Expressions

The fourth part of clause 5 of C++14 as the compiler takes it, constant expressions
([expr.const]): what a core constant expression is, and what keeps an expression from being one;
what integral and converted constant expressions are; where the language needs a constant; how
`constexpr` functions and constructors are run while the program is compiled; how the compiler
works a constant out, and its limits; and what value a constant has on each processor.  Each rule is
said in the page's own words with its N4140 section, and beside it the cases that show it.

The `constexpr` specifier itself (what a `constexpr` variable, function or constructor must be
when it is declared) is on [Declarations](declarations.md); the literal types are on
[Basic Concepts](basic.md#literal-types); the operators a constant is made of are on
[Expressions](expressions.md) and [Operators](operators.md).  What happens to a global whose
initialiser is a constant is on [Start-up and Exit](startup.md#initialising-globals).

A constant is worked out for the processor the program is built for, with that processor's types:
`int` is 16 bits on the W65C816 and 32 on the 65C64 ([Data Layout](data.md#fundamental-types)),
so an integer constant can have another value, or be no constant at all, on the other processor
([Constants on each processor](#constants-on-each-processor)).  What C++14 leaves to the
implementation is gathered at the end in [Left to the implementation](#left-to-the-implementation),
and where the compiler differs from C++14 in
[Where the compiler differs](#where-the-compiler-differs).

## Core constant expressions

<!-- tests ConstantOnlyEvaluatedMatters ConstantUnevaluatedBranchTakenRefused -->

Some places in a program need an expression whose value is known while the program is compiled: a
*constant expression* ([expr.const] p1).  The rules start from the *core constant expression*: an
expression is one unless working it out, as the program would, does one of the things listed
in the sections below ([expr.const] p2).  What matters is only what is worked out:

- The operand that `?:` doesn't choose, the right of `&&` after a false left and the right of
  `||` after a true left aren't worked out, so they may call a function that isn't `constexpr`.
  `true ? 1 : NotConstant()` and `false && NotConstant()` are constants.
- A `constexpr` function is a constant for the arguments whose path through it is one: `Pick(3)`
  with `Pick(v)` returning `v > 0 ? v * 2 : NotConstant()` is 6, and a `Divide(a, b)` that tests
  `b == 0` before it divides is a constant for `b` of 0 (`#!case ConstantOnlyEvaluatedMatters`).
  The same `Pick(0)` takes the other branch and is refused
  (`#!case ConstantUnevaluatedBranchTakenRefused`).
- The operand of `sizeof` isn't worked out, so `sizeof(NotConstant())` and `sizeof(gVariable)` are
  constants.

A `constexpr` function called where no constant is needed is an ordinary call made when the
program runs: `Pick(0)` and `Guarded(-1)`, which reads a global, give 7 and the global's value then
(`#!case ConstantOnlyEvaluatedMatters`).

### Reading a variable

<!-- tests ConstantConstVariables ConstantRunTimeConstRefused ConstantNonConstVariableRefused
ConstantConstDoubleRefused ConstantVolatileRefused ConstantStaticMemberOutside
ConstantClassTemplateStaticMember ConstantObjects ConstantLocalObjects ConstexprNotConstant
ConstexprAggregate ConstexprArray ConstexprString ConstexprReferencesAndPointers
ConstantReadBeforeInitialiserRefused ConstantDefinedAfterExtern ConstantConstClassObjectRefused
ConstantStaticLocal*
TestCPPConstantMutableAndReference -->

Reading the value of an object (the lvalue to rvalue conversion) is allowed in a constant
expression only for these objects ([expr.const] p2.7):

- An object of an integer or enumeration type that is `const`, not `volatile`, and initialised with
  a constant expression before the read ([below](#const-integers)).
- An object defined `constexpr`, or a part of one that isn't `mutable`
  ([below](#constexpr-objects)).
- An object whose life began while the expression is being worked out: a `constexpr` function's
  locals and parameters ([constexpr functions](#constexpr-functions-as-they-are-run)).

A string literal is an array of `const` characters, so its characters are read: `"abc"[1]` and a
loop that counts a literal's characters are constants (`#!case ConstexprString`).

Anything else isn't read in a constant: a variable that isn't `const`
(`#!case ConstantNonConstVariableRefused`, `#!case ConstexprNotConstant`), a `const int` whose
initialiser isn't a constant (`const int n = Get();`, `#!case ConstantRunTimeConstRefused`), a
`const double`, which isn't `constexpr` (`#!case ConstantConstDoubleRefused`), and anything
`volatile`, `const` or not (`#!case ConstantVolatileRefused`).  A `const` object of a class type is
no constant either, even when its initialiser is a constant: `const P gp = { 1 };` makes `gp.a` no
enumerator's value (`#!case ConstantConstClassObjectRefused`), and an object that is constant
initialised but isn't `constexpr` isn't read (`#!case BasicConstantInitialisedIsNoConstantRefused`).

The compiler differs in two things.  A `mutable` member of a `constexpr` object is read as a
constant (`struct S { int a; mutable int m; };` with `constexpr S s = { 1, 2 };` makes
`enum { E = s.m }` 2), which C++14 refuses.  And a reference variable that isn't `constexpr` is
never read, even one bound to an object with static storage, which C++14 allows ([expr.const] p2.9):
`int& r = gi; constexpr int* p = &r;` is refused, `It reads what isn't a constant`.
`#!case TestCPPConstantMutableAndReference` shows both.

#### const integers

A `const int`, `const long`, `const unsigned char`, `const bool`, `const char` and a `const` of an
enumeration are constants (`#!case ConstantConstVariables`):

- at namespace scope, a `static` one too, and as a local;
- as a `static const` member initialised in its class or by its definition after it.  One defined
  after its class is a constant from its definition on (`#!case ConstantStaticMemberOutside`).
- as a class template's member defined after the class, `template<class T> const int W<T>::k = 3;`,
  in each instance, an explicit specialisation's own value included
  (`#!case ConstantClassTemplateStaticMember`).

A `const int` read before its initialiser is no constant:
`extern const int k; int a[k]; const int k = 3;` is refused
(`#!case ConstantReadBeforeInitialiserRefused`).  After `const int k = 3;` it is one, though
`extern` declared it first, and so is a `constexpr` variable (`#!case ConstantDefinedAfterExtern`).

#### constexpr objects

A constant of a floating point or class type, an array or a pointer is read from a `constexpr`
object:

- `gp.b`, `gl.to.b`, `gt[1][2]`, `gpp->b`, `(*gpp).a`, `gc.Sum()` and a copy of a `constexpr` object
  (`#!case ConstantObjects`);
- an aggregate's member (`#!case ConstexprAggregate`);
- an array's element, also through a pointer a `constexpr` function is given
  (`#!case ConstexprArray`);
- a value through a `constexpr` reference or pointer (`#!case ConstexprReferencesAndPointers`).

A `constexpr` local is read the same way, `p.Sum() + q.y` as an array's bound
(`#!case ConstantLocalObjects`), and so is a `static constexpr` one:

- its member (`#!case ConstantStaticLocal`), or an array's element
  (`#!case ConstantStaticLocalArray`);
- a string, a `double` or an `int` (`#!case ConstantStaticLocalKinds`);
- through a pointer in a `constexpr` function (`#!case ConstantStaticLocalCall`);
- in a local class (`#!case ConstantStaticLocalArrayOfObjects`) or a lambda
  (`#!case ConstantStaticLocalLambda`);
- in each instance of a template (`#!case ConstantStaticLocalTemplate`);
- each block's own of one name (`#!case ConstantStaticLocalSameName`).

A `static const` object of a class isn't one (`#!case ConstantStaticLocalNotConstexprRefused`).

### Calls

<!-- tests ConstantUndefinedFunctionRefused ConstantDefinedBeforeUse ConstexprCallsOrdinary
ConstantLiteralOperator ConstantLiteralOperatorNotConstexprRefused ConstantLambdaRefused
ConstantOperatorMember ConstantOperatorLogicalAndAddress ConstantOperatorNotBuiltin
ConstantOperatorNotBuiltinComparison ConstantOperatorEnum ConstantOperatorPlaces
ConstantOperatorObjects ConstantOperatorLiterals ConstantOperatorTemplates ConstantOperatorFloat
ConstantOperatorBuiltinConversion ConstantOperatorNotConstexpr ConstantOperatorNotConstexprRefused
ConstantOperatorEnumNotConstexprRefused ConstantOperatorDivideRefused
ConstantMemberFunctionStaticAssertRefused ConstantMemberFunctionStaticMemberRefused
ConstantMemberFunctionBoundRefused ConstantMemberFunctionNestedRefused ConstantMemberFunctionBodies
ConstantMemberFunctionLater ConstantMemberFunctionOtherClass ConstantMemberFunctionTemplate
ConstantMemberFunctionTemplateStaticAssert ConstantMemberFunctionTemplateNested
ConstantMemberFunctionNestedConstructorRefused ConstantMemberFunctionTemplateConstructor
ConstantCallThrough* ConstantAddressAsPointerWideNumberRefused ConstantAddressAsWideNumberRefused
TestCPPConstantMemberInSpecification TestCPPConstantBuiltinPlaces -->

The only calls allowed in a constant expression are of a `constexpr` function or of a `constexpr`
constructor of a literal class ([expr.const] p2.2).  A `constexpr` function that calls one that
isn't is no constant when that call is made:
`It calls what isn't a function whose value can be worked out [_f__Fi], in g(int)`
(`#!case ConstexprCallsOrdinary`).  The same holds of a literal operator: `3_twice` is a constant
when `operator"" _twice` is `constexpr`, in an array's bound, an enumerator, a template argument and
a `case` (`#!case ConstantLiteralOperator`), and isn't when it isn't
(`#!case ConstantLiteralOperatorNotConstexprRefused`, [lex.ext] p2).

An operator on an object or an enum's value that an operator function takes is a call of it, and a
constant when the function is `constexpr`: `int a[(s + 4)];` (`#!case ConstantOperatorMember`), `&&`
and `&` among them (`#!case ConstantOperatorLogicalAndAddress`).

- Its value is what the function gives, though the class converts to a number too
  (`#!case ConstantOperatorNotBuiltin`, `#!case ConstantOperatorNotBuiltinComparison`); and `A + B`
  of an enum is its `operator+` (`#!case ConstantOperatorEnum`), in an enumerator, a `case` and a
  template argument as well (`#!case ConstantOperatorPlaces`).
- It may return an object (`#!case ConstantOperatorObjects`) or a `double`
  (`#!case ConstantOperatorFloat`), take literals (`#!case ConstantOperatorLiterals`), and be a
  template's (`#!case ConstantOperatorTemplates`).
- One that isn't `constexpr` gives no constant, whatever the operands convert to
  (`#!case ConstantOperatorNotConstexprRefused`, `#!case ConstantOperatorEnumNotConstexprRefused`),
  but is called where the program runs (`#!case ConstantOperatorNotConstexpr`); nor does one that
  divides by 0 (`#!case ConstantOperatorDivideRefused`).
- With no operator function, the built-in operator works on what a `constexpr` conversion function
  gives (`#!case ConstantOperatorBuiltinConversion`).

A pointer to a function is a constant when it is initialised with one's name or `&` and that name,
and a call through it is a call of the function: `constexpr int (*p)(int) = g;` makes `p(3)` and
`(*p)(3)` constants, through a reference, an array's element, a field, a function's result and a
class's conversion as well (`#!case ConstantCallThroughPointer`).  A pointer to a member function is
the same, `(x.*p)(4)`, one of a base's too, and one to a data member reads it
(`#!case ConstantCallThroughMemberPointer`).  It is no constant:

- when the function isn't `constexpr` (`#!case ConstantCallThroughPointerNotConstexprRefused`,
  `#!case ConstantCallThroughMemberPointerNotConstexprRefused`);
- when the pointer isn't a constant (`#!case ConstantCallThroughPointerNotConstantRefused`) or is
  null (`#!case ConstantCallThroughNullPointerRefused`).

An address isn't a number where a constant is worked out, so a cast of one to an integer is none
(`#!case ConstantAddressAsPointerWideNumberRefused`, `#!case ConstantAddressAsWideNumberRefused`).

The `constexpr` function called must be defined before the constant is worked out ([expr.const]
p2.3).  A `constexpr` variable is worked out where it is defined, so one that calls a function
declared but defined after it is refused (`#!case ConstantUndefinedFunctionRefused`).  A function
that calls another declared before it and defined later is fine, as long as both are defined before
the call is worked out (`#!case ConstantDefinedBeforeUse`).

A lambda expression is never a constant ([expr.const] p2.6): `constexpr int a = [] { return 1; }();`
is refused (`#!case ConstantLambdaRefused`).  (C++17 allows it; C++14 doesn't.)

A builtin function is worked out as a constant only in some places.  `__builtin_popcount` and, on
the 65C64, `__builtin_clz` and `__builtin_ctz` give constants in a `constexpr` variable's
initialiser, a `static_assert` and inside a `constexpr` function, but a call written straight into
an array's bound, a `case` or a template argument is refused,
`An array size must be a positive constant` (`char a[__builtin_popcount(7u)];`,
`#!case TestCPPConstantBuiltinPlaces`).  On the W65C816 `clz` and `ctz` are never constants: they
call runtime routines ([Extensions](extensions.md#counting-bits)),
`It calls what isn't a function whose value can be worked out [R816_Clz16]`.

A function a class defines has no body until the class's closing brace ([class.mem] p2).  So calling
it is no constant ([`CCPPClasses::IsBeforeBodies`]),
`It calls a member function of a class before the end of the class's definition`:

- in the class's own `static_assert` (`#!case ConstantMemberFunctionStaticAssertRefused`);
- in a static member's initialiser (`#!case ConstantMemberFunctionStaticMemberRefused`);
- in an array member's bound (`#!case ConstantMemberFunctionBoundRefused`);
- in a nested class's enumerator (`#!case ConstantMemberFunctionNestedRefused`).

A nested class's functions wait for the outer class's brace too, its constructors among them
(`#!case ConstantMemberFunctionNestedConstructorRefused`).

These may call it: the class's functions' bodies (`#!case ConstantMemberFunctionBodies`), what comes
after the class (`#!case ConstantMemberFunctionLater`), and an exception specification in the class,
`void f() noexcept(Yes());`, which g++ and Clang refuse
(`#!case TestCPPConstantMemberInSpecification`).  Another class's functions may be called anywhere
(`#!case ConstantMemberFunctionOtherClass`).

A class template's are there when an instance is made.  So these may use them:

- a static member's initialiser (`#!case ConstantMemberFunctionTemplate`);
- a `static_assert` (`#!case ConstantMemberFunctionTemplateStaticAssert`);
- a nested class (`#!case ConstantMemberFunctionTemplateNested`) and its constructor
  (`#!case ConstantMemberFunctionTemplateConstructor`).

### Undefined behaviour

<!-- tests ConstantUnsignedWraps ConstantShiftIntoSign ConstantSignedSumOverflows
ConstantSignedProductOverflows ConstantLeastDividedByMinusOne ConstexprCallOverflows
ConstexprLoopOverflows ConstantShiftTooFarRefused ConstantNegativeShiftRefused
ConstexprDivisionByZero ConstexprOutOfBounds ConstantNullDereferenceRefused
SignedOverflowAtRunTimeCompiles ConstantNegateLeastRefused ConstantDanglingLocalRefused
ConstantFloatDivideByZeroRefused ConstantFloatToIntegerTooLargeRefused TestCPPConstantFloatTooLarge
-->

An operation whose behaviour C++14 leaves undefined is no constant ([expr.const] p2.5).  The
compiler finds these:

- A signed `+`, `-` or `*` whose value its type can't hold ([expr] p4)
  (`#!case ConstantSignedSumOverflows`, `#!case ConstantSignedProductOverflows`), and unary `-`
  of the least value (`-L` of the least `long long`, `#!case ConstantNegateLeastRefused`).
- A division or remainder by 0, and the least value divided by -1 ([expr.mul] p4)
  (`#!case ConstexprDivisionByZero`, `#!case ConstantLeastDividedByMinusOne`).
- A shift by a negative count, or by the width of the promoted left operand or more ([expr.shift]
  p1) (`#!case ConstantShiftTooFarRefused`, `#!case ConstantNegativeShiftRefused`): `3 << 30` on the
  W65C816, whose `int` is 16 bits (`#!case TestCPPConstantsOnEachProcessor`).
- A left shift of a negative value, or one whose value the unsigned type of the same width can't
  hold ([expr.shift] p2): `-1 << 1` on both processors, `3 << 15` on the W65C816.
- A read or write outside an object, an array's element past its end ([expr.add] p5,
  `#!case ConstexprOutOfBounds`), or through a null pointer
  (`#!case ConstantNullDereferenceRefused`).
- A read or write of a local of a function that has returned ([basic.life] p6): `*F()` of an `F`
  that returns the address of its local (`#!case ConstantDanglingLocalRefused`).
- A floating point division by 0 ([expr.mul] p4): `constexpr double d = 1.0 / 0.0;`
  (`#!case ConstantFloatDivideByZeroRefused`).
- A floating point value converted to an integer type that can't hold it ([conv.fpint] p1):
  `constexpr long x = (long)1e30;` (`#!case ConstantFloatToIntegerTooLargeRefused`).

An overflow found inside a `constexpr` function is found as well: `Add(M, 1)` with `M` the largest
`int` (`#!case ConstexprCallOverflows`), and a loop that multiplies by 3 forty times
(`#!case ConstexprLoopOverflows`).  The errors say what went wrong,
`Its signed arithmetic overflows, in Add(int, int)`,
`It divides by zero, or the least number by -1, in f(int)`,
`It reads or writes outside an object [_ga], in f(int)`.

What is defined isn't refused.  Unsigned arithmetic wraps: `0u - 1u` is the largest `unsigned int`
(`#!case ConstantUnsignedWraps`).  A left shift of a signed value into the sign bit is defined,
since the value fits the unsigned type: `1 << (sizeof(int) * 8 - 1)` is the least `int`
(`#!case ConstantShiftIntoSign`).  A constant that only an implicit conversion cuts short is defined
too, and is warned of ([Diagnostics](diagnostics.md#constants-that-dont-fit)).

Where no constant is needed an expression that would overflow is no error: it is worked out when the
program runs, and wraps (`#!case SignedOverflowAtRunTimeCompiles`,
[Expressions](expressions.md#undefined-behaviour)).

A floating point value too large for its type is not refused: `constexpr float f = 1e39;` and
`constexpr double d = 1e308 * 10;` are infinity (`#!case TestCPPConstantFloatTooLarge`), the value
the soft float gives when the program runs.  C++14 leaves such a result undefined ([expr] p4,
[conv.double] p1), so it is no constant there.

### Unions, lifetimes and changes

<!-- tests ConstantEmptyClassByValue ConstantEmptyClassChooses ConstantEmptyClassStaticMember
ConstantEmptyClassReturned ConstantEmptyMemberByValue ConstantUnionByValue
ConstantUninitialisedReadRefused ConstantInactiveUnionMemberRefused ConstantModifiesGlobalRefused
ConstantAssignsGlobalRefused TestCPPConstantUnionOtherMember TestCPPConstantConstCastWrite -->

Reading a member of a union that isn't its active member, the one last given a value, is no constant
([expr.const] p2.8).  The compiler finds such a read only when the bytes read were never written: it
keeps, for each byte of an object, whether it has a value ([how a constant is run](#interpreter)).
So (`#!case ConstantInactiveUnionMemberRefused`), a union of an `int` and a `long` made by its
`int`, reading the `long`, is refused on the W65C816, where the `int` is 2 bytes and the `long` 4:
`It reads a variable that has no value yet`.  It is accepted on the 65C64, where both are 4 bytes,
and gives 1.  On both processors a `short` read from a union made by its `long`, and an
`unsigned long` read from one made by its `float` (giving the `float`'s bits), are accepted
(`#!case TestCPPConstantUnionOtherMember`); C++14 refuses all of these.

An object is copied, or passed by value, with the bytes that have no value left so: those of an
empty class, which a function may take to choose an overload (`#!case ConstantEmptyClassChooses`) or
for its static members (`#!case ConstantEmptyClassStaticMember`), those of an empty member
(`#!case ConstantEmptyMemberByValue`), and those of a union past the member it was made by
(`#!case ConstantUnionByValue`).  An empty class made by another call is one too
(`#!case ConstantEmptyClassReturned`, `#!case ConstantEmptyClassByValue`).  Only a use of such a
byte is no constant, as reading a local that was given no value is
(`#!case ConstantUninitialisedReadRefused`).

An object may be changed only if its life began in the evaluation ([expr.const] p2.15).  A
`constexpr` function that increments or assigns a global is no constant
(`#!case ConstantModifiesGlobalRefused`, `#!case ConstantAssignsGlobalRefused`).  A `const` local
changed through a `const_cast` isn't caught: it is changed (`#!case TestCPPConstantConstCastWrite`),
where C++14 makes the change undefined ([dcl.type.cv] p4).

### Casts, this, new and comparisons

<!-- tests ConstantReinterpretCastRefused ConstantAddressAsNumberRefused ConstantNamedCast
ConstantThisOutsideRefused ConstantNewRefused ConstantUnrelatedPointerCompareRefused
ConstantDynamicCastRefused TestCPPConstantThrowRefused ConstantDifferentObjectsEqual
TestCPPConstantVoidPointerCast -->

- `reinterpret_cast` is no constant ([expr.const] p2.13, `#!case ConstantReinterpretCastRefused`),
  and neither is an address cast to an integer in the cast notation, which is a `reinterpret_cast`:
  where an object is isn't known until the program is linked
  (`#!case ConstantAddressAsNumberRefused`).
- `dynamic_cast` is no constant ([expr.const] p2.12); it calls the runtime
  (`#!case ConstantDynamicCastRefused`).
- `static_cast` of a constant to an integer type is a constant, as the cast notation is:
  `static_cast<int>(7.9)` is 7 and `static_cast<unsigned char>(300)` 44
  (`#!case ConstantNamedCast`).  A `static_cast` from `void*` to a pointer to an object is accepted
  (`static_cast<int*>((void*)&gi)`, `#!case TestCPPConstantVoidPointerCast`), which C++14 refuses
  ([expr.const] p2.11).
- `this` is a constant only inside a `constexpr` member function or constructor being run for the
  constant ([expr.const] p2.1).  A `constexpr` local initialised with `this` in an ordinary member
  function is refused, `It uses this, which has no value until the program runs`
  (`#!case ConstantThisOutsideRefused`).
- `new` and `delete` are no constants ([expr.const] p2.17, p2.18, `#!case ConstantNewRefused`), and
  neither is `throw` ([expr.const] p2.20): a `constexpr` function that reaches a `throw` is no
  constant, in a build with exceptions, and one whose `throw` isn't reached is
  (`#!case TestCPPConstantThrowRefused`).
- A relational comparison whose result C++14 leaves unspecified is no constant ([expr.const] p2.19,
  [expr.rel] p4): `&ga < &gb` of two globals is refused, `It compares pointers to different objects`
  (`#!case ConstantUnrelatedPointerCompareRefused`).  Pointers into one array compare by their
  places in it.  `==` and `!=` of two different objects are defined: `&ga == &gb` is false
  (`#!case ConstantDifferentObjectsEqual`).  A pointer compared with a number that isn't 0 is
  refused.

## Constant expressions

<!-- tests ConstantAddresses ConstantAddressOfLocalRefused ConstantReferenceToLocalRefused
ConstantMemberFunctionPointerData ConstexprPointerData TestCPPConstantPointerBeyondEnd -->

A *constant expression* is a core constant expression whose value may outlive it
([expr.const] p4).  It is one of these:

- a value that is no address;
- a reference to an object with static storage or to a function;
- a pointer that is null, points to an object with static storage or just past its end, or points
  to a function.

A class or array value holds only such pointers and references.  So `#!case ConstantAddresses`
makes all of these `constexpr` at namespace scope: a pointer to a global (`&gi`), to an element
(`&ga[2]`) and to a member's element (`&gs.a[1]`), a string literal's address, a pointer to a
function, a pointer to a data member and to a member function, references to a global and to a
class object, and null pointers and `nullptr_t`.  In `main` it makes a pointer to a static local
`constexpr` too.

Differences and comparisons of pointers into one array (`&ga[3] - &ga[1]`, `&ga[1] < &ga[2]`,
`&ga[1] == ga + 1`) and a pointer compared with `nullptr` are constants.  So are the characters
read through a `constexpr` pointer to a string literal.

A pointer or a reference to an automatic variable is no constant expression, even in `main`:
`constexpr int* p = &local;` and `constexpr int& r = local;` are refused
(`#!case ConstantAddressOfLocalRefused`, `#!case ConstantReferenceToLocalRefused`).

A `constexpr` pointer is written into the program's data as the address it holds, which the linker
fills in.  A `constexpr` pointer to a non-`const` object may be written through: `*gq = 4` changes
`gv`, and a `constexpr` class object may hold pointers to a string and to a global
(`#!case ConstexprPointerData`).  A pointer to a member function that nothing else names still makes
the function (`#!case ConstantMemberFunctionPointerData`).

A pointer beyond one past an array's end isn't caught until it is read: `constexpr int* p = ga + 5;`
of a 4 element array is accepted (`#!case TestCPPConstantPointerBeyondEnd`); C++14 refuses it
([expr.add] p5).

## Integral and converted constant expressions

<!-- tests ConstantConvertedFits ConstantConvertedNarrowingRefused ConstantConvertedNegativeRefused
ConstantConvertedFloatRefused ConstantEnumeratorNarrowingRefused ConstantCaseNarrowingRefused
ConstantArrayBoundFloatRefused ConstantClassConversion ExprFloatComparisonConstants -->

An *integral constant expression* is a core constant expression of an integer or unscoped
enumeration type ([expr.const] p3).  It may be made of floating point constants as long as its type
is an integer: a comparison, `&&` and `||` of floating constants, and a floating type's `T(-1)` and
`T()` compared, make template arguments and enumerators (`#!case ExprFloatComparisonConstants`), and
`(int)(gd * 2)` of a `constexpr double` is one (`#!case ConstantObjects`).

A *converted constant expression* of a type `T` is a core constant expression converted to `T`
by user-defined conversions, the lvalue to rvalue conversion, integral promotions and integral
conversions that don't narrow, and nothing else ([expr.const] p3).  The value must be one `T`
holds, and no floating point value converts.  The compiler checks this where C++14 asks for it:

- A template argument of an integer type: `Byte<300>` for `unsigned char`
  (`#!case ConstantConvertedNarrowingRefused`), `Count<-1>` for `unsigned int`
  (`#!case ConstantConvertedNegativeRefused`), `Size<1.0>` for `int`
  (`#!case ConstantConvertedFloatRefused`).
- An enumerator of an enumeration with a fixed type: `E0 = 256` in `enum E : unsigned char`
  (`#!case ConstantEnumeratorNarrowingRefused`).
- A `case`: `case -1:` in a `switch` on an `unsigned int` (`#!case ConstantCaseNarrowingRefused`).
- An array's bound, of `std::size_t`: `int a[2.0]` (`#!case ConstantArrayBoundFloatRefused`).

A value the type holds is taken: `Byte<255>`, `Byte<'a'>`, a `const int` of 200 for `unsigned char`,
`Of<signed char, -128>`, `Long<70000L>`, `Flag<(3 > 2)>`, and an `enum class F : short` from -32768
to 32767 (`#!case ConstantConvertedFits`).  The error for a value that doesn't fit is
`The constant's value isn't one of the type it is converted to`.

An object of a class may be used where an integer constant is needed when the class converts to an
integer by a `constexpr` conversion function, which is called ([expr.const] p6): a class with
`constexpr operator int()` or `constexpr operator unsigned char()` gives an array's bound, an
enumerator, a template argument, a `case` and a `static_assert`'s operand
(`#!case ConstantClassConversion`).

## Where a constant is needed

<!-- tests ConstantContexts ConstantArrayBoundNotConstantRefused ConstantCaseNotConstantRefused
ConstantEnumeratorNotConstantRefused ConstantTemplateArgumentNotConstantRefused
ConstantBitFieldWidthNotConstantRefused ConstexprVariable ConstexprCaseAndTemplateArgument
ConstexprStaticAssert ConstexprStaticAssertFalse ConstantAlignasFloatingRefused
TestCPPConstantEnumeratorsUnused -->

These need a constant ("converted" is a converted constant expression, "integral" an integral
constant expression):

| Where | What it must be | N4140 |
|---|---|---|
| An array's bound | converted, of `std::size_t`, more than 0 | [dcl.array] p1 |
| A `case` | converted, of the condition's promoted type | [stmt.switch] p2 |
| An enumerator's value | integral; converted, of the fixed type, if there is one | [dcl.enum] p5 |
| An integer template argument | converted, of the parameter's type | [temp.arg.nontype] p1 |
| A bit-field's width | integral, 0 or more | [class.bit] p1 |
| `static_assert` | a constant expression converted to `bool` | [dcl.dcl] p6 |
| `alignas` | integral | [dcl.align] p2 |
| `noexcept(...)` as a specifier | a constant expression converted to `bool` | [except.spec] p1 |
| A `constexpr` variable's initialiser | a constant expression | [dcl.constexpr] p9 |

An expression that isn't a constant is refused in each: an array's bound
(`#!case ConstantArrayBoundNotConstantRefused`), a `case` (`#!case ConstantCaseNotConstantRefused`),
an enumerator (`#!case ConstantEnumeratorNotConstantRefused`), a template argument
(`#!case ConstantTemplateArgumentNotConstantRefused`), a bit-field's width
(`#!case ConstantBitFieldWidthNotConstantRefused`), a `constexpr` variable
(`#!case ConstexprNotConstant`), and `alignas(2.0)` (`#!case ConstantAlignasFloatingRefused`).

`#!case ConstantContexts` uses each place: array bounds (of more than one dimension too),
enumerators, bit-field widths, template arguments (two instances with arguments of the same value
are the same type), `case` labels, `static_assert` and `alignas(1 << 2)`, with a `const int`, a
`constexpr` function's call, `sizeof`, an enumerator, `static const` and `static constexpr` members,
a character, a `constexpr` local and `?:` as the constants.  A `constexpr` variable is a constant at
once (`#!case ConstexprVariable`), and a `constexpr` function's call is one as a `case` and a
template argument (`#!case ConstexprCaseAndTemplateArgument`) and in a `static_assert` at namespace
scope, which is worked out where it is written (`#!case ConstexprStaticAssert`,
`#!case ConstexprStaticAssertFalse`, `The static_assert failed`).

The `noexcept` operator's value is a constant too, and its operand isn't worked out: in
`#!case ConstantContexts` `noexcept(Square(2))` is false, as the function isn't declared `noexcept`.
C++14 makes a call that is a constant expression one that can't throw ([expr.unary.noexcept] p3),
so true; the compiler gives false, as g++ and the Microsoft compiler do in their C++14 modes, and
as C++17 has it ([Operators](operators.md)).

The errors name the place: `An array size must be a positive constant`, `A case's value is a
constant`, `The template argument must be a constant`, `A bit-field's width must be a constant of
0 or more`, `The alignment must be a constant`, `A static_assert's expression is a constant`,
`A constexpr variable's initialiser must be a constant`, `An enumerator's value must be a
constant`.  When the expression is run and found not to be a constant, the reason follows after a
colon, with the `constexpr` functions it was in: `An array size must be a positive constant: It
divides by zero, or the least number by -1, in f(int)`.

An enumerator is worked out when it is first used, so the error for one that isn't a constant is
often given where it is used, `The value is not a constant [E0]`
(`#!case ConstantEnumeratorNotConstantRefused`).  An enumeration none of whose enumerators is used
isn't checked: `int g; enum { E = g };`, `enum { E = 1 / 0 };` and `enum { E = 1 << 40 };` are
accepted when nothing names `E` (`#!case TestCPPConstantEnumeratorsUnused`), where C++14 refuses
them.  An enumerator whose value calls a `constexpr` function, or overflows, is refused where it is
written.

## constexpr functions as they are run

<!-- tests ConstexprFunction ConstexprRecursion ConstexprLoop ConstexprStatements ConstexprClass
ConstexprLocalObjects ConstantEvaluationChangesLocals ConstexprRunTime ConstexprGoto
ConstexprStaticLocal ConstexprUninitialised ConstexprConstructorMissesMember
ConstexprNonLiteralParameter ConstexprVirtual -->

A `constexpr` function or constructor called for a constant is run, statement by statement, with
the arguments it is given; called with values known only at run time it is an ordinary function
(`#!case ConstexprFunction`: `sq(3)` is an array's bound and `sq(v)` a call).  C++14 relaxed what
a `constexpr` function may hold, and the compiler runs all of it:

- recursion (`#!case ConstexprRecursion`);
- local variables, loops (`for`, `while`), `if`, and `switch` with `case`s that fall through
  (`#!case ConstexprLoop`, `#!case ConstexprStatements`);
- changes to its locals and parameters ([expr.const] p2.15): compound assignments of every kind,
  `++` and `--`, a local changed through a reference or a pointer, in this function or one it calls,
  a local array filled in a loop, a local object changed by its member functions (`p.Swap()`,
  `p.Add(10).Add(1)`), and an object returned by value (`#!case ConstantEvaluationChangesLocals`);
- objects of literal classes made by `constexpr` constructors, as globals, locals, arguments and
  results, and their `constexpr` member functions (`#!case ConstexprClass`,
  `#!case ConstexprLocalObjects`).

`#!case ConstantEvaluationChangesLocals` works out `SumTo(100)`, `Fibonacci(20)` and the 111 steps
of `Collatz(27)` as template arguments, and calls the same functions at run time with the same
results.  `#!case ConstexprRunTime` calls a `constexpr` function and constructor at run time only.

What a `constexpr` function's definition may not have is checked where it is defined, whether or not
it is ever called for a constant ([Declarations](declarations.md) has the rules): `goto`
(`#!case ConstexprGoto`), a `static` or `thread_local` variable (`#!case ConstexprStaticLocal`), a
variable with no initialiser (`#!case ConstexprUninitialised`), a parameter of a type that isn't
literal (`#!case ConstexprNonLiteralParameter`), `virtual` (`#!case ConstexprVirtual`), and a
constructor that leaves a member uninitialised (`#!case ConstexprConstructorMissesMember`).  A
function that could never give a constant isn't refused (C++14 requires no diagnostic,
[dcl.constexpr] p5): `constexpr int F() { return g; }` of a global `g` that isn't `const` is
accepted, and is refused only where it is called for a constant.

## How the compiler works a constant out

A constant is worked out in one of two ways, the quick one first.

### Constant folder

[`CCPPConstantFolder`] works the value out from the syntax tree in one walk: literals,
enumerators, `sizeof` and `alignof`, the type traits, `noexcept`, `const` integers with constant
initialisers, template value parameters, casts and the arithmetic, logical and comparison
operators on integers and floating point values.  An integer is kept as its type keeps it, cut to
its width and sign or zero extended, so unsigned and narrow arithmetic wraps as the processor's
does; a signed operation that overflows, a division by 0 and a shift out of range are no value.
Most array bounds, enumerators and `case` labels are worked out here, without running anything.
An operator function's call isn't folded: the interpreter runs it
([`CCPPConstantFolder::CallsOperator`]).

### Interpreter

What the folder can't give is worked out by running it:

- a call of a `constexpr` function;
- a member or element of a `constexpr` object, and what a pointer or a reference to one holds;
- a conversion by a `constexpr` conversion function;
- a `constexpr` variable's initialiser.

The expression is written as a function in the compiler's IR for the processor the program is
built for, as the code generator would write it but not optimised.  An interpreter,
[`CIRInterpreter`], driven by [`CCPPConstants`], runs it.  The `constexpr` functions the expression
calls are written as IR when they are first called, and kept.

The interpreter does the arithmetic the processor does, at each type's width.  Its memory is made
of objects, each a global, a string literal, a call's locals or arguments, or a `constexpr`
variable's value.  An object keeps its bytes as the processor lays them out, which of them have
been written, and which hold a pointer.  A pointer is an object and an offset into it.  So it
finds, and gives as the reason a value isn't a constant:

- a read or write outside its object, through a null pointer, or of a local of a call that has
  returned;
- a read of a byte that was never written, but in a copy of its whole object
  ([`CCPP65IRFrontEnd::LoadPiece`]): `It reads a variable that has no value yet`;
- a read or write of a global that isn't constant: `It reads what isn't a constant`,
  `It writes what isn't a constant`;
- a write to a `constexpr` object, or other constant data, that isn't being made by the
  evaluation: `It writes what can't be changed`;
- a read or write of something `volatile`;
- a call of a function it has no IR for: one that isn't `constexpr`, isn't defined, or is a
  runtime routine (a `throw`, `dynamic_cast`, and on the W65C816 `__builtin_clz`);
- an address used as a number, and a relational comparison of pointers to different objects.

A value that is an address where a number is wanted is no constant: `It is an address, which is
no number until the program is linked`.

A `constexpr` variable whose initialiser the compiler can't yet write as IR is not refused: it is
made by the start-up code, as a global with a dynamic initialiser is, and is no constant to what
reads it.  This is on purpose, so that such a program still builds.  C++14 has a `constexpr`
variable's initialiser be a constant expression ([dcl.constexpr] p9): where it is one, the variable
is a constant there, and a constant expression that reads it, which C++14 takes, is refused here.

### Limits

<!-- tests TestCPPConstantLimits -->

C++14 lets an implementation limit what it works out ([expr.const] p2.4, [implimits]).  The compiler
gives up on a constant that evaluates more than 1,048,576 full-expressions, or whose `constexpr`
calls go more than 512 deep, the numbers annex B suggests.  A loop whose full-expressions do nothing
is stopped too: the interpreter runs at most 64 times as many instructions as the full-expressions
it allows.  The limits are [`CCPPCompileOptions::muiConstantSteps`] and
[`CCPPCompileOptions::muiConstantDepth`] ([Compile Options](options.md#constant-expressions)).

Where a constant is needed, the program is then refused (`#!case TestCPP65GeneratorErrors`):

- `It takes too long to work out, in L(long)`;
- `Its calls go too deep to be worked out, in D(int), called from itself 511 times`.

A recursion 512 calls deep is worked out, and 513 isn't, on both processors.  Allowed one
full-expression, the interpreter runs 63 instructions and a return, and not 64
(`#!case TestCPPConstantLimits`).

## Constant initialisation

<!-- tests ConstexprInitialisedFirst -->

A variable with static storage whose initialiser is a constant expression is initialised before any
code runs ([basic.start.init] p2): its value is written into the program's data, with no start-up
code.  So a dynamic initialiser that runs earlier reads it: `int g = read();`, defined before
`constexpr P gp(5);`, reads `gp.x` as 5 (`#!case ConstexprInitialisedFirst`).  This holds for a
variable that isn't `constexpr` too, `float gk = Twice(1.25f);` being data
(`#!case TestCPP65GeneratorFloatConstexpr`).  [Start-up and Exit](startup.md#initialising-globals)
says which globals are constant initialised and which dynamically.

## A constant's value

<!-- tests ConstantAgreesWithRunTime -->

A constant has the value the same expression has when the program runs on the same processor
([expr.const] p5 leaves this open for floating point, and the compiler gives the same).
`#!case ConstantAgreesWithRunTime` works each operation out as a constant and at run time, with
`volatile` operands, and compares them: a negative quotient truncated towards zero (`-7 / 2` is
-3, `-7 % 2` is -1, `7 % -2` is 1), `>>` of a negative value (arithmetic: `-8L >> 1` is -4), a
value cut to `unsigned char` (300 gives 44) and to `signed char` (200 gives -56), widening,
unsigned negation, 64 bit multiplies and divides, `(int)-3.99` (-3), `long long` to `double`,
`long` to `bool`, a signed and unsigned comparison, the promotions of `unsigned char`, and
`double` arithmetic.

### Constants on each processor

<!-- tests TestCPP816NestedConstants TestCPP65IRConstantTypes TestCPPConstantsOnEachProcessor -->

A constant's type is the type C++ gives the expression on the processor built for, so an
expression of `int` or `unsigned int` is worked out in 16 bits on the W65C816 and 32 on the 65C64:

| Expression | W65C816 | 65C64 |
|---|---|---|
| `sizeof(int)` | 2 | 4 |
| `0u - 1` | 65535 | 4294967295 |
| `65535u + 1` | 0 | 65536 |
| `32767 + 1` | refused: overflows | 32768 |
| `0x7FFF * 2` | refused: overflows | 65534 |
| `1 << 15` | -32768 (warned) | 32768 |
| `3 << 30` | refused: shifts too far | -1073741824 |
| `-1 < 1u` | false | false |
| `(unsigned char)255 + 1` | 256 | 256 |

(`#!case TestCPPConstantsOnEachProcessor`; `#!case TestCPP65IRConstantTypes` shows more of the
65C64's.)  So a template argument may pick another specialisation: `A<65535u + 1>` is `A<0>` on the
W65C816, and the `long long` it then names makes `((A<65535u + 1>::T)1 + 65535u) >> 8` 256 there, as
the `char` of `A<65536>` makes it 256 on the 65C64 (`#!case TestCPP816NestedConstants`):

```cpp
template<long N> struct ANested { typedef char T; };
template<> struct ANested<0> { typedef long long T; };
enum { VNested = ((ANested<65535u + 1>::T)1 + 65535u) >> 8 };
```

`#!case TestCPP65IRConstantTypes` checks the 65C64's unsigned constants as globals' initialisers,
a `static_assert` and an array's bound: `(0u - 1) / 2` is `0x7FFFFFFF`, `(0u - 1) >> 28` is 15,
`(0u - 1) % 7` is 3, `-(1LL << 62) / -2` is 2<sup>61</sup>, and `!256 + ~0u % 3` is 0.

The cases with an overflow find the largest `int` from `sizeof(int)`, so each overflows on both
processors (`#!case ConstantSignedSumOverflows`).

### Floating point

<!-- tests ConstexprFloating ConstexprFloatAgrees TestCPP65GeneratorFloatConstexpr -->

Neither processor has floating point instructions: at run time Libc65's soft float works `float`
and `double` out, IEEE single and double precision rounded to the nearest, ties to even
([Runtime Routines](runtime.md#floating-point)).  At compile time the compiler works them out with
the machine it runs on, rounding each result to its type as the soft float does, which gives the
same bits.  A `float` operation's result is rounded to `float`, and `long double` is `double`.

`#!case ConstexprFloatAgrees` compares constants with the same operations at run time, on both
processors: `1.0 / 3.0`, `0.1 + 0.2`, `1.0f / 3.0f`, `(float)(2.0 / 3.0)`, a product beyond
2<sup>53</sup>, a subnormal product of `1e-300` and `1e-10`, and `(int)(-7.9)`; all are equal.  A
floating point constant is truncated to an integer for an array's bound, also through a `constexpr`
function's result (`#!case ConstexprFloating`).

A `float` or `double` global whose initialiser is a constant is written as its bits:
`float gk = Twice(1.25f);` is `.long 1075838976` (2.5f) and `double gh = Half(5.0);` is
`.quad 4612811918334230528` (2.5), with no start-up code, and a `constexpr float` worked out from
`0.1f` equals the run time's `0.1f * 2` (`#!case TestCPP65GeneratorFloatConstexpr`).

A floating point division by 0 and a conversion to an integer that can't hold the value are
refused when they are run ([Undefined behaviour](#undefined-behaviour)).  A cast of a floating
point constant that the folder works out as an integral constant, an enumerator's value or an
array's bound, isn't checked: `enum E : long { X = (long)1e30 };` gives `X` 0 (the run time gives
`0x80000000`), `enum { S = (short)70000.0 };` 4464, and `enum { X = (int)(1.0 / 0.0) };` 0, all
accepted on both processors ([Standard Conversions](conversions.md#floating-to-integer)).  C++14
refuses them.

## Left to the implementation

| N4140 | Left open | The compiler |
|---|---|---|
| [expr.const] p2.4, [implimits] | The limits | 1,048,576 full-expressions, 512 calls ([Limits](#limits)) |
| [expr.const] p5 | Whether a floating constant equals the run time's value | Always, bit for bit |
| [dcl.constexpr] p5 | A `constexpr` function that is never a constant (no diagnostic) | Accepted |
| [conv.integral] p3 | A value converted to a signed type too narrow | Wraps (`(signed char)200` is -56) |
| [expr.shift] p3 | `>>` of a negative value | Arithmetic (`-8L >> 1` is -4) |

## Where the compiler differs

The compiler differs from C++14 in this part of the clause in these places, each said in its
section:

- It accepts what C++14 refuses: reading a union's member that isn't active whose bytes were written
  ([Unions, lifetimes and changes](#unions-lifetimes-and-changes)), so
  (`#!case ConstantInactiveUnionMemberRefused`) on the 65C64; reading a `mutable` member of a
  `constexpr` object ([Reading a variable](#reading-a-variable)); changing a `const` local through
  `const_cast`; `static_cast` from `void*`
  ([Casts, this, new and comparisons](#casts-this-new-and-comparisons)); a pointer beyond one past
  an array's end ([Constant expressions](#constant-expressions)); a floating point result too large
  for its type ([Undefined behaviour](#undefined-behaviour)); a floating point cast or division by 0
  folded as an integral constant ([Floating point](#floating-point)); an enumerator that isn't a
  constant when nothing uses its enumeration
  ([Where a constant is needed](#where-a-constant-is-needed)).
- It refuses what C++14 takes: a reference variable bound to an object with static storage, read in
  a constant ([Reading a variable](#reading-a-variable)); a builtin called straight in an array's
  bound, a `case` or a template argument, and on the W65C816 `__builtin_clz` and `__builtin_ctz`
  anywhere ([Calls](#calls)); a constant expression reading a `constexpr` variable whose initialiser
  the compiler can't yet write as IR ([Interpreter](#interpreter)).
- `noexcept` of a call that is a constant expression is false ([Where a constant is
  needed](#where-a-constant-is-needed)).
