# Overloading

C++14's clause 13: which function declarations may share a name; when two declarations are the
same function; how a call chooses among the functions of a name (the candidates of each kind of
call, the viable ones, and the ranking of the conversions that picks the best); the address of an
overloaded function; operator functions; the built-in operators as candidates; and literal
operators.  Each rule is given in this page's own words with its N4140 section; then what N4140
leaves to the implementation and the compiler's answer; where the compiler differs from C++14; and
what it doesn't support.

The conversions an argument may need, and their names (promotion, qualification conversion and the
rest), are on [Standard Conversions](conversions.md); how a call passes its arguments on
[Calling Conventions](calling.md); what an operator does once it is the built-in one on
[Operators](operators.md); how a user-defined literal is written and which literal operator form it
calls on [Lexical Conventions](lexical.md#user-defined-literals); function templates' deduction on
[Template Argument Deduction](templates-deduction.md), and their partial ordering on
[Templates](templates.md#partial-ordering); constructors and conversion functions themselves on
[Special Member Functions](special.md).

Overload resolution chooses the same function on both processors, but for one thing: `int` is 16
bits on the W65C816 and 32 on the 65C64, so an `unsigned short`, a `wchar_t`, a `char16_t`, a
`char32_t` and some enumerations promote to different types, and a call that is a promotion on one
processor is a conversion on the other ([Left to the implementation](#left-to-the-implementation)).

## Overloadable declarations

<!-- tests OverLoadReturnTypeOnlyRefused OverLoadStaticMemberRefused OverLoadStaticMemberOverloads
ClassRefQualifierMixedRefused OverLoadEquivalentDeclarations OverLoadArrayPointerRedefinitionRefused
OverLoadConstParameterRedefinitionRefused OverLoadDistinctQualifiedParameters
OverLoadDefaultArgumentAmbiguousRefused OverLoadDefaultArgumentOverloads -->

A name declared more than once in one scope with different types is *overloaded*; only functions and
function templates may be ([over] p1).  A call of an overloaded name is resolved to one of them by
the arguments' types ([over] p2, [Overload resolution](#overload-resolution)).

Some declarations can't be overloads of each other, and two of them in one scope are refused
([over.load] p1, p2):

- Functions that differ only in their return type: `int F(int)` and `long F(int)`
  (`#!case OverLoadReturnTypeOnlyRefused`).
- Member functions with the same parameters where one is `static`: `static int F(int)` and
  `int F(int)` (`#!case OverLoadStaticMemberRefused`).  The `const` or `volatile` of the others
  doesn't count.  With other parameters they overload: `static int F(int)` beside `int F(long)`, and
  `int G() const` beside `static int G(int)` (`#!case OverLoadStaticMemberOverloads`).
- Member functions with the same parameters where some have a ref-qualifier (`&` or `&&`) and some
  don't: `int F() &` beside `int F()` (`#!case ClassRefQualifierMixedRefused`).

Two parameter lists that are the same once each parameter's type is adjusted declare the same
function, not two ([over.load] p3, a note restating [dcl.fct] p5).  These are the same:

| Written | The same as |
|---|---|
| A typedef of a type | The type: `int A(Int)` and `int A(int)` |
| An array | A pointer to its element: `int B(int a[])` and `int B(int*)` |
| An array's first bound | Any other: `int G(int a[3])` and `int G(int a[5])` |
| A function type | A pointer to it: `int C(int f(int))` and `int C(int (*f)(int))` |
| `const` or `volatile` on the parameter itself | None: `int D(const int)` and `int D(int)` |
| A default argument | None: `int E(int, int)` and `int E(int, int b = 4)` |

`#!case OverLoadEquivalentDeclarations` declares each pair and calls the one function.  So defining
both of a pair defines one function twice, which is refused: `int B(int a[])` and `int B(int* a)`
(`#!case OverLoadArrayPointerRedefinitionRefused`), `int D(int)` and `int D(const int)`
(`#!case OverLoadConstParameterRedefinitionRefused`).  `const` or `volatile` under a pointer or a
reference is part of the type, so `F(int*)` and `F(const int*)` are two functions, as are `G(int&)`
and `G(const int&)`, and a `const` argument calls the `const` one
(`#!case OverLoadDistinctQualifiedParameters`).  An enumeration is a type of its own, so `G(int)`
and `G(EColour)` overload (`#!case TestCPP65GeneratorOverloadRanking`, under
[Standard conversion sequences](#standard-conversion-sequences)).

Functions told apart only by a parameter that has a default argument are overloads, and a call that
both take is ambiguous: with `int F(int)` and `int F(int, int b = 2)`, `F(1)` is refused
(`#!case OverLoadDefaultArgumentAmbiguousRefused`), while `F(1, 2)` and `int (*p)(int) = F` each
have one choice (`#!case OverLoadDefaultArgumentOverloads`).

## Declaration matching

<!-- tests OverDclDerivedHidesBaseRefused OverDclDerivedHides OverDclBlockDeclarationHidesRefused
OverDclBlockDeclaration OverDclAccessAfterChoiceRefused OverDclAccessAfterChoice
TestCPPOverloadsBasesAndConversions -->

Two declarations of a name are the same function when they are in the same scope and their
parameters are the same in the sense above ([over.dcl] p1).  A derived class's member function is
not in its base's scope, so it hides the base's functions of its name rather than overloading them.
With `B::F(int)` and `D::F(const char*)`, `d.F(1)` is refused, as the only `F` found is `D`'s
(`#!case OverDclDerivedHidesBaseRefused`).

The base's functions are reached by a qualified name, `d.B::F(1)`.  A using-declaration,
`using B::F;`, makes them overloads of the derived class's: after it, `u.F(1L)` calls `B::F(long)`
(`#!case OverDclDerivedHides`).

So what the derived class declares decides which functions a call finds:

- If it declares no function of the name, the base's are found: `F(1)` in `D` calls `B::F(int)`.
- If it declares one that doesn't take the arguments, the call is refused rather than passed to the
  base.
- If it declares one that takes them by converting, that one is called: `d.F(1000)` calls
  `D::F(char)`, though `B::F(int)` would match exactly.  With `using B::F;` it calls `B::F(int)`
  (`#!case TestCPPOverloadsBasesAndConversions`).

A function declared in a block is in that block's scope, and hides the functions of its name outside
it: in a block that declares `extern int F(const char*);`, `F(1)` is refused though an `F(int)` is
declared at namespace scope (`#!case OverDclBlockDeclarationHidesRefused`).  Outside that block the
outer functions are found again (`#!case OverDclBlockDeclaration`, [over.dcl] p2).

Overloads may have different access ([over.dcl] p3), and access is checked on the function chosen,
after it is chosen ([class.access] p4, [over.match] p3): a `private` `F(long)` makes `s.F(1L)` an
error (`#!case OverDclAccessAfterChoiceRefused`), but not `s.F(1)` or `s.F((short)1)`, which choose
`public` overloads (`#!case OverDclAccessAfterChoice`).

## Overload resolution

<!-- tests TestCPPOverloadsBest AmbiguousCall DeletedOverloadNotChosen OverDeletedChosenRefused -->

Overload resolution chooses the function a use of a name means from a set of *candidate functions*,
given the list of arguments ([over.match] p1).  Each context that resolves overloads says what its
candidates and its argument list are: a call of a named function, a call of an object, an operator
in an expression, a constructor for a direct initialisation, a conversion for a copy initialisation
of a class, a conversion function for an object that isn't a class, and a conversion function for a
reference bound directly (p2, and [Candidate functions](#candidate-functions)).  Then, the same in
every context:

1. The *viable* functions are chosen from the candidates: those that take as many arguments as are
   given, and to whose parameters each argument has an implicit conversion
   ([Viable functions](#viable-functions)).
2. The best viable function is chosen by comparing those conversions
   ([Best viable function](#best-viable-function)).

If there is exactly one best, it is the answer; otherwise the use is refused (p3).  Where the
candidates are declared makes no difference: `F(1000)` with `F(char)`, `F(int)` and `F(long long)`
calls `F(int)` in each of three orders, and `F(1, 1)` with `F(int, long long)`, `F(long long, int)`
and `F(char, char)` is ambiguous in each order (`#!case TestCPPOverloadsBest`).  `f(1)` with
`f(unsigned char)` and `f(char)` is ambiguous, both being integral conversions
(`#!case AmbiguousCall`).  A call that no candidate takes is refused, *"No function matches the
arguments"*, the message naming the arguments' types and, where the name has one function, its
parameters'.

A deleted function is a candidate as any is, and the use is refused only if it is chosen: with
`void f(char) = delete;` and `int f(long)`, `f(1L)` calls `f(long)`
(`#!case DeletedOverloadNotChosen`), while `f('a')` chooses the deleted one and is refused
([dcl.fct.def.delete] p2, `#!case OverDeletedChosenRefused`).

The compiler does all of this in [`CCPPOverloads`]: [`CCPPOverloads::FindFunction`] gathers the
candidates of a name, [`CCPPOverloads::ConversionRank`] ranks each argument's conversion, and
[`CCPPOverloads::CompareCandidates`] compares two candidates.

## Candidate functions

The candidates of each context, and its argument list ([over.match.funcs]).

### Implicit object parameter

<!-- tests OverFuncsImplicitObjectParameter OverFuncsConstObjectRefused
OverFuncsRvalueOnLvalueQualifiedRefused ClassRvalueOnLvalueRefused ConstMemberOverload
TestCPPOverloadsCalledObject PrimThisQualifierAmbiguousRefused -->

A member function is compared with other candidates as if it had an extra first parameter, the
*implicit object parameter*, and the call an extra first argument, the object it is called on
([over.match.funcs] p2, p3).  For a non-static member function of a class `X` the parameter is
([over.match.funcs] p4):

- `cv X&`, without a ref-qualifier or with `&`, `cv` being the function's `const` and `volatile`;
- `cv X&&` with `&&`.

So:

- A `const` object takes only `const` member functions.  An object that isn't `const` prefers the
  one that isn't, as an argument would bind `X&` better than `const X&`.
- An rvalue object binds a member function without a ref-qualifier though its parameter is `X&`
  ([over.match.funcs] p5), but not one declared `&`.  Of `F() &` and `F() &&`, an lvalue calls the
  first and an rvalue the second.
- A static member function's implicit object parameter matches any object, neither better nor worse
  than another function's ([over.match.funcs] p4, [over.match.best] p1).

`#!case OverFuncsImplicitObjectParameter` shows each:

- `s.F()` and `S().F()` call the `&` and the `&&` one;
- `s.G()` and `cs.G()` call the plain and the `const` one;
- `S().H()` calls a `const` function on an rvalue;
- `s.K(1)` calls a static `K(int)` over a non-static `K(long)`;
- `S().G()` calls the function that isn't `const` on an rvalue.

`s.f()` and `c.f()` of a `const` object call different overloads (`#!case ConstMemberOverload`).  So
do a `const` reference, a pointer to `const`, an `operator[]` overloaded on `const`, and a call
inside a `const` member function, which is on a `const` `*this`
(`#!case TestCPPOverloadsCalledObject`).

These are refused: a `const` object's call of a member function that isn't `const`
(`#!case OverFuncsConstObjectRefused`) (the message says the object is `const`
`#!case TestCPPOverloadsCalledObject`); an rvalue's call of a `&` member function
(`#!case OverFuncsRvalueOnLvalueQualifiedRefused`); an lvalue's call of a `&&` one
(`#!case ClassRvalueOnLvalueRefused`).  The object is an argument like the others, so `s.G(1)` with
`G(long long)` and `G(int) const` is ambiguous: the object binds better to the first, the argument
converts better for the second (`#!case TestCPPOverloadsCalledObject`).  And `const` and `volatile`
are neither better than the other: `s.f()` with `f() const` and `f() volatile` is ambiguous
([over.ics.rank] p3, `#!case PrimThisQualifierAmbiguousRefused`).

### Calls of named functions

<!-- tests OverFuncsStaticContext OverFuncsStaticContextRefused TestCPPOverloadsAddressOfCall -->

A call `f(args)`, `obj.f(args)` or `p->f(args)` has as candidates the functions its name's lookup
finds ([over.call.func] p1 to p3):

- For `obj.f(args)` and `p->f(args)`, the members of the object's class.  The object is the implied
  object argument.
- For an unqualified `f(args)` that finds functions that aren't members, all of them.  The arguments
  are the call's.
- For one that finds a class's members, all of them.  The object is `*this` where there is one of
  that class.  Otherwise it is a made-up object that matches any candidate, and the call is refused
  only if a non-static member function is chosen.

So in a static member function `F(1)` calls the static `F(int)` though a non-static `F(long)` is a
candidate too (`#!case OverFuncsStaticContext`), and `F(1L)` there is refused, choosing the
non-static one with no object (`#!case OverFuncsStaticContextRefused`).

How names are looked up, including in the arguments' namespaces, is on [Basic Concepts](basic.md).
A call that names a function through `&` or parentheses, `(&f)(1L)`, is a call of the overloaded
name too ([over.match.call] p2); the compiler refuses `(&f)(...)` when `f` is overloaded, while
`(f)(1)` works (`#!case TestCPPOverloadsAddressOfCall`)
([Where the compiler differs](#where-the-compiler-differs)).

### Function templates among the candidates

<!-- tests TestCPPOverloadsTemplates TestCPPOverloadsUsingTemplates
TestCPP65GeneratorMemberTemplateCallsPlainOverload TestCPP816MemberTemplateCallsPlainOverload
OverTemplatesAmbiguousFunctionChosen OverMemberTemplate* OverConstructorTemplatesAmbiguousRefused
OverCallOperatorTemplatesAmbiguousRefused -->

Where the name is a function template's, its arguments are deduced from the call, and the instance
they make is a candidate like any function; a template whose arguments can't be deduced makes no
candidate ([over.match.funcs] p7).  Member templates overloaded on their parameters, `Get<int>(1)`
and `Get<int>("a")`, or on `const`, call the one the arguments and the object fit
(`#!case TestCPPOverloadsTemplates`).  A template found twice, through a using-declaration and in
its own namespace, or by a using-directive and by its argument's namespace, is one candidate, not
two that are ambiguous; two different templates of the name as good as each other are ambiguous
(`#!case TestCPPOverloadsTemplates`).

A class's templates are compared as its functions are, the object an argument of the call.  One that
can't take the object is no candidate, `F(T) &&` on an lvalue
(`#!case OverMemberTemplateObjectRefused`); of those that can, `const`, `&` and `&&` choose
(`#!case OverMemberTemplatesChosenByObject`), then the arguments, then which is more specialised
(`#!case OverMemberTemplateChosenByArguments`).  Two that are left are ambiguous: each better in one
argument (`#!case OverMemberTemplatesAmbiguousRefused`), or differing by a parameter the call leaves to
its default (`#!case OverMemberTemplatesDefaultAmbiguousRefused`), a member function's, a constructor's
(`#!case OverConstructorTemplatesAmbiguousRefused`) or an `operator()`'s
(`#!case OverCallOperatorTemplatesAmbiguousRefused`).  In a declaration such a call takes the function
away and is no error (`#!case OverMemberTemplateAmbiguousDeduction`).

A class's own member templates of a name hide its bases'; `using Base::Add;` in the class makes the
base's member templates candidates beside them, as it does a base's functions ([namespace.udecl]
p15), so `Add(&listener, &CListener::Clicked)` reaches the base's `Add` when the class's own takes a
function of other parameters (`#!case TestCPPOverloadsUsingTemplates`).  A base's template with the
same parameters as one of the class's own is hidden by it
(`#!case OverMemberTemplateChosenByArguments`).  A member template's parameter that names its class
template's parameter, `void (M::*)(S*)` in a class template of `S`, is deduced with the class's
argument for it.

Inside a member template `template<class M> Ptr<M> Get(const char*)`, the call `Get(szName)`
can't deduce `M`, so the templates drop out and the plain `Get(const char*)` of the same class is
called, on both processors (`#!case TestCPP65GeneratorMemberTemplateCallsPlainOverload`,
`#!case TestCPP816MemberTemplateCallsPlainOverload`).

The compiler first chooses one template's instance from the templates of the name, by how well each
takes the arguments and then by which is more specialised, and puts that instance beside the
functions that aren't templates.  This chooses as C++14 does: with `F(T, int)`, `F(int, T)` and
`F(int, int)`, `F(1, 1)` calls `F(int, int)`, though the two templates are ambiguous with each other
(`#!case OverTemplatesAmbiguousFunctionChosen`).  Constructors, conversion functions and operators
are chosen so too ([Templates](templates.md#partial-ordering)).

### Calls of objects

<!-- tests OverCallObjectSurrogate OverCallObjectAmbiguousRefused -->

A call `obj(args)` of an object of a class `T` has as candidates `T`'s `operator()` functions
([over.call.object] p1) and, for each conversion function of `T` (or a base) that isn't `explicit`,
isn't less qualified than the object, and gives a pointer or reference to a function, a *surrogate*
function that takes that pointer and the call's arguments and calls through it (p2).  The object
is the first argument: it binds to `operator()`'s implicit object parameter, or is converted by the
conversion function to the surrogate's first parameter (p4).  If a surrogate is chosen, the
conversion function is called and then the function it gives (p3).

`p(3)` of a class whose only member is `operator FI() const` calls `Twice` through the pointer, and
so does a `const` object's `cp(4)`; with both `operator()(int)` and `operator FI()`, `q(1)` calls
`operator()`, which takes the object without a conversion (`#!case OverCallObjectSurrogate`).  With
`operator()(long)` and `operator FI()` of `int (*)(int)`, `q(2)` is ambiguous: `operator()` takes
the object better, the surrogate the argument (`#!case OverCallObjectAmbiguousRefused`).  The
compiler chooses the best surrogate, then compares it with the best `operator()` as C++14 does: the
surrogate wins only where it takes some argument better and none worse
([`CCPPOverloads::FindSurrogate`]).

### Operators in expressions

<!-- tests OverOperatorCandidates OverOperatorAmbiguousRefused
OverOperatorMemberLeftOperandRefused OverOperatorUsingInBlock OverOperatorUsingInNamespace
OverOperatorUsingOtherBlockRefused OverOperatorUsingBeforeRefused
OverOperatorUsingOtherNamespaceRefused OverOperatorHiddenByNamespaceRefused
OverOperatorHiddenByUsing OverOperatorNotHidden OverOperatorUsingDirectiveGlobalInitialiser
OverLogicalOperators OverLogicalObjects OverLogicalConditions OverLogicalBuiltin
OverLogicalTemplates OverLogicalNoexcept OverLogicalAmbiguousRefused OverLogicalOtherClassRefused
OverComparisonValue OverAddressOperator OverAddressOperatorBuiltin
OverAddressOperatorAmbiguousRefused -->

An operator none of whose operands is a class or an enumeration is the built-in operator
([over.match.oper] p1).  Otherwise it may be an operator function's call: `@a` is `a.operator@()` or
`operator@(a)`, `a@b` is `a.operator@(b)` or `operator@(a, b)`, `a=b`, `a[b]` and `a->` are calls
of the left operand's member functions only, and `a@` (postfix) is `a.operator@(0)` or
`operator@(a, 0)` (p2).  The candidates are (p3):

- the *member candidates*: the left operand's class's `operator@` functions, if it is a complete
  class;
- the *non-member candidates*: the `operator@` functions an unqualified call would find, in the
  scopes around the expression and the operands' namespaces, ignoring members; where no operand is
  a class, only those with a parameter of an operand's enumeration type;
- the *built-in candidates* ([Built-in operators as candidates](#built-in-operators-as-candidates)),
  but none for `,`, unary `&` and `->`.

The best of them all is chosen (p6).  If it is a built-in one, the operands are converted to its
parameters and the built-in operator is done (p7).  `#!case OverOperatorCandidates` shows each kind:

- `s + 1` calls the member `operator+(int)`;
- `s + 1L` calls the non-member `operator+(const S&, long)`, which takes `1L` exactly;
- `1 - s` calls a non-member whose class operand is on the right;
- `A | B`, of an enumeration's values, calls a non-member `operator|(E, E)`;
- `c + 1` is the built-in `+` on what `operator int()` gives;
- `A + B` is the built-in `+`, as no `operator+` takes an `E`.

A member and a non-member that take the operands as well as each other are ambiguous
(`#!case OverOperatorAmbiguousRefused`).  A member operator function is never found for the right
operand: `1 + s` with only `S::operator+(int)` is refused
(`#!case OverOperatorMemberLeftOperandRefused`).

The non-member candidates are looked up from the expression outwards, through its blocks and then
the namespaces around it, to the first that has the operator
([`CCPPOverloads::AddOperatorNamespaces`]):

- A using-declaration in a block, `using M::operator+;`, brings `M`'s in from there to the end of
  the block, and a using-directive does (`#!case OverOperatorUsingInBlock`): not before it
  (`#!case OverOperatorUsingBeforeRefused`) nor after its block
  (`#!case OverOperatorUsingOtherBlockRefused`).
- A namespace's using-declaration brings them in for the namespace, and for what has a
  using-directive of it (`#!case OverOperatorUsingInNamespace`), and for no other
  (`#!case OverOperatorUsingOtherNamespaceRefused`).  At namespace scope a using-directive holds for
  the initialisers there too (`#!case OverOperatorUsingDirectiveGlobalInitialiser`).
- What is found hides the ones further out: `Z`'s `operator+(T, T)` hides the global
  `operator+(S, int)` in `Z` (`#!case OverOperatorHiddenByNamespaceRefused`), and a
  using-declaration in a block hides an operator function that would be as good
  (`#!case OverOperatorHiddenByUsing`).
- A class's operator functions hide none, nor does a friend that is declared only in its class, or
  one declared after the expression; and the operands' namespaces are looked in whatever is found
  (`#!case OverOperatorNotHidden`).

`&&` and `||` are chosen as any operator is, a member or not, a template's instance or an enum's
(`#!case OverLogicalOperators`, `#!case OverLogicalTemplates`):

- An operator function's call works both operands out, in no order a program may rely on, though the
  class converts to `bool` too.  Where none takes the operands the built-in one is used, which works
  the right operand out only where it decides (`#!case OverLogicalBuiltin`).
- The value is what the function returns, an object or a reference to one among them
  (`#!case OverLogicalObjects`); a comparison's is too: an `operator==` that returns 7 gives 7
  (`#!case OverComparisonValue`).  As a condition it is converted to `bool` as any other expression
  (`#!case OverLogicalConditions`).
- `noexcept` looks at the function called (`#!case OverLogicalNoexcept`).
- Two that take the operands as well are refused (`#!case OverLogicalAmbiguousRefused`), and so are
  objects that no `operator&&` takes and that don't convert to `bool`
  (`#!case OverLogicalOtherClassRefused`).

Unary `&` of an object or an enum's value calls the `operator&` that takes it, a member or not
([`CCPPBinder::IsOverloadedAddress`]): `&s`, `&Make()` of a temporary, an element's, and one in a
global's initialiser (`#!case OverAddressOperator`).  Two that are as good are refused
(`#!case OverAddressOperatorAmbiguousRefused`).  It is the built-in address where none does
([over.match.oper] p9): of a class that has only the `operator&` of two operands, of one that is
only declared, and in `&Class::member`, a pointer to a member (`#!case OverAddressOperatorBuiltin`).

The compiler differs from this in one way ([`CCPPBinder::BindOperator`]): it looks at the built-in
operators only when no operator function takes the operands, so an operator function is chosen, with
a warning, where C++14 finds it ambiguous with a built-in operator or chooses the built-in operator
([Operators](operators.md#operands-of-class-type)).

### Initialisation by constructor

<!-- tests OverCtorCopyInitialisationConverting -->

A class object initialised directly, or copy initialised from an object of its class or a derived
class, is made by a constructor chosen by overload resolution: for a direct initialisation every
constructor is a candidate, for a copy initialisation only the converting ones, those not `explicit`
([over.match.ctor] p1).  With `explicit S(int)` and `S(long)`, `S a(1)` calls `S(int)`, and
`S c = S(1)` copies an `S(int)` (`#!case OverCtorCopyInitialisationConverting`).

### Copy initialisation of a class by conversion

<!-- tests OverCopyInitConversionFunctionChosen OverCopyInitConversionAmbiguousRefused -->

A class `S` copy initialised from an expression of another type `T` is made by a user-defined
conversion ([over.match.copy] p1).  So with `explicit S(int)` and `S(long)`, `S b = 1` calls
`S(long)`, the only converting constructor (`#!case OverCtorCopyInitialisationConverting`).  The
candidates are `S`'s converting constructors, and, where `T` is a class, the conversion functions of
`T` and its bases that aren't `explicit` and give an `S` or a class derived from it, or a reference
to one.  The argument is the initialiser, bound to a constructor's first parameter or to a
conversion function's implicit object parameter (p2).

With `S(const T&)` and `T::operator S()`:

- `S a = t`, of a `T` that isn't `const`, calls the conversion function, as `t` binds better to
  `T&` than to `const T&` ([over.ics.rank] p3);
- `S b = ct`, of a `const T`, calls the constructor, as the conversion function doesn't take a
  `const` object (`#!case OverCopyInitConversionFunctionChosen`).

With `operator S() const` both bind `const T&`, and the initialisation is ambiguous
(`#!case OverCopyInitConversionAmbiguousRefused`).

An `explicit` conversion function is no candidate here, nor for an argument or a value returned:
with `operator int()` and `explicit operator long long()`, `long long a = s`, `F(s)` of an
`F(long long)` and `return s;` from a `long long` function all use `operator int()`; a cast,
`(long long)s`, and a condition, `if (s)` with an `explicit operator bool`, use the `explicit` ones
(`#!case TestCPPOverloadsBasesAndConversions`).

### Initialisation by conversion function

<!-- tests OverConvFunctionNonClass OverConvFunctionAmbiguousRefused OverConvFunctionReference -->

An object of a type that isn't a class, initialised from a class object, is given what a conversion
function returns ([over.match.conv] p1).  The candidates are the conversion functions of the class
and its bases that aren't `explicit` and give the type, or one a standard conversion takes to it.
For this, a reference gives what it refers to, with its `const` dropped.  For a direct
initialisation, the `explicit` ones that give the type, or one a qualification conversion takes to
it, are candidates too.  The argument is the initialiser, bound to the implicit object parameter
(p2).

Of two candidates that take the object as well as each other, the better is the one whose result
converts better to the type wanted ([over.match.best] p1):

- With `operator int()`, `operator double()` and `operator char()`, `int i = s`, `double d = s`,
  `char c = s` and `(int)s` each call the one of their type (`#!case OverConvFunctionNonClass`).
- With `operator char*()` beside `operator int()`, `int a = s` calls `operator int()`
  (`#!case TestCPPOverloadsBasesAndConversions`).
- A `long` from `operator int()` or `operator double()` needs a conversion after either, so it is
  ambiguous (`#!case OverConvFunctionAmbiguousRefused`).

A direct initialisation takes the `explicit` ones: `bool b(s);` with only an
`explicit operator bool` ([Standard Conversions](conversions.md#conversion-sequences)).

A reference may bind directly to what a conversion function returns ([over.match.ref] p1): the
candidates are the conversion functions that give an lvalue reference (for an lvalue reference) or a
value or rvalue reference (for an rvalue reference) to a type the reference can bind to.  With
`operator int&()` returning a global, `int& ri = s` refers to the global, and `const int& cr = s`
too (`#!case OverConvFunctionReference`).  More of reference binding through conversion functions is
on [Declarators](declarators.md#through-conversion-functions).

### List initialisation

<!-- tests OverListInitInitializerListFirst OverListInitNarrowingRefused OverListInitExplicitRefused
OverListInitExplicitDirect OverloadExplicitList* TestCPPOverloadsExplicitListConstReference -->

A class that isn't an aggregate, initialised by a list in braces, has its constructor chosen in two
rounds ([over.match.list] p1):

1. Its *initializer-list constructors* are the candidates, with the list as one argument.  They are
   those whose first parameter is a `std::initializer_list<E>` or a reference to one, the rest
   defaulted.
2. If none is viable, all its constructors are, with the list's elements as the arguments.

An empty list for a class with a default constructor skips the first round.  With a default
constructor, `S(int, int)` and `S(std::initializer_list<int>)`, `S a{}` calls the default
constructor, and `S b{ 1, 2 }` and `S d = { 3 }` the `initializer_list` one; `S c(1, 2)`, which
isn't a list, calls `S(int, int)` (`#!case OverListInitInitializerListFirst`).

The first round's choice stands.  So `S b{ 1.5, 2 }`, with `S(double, int)` beside
`S(std::initializer_list<int>)`, chooses the second and is refused for narrowing `1.5` to `int`
(`#!case OverListInitNarrowingRefused`).

Every constructor is a candidate in both kinds of list initialisation, but a copy list
initialisation (after `=`) that chooses an `explicit` one is refused (p1): `E e = { 1 }` with
`explicit E(int)` (`#!case OverListInitExplicitRefused`), where `E e{ 1 }` and `E f(2)` are taken
(`#!case OverListInitExplicitDirect`).

It is so for each list in braces that copy initialises ([`CCPPBinder::IsCopyList`]).  The list may
initialise:

| What | Case |
|---|---|
| A parameter | `#!case OverloadExplicitListArgumentRefused` |
| A `const S&` or an `S&&` parameter | `#!case OverloadExplicitListReferenceArgumentRefused`, `#!case OverloadExplicitListRvalueArgumentRefused` |
| A member function's parameter, or an `operator=`'s | `#!case OverloadExplicitListMemberArgumentRefused`, `#!case OverloadExplicitListAssignedRefused` |
| A constructor's parameter, or a function template's | `#!case OverloadExplicitListConstructorArgumentRefused`, `#!case OverloadExplicitListTemplateArgumentRefused` |
| A reference, a global one or a static local | `#!case OverloadExplicitListReferenceRefused`, `#!case OverloadExplicitListGlobalRefused`, `#!case OverloadExplicitListStaticLocalRefused` |
| An aggregate's member, a reference one too | `#!case OverloadExplicitListMemberRefused`, `#!case OverloadExplicitListReferenceMemberRefused` |
| An array's element | `#!case OverloadExplicitListElementRefused` |

The explicit constructor is refused though another that isn't would do
(`#!case OverloadExplicitListChosenRefused`), and so is an explicit copy constructor
(`#!case OverloadExplicitListCopyRefused`).

These are taken:

- a constructor's member initialiser, which is direct (`#!case OverloadExplicitListDirect`), and
  `S{ 5, 6 }`, which names the class (`#!case OverloadExplicitListNamed`);
- a list of one object of the class, which copies it or refers to it
  (`#!case OverloadExplicitListObject`), one of a derived class too
  (`#!case OverloadExplicitListDerived`), by a copy constructor if the class has one
  (`#!case OverloadExplicitListCopied`);
- a list for constructors that aren't `explicit` (`#!case OverloadExplicitListConverting`);
- `const S& s{ 5, 6 }`, which is direct too, as Clang has it
  (`#!case TestCPPOverloadsExplicitListConstReference`); g++ refuses it.

What a list does for every other type is on
[Declarators](declarators.md#list-initialisation).

## Viable functions

<!-- tests OverViableArgumentCounts OverDeletedMoveNotCandidate -->

A candidate is viable when it can take the arguments ([over.match.viable]).  First the number: with
`m` arguments, a function of exactly `m` parameters; one of fewer if it ends with `...`, the
arguments past its parameters matching the ellipsis; and one of more if the parameter after the
`m`th has a default argument, the parameters past `m` then being left out (p2).  Then each argument
must have an implicit conversion to its parameter, and a reference parameter must be able to bind
to its argument: an lvalue reference that isn't to `const` can't bind an rvalue, and an rvalue
reference can't bind an lvalue (p3).

`F(1)` calls `F(int)`, and `F(1, 2, 3, 4)` the `F(int, int, ...)` that takes the extra two in its
ellipsis; `G(1)` calls `G(long)` over `G(...)`, an ellipsis being the worst match ([over.ics.rank]
p2); `G()` calls `G(...)`; and `H(1)` calls `H(int a, int b = 15)`
(`#!case OverViableArgumentCounts`).

A move constructor that is defaulted and defined as deleted is no candidate, so the copy constructor
is used ([over.match.funcs] p8): `Y b = static_cast<Y&&>(a)` copies a `Y` with a member whose move
constructor is deleted (`#!case OverDeletedMoveNotCandidate`).

## Best viable function

<!-- tests OverBestTemplateAndNonTemplate OverBestAmbiguousRefused OverBestEachArgumentNoWorse
OverTemplateLessQualifiedParameter TestCPPOverloadsFunctionReferenceKinds
TestCPPOverloadsRepeatedDefault OverTemplateBeside* OverTemplateCrossesFunction* -->

Of two viable functions, `F1` is better than `F2` when no argument's conversion is worse for `F1`
than for `F2` (the implicit object argument of a static member function compared as neither better
nor worse), and then ([over.match.best] p1):

1. some argument's conversion is better for `F1`; or, if not,
2. in an initialisation by a conversion function, `F1`'s result converts better to the type wanted
   ([Initialisation by conversion function](#initialisation-by-conversion-function)); or, if not,
3. `F1` isn't a template's instance and `F2` is; or, if not,
4. both are templates' instances and `F1`'s template is more specialised ([temp.func.order]).

C++14 has one rule more, which the compiler leaves out: where a reference to a function is bound to
what a conversion function gives, the one that gives the same kind of reference is better.  So
`void (&r)() = c;` is refused as ambiguous of a `c` that converts to both `void (&)()` and
`void (&&)()` (`#!case TestCPPOverloadsFunctionReferenceKinds`).

The function better than every other is chosen; with none, the call is ambiguous and refused (p2).
`F(1, 1)` with `F(int, long)` and `F(long, int)` is ambiguous, each better for one argument
(`#!case OverBestAmbiguousRefused`); with `F(int, long)` and `F(long, long)` it calls the first, no
worse for either argument and better for one, and `F(1L, 1)` the second
(`#!case OverBestEachArgumentNoWorse`).

With `template<class T> F(T)` and `F(int)`, `F(1)` calls `F(int)`, the arguments converting as well
for both; `F('a')` calls the template's `F<char>`, an exact match where `F(int)` needs a promotion;
and `F<>(1)`, naming a template, calls `F<int>`.  With `G(T)` and `G(T*)`, `G(&i)` calls the more
specialised `G(T*)` (`#!case OverBestTemplateAndNonTemplate`).  Two templates' instances whose
arguments convert differently are told apart by the conversions before specialisation: with
`k(volatile A<T>*)` and `k(A<T>*)`, and `m(const A<T>*)` and `m(A<T>*)`, an `A<int>*` calls the less
qualified of each (`#!case OverTemplateLessQualifiedParameter`).

A template's instance is compared with each function of the name in this way
([`CCPPOverloads::ChooseWithInstance`]).  With `template<class T> int F(T, int)` and
`int F(long, long)`, `F(1, 2L)` is ambiguous, whichever is declared first: the template is better for
the first argument and the function for the second (`#!case OverTemplateCrossesFunctionRefused`,
`#!case OverTemplateCrossesFunctionBeforeRefused`,
`#!case OverTemplateCrossesFunctionReferenceRefused`).  So it is in a template's instance
(`#!case OverTemplateCrossesFunctionInInstanceRefused`); in a function template's type it takes that
template out of its call (`#!case OverTemplateCrossesFunctionSfinae`).

Where two functions are ambiguous between themselves, a template that is better than both is called
(`#!case OverTemplateBesideFunctions`), and one that isn't leaves the call ambiguous
(`#!case OverTemplateBesideAmbiguousFunctionsRefused`).  A deleted function that takes the arguments
as well as the template is chosen, and the call refused
(`#!case OverTemplateBesideDeletedFunctionRefused`).  The functions and templates that are only in
the arguments' namespaces are compared together too (`#!case OverTemplateBesideFunctionsOfNamespace`,
`#!case OverTemplateCrossesFunctionOfNamespaceRefused`).

A function whose default argument made it viable, found by two declarations that each give that
default (`extern "C" int f(int = 5)` in two namespaces, both named by using-declarations), makes
`f()` ill-formed ([over.match.best] p3).  The compiler takes it, using the default, as g++ does
(`#!case TestCPPOverloadsRepeatedDefault`).

## Implicit conversion sequences

<!-- tests OverIcsTwoUserDefinedRefused -->

An *implicit conversion sequence* is what converts an argument to its parameter's type, as
initialising the parameter from the argument would ([over.best.ics] p1).  It looks only at the
argument's type, `const` and value category: a bit-field, for example, has a sequence to `int&`
and is refused only if that function is chosen (p2).  There are three kinds (p3):

- a *standard conversion sequence*: at most one of each of an lvalue to rvalue, array to pointer or
  function to pointer conversion; a promotion or conversion; a qualification conversion
  ([over.ics.scs]);
- a *user-defined conversion sequence*: a standard conversion sequence, then one constructor or
  conversion function, then a second standard conversion sequence ([over.ics.user] p1);
- an *ellipsis conversion sequence*, an argument matching `...` ([over.ics.ellipsis] p1).

Only one user-defined conversion may be used: where a constructor's first parameter or a conversion
function's object is being initialised by a user-defined conversion already, another isn't tried
([over.best.ics] p4).  So `Y y1 = A();` with `Y(int)` and `A::operator int()` is refused, *"=
converts the value by one constructor or conversion function of the program's, not two"*
(`#!case OverIcsTwoUserDefinedRefused`).

An argument with two different user-defined conversions to its parameter has the *ambiguous
conversion sequence*, ranked as a user-defined one, and choosing a function that needs it is an
error ([over.best.ics] p10): `G(t)` of `G(double)` with `T::operator int()` and `T::operator long()`
(`#!case OverRankUserDefinedAmbiguousRefused`).

A parameter of class type initialised from an object of that class is an identity conversion, and
from a derived class a derived to base conversion, which has the rank of a *Conversion*
([over.best.ics] p6).  A reference that binds directly to its argument is an identity conversion, or
derived to base for a derived class's object ([over.ics.ref] p1); one bound to a temporary has the
sequence that converts the argument to the referred type ([over.ics.ref] p2).

### Standard conversion sequences

<!-- tests OverRankPromotionsAndConversions OverRankConversionsAmbiguousRefused
OverRankExactMatchCategory TestCPP65GeneratorOverloadRanking NullPointerArgument
NullPointerOverload
OverRankZeroEnumerator OverRankZeroConstant OverRankZeroMember OverRankZeroToClass
OverRankZeroLiteralAmbiguousRefused OverRankMemberPointerClass OverRankMemberPointerOtherClass
OverRankMemberPointerToBaseRefused -->

Each standard conversion has a rank ([over.ics.scs] p3): the lvalue to rvalue, array to pointer,
function to pointer and qualification conversions are *Exact Match*; the integral and floating
point promotions are *Promotion*; every other (integral, floating, floating-integral, pointer,
pointer to member and boolean conversions) is *Conversion*.  A sequence's rank is its worst step's.
An Exact Match is better than a Promotion, which is better than a Conversion; two sequences of the
same rank are as good as each other but for the rules below ([over.ics.rank] p4).

So `F('a')`, `F(sh)` of a `short`, `F(true)`, `F(A)` of an enumerator and `F(uc)` of an
`unsigned char` call `F(int)` over `F(long)`; `F(1L)` calls `F(long)`; `G(1.0f)` calls `G(double)`
over `G(int)`, `float` to `double` being a promotion; `G(sh)` calls `G(int)`; and `H(1.0f)` calls
`H(double)` over `H(long)` (`#!case OverRankPromotionsAndConversions`).  `H(1)` of `H(long)` and
`H(double)`, two Conversions, is ambiguous (`#!case OverRankConversionsAmbiguousRefused`).  An array
to pointer conversion and a function to pointer conversion are exact: `F(arr)` of a `char[2]` calls
`F(const char*)` over `F(bool)`, and `G(Fn)` calls `G(int (*)(int))` over `G(bool)`
(`#!case OverRankExactMatchCategory`).

On the 65C64, `F((short)1)` and `F((unsigned short)1)` call `F(int)` over `F(unsigned int)`,
`F(long long)` and `F(char)`; `F('c')` calls `F(char)`; `F(1u)` and `F(2LL)` their own types; an
enumerator calls `G(EColour)` over `G(int)`, and `(int)Red` calls `G(int)`; and a cast to a pointer
to a function chooses the overload of that type (`#!case TestCPP65GeneratorOverloadRanking`).

A null pointer constant converts to any pointer, a Conversion: `f(nullptr)` passes a null `int*` and
`S*` (`#!case NullPointerArgument`).  With `f(int*)` and `f(int)`, `f(nullptr)` calls `f(int*)`,
`nullptr` not converting to `int`, and `f(0)` calls `f(int)`, an exact match
(`#!case NullPointerOverload`).  A `std::nullptr_t` doesn't convert to `bool` in an argument, so
`f(bool)` doesn't take it.

Of integers, only a literal zero is a null pointer constant ([conv.ptr] p1).  So with
`F(const char*)` and `F(long)`, `F(A)` calls `F(long)` for an enumerator `A` that is 0
(`#!case OverRankZeroEnumerator`), and so do a `const int` of 0, `1 - 1` and `false`
(`#!case OverRankZeroConstant`), a member function's overloads being chosen in the same way
(`#!case OverRankZeroMember`); `F(0)` is ambiguous (`#!case OverRankZeroLiteralAmbiguousRefused`).
A class whose constructor takes a pointer takes `0` and not `A` (`#!case OverRankZeroToClass`).

A pointer to a member of a base converts to one to a member of a class derived from it, a
Conversion, and not the other way ([conv.mem] p2).  With `F(void (A::*)())` and `F(void (D::*)())`,
`D` derived from `A`, `F(&D::V)` calls the second and `F(&A::U)` the first, overloaded members the
same (`#!case OverRankMemberPointerClass`); an overloaded member isn't taken for a pointer to
another class's (`#!case OverRankMemberPointerOtherClass`), nor for one to its base's
(`#!case OverRankMemberPointerToBaseRefused`, [`CCPPOverloads::OverloadRank`]).

### Ranks the compiler uses

<!-- tests OverRankStringLiteralConst -->

[`CCPPOverloads::ConversionRank`] gives each argument one rank of a single list, best first:

| Rank | What it is |
|---|---|
| Exact | The same type; array or function to pointer; a string literal to `const char*` |
| An rvalue to a `const` reference | A class prvalue bound to `const T&` (an rvalue reference to it is Exact), or a function bound to `T&&`, which `T&` takes better |
| Qualification | Exact but for `const` or `volatile` added |
| Fixed promotion | An enumeration's value to its fixed underlying type |
| Promotion | An integral or floating point promotion |
| Conversion | Every other standard conversion, derived to base included |
| Boolean | A pointer or pointer to member to `bool` |
| User-defined, exact | A converting constructor, or a conversion function whose result matches or promotes |
| User-defined | A conversion function whose result then needs a Conversion |
| Ellipsis | An argument matching `...` |
| An rvalue to a reference that isn't `const` | A class rvalue bound to `T&`, as MSVC lets it ([below](#where-the-compiler-differs)) |

Two arguments of the same rank are then compared by the rules of
[ranking within a rank](#ranking-within-a-rank), the pointer and reference rules in
[`CCPPOverloads::CompareParameters`].  For standard conversions this orders sequences as C++14 does;
for user-defined ones it is the difference [below](#user-defined-and-ellipsis-conversions).  A
string literal is an array of `const char`, so `f("x")` calls `f(const char*)` over `f(char*)`
(`#!case OverRankStringLiteralConst`); `char* p = "x"` is still accepted
([Lexical Conventions](lexical.md#string-literals)).

### Ranking within a rank

<!-- tests OverRankReferenceBindings RvalueOverload ConstReferenceAndRvalueOverload
ConstPointerOverload TestCPPOverloadsQualifiers TestCPP65IRConstOverloads
OverRankLiteralByValueBindsRvalue OverRankFixedEnum OverRankFixedEnumTypes OverRankFixedEnumPromoted
OverRankUnfixedEnum OverRankFixedEnumOverConversion OverRankFixedEnumConstructor
OverRankFixedEnumOwnType OverRankFixedEnumUnsigned OverRankFixedEnumAmbiguousRefused
OverRankScopedEnumRefused OverRankPointerConversions OverRankFunctionLvalueReference
OverValueAndReferenceOtherArgument OverValueAndReferenceRefused OverValueAndReferenceScalarRefused
OverRankIdentityReferenceOverBase -->

Two standard conversion sequences of the same rank are still told apart ([over.ics.rank] p3, p4).
`S1` is better than `S2` when:

- `S1` is a part of `S2`, lvalue transformations aside: no conversion is better than a qualification
  conversion, so `F(&i)` calls `F(int*)` over `F(const int*)` (p3);
- both bind references, neither to a member function's object without a ref-qualifier, and `S1`
  binds an rvalue reference to an rvalue where `S2` binds an lvalue reference: `F(1)` calls
  `F(int&&)` over `F(const int&)`;
- both bind references to a function lvalue, `S1` an lvalue reference and `S2` an rvalue one: `f(g)`
  calls `f(void (&)())` over `f(void (&&)())` (`#!case OverRankFunctionLvalueReference`);
- they differ only in a qualification conversion and `S1`'s result has a subset of `S2`'s `const`
  and `volatile`: `H(&i)` calls `H(const int*)` over `H(const volatile int*)`
  (`#!case OverRankExactMatchCategory`);
- both bind references to the same type but for its own `const` and `volatile`, and `S2`'s has
  more: `G(i)` calls `G(int&)` over `G(const int&)`.

These cases show the rules for integers and pointers:

- `#!case OverRankReferenceBindings` shows the rvalue and lvalue cases.  `G(ci)` of a `const int`
  calls `G(const int&)`, as `G(int&)` isn't viable, and `G(1)` calls `G(const int&)` too.  `H(&i)`
  and `H(&ci)` choose between `H(int*)` and `H(const int*)`.
- `f(int&)` and `f(int&&)` are called for an lvalue and an rvalue (`#!case RvalueOverload`), and so
  are `f(const int&)` and `f(int&&)` (`#!case ConstReferenceAndRvalueOverload`).
- `f(&a)` and `f(&b)` choose `f(int*)` and `f(const int*)` (`#!case ConstPointerOverload`).

A parameter that is a value and one that is a reference take the same argument equally well, as the
reference binds without a conversion ([over.ics.ref] p1) and `const` counts only between two
references: `f(S)` and `f(const S&)` are ambiguous for an `S` unless another argument decides
(`#!case OverValueAndReferenceRefused`, `#!case OverValueAndReferenceScalarRefused`,
`#!case OverValueAndReferenceOtherArgument`, [`CCPPOverloads::IsSameByReference`]).

A class's prvalue calls `F(const S&)` over `F(S&)`, while a named `S` calls `F(S&)`
(`#!case TestCPPOverloadsQualifiers`).  The prvalue may be made by a call, `F(Make())`, or by a
constructor, `F(S())` and `F(S(4))`.  A temporary of a class derived from `S` calls `F(const S&)`
too, and so does one made from the argument by a converting constructor or a conversion function
returning an `S`.  With `S(unsigned)`, `F(5u)` calls `F(const S&)` over `F(S&)`, and `F(S&&)` over
either (findings 12 and 15 of [differential testing](../design/differential.md#findings)).

What a conversion function returns binds by its value category (finding 16 of differential testing):

- from an `operator S&()`, an lvalue, it binds `F(S&)` over `F(const S&)`, and never `F(S&&)`;
- from an `operator S()` or `operator S&&()`, an rvalue, it binds `F(S&&)` over `F(const S&)`, and
  never `F(S&)`.

A user-defined literal whose literal operator returns a class by value is a prvalue, so `f(5_r)`
calls `f(R&&)` over `f(R&)` (`#!case OverRankLiteralByValueBindsRvalue`).

A qualification conversion is still Exact Match, better than any Conversion: `Convert(&a)` calls
`Convert(const int*)` over `Convert(void*)`.  An `int*` binds a function taking only a `const int*`;
a `const int*` converts to `const void*` but not `void*`; a `D*` and a `const D*` choose between
`P(B*)` and `P(const B*)` of a base `B`, and between `R(B&)` and `R(const B&)` alike; and a
`const char` array calls `A(const char*)` over `A(char*)` (`#!case TestCPP65IRConstOverloads`).

Among Conversions, where `B` is derived from `A` and `C` from `B` ([over.ics.rank] p4):

- a conversion of a pointer or pointer to member to `bool` is worse than any other;
- `B*` to `A*` is better than `B*` to `void*`, and `A*` to `void*` than `B*` to `void*`;
- `C*` to `B*` is better than `C*` to `A*`, a `C` bound to `B&` better than to `A&`, a `C` copied
  to a `B` better than to an `A`;
- `A::*` to `B::*` is better than `A::*` to `C::*`;
- with the source varying (comparing the second conversions of user-defined sequences), `B*` to
  `A*` is better than `C*` to `A*`, and so on for references, objects and pointers to members.

`#!case OverRankPointerConversions` shows the first four: `F(&c)` calls `F(const void*)` over
`F(bool)`; `G(&c)` and `G(&b)` call `G(A*)` over `G(void*)`; `H(&c)` calls `H(B*)` over `H(A*)`;
`K(c)` calls `K(B&)` over `K(A&)`; and `M(&A::m)` calls `M(int B::*)` over `M(int C::*)`.  With
`f(A)` and `f(const B&)`, a `B` calls the second, an identity binding where the first is a derived
to base Conversion (`#!case OverRankIdentityReferenceOverBase`).

An unscoped enumeration with a fixed underlying type promotes both to that type and to what that
type promotes to, and the first is the better ([over.ics.rank] p4, [conv.prom] p4).  With
`enum E : short`:

- `f(short)` is called over `f(int)` (`#!case OverRankFixedEnum`), by a constructor too
  (`#!case OverRankFixedEnumConstructor`), and over `f(double)`
  (`#!case OverRankFixedEnumOverConversion`); so it is for the other types
  (`#!case OverRankFixedEnumTypes`, `#!case OverRankFixedEnumUnsigned`).
- `f(int)` is called over `f(long)`, a promotion over a conversion
  (`#!case OverRankFixedEnumPromoted`).
- `f(E)` is called over both, being exact (`#!case OverRankFixedEnumOwnType`).
- With `f(int, int)` and `f(short, long)`, `f(e, 1)` is ambiguous
  (`#!case OverRankFixedEnumAmbiguousRefused`).

An enumeration without a fixed type promotes only to `int` or the first wider type that holds its
values, so it calls `f(int)` over `f(short)` (`#!case OverRankUnfixedEnum`); a scoped one promotes
to nothing (`#!case OverRankScopedEnumRefused`).

### User-defined and ellipsis conversions

<!-- tests OverRankUserDefined OverRankUserDefinedAmbiguousRefused OverRankNullptrToClass
OverRankNullptrToClassReference OverRankNullptrToClassTemplate OverRankNullptrToClassLast
OverRankNullptrExplicitRefused OverRankNullptrBoolConstructorRefused OverRankNullptrAmbiguousRefused
OverRankNullptrTwoClassesRefused OverRankConstructorTemplateOfItsClass
OverRankConstructorTemplateTwoClassesRefused OverRankConstructorsOfTwoClassesRefused
TestCPPOverloadsConversionFunctionRanks -->

A standard conversion sequence is better than a user-defined one, and a user-defined one better than
an ellipsis ([over.ics.rank] p2).  Two user-defined sequences are told apart only when they use the
same constructor or conversion function, by their second standard conversions (p3): with
`S::operator short()`, `F(s)` calls `F(int)` over `F(double)`, `short` to `int` being a promotion
and `short` to `double` a conversion.  `H(1)` calls `H(long)`, a standard Conversion, over `H(U)`
through `U(int)`; and `K(1)` calls `K(U)` over `K(...)` (`#!case OverRankUserDefined`).  Two
conversion functions that both reach the parameter make an ambiguous conversion
(`#!case OverRankUserDefinedAmbiguousRefused`), and so do two constructors of different classes:
`f(1)` with `f(A)` and `f(B)`, `A(int)` and `B(long)`, is refused
(`#!case OverRankConstructorsOfTwoClassesRefused`).

`nullptr` converts to a class whose constructor takes a pointer, as a pointer does: `F(nullptr)`
with `F(R)` and `R(O*)` (`#!case OverRankNullptrToClass`), a `const R&` or `R&&`, a member
function's parameter or an operator's (`#!case OverRankNullptrToClassReference`), and a class
template's instance (`#!case OverRankNullptrToClassTemplate`).  A pointer parameter is better, and
the class is better than `bool`, which `nullptr` doesn't become
(`#!case OverRankNullptrToClassLast`).  It is refused where the constructor is explicit
(`#!case OverRankNullptrExplicitRefused`) or takes a `bool`
(`#!case OverRankNullptrBoolConstructorRefused`), where two take it as well as each other
(`#!case OverRankNullptrAmbiguousRefused`), and where it would take two classes' constructors
(`#!case OverRankNullptrTwoClassesRefused`).

An argument is converted by one constructor, never two in a row ([over.best.ics] p4), and a
constructor template is held to that too (`#!case OverRankConstructorTemplateTwoClassesRefused`).
So a class whose constructor template takes the class itself, `template<class D = int> U(U&&)` as in
other libraries' `unique_ptr`, is made from a pointer by its own `U(int*)`
(`#!case OverRankConstructorTemplateOfItsClass`).

The compiler tells apart user-defined sequences that use different functions too, which C++14
doesn't: a conversion function whose result matches the parameter or promotes to it, or a converting
constructor, is better than a conversion function whose result needs a Conversion.  So with
`S::operator int()` and `S::operator char*()`, `f(s)` calls `f(const char*)` over `f(long)`, and
with `S::operator int()` and `T(S)`, `f(s)` calls `f(T)` over `f(double)`
(`#!case TestCPPOverloadsConversionFunctionRanks`); C++14 (and g++) find both ambiguous.

### Lists in braces

<!-- tests OverRankListInitialisation BracedListOverloads -->

A list in braces as an argument converts to its parameter as the parameter would be initialised by
it ([over.ics.list]): to a `std::initializer_list<X>`, by the worst of its elements' conversions to
`X` (p2); to a class that isn't an aggregate, by the constructor [over.match.list] chooses, a
user-defined conversion (p4); to an aggregate it can initialise, a user-defined conversion (p5); to
a reference, as for the referred type (p6); to a type that isn't a class, a list of one element
converts as the element and an empty list is an identity conversion (p7).  Of two list conversions,
one to a `std::initializer_list` is better than one that isn't ([over.ics.rank] p3).

`F({ 1, 2 })` and `F({ 1 })` call `F(std::initializer_list<int>)` over `F(int)`; `G({ 1, 2 })` calls
`G(P)` of an aggregate `P`, which `int` can't take; `G({ 1 })` calls `G(int)`, an identity
conversion over a user-defined one (`#!case OverRankListInitialisation`).  `f({9, 4})` binds a
`const S&` to an aggregate made from the list; `g({1, 2})` calls `g(S)` and `g({7})` `g(int)`;
`h({5})` calls `h(long)` over `h(const char*)`; `k({2, 3})` makes a `P` by `P(int, int)`; and
`m({})` passes a `double` 0 (`#!case BracedListOverloads`).

## Address of an overloaded function

<!-- tests OverAddressByTarget OverAddressTemplates OverAddressNoMatchRefused
OverAddressNoTargetRefused OverloadedFunctionAddress PointerToOverloadedMember
OverFunctionReferences OverFunctionReferenceOtherTypeRefused
OverFunctionReferenceMemberOtherTypeRefused OverFunctionReferenceReturnedOtherTypeRefused
OverFunctionNamesInConstructorList OverFunctionNameArguments OverAddressOfEnclosingClassFunction
OverAddressOfQualifiedNamespaceFunction OverAddressWritten OverAddressWrittenTargets
OverAddressWrittenPlaces OverAddressWrittenCasts OverAddressWrittenMembers
OverAddressWrittenSomeDeduced OverAddressWrittenMoreSpecialised OverAddressWrittenValue
OverAddressWrittenArgument OverAddressWrittenArgumentKinds OverAddressWrittenArgumentMember
OverAddressWrittenArgumentDependent OverAddressWrittenSpecialised OverAddressWrittenNamespace
OverAddressWrittenNotViable OverAddressWrittenDependent OverAddressResultDeduced
OverAddressResultDeducedMembers OverAddressStaticMemberTemplate* OverAddressWrittenNoMatchRefused
OverAddressWrittenNoTargetRefused
OverAddressWrittenArgumentRefused OverOperatorAddress OverOperatorAddressNoTargetRefused
OverOperatorAddressUndeclaredRefused OverOperatorAddressTemplate OverOperatorAddressMember
OverAddressNamespaces* OverAddressGlobalAndNamespaceRefused OverAddressCLinkage OverAddressBases
OverAddressTwoBases* TestCPP65IROverloadedFunctionPointers TestCPP816OverloadedFunctionPointers
OverAddressMoreSpecialisedTemplate -->

An overloaded function's name used without a call, with or without `&`, means the overload whose
type is the type its *target* wants ([over.over] p1).  The target is a pointer or reference being
initialised or assigned, a parameter, a function's result, a cast, or a template's non-type
parameter.

`#!case OverAddressByTarget` shows each target:

- `int (*p)(long) = F` takes `F(long)`, and `q = &F` takes `F(int)`;
- `Call(F)` takes the overload of `Call`'s parameter;
- `return F;` takes the overload of the result;
- `(int (*)(long))F` and `static_cast<int (*)(int)>(F)` take the cast's;
- `&S::G`, of a member's overloads, takes the pointer to member's;
- `int (&ref)(int) = F` takes the reference's.

The same is shown for a global pointer, a `volatile` one, a local, an argument, a result and casts
on both processors, whichever overload is declared first
(`#!case TestCPP65IROverloadedFunctionPointers`, `#!case TestCPP816OverloadedFunctionPointers`).
`int (*p)(long) = f` with `f(char)` beside `f(long)` takes `f(long)`
(`#!case OverloadedFunctionAddress`).

A non-static member function matches a pointer to member, and a static one or a function that isn't
a member matches a pointer to a function (p3): `int (S::*p)(long) = &S::f`, and
`int (*r)(long) = &S::g` of a static `g` (`#!case PointerToOverloadedMember`).

A function template's name is the set of its instances: one is deduced from the target's type and
added to the overloads (p2).  If both a function that isn't a template and a template's instance
match, the first is taken, and of two templates' instances the more specialised's (p4).  With
`template<class T> H(T)` and `H(int)`, an `int (*)(int)` takes `H(int)` and an `int (*)(char)`
`H<char>`; `&H<char>` names the instance; and `int (*d)(int*) = K` deduces `K(T*)`'s `T`
(`#!case OverAddressTemplates`).  With `K(T)` and `K(T*)` both, an `int (*)(int*)` takes `K(T*)`
(`#!case OverAddressMoreSpecialisedTemplate`).  What the type returns is deduced from as well
([temp.deduct.funcaddr] p1): with `template<class T> T f(int)`, `short (*p)(int) = f` is `f<short>`
(`#!case OverAddressResultDeduced`), and a member template's address is the same
(`#!case OverAddressResultDeducedMembers`).

Where no type is wanted the template's arguments choose the instance (p3), so `auto p = &k<int>;` and
`decltype(&S::k<int>)` are taken, of a static member template too
(`#!case OverAddressStaticMemberTemplate`, [`CCPP65TypeChecker::FunctionTemplateAddress`]), unless two
templates have one (`#!case OverAddressStaticMemberTemplatesAmbiguousRefused`) or the template is private
(`#!case OverAddressStaticMemberTemplatePrivateRefused`).

With arguments written, `f<char>` is the set of the instances that begin with them (p2).  Of `f(T)`
and `f(T*)`, `int (*q)(char*) = f<char>` takes `f(T*)`, though `f<char*>` of the first has that type
too (`#!case OverAddressWritten`).  The rest is as without them:

- The target is what is initialised, assigned or passed (`#!case OverAddressWrittenTargets`), a
  result, a member, a global or an element (`#!case OverAddressWrittenPlaces`), or a cast's type
  (`#!case OverAddressWrittenCasts`).
- The arguments not written are deduced from its type (`#!case OverAddressWrittenSomeDeduced`), and
  a value may be written (`#!case OverAddressWrittenValue`).
- A template with no such instance is left out (`#!case OverAddressWrittenNotViable`), and of two
  instances the more specialised template's is taken (`#!case OverAddressWrittenMoreSpecialised`).
- The templates may be a class's, static or not (`#!case OverAddressWrittenMembers`), or a
  namespace's (`#!case OverAddressWrittenNamespace`), and the instance an explicit specialisation
  (`#!case OverAddressWrittenSpecialised`).
- The arguments may depend on a class template's (`#!case OverAddressWrittenDependent`).

`f<char>`, `&f<char>` and `f` are a template's argument for a pointer or reference to a function as
well (`#!case OverAddressWrittenArgument`), and one argument when they are one instance
(`#!case OverAddressWrittenArgumentKinds`); so are a class's `S::f<char>`
(`#!case OverAddressWrittenArgumentMember`) and `f<T>` for an `int (*)(T)`
(`#!case OverAddressWrittenArgumentDependent`).

Refused are a target none of the instances has the type of
(`#!case OverAddressWrittenNoMatchRefused`, `#!case OverAddressWrittenArgumentRefused`), and
`auto p = f<char>` of two templates (`#!case OverAddressWrittenNoTargetRefused`).

The overloads are those of every namespace the name is found in.  With `using namespace M;` and
`using namespace N;`, each with a `g`, the target picks the one of its type
(`#!case OverAddressNamespaces`).  Two of the type wanted are two functions, and ambiguous (p4):

- in two namespaces (`#!case OverAddressNamespacesRefused`), or in one and the global namespace
  (`#!case OverAddressGlobalAndNamespaceRefused`);
- as an argument (`#!case OverAddressNamespacesArgumentRefused`), a cast's operand
  (`#!case OverAddressNamespacesCastRefused`), a template's argument
  (`#!case OverAddressNamespacesTemplateArgumentRefused`) or for a reference
  (`#!case OverAddressNamespacesReferenceRefused`);
- where a namespace's directives find both, `P::g` (`#!case OverAddressNamespacesQualifiedRefused`).

An `extern "C"` function declared in both is one function, and isn't (`#!case OverAddressCLinkage`).
A class's bases aren't overloads of one another: a name in the class hides them, and one base's is
taken (`#!case OverAddressBases`), but one that two bases have is ambiguous before the target is
looked at ([class.member.lookup] p7), static (`#!case OverAddressTwoBasesRefused`) or not
(`#!case OverAddressTwoBasesMemberRefused`), and in the class's own members
(`#!case OverAddressTwoBasesUnqualifiedRefused`).

A target with no overload of its type is refused, `int (*p)(double) = F` of `F(int)` and `F(long)`
(`#!case OverAddressNoMatchRefused`); and so is a use with no target, `auto p = F`
(`#!case OverAddressNoTargetRefused`).  There are no conversions between pointers to functions, so
the type must be the overload's exactly (p7).

A reference to a function takes the overload of its type wherever it is made: a global, a local, a
parameter, a result, and a member by its default initialiser or in a constructor's list
(`#!case OverFunctionReferences`).  `int (&&)(int)` binds to a function's name too, as a function is
always an lvalue and a reference to one binds to it either way ([dcl.init.ref] p5).  A function of
another type is refused, "A reference to int (char) doesn't bind to double (double)"
(`#!case OverFunctionReferenceOtherTypeRefused`,
`#!case OverFunctionReferenceMemberOtherTypeRefused`,
`#!case OverFunctionReferenceReturnedOtherTypeRefused`).  In a constructor's list a name is the
overload its base's or member's constructor, reference, array element or pointer to member wants
(`#!case OverFunctionNamesInConstructorList`).

An argument is the overload of its parameter's type, and a function that has no such parameter isn't
a candidate: `f`, `S::f` and `&S::f`, for a pointer, a reference and a pointer to member
(`#!case OverFunctionNameArguments`).

The name is looked for as a call's is.  In a nested class, `P` alone is the enclosing class's
static `P`, unless the nested class has one ([basic.lookup.unqual] p7,
`#!case OverAddressOfEnclosingClassFunction`); and `::Ov` and `N::Ov` are the namespace's though
the class has an `Ov` ([namespace.qual] p1, `#!case OverAddressOfQualifiedNamespaceFunction`).

An operator function's name is one of these names as well ([over.oper] p1).  `&operator+`,
`operator+` and `&N::operator-` are the overload of the type wanted, as a value, a reference, an
argument, a template's argument and a cast's operand (`#!case OverOperatorAddress`).  An operator
template's is its instance, `&operator+<char>` or one deduced
(`#!case OverOperatorAddressTemplate`), and a member's is a pointer to member, `&S::operator()`
(`#!case OverOperatorAddressMember`).  `auto p = &operator+` of two is refused
(`#!case OverOperatorAddressNoTargetRefused`), and so is `&N::operator+` where `N` has none
(`#!case OverOperatorAddressUndeclaredRefused`).  The parser gives an operator no symbol, so
[`CCPPOverloads::NamesOperator`] says whether such a name finds a function and
[`CCPPOverloads::AddNamedOperators`] in which namespaces.

## Overloaded operators

<!-- tests TestCppParserOperatorNames TestCppParserOperators OverOperatorNoClassOperandRefused
OverOperatorDefaultArgumentRefused OverOperatorArityRefused OverOperatorArityUnusedRefused
OverOperatorArityNonMemberRefused OverOperatorStaticMemberRefused OverOperatorInherited
OverOperatorImplicitAssignmentByName Operators OperatorChain
OverOperatorArityDeclaredOnlyRefused OverOperatorNoClassOperandDeclaredOnlyRefused
OverOperatorDefaultArgumentDeclaredOnlyRefused OverOperatorPostfixDeclaredOnlyRefused
OverOperatorFriendDeclaredOnlyRefused OverLiteralDeclaredOnlyRefused OverOperatorsDeclaredOnly
OverOperatorNameQualified OverOperatorNameQualifiedRefused OverOperatorNameDependent -->

A function named `operator@` is an *operator function*, and a function template so named is an
operator function template ([over.oper] p1).  `@` is one of `new`, `delete`, `new[]`, `delete[]`,
`+ - * / % ^ & | ~ ! = < >`, the compound assignments,
`<< >> <<= >>= == != <= >= && || ++ -- , ->* ->`, `()` and `[]`.  The unary and binary forms of
`+`, `-`, `*` and `&` may both be overloaded (p2).  `.`, `.*`, `::` and `?:` can't be (p3).

So `operator->*`, `operator->`, `operator,`, `operator()`, `operator[]`, `operator<<=` and
`operator new[]` are declared, while `operator.*`, `operator.`, `operator::`, `operator?`,
`operator...`, `operator)` and `operator]` don't parse (`#!case TestCppParserOperatorNames`).
`operator()`, `operator new`, `operator delete`, conversion functions (`operator int()`,
`explicit operator bool()`) and a defaulted `operator=` parse as members
(`#!case TestCppParserOperators`).  `operator new` and `operator delete` follow their own rules
([Basic Concepts](basic.md)), not this section's (p5).

An operator function is called by the operator it implements, or by its name: `s.operator-()`,
`operator!(s)` (p4, `#!case OverOperatorUnaryAndBinary`).  The copy assignment operator the compiler
declares is called by name as a declared one is: `s.operator=(t)`
(`#!case OverOperatorImplicitAssignmentByName`).

An operator function is a non-static member function, or a function that isn't a member with a
parameter of a class or enumeration type, or a reference to one (p6): `int operator+(int, int)` is
refused (`#!case OverOperatorNoClassOperandRefused`).  It is inherited as other members are: `d + 1`
calls a base's `operator+` (`#!case OverOperatorInherited`).

Its precedence, grouping and number of operands are the built-in operator's.  The identities of the
built-in operators (`++a` as `a += 1`) needn't hold, nor need an operand be an lvalue (p7).  It has
no default arguments, but for `operator()` (`#!case OverOperatorDefaultArgumentRefused`).  It has as
many parameters as its operator has operands, less one for a member (p8): a member
`operator+(int, int)` is refused (`#!case OverOperatorArityRefused`).

[`CCPPFunctionDeclarer::CheckOperatorSignature`] checks these where the function is declared:

- It has no default arguments.
- It has as many parameters as its operator has operands, a member's object being the first
  ([`CCPPFunctionDeclarer::OperatorOperands`]).  A member `operator+(int, int)` that nothing uses is
  refused (`#!case OverOperatorArityUnusedRefused`), and so is an `operator!` of two parameters that
  isn't a member (`#!case OverOperatorArityNonMemberRefused`).
- A member isn't `static` (p6): `static int operator-(S)` in a class is refused
  (`#!case OverOperatorStaticMemberRefused`).  `operator new` and `operator delete` are static
  members by their nature and aren't operator functions here.
- One that isn't a member has a parameter of a class or enumeration.
- A postfix `++` or `--` has an `int` as its extra parameter.

A name finds what any function's does (p4).  `B::operator+(s, 4)` is `B`'s, or an inline
namespace's of it, a using-declaration's, or, when `B` has none, one its using-directives reach;
`operator+(s, 4)` is looked for in the arguments' namespaces as well, and `(operator+)(s, 4)` isn't
(`#!case OverOperatorNameQualified`).  So `::operator+(s, 4)` with none in the global namespace is
refused (`#!case OverOperatorNameQualifiedRefused`).  In a template a qualified one is of those
declared before the template (`#!case OverOperatorNameDependent`).

An operator function that is only declared, and that nothing defines or calls, is held to these as
one that is defined is: what its declaration gets wrong is kept and said when the unit ends
([`CCPPFunctionDeclarer::OperatorError`]).  So an `operator!` of two parameters is refused
(`#!case OverOperatorArityDeclaredOnlyRefused`), an `operator-(int)` in an `extern "C"` block
(`#!case OverOperatorNoClassOperandDeclaredOnlyRefused`), one with a default argument
(`#!case OverOperatorDefaultArgumentDeclaredOnlyRefused`), a postfix `++` in a namespace whose
second parameter is a `char` (`#!case OverOperatorPostfixDeclaredOnlyRefused`), a friend
declaration's (`#!case OverOperatorFriendDeclaredOnlyRefused`) and a literal operator's parameters
(`#!case OverLiteralDeclaredOnlyRefused`).  Operator functions that are right and only declared,
templates among them, are taken (`#!case OverOperatorsDeclaredOnly`).

`#!case Operators` defines `+`, `+=`, `==`, `[]` and unary `-` as members and `*` as a function that
isn't a member, and uses each; `s << 2 << 3` chains a member `operator<<` returning `S&`
(`#!case OperatorChain`).

### What an operator function returns

<!-- tests OverOperatorReturnsReference OverOperatorReturnsReferenceUnary
OverOperatorReturnsReferenceLogical OverOperatorReturnsReferenceTypes
OverOperatorReturnsReferenceFunctions OverOperatorReturnsXvalue
OverOperatorAssignmentReturnsReference OverOperatorArrowStarReturns OverLiteralReturnsReference
OverOperatorReturnsValueAssignRefused OverOperatorReturnsConstAssignRefused
OverOperatorPostfixValueAssignRefused -->

An operator function's call is a call, so what it returns by reference is an lvalue ([expr.call]
p10), of a number or a pointer as of an object: with `int& operator+(int)`, `a + 1 = 5`,
`(a + 1)++`, `&(a + 1)` and `int& r = a + 1` reach the `int`
(`#!case OverOperatorReturnsReference`).  So do

- a unary one, `-a = 0` and `++-a` (`#!case OverOperatorReturnsReferenceUnary`), and `!`, `&` and
  `&&` (`#!case OverOperatorReturnsReferenceLogical`);
- a `double&` or a `long&` (`#!case OverOperatorReturnsReferenceTypes`), and a reference to a
  function or to a pointer to one, which is called (`#!case OverOperatorReturnsReferenceFunctions`);
- `=`, `+=` and `++` that return a number's reference
  (`#!case OverOperatorAssignmentReturnsReference`);
- `->*`, `p->*&M::x += 2`; and of one that returns an object, `(p->*&M::x)(3)` calls the object
  (`#!case OverOperatorArrowStarReturns`);
- a literal operator's, `5_r += 3` (`#!case OverLiteralReturnsReference`).

An `int&&` it returns is an xvalue, which an `int&&` binds (`#!case OverOperatorReturnsXvalue`).  A
value it returns is no lvalue, and isn't assigned (`#!case OverOperatorReturnsValueAssignRefused`,
`#!case OverOperatorPostfixValueAssignRefused`), nor is a `const int&`
(`#!case OverOperatorReturnsConstAssignRefused`).

### Unary and binary operators

<!-- tests OverOperatorUnaryAndBinary DereferenceObject CommaAndLogicalOverloads
TestCPP65IROverloadedComma TestCPP816OverloadedComma TestCPPOverloadsOperandsRightFirst -->

A prefix unary operator is a member with no parameter or a function that isn't a member with one
([over.unary] p1); a binary operator a member with one parameter or a function that isn't a member
with two ([over.binary] p1).  Which of the two forms is called, when both are declared, is
[overload resolution](#operators-in-expressions).  `#!case OverOperatorUnaryAndBinary` declares
unary and binary `-` as members, unary `*` as a member, and `!`, binary `*` and binary `&` as
functions that aren't members.  `*` of an object may return a value, an `int&` that is assigned
through and bound, or a `P&` whose member is changed (`#!case DereferenceObject`).  `operator,`,
`operator!` and `operator~` are called for `(a, b)`, `!a` and `~b`
(`#!case CommaAndLogicalOverloads`).

A comma with an object as an operand calls an `operator,` that takes its operands.  These are
called:

- a member;
- a function that isn't a member, with the object on either side (`(x, y)` and `(2, x)`);
- a `const` member, on a `const` object;
- one returning an object that is the left operand of the next comma;
- one in an argument, `Twice((s, 1))`.

Where no `operator,` takes the operands it is the built-in comma ([over.match.oper] p9): for an
object of a class with none, or for an `int` where the class's only one takes a `char*`.  This holds
in a `for` statement's third part too.  Both processors give the same answers
(`#!case TestCPP65IROverloadedComma`, `#!case TestCPP816OverloadedComma`).

The operands of an operator function that isn't a member are worked out right to left, as any call's
arguments are ([Expressions](expressions.md#order-of-evaluation)).  So an overloaded comma doesn't
keep the built-in operator's order: `Make(1) + Make(2)` and `(Make(3), Make(4))` make the second
operand first on both processors (`#!case TestCPPOverloadsOperandsRightFirst`).  C++14 leaves the
order of a call's arguments open ([expr.call] p8); g++ 13 makes the comma's left operand first, with
`-std=c++14` too.

Unary `&`, `&&` and `||` are on [Operators in expressions](#operators-in-expressions).

### Assignment

<!-- tests OverOperatorAssignmentHiddenRefused OverOperatorAssignmentNonMemberRefused
OverOperatorAssignmentVirtual OverOperatorCompoundNonMember OverOperatorCompoundMemberOrNot
OverOperatorEnumCompound OverOperatorEnumCompoundNumber OverOperatorCompoundArgumentRefused
OverAssignUsingBase OverAssignHiddenTemplateRefused -->

An assignment operator is a non-static member function with one parameter ([over.ass] p1):
`S& operator=(S&, int)` that isn't a member is refused
(`#!case OverOperatorAssignmentNonMemberRefused`).  Every class has a copy assignment operator,
declared by the compiler if not by the class ([class.copy] p18), and it hides a base's `operator=`:
with `B::operator=(int)`, `d = 5` of a `D` is refused
(`#!case OverOperatorAssignmentHiddenRefused`), while `d.B::operator=(5)` works
(`#!case OverOperatorInherited`).  A base's `operator=` template is hidden as well
(`#!case OverAssignHiddenTemplateRefused`).  `using B::operator=;` brings the base's into the class, those
the compiler declares for it among them, beside the class's own copy and move: `s = b` then assigns
`s`'s `B` part (`#!case OverAssignUsingBase`).  An assignment operator may be virtual (p2), and `*p = 98` through
a `B*` calls a derived class's overrider.  An `operator=` may return anything: `t = 5` returning an
`int` (`#!case OverOperatorAssignmentVirtual`).

A compound assignment operator is one of the others, a member or not: `S& operator+=(S&, int)`, a
template's `operator*=`, and one whose left operand is a number, `int& operator<<=(int&, const S&)`
(`#!case OverOperatorCompoundNonMember`).  The class's own and those that aren't members are
candidates together (`#!case OverOperatorCompoundMemberOrNot`).  An enum's value has them too,
`f |= Y` by `F& operator|=(F&, F)` (`#!case OverOperatorEnumCompound`), or with a number on either
side (`#!case OverOperatorEnumCompoundNumber`).  Where none takes the right operand it is refused
(`#!case OverOperatorCompoundArgumentRefused`).

### Function call

<!-- tests OverOperatorCallDefaultArgument OverOperatorCallNonMemberRefused CallOperator
CallOperatorOnCopy -->

`operator()` is a non-static member function with any number of parameters, and may have default
arguments ([over.call] p1).  `obj(args)` calls the `operator()` overload resolution chooses
([Calls of objects](#calls-of-objects)).  With `operator()(int a, int b = 2)` and `operator()()`,
`s(1)`, `s(3, 3)` and `s()` each call the one that fits (`#!case OverOperatorCallDefaultArgument`);
an `operator()` that isn't a member is refused (`#!case OverOperatorCallNonMemberRefused`).
`a(5, 6)` calls a `const` member with two arguments (`#!case CallOperator`), and so does a call of
an object made by other operator functions, `c(10, 20)` of `c = -(b * 2)`
(`#!case CallOperatorOnCopy`).

### Subscripting

<!-- tests OverOperatorSubscript OverOperatorSubscriptNonMemberRefused
OverOperatorSubscriptBracedList -->

`operator[]` is a non-static member function with one parameter, and `x[y]` (or `x[{...}]`) is
`x.operator[](y)` ([over.sub] p1).  It overloads on `const` and on its parameter's type: `s[1] = 1`
assigns through `int& operator[](int)`, `cs[1]` of a `const` reference calls the `const` one, and
`s["x"]` an `operator[](const char*)` (`#!case OverOperatorSubscript`).  One that isn't a member is
refused (`#!case OverOperatorSubscriptNonMemberRefused`).  A list in braces is an argument too:
`s[{2}]` passes 2 (`#!case OverOperatorSubscriptBracedList`).

### Class member access

<!-- tests OverOperatorArrowChain OverOperatorArrowNonMemberRefused ArrowReturnsObject
OverOperatorArrowResultRefused -->

`operator->` is a non-static member function with no parameters, and `x->m` is `(x.operator->())->m`
([over.ref] p1).  What it returns is used with `->` again: a pointer gives its member, and an object
of a class calls that class's `operator->` in turn, until a pointer is given ([over.match.oper] p8).
`p->v` through `A* operator->()`, and `q->v` and `q->F()` through `P& operator->()` whose `P` then
gives an `A*` (`#!case OverOperatorArrowChain`); `q->v++` through a `P` returned by value
(`#!case ArrowReturnsObject`).  One that isn't a member is refused
(`#!case OverOperatorArrowNonMemberRefused`), and one that returns neither a pointer nor such an
object is refused where it is used, *"operator-> must return a pointer, or an object whose
operator-> does"* (`#!case OverOperatorArrowResultRefused`).

### Increment and decrement

<!-- tests OverOperatorIncrement OverOperatorIncrementLongRefused PostfixOnObjects
OverOperatorEnumIncrement OverOperatorEnumPostfixRefused -->

`operator++` as a member with no parameter, or a function that isn't a member with one, is prefix
`++`; as a member with one `int` parameter, or a function that isn't a member with a second `int`,
it is postfix `++`, and `a++` passes it 0 ([over.inc] p1).  Called by name, it is given what is
written.  `--` is the same (p2).  `#!case OverOperatorIncrement` shows prefix and postfix `++` as
members, prefix and postfix `--` as functions that aren't, `s.operator++(4)` passing 4, and
`(++s).v` of the returned reference.  A postfix one whose extra parameter isn't an `int`,
`operator++(long)`, is refused (`#!case OverOperatorIncrementLongRefused`).  `s++`, `++s` and `s--`
each call their own (`#!case PostfixOnObjects`).

An enum's value has no built-in `++`, but one that isn't a member may take it, `E& operator++(E&)`
and `E operator++(E&, int)` (`#!case OverOperatorEnumIncrement`); `e++` with only the first is
refused (`#!case OverOperatorEnumPostfixRefused`).

## Built-in operators as candidates

<!-- tests BuiltinOperatorsOnObjects BuiltinOperatorObjectNoConversionRefused
BuiltinOperatorObjectTwoConversionsRefused BuiltinOperatorPointerObjectTimesRefused
OverBuiltDereferenceConversion OverBuiltDereferenceNoPointerRefused
OverBuiltDereferenceAmbiguousRefused OverBuiltSubscriptConversion OverBuiltSubscriptNoPointerRefused
OverBuiltSubscriptAmbiguousRefused -->

Each built-in operator is a set of candidate functions, one for each type it takes.  They are used
only in the overload resolution of an operator ([over.built] p1).  Some of them:

- For every pair of *promoted arithmetic types* `L` and `R`, an `LR operator+(L, R)`, where `LR` is
  the type the usual arithmetic conversions give; and the comparisons alike (p2, p12).  The
  promoted arithmetic types are the floating types and the integer types that integral promotion
  leaves as they are: `int` and `long`, but not `char`.
- For every object type `T`, `T& operator*(T*)` (p6); and for every function type,
  `T& operator*(T*)` too (p7).
- `T* operator+(T*, std::ptrdiff_t)` and its kin, for pointer arithmetic (p13).
- `operator%`, `&`, `^`, `|`, `<<` and `>>`, for pairs of promoted integral types (p17).
- The assignments, for an arithmetic left operand and a promoted arithmetic right one (p18).

So a class object reaches a built-in operator through a conversion function to a type the operator
takes.

`#!case BuiltinOperatorsOnObjects` shows the arithmetic, shift, bitwise, comparison and logical
operators, pointer arithmetic and compound assignments on objects of classes with `operator int()`,
`operator long()` and `operator int*()`: `t + 1`, `t * t`, `t - u` in `long` and `t / 2.0`; `q + 1`
and `q - p` as pointers; and `x += t` and `p += t`.  It is refused when no conversion gives a type
the operator takes: a class with none (`#!case BuiltinOperatorObjectNoConversionRefused`), and
`q * 2` of a class that converts only to a pointer
(`#!case BuiltinOperatorPointerObjectTimesRefused`).  It is refused when two conversions give types
it takes, `x + 1` with `operator int()` and `operator double()`
(`#!case BuiltinOperatorObjectTwoConversionsRefused`).

`*` of a class with no `operator*` is the built-in `*` of the pointer its conversion function gives:
an lvalue to add to and bind `int&` to for an `int*`, a function to call for a function pointer; and
a class's own `operator*` is chosen before its conversion (`#!case OverBuiltDereferenceConversion`).
It is refused for a class whose conversion is to no pointer
(`#!case OverBuiltDereferenceNoPointerRefused`), and for one with conversions to two pointer types
(`#!case OverBuiltDereferenceAmbiguousRefused`).  The unary operators on objects are on
[Operators](operators.md#operands-of-class-type).

`[]` is the same, through `T& operator[](T*, std::ptrdiff_t)` and its reverse (p13): `q[i]` of a
class with no `operator[]` is the built-in `[]` of the pointer its conversion function gives, an
lvalue to add to and bind `int&` to, either way round (`1[q]`); an index whose class converts to an
integer is taken too; and a class's own `operator[]` is chosen before its conversion
(`#!case OverBuiltSubscriptConversion`).  It is refused for a class whose conversion is to no
pointer (`#!case OverBuiltSubscriptNoPointerRefused`), and for one with conversions to two pointer
types (`#!case OverBuiltSubscriptAmbiguousRefused`).

The compiler considers these candidates only after the operator functions, and only if none takes
the operands ([Operators in expressions](#operators-in-expressions)).

## User-defined literals

<!-- tests OverLiteralOperators OverLiteralBadParametersRefused
LexUserDefinedLiteralBadParametersRefused LiteralOperators LiteralOperatorRaw LiteralOperatorForms
LiteralOperatorMissing OverLiteralConstexpr OverLiteralUsing OverLiteralUsingOtherBlockRefused
OverLiteralOperatorNamed TestCPPOverloadsLiteralOperatorForms -->

A function named `operator"" X` (or `operator""X`) is a *literal operator*, and a function template
so named a *literal operator template*; `X` is its *literal suffix identifier* ([over.literal] p1,
p2).  How a user-defined literal such as `12_k` finds and calls one is on
[Lexical Conventions](lexical.md#user-defined-literals).  A literal operator's parameters are one of
these lists (p3):

| Parameters | Called for |
|---|---|
| `const char*` | An integer or floating literal's characters: the *raw* literal operator (p4) |
| `unsigned long long` | An integer literal's value |
| `long double` | A floating literal's value |
| `char`, `wchar_t`, `char16_t` or `char32_t` | A character literal of that type |
| `const char*, std::size_t`, and the `wchar_t`, `char16_t` and `char32_t` pointers | A string literal and its length |

A literal operator template has no parameters and one template parameter, a pack of `char` values.
An integer or floating literal's characters are given to that pack (p5).

These cases call each kind:

- `#!case OverLiteralOperators`: `1_k`, `1.5_f`, `"abc"_s` with a length of 3, `'x'_c`, `12_raw`
  given `"12"`, and `123_t` given three characters.
- `#!case LiteralOperators`: `2_k` returning a `long long`, `5.0_half` returning a `long double`,
  `"abcd"_len` and `'c'_c`.
- `#!case LiteralOperatorRaw`: a raw operator counting the characters of `12345_digits` and
  `0x1F_digits`, and a template's `sizeof...(C)`.
- `#!case LiteralOperatorForms`: a literal operator returning a class, `"ab" "cd"_len` of joined
  strings, `L"xyz"_wlen` with a `const wchar_t*`, and `1.25_raw` given `"1.25"`.

A literal operator with a parameter of another type, `int`, is refused
(`#!case OverLiteralBadParametersRefused`, `#!case LexUserDefinedLiteralBadParametersRefused`).  So
is a literal with no literal operator of its suffix, `12_nothere` (`#!case LiteralOperatorMissing`).

Otherwise a literal operator is an ordinary function, looked up and overloaded as one (p7): it may
be `inline` or `constexpr`, so `4_k` of a `constexpr` one is a constant expression, an array's bound
and a `static_assert`'s condition; and several of one suffix overload, `1.5_k` and `0x10_k` calling
the `long double` one and the `unsigned long long` one (`#!case OverLiteralConstexpr`).  A literal
operator in a namespace is found by a literal in that namespace, and where a using-directive or a
using-declaration of it is in reach (`#!case OverLiteralUsing`), not after the block that has one
(`#!case OverLiteralUsingOtherBlockRefused`).  It is called by its name too, `operator"" _k(5ull)`
or `N::operator"" _m(7)`, and `&operator"" _k` is its address (`#!case OverLiteralOperatorNamed`).

The compiler differs here.  It accepts these, which C++14 refuses: a default argument on a literal
operator's parameter (p3); a literal operator that is a class's member (p2); one declared
`extern "C"` (p6); a literal operator template with parameters,
`template<char...> int operator"" _j(const char*)`, or whose template parameter isn't a `char` pack,
`template<class T> int operator"" _j()` (p5) (`#!case TestCPPOverloadsLiteralOperatorForms`).  g++
refuses all but the first.

## Left to the implementation

<!-- tests TestCPPOverloadsPromotionsByProcessor -->

Clause 13 leaves nothing to the implementation: the transformations it describes are only a way of
saying which function is chosen, and an implementation needn't make them ([over.match.funcs] p1).
What does differ is the processor, as a promotion's result depends on the size of `int`
([Standard Conversions](conversions.md#integral-promotions)).  With overloads `f(int)`,
`f(unsigned int)`, `f(long)` and `f(unsigned long)`:

| Argument | W65C816 | 65C64 |
|---|---|---|
| `unsigned short` | `f(unsigned int)` | `f(int)` |
| `wchar_t`, `char16_t` | `f(unsigned int)` | `f(int)` |
| `char32_t` | `f(unsigned long)` | `f(unsigned int)` |

`#!case TestCPPOverloadsPromotionsByProcessor` makes each call on both processors, and
`#!case ConvPromotionOverload` on [Standard Conversions](conversions.md) shows the first two rows
too.  So a call of `f(int)` and `f(unsigned int)` with an `unsigned short` argument is a promotion
on both processors, but calls a different function on each, and a call that is ambiguous on one
processor may not be on the other.

## Where the compiler differs

<!-- tests TestCPPOverloadsRvalueToReference -->

The compiler accepts these, which C++14 refuses:

- A class rvalue bound to an lvalue reference that isn't `const`: `F(S{3})`, `F(Make())` and
  `F(std::move(s))` of an `F(S&)`, and `S& r = S{3};`, as MSVC takes them
  (`#!case TestCPPOverloadsRvalueToReference`; [over.ics.ref] p3, [dcl.init.ref] p5).  As in MSVC it
  is the last resort, ranked below every conversion C++ allows
  ([Ranks the compiler uses](#ranks-the-compiler-uses)): an overload beside it taking the argument
  by value, by `const S&` or `S&&`, or by a user-defined conversion is chosen first, and between two
  that need it the nearer base's, `F(A&)` and `F(B&)` calling `F(B&)` for a `B`
  (`#!case TestCPPOverloadsRvalueToReference`) (MSVC 14.29's answers; finding 43 of
  [differential testing](../design/differential.md#findings) found `F(A)` beside `F(B&)` losing).
- Two user-defined conversion sequences that use different functions, told apart by their second
  conversions ([User-defined and ellipsis conversions](#user-defined-and-ellipsis-conversions)).
- An operator function where C++14 finds it ambiguous with a built-in operator
  ([Operators in expressions](#operators-in-expressions)).
- A default argument found twice that made the function viable
  ([Best viable function](#best-viable-function)).
- Literal operators declared with a default argument, as members, `extern "C"`, or as templates of
  the wrong form ([User-defined literals](#user-defined-literals)).
- A string literal for a `char*`, `char* p = "x"`
  ([Ranks the compiler uses](#ranks-the-compiler-uses)).

It refuses these, which C++14 takes:

- `(&f)(args)` of an overloaded `f` ([Calls of named functions](#calls-of-named-functions)).
- A call that both a class's member template and a base's with the same parameters take, though a
  using-declaration's is hidden
  ([Function templates among the candidates](#function-templates-among-the-candidates)).
- A reference to a function bound to what one of two conversion functions gives, where only the kind
  of reference tells them apart ([Best viable function](#best-viable-function)).

## Not supported

Every part of clause 13 is supported, with the differences above.  The conversion of an operand of
`?:`, which uses this clause's rules ([over.match.oper] p1), is on
[Operators](operators.md#class-operands).
