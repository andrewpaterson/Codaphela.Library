# Declarators

Clause 8 of C++14 as the compiler takes it: how a declarator gives a name its type (pointers,
references, pointers to members, arrays and functions); how a declaration that could be read two
ways is read; default arguments; function definitions with `= default` and `= delete`; and
initialisation: zero, default and value initialisation, aggregates, character arrays, references
and lists in braces, with the narrowing conversions a list refuses.  Each rule is said in the
page's own words with its N4140 section, and beside it the cases that show it.

What a declaration's specifiers mean (`const`, `auto`, `constexpr`, `typedef`, linkage) is on
[Declarations](declarations.md); the conversions an initialiser makes on
[Standard Conversions](conversions.md); which constructor a list or a value picks on
[Overloading](overloading.md); constructors, destructors, member initialisers and the lifetime of
temporaries on [Special Member Functions](special.md).  How references, arrays and pointers to
members are laid out in memory is on [Data Layout](data.md).

The two processors differ here where `int` does: it is 16 bits on the W65C816 and 32 on the 65C64
([Data Layout](data.md#fundamental-types)).  So some conversions in braces narrow on one processor
and not the other ([Narrowing](#narrowing)), and the largest array differs
([Largest array](#largest-array)).  Every case on this page returns the same value on
both.  What C++14 leaves to the implementation is gathered in
[Left to the implementation](#left-to-the-implementation), and where the compiler differs from
C++14 in [Where the compiler differs](#where-the-compiler-differs).

## Declarators and type names

<!-- tests DclTypeNames TestCPP65IRFunctionsReturningFunctions -->

A simple declaration is specifiers, then one or more declarators, each with an optional
initialiser.  Each declarator is taken as if it were declared alone with the same specifiers
([dcl.decl] p3): in `int *a, b, *c;` only `a` and `c` are pointers (`#!case DclPointers`).  A
declarator is read from its name outwards: `*` makes a pointer, `&` and `&&` a reference, `C::*`
a pointer to a member, `[n]` an array and `(parameters)` a function, with brackets to bind them
otherwise ([dcl.meaning] p6).  `int* a[3]` is an array of three pointers, `int (*a)[3]` a pointer to
an array of three; `int* f()` is a function returning a pointer, `int (*f)()` a pointer to a
function.  Brackets round the name alone change nothing: `int (Bracketed)(int a)` and
`int ((Twice))(int a)` are functions (`#!case TestCPP65IRFunctionsReturningFunctions`).

A function may return a pointer to a function or to a member without a typedef:
`int (*Pick(int i))(int)` takes an `int` and returns an `int (*)(int)`, as a free function, a
member function and a static one (`#!case TestCPP65IRFunctionsReturningFunctions`,
`#!case AccessMemberPointerResults`).

A type is named where no object is declared (in a cast, `sizeof`, `new`, a template argument) by a
declaration with the name left out, a *type-id* ([dcl.name] p1).  The type is the one the
declarator would give the name: `int (*)[3]` is a pointer to an array of three `int`, `int* [3]`
an array of three pointers, `int (*)(double)` a pointer to a function.  A typedef names the same
type as the type-id it stands for ([dcl.name] p2): with `typedef int Row[3]`, `Row*` is
`int (*)[3]`, and a cast to a pointer to a function or to an array works as written
(`#!case DclTypeNames`).

### Types that can't be

<!-- tests DclForm* -->

There is no pointer to a reference, reference to a reference or to `void`, array of references, of
`void` or of functions, pointer to a member that is `void` or a reference, or function that returns
an array or a function ([dcl.ptr] p4, [dcl.ref] p1, p5, [dcl.array] p1, [dcl.mptr] p3, [dcl.fct] p8).
Nor is there a parameter, a variable or a member of `void`; `(void)` alone is no parameters.

A declaration of one is refused whether or not anything uses it:

- a typedef or an alias, in a namespace, a class or a block
  (`#!case DclFormTypedefPointerToReferenceRefused`, `#!case DclFormTypedefArrayRefused`,
  `#!case DclFormTypedefArrayOfReferencesRefused`, `#!case DclFormTypedefMemberPointerRefused`,
  `#!case DclFormAliasReferenceToVoidRefused`, `#!case DclFormMemberTypedefRefused`,
  `#!case DclFormLocalRefused`), a typedef of another's type too
  (`#!case DclFormTypedefOfTypedefRefused`);
- a function's parameters, and theirs (`#!case DclFormParameterRefused`,
  `#!case DclFormParameterOfParameterRefused`, `#!case DclFormParameterVoidRefused`), and what it
  returns (`#!case DclFormReturnsArrayRefused`, `#!case DclFormTrailingReturnRefused`);
- a variable declared `extern` (`#!case DclFormExternRefused`), and a member of a class nothing uses
  (`#!case DclFormMemberFunctionRefused`);
- a member of a class template's instance, the instance made or not used beyond that
  (`#!case DclFormInstanceRefused`).

`#!case DclFormsTaken` has the types near these that can be.  A function template that has no
instance isn't asked, as C++14 lets a compiler leave it ([temp.res] p8).
[`CCPPUnit::CheckDeclaredTypes`] is asked of each declaration, and [`CCPPDeclarators::CheckForm`]
goes through its type without working out bounds or laying out classes.

## Ambiguity resolution

<!-- tests DclAmbiguityFunctionOrObject DclAmbiguityStatement DclAmbiguityTypeId
DclAmbiguityInitialisers DclAmbiguityParameterInBrackets DclAmbiguityValueInBrackets
DclAmbiguityValueInBracketsArgument DclAmbiguityValueInBracketsInitialiser
DclAmbiguityValueInBracketsTemplate DclAmbiguityValueInBracketsMember
DclAmbiguityValueInBracketsOperator DclAmbiguityValueInBracketsList
DclAmbiguityValueInBracketsScalar DclAmbiguityFunctionTypeCast
DclAmbiguityFunctionTypeCastRefused DclAmbiguityFunctionTypeCallRefused DclInitMemberBrackets
DclInitMemberBracketsNames DclInitMemberBracketsTemplate DclAmbiguityMemberFunction
DclInitMemberBracketsRefused DclInitMemberBracketsTypeRefused -->

A declaration whose initialiser is in brackets can sometimes be read as a function's declaration
with a parameter list.  Whatever can be a declaration of a function is one ([dcl.ambig.res] p1):

| Declaration | Is |
|---|---|
| `S x(int(a));` | A function `x` taking an `int` named `a`, returning `S` |
| `S w(S());` | A function `w` taking a pointer to a function returning `S` |
| `S y((int)a);` | An object made from `a`: `(int)a` can't be a parameter |
| `S z(int(ga) + 1);` | An object: no parameter goes on with `+` |
| `S p(int(a) * 2);`, `S t(S(a).Plus(1));` | Objects |
| `S (w)(7);`, `Int (k)(a + 1);` | Objects whose names are in brackets |
| `Int f(Int(a));` | A function, `Int` being a type |

(`#!case DclAmbiguityFunctionOrObject`, `#!case DclAmbiguityInitialisers`.)  A statement that may be
an expression or a declaration is a declaration (`int(x);` declares `x`, `T(b)(4);` makes `b`),
and one that can't be, `T(a)->m = 7;` or `int(Call(3));`, is an expression
(`#!case DclAmbiguityStatement`); the rules for statements are on
[Statements](statements.md#expression-or-declaration).

A variable of a class or a namespace that is defined outside it is read the same way: `K X::k(4);`
makes the static data member `k` from 4 (`#!case DclInitMemberBrackets`), a class template's too
(`#!case DclInitMemberBracketsTemplate`).

- The names in the parentheses are looked up in the class first.  With `typedef int n;` outside `X`
  and a member `static const int n = 7;` in it, `K X::k(n);` is the object made from 7
  (`#!case DclInitMemberBracketsNames`).
- What can be read as parameters makes it a function: `int X::f(n) { ... }` with `n` a type of
  `X`'s, or a member declared by a function's type, `static F h;`
  (`#!case DclAmbiguityMemberFunction`).
- An error in the parentheses is given as the initialiser's (`#!case DclInitMemberBracketsRefused`,
  `#!case DclInitMemberBracketsTypeRefused`).

Where a type-id and an expression look alike, as a template argument or in `sizeof`, what can be a
type is one ([dcl.ambig.res] p2): `Holder<int()>` is given the type of a function returning `int`,
not the value `int()` (`#!case DclAmbiguityTypeId`).

`(A())` begins a cast to the type of a function returning `A` only where an operand of the cast
follows it ([expr.cast] p2, [`CCPPParser::IsOperandAhead`]).  Where none does it is an `A()` in
parentheses:

- the argument of `S a((A()));` (`#!case DclAmbiguityValueInBrackets`) or of a call
  (`#!case DclAmbiguityValueInBracketsArgument`);
- an initialiser (`#!case DclAmbiguityValueInBracketsInitialiser`), in a template too
  (`#!case DclAmbiguityValueInBracketsTemplate`), or an element of a list
  (`#!case DclAmbiguityValueInBracketsList`);
- before `.` and `[` (`#!case DclAmbiguityValueInBracketsMember`), `==` and `?`
  (`#!case DclAmbiguityValueInBracketsOperator`), and a comma
  (`#!case DclAmbiguityValueInBracketsScalar`).

`(A()) + 1` and `(A())(3)` are casts of `+1` and `(3)` to a function's type, which is refused
(`#!case DclAmbiguityFunctionTypeCastRefused`, `#!case DclAmbiguityFunctionTypeCallRefused`).  A
cast to a pointer or a reference to a function is taken (`#!case DclAmbiguityFunctionTypeCast`).

A parameter's declarator in parentheses is read the same way ([dcl.ambig.res] p7): with `T` a type,
`int f(int(T))` takes a pointer to a function taking a `T`, and `int g(int(x))` an `int` named `x`
(`#!case DclAmbiguityParameterInBrackets`).

## Pointers

<!-- tests DclPointers DclConstPointerAssignedRefused DclPointerToConstWrittenRefused
DclPointerToReferenceRefused -->

`*` followed by `const` or `volatile` makes a pointer that is itself `const` or `volatile`; the
qualifiers before the `*` belong to what is pointed to ([dcl.ptr] p1).  So `int* const cp` can't
be pointed elsewhere but writes through `*cp`, `const int* pc` can be pointed elsewhere but not
written through, and `int* const* pcp` points to a `const` pointer.  `decltype(*pc)` is
`const int&` (`#!case DclPointers`).  Assigning to a `const` pointer is refused
(`#!case DclConstPointerAssignedRefused`), and so is writing through a pointer to `const`
(`#!case DclPointerToConstWrittenRefused`).

There are no pointers to references: `int&* p` is refused ([dcl.ref] p5,
`#!case DclPointerToReferenceRefused`).  A pointer is 4 bytes on both processors
([Data Layout](data.md#pointers-and-references)).

## References

<!-- tests DclReferences DclReferenceNoInitialiserRefused DclReferenceToVoidRefused
DclArrayOfReferencesRefused DclReferenceToReferenceRefused DclConstReferenceQualifierRefused
RvalueDistinctType DclReferenceCvThroughTypedef TestCPPOverloadsArrayReference
DclReferenceToVoidSubstituted DclReferenceToVoidParameterRefused -->

`&` makes an lvalue reference and `&&` an rvalue reference ([dcl.ref] p1, p2); the two are different
types, so `int&` and `int&&` are told apart by a template's specialisations
(`#!case RvalueDistinctType`).  A reference names the object it is bound to: assigning through it,
taking its address, or passing it on reaches that object.  A reference to an array keeps the array's
bound, so `sizeof` of an `int (&ra)[3]` is the array's, and a reference to a pointer repoints the
pointer (`#!case DclReferences`).  An array passed to a parameter `int (&r)[3]` binds the array
itself, not a pointer to its first element (`#!case TestCPPOverloadsArrayReference`).  How a
reference is bound is under [Binding references](#binding-references).

Refused:

- A reference with no initialiser ([dcl.ref] p5, `#!case DclReferenceNoInitialiserRefused`), but for
  a parameter, a return type, a class member, and an `extern` declaration.
- A reference to `void` ([dcl.ref] p1, `#!case DclReferenceToVoidRefused`), a parameter's too
  (`#!case DclReferenceToVoidParameterRefused`).  Where a template's argument would make one, the
  template is taken out of the call, or the specialisation doesn't match
  (`#!case DclReferenceToVoidSubstituted`).
- A reference to a reference, `int& & r` ([dcl.ref] p5, `#!case DclReferenceToReferenceRefused`),
  and an array of references (`#!case DclArrayOfReferencesRefused`).
- `const` or `volatile` after the `&`, `int& const r` ([dcl.ref] p1,
  `#!case DclConstReferenceQualifierRefused`).  The same qualifier brought in by a typedef is
  ignored: with `typedef int& A`, `const A r = i;` is an `int&`
  (`#!case DclReferenceCvThroughTypedef`).

### Reference collapsing

<!-- tests ReferenceCollapsing -->

A reference to a reference can be formed through a typedef, a template parameter or `decltype`, and
is then collapsed into one ([dcl.ref] p6): an lvalue reference to either kind of reference is an
lvalue reference, and an rvalue reference to a reference is that reference.  So with
`typedef int& LRef` and `typedef int&& RRef`, `LRef&`, `LRef&&` and `RRef&` are `int&`, and `RRef&&`
is `int&&` (`#!case DclReferences`); `T&&` with `T` an `int&` is `int&`
(`#!case ReferenceCollapsing`).  This is what makes a
[forwarding reference](templates-deduction.md#forwarding-references) work.

## Pointers to members

<!-- tests DclMemberPointers DclMemberPointerToStaticRefused DclMemberPointerToConstFunctionRefused
DclMemberPointerConst DclMemberPointerConstAssignedRefused AccessMemberPointerResults -->

`C::*` makes a pointer to a member of the class `C` ([dcl.mptr] p1): `int S::* pa` points to an
`int` member, `int (S::*pf)()` to a member function, and `int (S::*pg)() const` to a `const` one.
`&S::a` is such a pointer, and `s.*pa` and `(s.*pf)()` reach the member of an object `s`.  A
`const` member gives a pointer to a `const` member, `const int S::*`; `int S::*` is a type of its
own, not `int*`; and a pointer to a member function keeps the function's `const`, so
`int (S::*)()` and `int (S::*)() const` are different types.  Pointers to members may be held in
arrays and named by a typedef (`#!case DclMemberPointers`).

A static member isn't reached through an object, so `&S::s` of a static member is a plain
pointer, `int*`, and a pointer to a member can't point to one ([dcl.mptr] p3,
`#!case DclMemberPointerToStaticRefused`).  A `const` member function's address isn't converted to
a pointer to a member function that isn't `const` (`#!case DclMemberPointerToConstFunctionRefused`).

`int S::* const pc` is a `const` pointer to a member: it is read, and copied into one that isn't
`const`, but not assigned (`#!case DclMemberPointerConst`,
`#!case DclMemberPointerConstAssignedRefused`).  What `.*` and `->*` do is on
[Operators](operators.md); a pointer to a member's bits are on
[Data Layout](data.md#pointers-to-members).

## Arrays

<!-- tests DclArrays DclArrayNegativeBoundRefused DclArrayZeroBoundRefused DclArrayOfVoidRefused
DclArrayOfFunctionsRefused DclArraySecondBoundMissingRefused DclArrayNoBoundNoInitialiserRefused
DclArrayAssignedRefused FunctionPointerArray -->

`[n]` makes an array of `n` elements ([dcl.array] p1).  The bound is a constant expression of an
integer type greater than zero: a `const int`, an enumerator, `sizeof`, or a `constexpr` call, as in
`char sized[gSize * 2 + Five]` (`#!case DclArrays`).  A bound that is negative
(`#!case DclArrayNegativeBoundRefused`), zero (`#!case DclArrayZeroBoundRefused`), not a constant
(a variable: the compiler has no variable length arrays) or not an integer (`int a[2.5]`) is
refused.  The elements can't be `void` (`#!case DclArrayOfVoidRefused`), functions
(`#!case DclArrayOfFunctionsRefused`), references, or objects of an abstract class.  An array of
pointers to functions is written with the pointer's type, by typedef or in full
(`#!case FunctionPointerArray`).

Arrays of arrays are multidimensional arrays, stored a row after another: in `int m[2][3]`, `m[1]`
is an `int[3]` and `m[1][2]` its last element; `&m` is an `int (*)[2][3]`, and `m` converted to a
pointer is an `int (*)[3]` to its first row ([dcl.array] p3, p7).  An array of `const` elements is
an array of `const`: `decltype(c[0])` of a `const int c[2]` is `const int&`.  `sizeof` an array is
its elements' bytes, with nothing between them (`#!case DclArrays`).

An array isn't assigned: `a = b;` of two arrays is refused ([dcl.array] p5,
`#!case DclArrayAssignedRefused`), and so is an array initialised from another array,
`int a[2] = b;` ([dcl.init] p17).  An array inside a class is copied with it.

### Arrays of unknown bound

Only the first bound may be left out: `int n[][2] = {...}` is taken and `int a[2][]` refused
([dcl.array] p3, `#!case DclArraySecondBoundMissingRefused`).  A bound left out is worked out from
the initialiser's elements: `int a[] = { 1, 2, 3 }` has three, `int n[][2]` with three pairs is
`int[3][2]`, and a typedef of an array of unknown bound takes its bound from each initialiser it is
used with (`#!case DclArrays`).  With no initialiser the bound must be given
(`#!case DclArrayNoBoundNoInitialiserRefused`), but an `extern` array may be declared without one
and used before it is defined with one: `extern int gLater[];`, then `int gLater[3] = {...}`, after
which `sizeof(gLater)` is the whole array's.

A parameter's array type becomes a pointer, so a parameter may have no first bound either
([Functions](#parameter-lists)).  A pointer or a reference to an array of unknown bound,
`int (*p)[]`, is refused, which C++14 takes as a type ([Where the compiler
differs](#where-the-compiler-differs)).

### Largest array

<!-- tests TestCPPDclLargestArray -->

C++14 leaves how big an array may be to the implementation.  The compiler sets no limit of its own
on an array with static storage, but [`size_t`] is `unsigned int`, 16 bits on the W65C816:

| | W65C816 | 65C64 |
|---|---|---|
| A global or static array | Any size the memory holds; `char ga[100000]` works, reached by a `long` index | Any size the memory holds |
| `sizeof` of 65536 bytes or more | Given modulo 65536: `sizeof` of `char ga[0x30000]` is 0 | Right |
| A local array | Its frame is at most 48KB: `char a[50000]` is refused | `char a[100000]` works |

(`#!case TestCPPDclLargestArray`.)  On the W65C816 an `int` index reaches 32767 elements at most,
so a bigger array is indexed by a `long`.  The frame's limit is on
[Calling Conventions](calling.md#w65c816s-frames), and `sizeof` beyond 65535 on
[Operators](operators.md#sizeof).

## Functions

<!-- tests DclFunctionTypes DclFunctionReturnsArrayRefused DclFunctionReturnsFunctionRefused
DclVoidParameterWithOthersRefused DclVoidParameterNamedRefused
DclFunctionRedeclaredDifferentReturnRefused DclFunctionsByTypedef DclFunctionByTypedefInBlock
TestCppParserParameterCounts DclFunctionTypeOfPointedConst DeclaratorFunctionReturnsConst
DeclaratorFunctionReturnsConstPointerRefused DeclaratorFunctionReturnsConstMemberRefused -->

`(parameters)` after a name makes a function ([dcl.fct] p1).  A function's type is its return type
and its parameters' types, adjusted as below, with whether it is variadic ([dcl.fct] p5).  A
parameter's own `const` isn't in it, and `const` of what it points or refers to is: `int (char&)`
and `int (const char&)` are two types ([`SCPP65Type::Equals`],
`#!case DclFunctionTypeOfPointedConst`).  `const` of the return type is in it as well:
`const int ()` isn't `int ()` ([dcl.fct] p7, `#!case DeclaratorFunctionReturnsConst`), and a pointer
to one doesn't point to the other (`#!case DeclaratorFunctionReturnsConstPointerRefused`).  Every
declaration of one function agrees on all of them: a second declaration with another return type is
refused (`#!case DclFunctionRedeclaredDifferentReturnRefused`), as the return type doesn't tell
overloads apart.  A function returns no array and no function, even through a typedef ([dcl.fct] p8,
`#!case DclFunctionReturnsArrayRefused`, `#!case DclFunctionReturnsFunctionRefused`); it returns a
pointer to one instead (`int (*Returned(int which))(int)`, `#!case DclFunctionTypes`).

A typedef or alias of a function type declares functions: `Binary Add;` declares
`int Add(int, int)`, defined later in full.  It declares member functions too (a `const` one from
`typedef int Getter() const`, a static one and a virtual one), and a parameter, which becomes a
pointer ([dcl.fct] p10, `#!case DclFunctionsByTypedef`), in a block too
(`#!case DclFunctionByTypedefInBlock`).  It can't define a function: `F f { ... }` is refused.

### Parameter lists

<!-- tests DclVariadicParameterForms BasicParameterInLaterParameterType
BasicParameterInLaterParameterTypeRefused BasicParameterInLaterParameterConstRefused -->

The parameter list says what arguments a call gives ([dcl.fct] p4):

- `()` and `(void)` take nothing.  `void` is allowed only as the whole list, unnamed:
  `(void, int v)` and `(void v)` are refused (`#!case DclVoidParameterWithOthersRefused`,
  `#!case DclVoidParameterNamedRefused`).
- A list ending in `...` is variadic: `int Variadic(int n, ...)` takes `n` and any more, of any
  type (`#!case DclFunctionTypes`).  `(int n...)` is `(int n, ...)`, and `(...)` takes any
  arguments at all (`#!case DclVariadicParameterForms`).  How the extra arguments are passed and
  read is on [Calling Conventions](calling.md#variadic-functions).
- A parameter needn't be named: `int Unnamed(int, int b)`.

A call gives at least the parameters that have no default argument, and at most all of them unless
the function is variadic: `void None(void)` and `void Empty()` take none,
`int Defaults(int a, int b = 2, int c = 3)` one to three, and `int Print(const char* sz, ...)` one
or more (`#!case TestCppParserParameterCounts`).

Each parameter's type is adjusted, and the function's type has the adjusted types ([dcl.fct] p5):

- an array of `T` becomes a pointer to `T`: `int a[10]` is an `int*`, whose `sizeof` is a
  pointer's;
- a function becomes a pointer to it: `int f(int)` is an `int (*)(int)`;
- `const` and `volatile` on the parameter itself are dropped from the function's type:
  `int ConstParameter(const int v)` and `int ConstParameter(int v)` are one function.  Inside the
  definition the parameter keeps them.

So `decltype(ArrayParameter)` is `int(int*)` and `decltype(Variadic)` is `int(int, ...)`
(`#!case DclFunctionTypes`).

Each parameter is in scope from its declarator to the end of the function, so a later parameter
names it where it isn't evaluated ([dcl.fct] p5, [basic.scope.pdecl] p1): in its type,
`int f(int a, decltype(a) b)` and `int G(char c, int (*q)[sizeof(c) + 2] = 0)`, and in a default
argument's `sizeof`, in a lambda's parameters too.  C++14 refuses the last ([dcl.fct.default] p9);
the compiler follows CWG 2082, which allows it.  `decltype(a)` is the type the parameter was
declared with, `const` and a reference kept, and in a function template it is worked out with the
template's arguments, `template<class T> int F(T t, decltype(t.m)* = 0)`
(`#!case BasicParameterInLaterParameterType`, `#!case BasicParameterInLaterParameterTypeRefused`,
`#!case BasicParameterInLaterParameterConstRefused`).  The function has no variables while its
declaration is read, so [`CCPP65TypeChecker::DeclaredParameterType`] gives the type from the
parameter's own declaration.

### Trailing return types

`auto` before the name and `-> type` after the parameters gives the return type after them
([dcl.fct] p2): `auto Trailing(int v) -> long` returns a `long` (`#!case DclFunctionTypes`).  The
parameters are in scope in the trailing type, so it may use them in `decltype`.  `auto` with no
trailing type has the type worked out from the function's `return` statements, on
[Declarations](declarations.md).

### Member functions' qualifiers

<!-- tests TestCPP65GeneratorFunctionDeclarations DclFunctionMemberTypes DclConstFreeFunctionRefused DclVolatileFreeFunctionRefused -->

A non-static member function may be declared `const` or `volatile` after its parameters, and `&`
or `&&` ([dcl.fct] p6).  `const` makes `this` a pointer to `const`, so a `const` object calls the
`const` overload and others the other: `cs.Get()` and `s.Get()` call different functions.  `&`
restricts a function to lvalue objects and `&&` to rvalue ones, so `s.Ref()` and `S().Ref()` call
different ones; `const &` takes both, as a `const&` parameter would.  The qualifiers are part of
the function's type: `int (S::*)()` and `int (S::*)() const` differ, and a typedef of
`int() const` declares a `const` member (`#!case DclFunctionMemberTypes`).

Only a member function has these: `int f() const` and `int f() volatile` outside a class are
refused (`#!case DclConstFreeFunctionRefused`, `#!case DclVolatileFreeFunctionRefused`), and so is
a static member function with any of them.  Where one overload with the same parameters is
declared `&` or `&&`, each one must be (`#!case TestCPP65GeneratorFunctionDeclarations`).  How the
qualifiers choose among overloads is on [Overloading](overloading.md).

## Default arguments

<!-- tests DclDefaultArguments DclDefaultArgumentGapRefused DclDefaultArgumentTwiceRefused
DclDefaultArgumentLocalRefused DclDefaultArgumentParameterRefused DclDefaultArgumentThisRefused
DclDefaultArgumentWrongTypeRefused DclDefaultArgumentUnevaluatedLocal
DclDefaultArgumentStaticLocalRefused DclDefaultArgumentsOutsideClass
DclDefaultArgumentAddedToTemplateRefused DclDefaultArgumentAddedBeforeDefinitionRefused
DclDefaultArgumentMemberTemplateOutsideRefused DclDefaultArgumentClassTemplateMemberOutsideRefused
DerivedDefaultArgumentStaticType DclDefaultArgumentGapDeclaredOnlyRefused
DclDefaultArgumentTwiceDeclaredOnlyRefused DclDefaultArgumentGapMemberRefused
DclDefaultArgumentGapBlockRefused DclDefaultArgumentsDeclaredOnly DclDefaultArgumentBlock
DclDefaultArgumentTwoBlocks DclDefaultArgumentInnerBlock DclDefaultArgumentBlockAndNamespace
DclDefaultArgumentNamespaceAfterBlock DclDefaultArgumentBlockAdded DclDefaultArgumentBlockLoop
DclDefaultArgumentBlockTemplate DclDefaultArgumentBlockLambda DclDefaultArgumentBlockHidesMember
DclDefaultArgumentBlockBeforeDefinition DclDefaultArgumentBlockUnevaluated
DclDefaultArgumentBlockCalled DclDefaultArgumentBlockTemporary DclDefaultArgumentBlockOverload
DclDefaultArgumentQualifiedCall DclDefaultArgumentAfterBlockRefused
DclDefaultArgumentOtherFunctionRefused DclDefaultArgumentInnerHidesRefused
DclDefaultArgumentNamespaceHiddenRefused DclDefaultArgumentBlockGapRefused
DclDefaultArgumentBlockTwiceRefused DclDefaultArgumentUncalled*
DclDefaultArgumentExplicitCalledRefused DclDefaultArgumentExplicitTemplateRefused
DclDefaultArgumentKinds DclDefaultArgumentLaterMember DclDefaultArgumentLaterFunction
DclDefaultArgumentConstructed DclDefaultArgumentCopied DclDefaultArgumentConverted
DclDefaultArgumentLists DclDefaultArgumentEnums DclDefaultArgumentFunctionOverload
DclDefaultArgumentPrivateMember DclDefaultArgumentLambdaCalled DclDefaultArgumentOwnClass
DclDefaultArgumentTemplateUncalled DclDefaultArgumentMemberTemplateUncalled
DclDefaultArgumentLocalTemplateUncalled DeclaratorFriendDefault* -->

A parameter given `= expression` has a default argument, used by a call that leaves the argument
out ([dcl.fct.default] p1): `One(1)`, `One(1, 5)` and `One(1, 5, 6)` of
`int One(int a, int b = 2, int c = 3)` (`#!case DclDefaultArguments`).  Only the last arguments can
be left out, so each parameter after one with a default argument has one too, in that declaration
or an earlier one ([dcl.fct.default] p4, `#!case DclDefaultArgumentGapRefused`).

A friend declaration that gives a default argument defines the function, and is its only declaration
([dcl.fct.default] p4, `#!case DeclaratorFriendDefault`).  Refused are one that is only a
declaration (`#!case DeclaratorFriendDefaultDeclarationRefused`), of a member of another class
(`#!case DeclaratorFriendDefaultMemberRefused`), of a template
(`#!case DeclaratorFriendDefaultTemplateRefused`) or in one
(`#!case DeclaratorFriendDefaultInTemplateRefused`); and a definition beside a declaration after it
(`#!case DeclaratorFriendDefaultDeclaredAfterRefused`) or before it
(`#!case DeclaratorFriendDefaultDeclaredBeforeRefused`), another class's friend declaration
(`#!case DeclaratorFriendDefaultOtherFriendRefused`) or, for a template, its namespace's
(`#!case DeclaratorFriendDefaultTemplateDeclaredRefused`).

The expression is converted to the parameter's type as an argument would be, and is refused where
it can't be: `int* p = 5` (p5, `#!case DclDefaultArgumentWrongTypeRefused`).  Its names are looked
up where the function is declared, but it is worked out at each call that uses it, in the caller
(p9): `Global()` sees `gBase` as it is at the call, and `Counted()` calls `Next()` once each time
(`#!case DclDefaultArguments`).  A member function's default argument may name its class's static
members.  The order default arguments are worked out in, and their place among the arguments given,
are on [Expressions](expressions.md#order-of-evaluation).

A default argument that can't be converted is refused where it is written, whether or not a call
takes it ([`CCPPCheck::CheckDefaultArguments`]):

- of a function that is only declared (`#!case DclDefaultArgumentUncalledRefused`) or defined
  (`#!case DclDefaultArgumentUncalledDefinitionRefused`);
- of a member function (`#!case DclDefaultArgumentUncalledMemberRefused`), a constructor
  (`#!case DclDefaultArgumentUncalledConstructorRefused`) or a friend
  (`#!case DclDefaultArgumentUncalledFriendRefused`);
- of a lambda (`#!case DclDefaultArgumentUncalledLambdaRefused`) and of a block's declaration
  (`#!case DclDefaultArgumentUncalledBlockRefused`).

These can't be converted, or aren't allowed:

- A value that no constructor takes (`#!case DclDefaultArgumentUncalledClassRefused`), or only a
  private one (`#!case DclDefaultArgumentUncalledPrivateRefused`).
- A value that only an explicit constructor takes, for a parameter
  (`#!case DclDefaultArgumentUncalledExplicitRefused`) or a reference
  (`#!case DclDefaultArgumentUncalledExplicitReferenceRefused`), as the parameter is copy
  initialised ([dcl.init] p15).  A call that takes it is refused too
  (`#!case DclDefaultArgumentExplicitCalledRefused`), and one of a template's
  (`#!case DclDefaultArgumentExplicitTemplateRefused`).
- A value that only an explicit conversion function converts
  (`#!case DclDefaultArgumentUncalledExplicitConversionRefused`).
- An rvalue for an `int&` (`#!case DclDefaultArgumentUncalledReferenceRefused`), and a number for a
  pointer to a function (`#!case DclDefaultArgumentUncalledFunctionPointerRefused`) or an enum
  (`#!case DclDefaultArgumentUncalledEnumRefused`).
- Too long a list (`#!case DclDefaultArgumentUncalledListRefused`), and a value of a class that
  isn't defined (`#!case DclDefaultArgumentUncalledIncompleteRefused`).
- One that uses `this` (`#!case DclDefaultArgumentUncalledThisRefused`) or a member that isn't
  static (`#!case DclDefaultArgumentUncalledFieldRefused`).

What converts is taken:

- numbers, a string and a temporary for a `const int&` (`#!case DclDefaultArgumentKinds`), enums,
  `bool` and `char` (`#!case DclDefaultArgumentEnums`), and lists
  (`#!case DclDefaultArgumentLists`);
- what a constructor (`#!case DclDefaultArgumentConstructed`), a copy constructor
  (`#!case DclDefaultArgumentCopied`) or a conversion function
  (`#!case DclDefaultArgumentConverted`) makes;
- a lambda's call (`#!case DclDefaultArgumentLambdaCalled`), and the overload of a function that the
  parameter's type chooses (`#!case DclDefaultArgumentFunctionOverload`).

A member function's may use what its class declares after it, a static member
(`#!case DclDefaultArgumentLaterMember`) or function (`#!case DclDefaultArgumentLaterFunction`), a
private one (`#!case DclDefaultArgumentPrivateMember`) and an object of the class itself
(`#!case DclDefaultArgumentOwnClass`).

A template's instance's default argument is worked out only where a call takes it ([temp.inst] p13):
one that couldn't be converted is no error while none does, of a function template
(`#!case DclDefaultArgumentTemplateUncalled`), a class template's member function
(`#!case DclDefaultArgumentMemberTemplateUncalled`) and what is written in a template
(`#!case DclDefaultArgumentLocalTemplateUncalled`).

A default argument may not use:

- a local variable of an enclosing function, from a local class's member function
  (p7, `#!case DclDefaultArgumentLocalRefused`), a static local too
  (`#!case DclDefaultArgumentStaticLocalRefused`).  Where it isn't evaluated, in `sizeof(c)`, a
  local is taken (`#!case DclDefaultArgumentUnevaluatedLocal`), on purpose: C++14's p7 refuses any
  use of a local, and the compiler follows CWG 2082, which allows it there, as g++ does;
- `this`, or a non-static member through it: `int f(int a = m)` (p8,
  `#!case DclDefaultArgumentThisRefused`);
- another parameter: `int f(int a, int b = a)` (p9, `#!case DclDefaultArgumentParameterRefused`).
  Where it isn't evaluated, `int b = sizeof(a)`, it is taken (CWG 2082).

Later declarations in the same scope may add default arguments to a function that isn't a template,
each parameter's default given once (p4): `int Later(int a, int b);` then
`int Later(int a, int b = 5);`, and `More` given `c`'s then `b`'s (`#!case DclDefaultArguments`).  A
default given again, even the same, is refused (`#!case DclDefaultArgumentTwiceRefused`).

These two rules hold for a function that is only declared, and that nothing defines or calls, as
for one that is used: `void f(int a = 1, int b);` alone is refused
(`#!case DclDefaultArgumentGapDeclaredOnlyRefused`), and so are a default given twice in two
declarations (`#!case DclDefaultArgumentTwiceDeclaredOnlyRefused`), a member function's gap in a
class nothing uses (`#!case DclDefaultArgumentGapMemberRefused`) and a block's declaration's
(`#!case DclDefaultArgumentGapBlockRefused`).  Declarations that add defaults one after another,
in a namespace opened twice too, are taken, and a block's declaration may give a default the
namespace's gave (`#!case DclDefaultArgumentsDeclaredOnly`).

A declaration in a block has defaults of its own, for the calls in that block that it is found by
([dcl.fct.default] p4, [`CCPPFunctionDeclarer::BlockDefaults`]).  With `int f(int a = 5);` in a
block:

- `f()` in the block passes 5 (`#!case DclDefaultArgumentBlock`), in a lambda there
  (`#!case DclDefaultArgumentBlockLambda`), a loop's body (`#!case DclDefaultArgumentBlockLoop`), a
  template's (`#!case DclDefaultArgumentBlockTemplate`) and in `sizeof` or `decltype`
  (`#!case DclDefaultArgumentBlockUnevaluated`).  It is worked out at each call
  (`#!case DclDefaultArgumentBlockCalled`), a temporary destroyed after it
  (`#!case DclDefaultArgumentBlockTemporary`), and lets an overload take the call
  (`#!case DclDefaultArgumentBlockOverload`).
- `f()` after the block (`#!case DclDefaultArgumentAfterBlockRefused`) or in another function
  `#!case DclDefaultArgumentOtherFunctionRefused` is refused, or has the default the namespace's
  declaration gives, before the block (`#!case DclDefaultArgumentBlockAndNamespace`) or after it
  (`#!case DclDefaultArgumentNamespaceAfterBlock`).  `::f()` in the block is the namespace's too
  (`#!case DclDefaultArgumentQualifiedCall`).
- Each block's are its own, in two functions (`#!case DclDefaultArgumentTwoBlocks`) and in a block
  in the block (`#!case DclDefaultArgumentInnerBlock`).  A declaration there without a default hides
  the outer block's (`#!case DclDefaultArgumentInnerHidesRefused`), and one in a block the
  namespace's (`#!case DclDefaultArgumentNamespaceHiddenRefused`).
- The block's next declaration may add to them (`#!case DclDefaultArgumentBlockAdded`) and not
  repeat one (`#!case DclDefaultArgumentBlockTwiceRefused`); a parameter after one with a default
  needs one from the block, whatever the namespace gave it
  (`#!case DclDefaultArgumentBlockGapRefused`).

The function may be defined after the block (`#!case DclDefaultArgumentBlockBeforeDefinition`), and
one declared in a member function's block hides the class's function of the name
(`#!case DclDefaultArgumentBlockHidesMember`).

A member function defined outside its class may add defaults there (p6).  A member template's, a
class template's member's and a function template's later declarations may not, and keep the
defaults their first declaration gave (`#!case DclDefaultArgumentsOutsideClass`,
`#!case DclDefaultArgumentAddedToTemplateRefused`,
`#!case DclDefaultArgumentAddedBeforeDefinitionRefused`,
`#!case DclDefaultArgumentMemberTemplateOutsideRefused`,
`#!case DclDefaultArgumentClassTemplateMemberOutsideRefused`).

A function template's default argument is worked out for each instance: `T b = T(6)` is 6 and 6.0
(`#!case DclDefaultArguments`).

A virtual function's call takes the default arguments of the function its object's static type
names, while the function called is the override ([dcl.fct.default] p10): `pb->F()` through a
`B*` gives `B`'s default to `D`'s override (`#!case DclDefaultArguments`,
`#!case DerivedDefaultArgumentStaticType`).

A default argument belongs only on a function's own parameters (p3).  The compiler also takes one
on the parameter of a pointer to a function, `int (*p)(int a = 3)`, which C++14 refuses.  Lambdas'
default arguments are on [Expressions](expressions.md#default-arguments).

## Function definitions

<!-- tests DclFunctionDefinedTwiceRefused DclFunctionDefinedInBlockRefused
DclFunctionDeclaredInBlock -->

A function is defined by its declaration with a body ([dcl.fct.def.general] p1), once in a program
(`#!case DclFunctionDefinedTwiceRefused`), and only in a namespace or a class: a function defined
in a block is refused ([dcl.fct.def.general] p2, `#!case DclFunctionDefinedInBlockRefused`).  A
function may be declared in a block, and is then the namespace's function defined after it; a local
class's member functions are defined in the class (`#!case DclFunctionDeclaredInBlock`).

Inside a function body `__func__` is its name.  What the string is, and the compiler's other names
for it, are on [Extensions](extensions.md#function-name-__func__-and-its-family).

### = default

<!-- tests DclDefaultedAndDeleted DclDefaultedNotSpecialRefused
DclDefaultedWithDefaultArgumentRefused DclDefaultedOutsideClass DclDefaultedOutsideMoves
DefaultedFunctions -->

`= default` instead of a body asks for the function the compiler would have made
([dcl.fct.def.default] p1): a default constructor, a copy or move constructor, a copy or move
assignment, or a destructor.  The default constructor leaves members without initialisers as the
implicit one does, the copies copy each member, and `D zero = D()` of a class whose constructor is
defaulted in the class zeroes it (`#!case DclDefaultedAndDeleted`, `#!case DefaultedFunctions`).
These don't throw, as no member's does: `noexcept(D())` and `noexcept(D(a))` are true.  `= default`
on any other function, or on one with a default argument, is refused
(`#!case DclDefaultedNotSpecialRefused`, `#!case DclDefaultedWithDefaultArgumentRefused`).

A function defaulted at its first declaration, in the class, isn't user-provided.  One declared in
the class and defaulted after it is user-provided, and is defined where it is defaulted
([dcl.fct.def.default] p5).  So `OutOfClass` with a constructor defaulted outside leaves `v` to its
default member initialiser (`#!case DclDefaultedAndDeleted`).

A copy constructor or copy assignment defaulted after its class is still the function called by
code written before it, and copies each member with its own copy
(`#!case DclDefaultedOutsideClass`).  A move constructor and move assignment defaulted after the
class move the members that have a move and copy the others, and a class with a virtual base moves
its base's members once (`#!case DclDefaultedOutsideMoves`).

Which special member functions a class gets without asking is on
[Special Member Functions](special.md).

### = delete

<!-- tests DclDeletedConversionCalledRefused DclDeletedTemplateInstanceRefused
DclDeletedAfterDeclaredRefused DeletedFunctionCalled DeletedCopy DeletedAssignment
SpecialDeletedConstructorRefused SpecialDeletedCopyRefused DclDeletedInSizeofRefused
SpecialDeletedAddress* SpecialDeletedMemberAddressRefused DclDeletedNotDefinedAgain
DclDeletedFriend* DclDeletedDefinedRefused DclDeletedMemberDefinedRefused -->

`= delete` instead of a body declares a function that a program may not use
([dcl.fct.def.delete] p1, p2).  A deleted function takes part in overload resolution, and a call
that chooses it is refused (`#!case DeletedFunctionCalled`).  So `int Only(double) = delete;` beside
`int Only(int)` refuses `Only(1.5)`, which would otherwise convert to `int`, but takes `Only(5)` and
`Only('a')` (`#!case DclDefaultedAndDeleted`, `#!case DclDeletedConversionCalledRefused`); and a
deleted function template beside a function refuses every argument type but the function's
(`#!case DclDeletedTemplateInstanceRefused`).  A deleted function named in `sizeof`, which doesn't
call it, is refused too (`#!case DclDeletedInSizeofRefused`), and so is its address
(`#!case SpecialDeletedAddressRefused`, `#!case SpecialDeletedMemberAddressRefused`), though another
overload's may be taken (`#!case SpecialDeletedAddress`).

A class with a deleted copy constructor or copy assignment can't be copied or assigned; it may still
be referred to (`#!case DeletedCopy`, `#!case SpecialDeletedCopyRefused`,
`#!case DeletedAssignment`); one with a deleted default constructor can't be made without
arguments (`#!case SpecialDeletedConstructorRefused`).

A function is deleted at its first declaration: `int f(int v);` then `int f(int v) = delete;` is
refused ([dcl.fct.def.delete] p4, `#!case DclDeletedAfterDeclaredRefused`).

`= delete` defines the function, so it has no other definition after it: `int F(int) = delete;` then
`int F(int) { return 1; }` is refused (`#!case DclDeletedDefinedRefused`), and so is a deleted
member's definition outside its class (`#!case DclDeletedMemberDefinedRefused`).  A friend that a
class declares `= delete` isn't defined by its namespace (`#!case DclDeletedFriendDefinedRefused`,
`#!case DclDeletedFriendOperatorDefinedRefused`), by the class itself
(`#!case DclDeletedFriendDefinedInClassRefused`), by another class
(`#!case DclDeletedFriendDefinedByOtherClassRefused`) or by another instance of a class template
that declares it (`#!case DclDeletedFriendOfInstancesRefused`).  It may be declared again, and a
deleted function template specialised (`#!case DclDeletedNotDefinedAgain`).  A deleted virtual
function can't be linked ([Objects at Run Time](objects.md#function-entries)).

## Initialisers

<!-- tests DclBlockExternInitialiserRefused -->

An initialiser gives a declared object its first value.  It is written `= expression`,
`= { list }`, `( expressions )` or `{ list }` ([dcl.init] p1).  `=` makes copy initialisation and
the others direct initialisation (p15, p16); a list in braces makes list initialisation, whichever
it is ([List initialisation](#list-initialisation)).  A variable declared `extern` in a block can't
have an initialiser (p5, `#!case DclBlockExternInitialiserRefused`).

### Zero, default and value initialisation

<!-- tests DclZeroAndDefaultInitialisation DclConstLocalNeedsInitialiserRefused
DclConstClassNeedsConstructorRefused DclConstClassWithConstructor DclFunctionNotObject
InitConstExternInBlock InitConstInBlockRefused -->

There are three ways an object is given a value without an expression for it ([dcl.init] p6-p8):

| | A scalar | A class with a user-provided default constructor | Another class | An array |
|---|---|---|---|---|
| Zero initialised | 0, a null pointer, 0.0 | Each member and base zeroed, padding too | The same | Each element |
| Default initialised | Not given a value | Its default constructor | Its implicit default constructor | Each element |
| Value initialised | Zero | Its default constructor | Zeroed, then its implicit default constructor if it is non-trivial | Each element |

An object with static storage (a global, a static member, a static local) is zeroed before anything
else happens to it, so `int gi;`, `P gs;` and `static int s;` are all zero
(`#!case DclZeroAndDefaultInitialisation`).  A local or a member given no initialiser is default
initialised ([dcl.init] p12): a class's constructor runs (`C c`, and each element of `C ca[2]`),
and a scalar holds whatever its frame's bytes held.

`()` value initialises (p11): `int()` is 0, and `P()` of an aggregate `P` is all zero.  A member
with a constructor is made by it and the rest zeroed.  A class with default member initialisers
keeps them, and its other members are zero.  An empty list in braces does the same: `int braced{}`,
`P bracedObject{}`, `int bracedArray[3]{}` (`#!case DclZeroAndDefaultInitialisation`).  But
`C notAnObject();` declares a function, not an object ([dcl.init] p11,
[Ambiguity resolution](#ambiguity-resolution)); `C object;` and `C braced{}` are objects
(`#!case DclFunctionNotObject`).

A `const` object must be given its value: a `const int x;` with no initialiser is refused, and so is
`const P p;` of a class without a user-provided default constructor, which would leave it without a
value ([dcl.init] p7, `#!case DclConstLocalNeedsInitialiserRefused`,
`#!case DclConstClassNeedsConstructorRefused`).  A `const C c;` whose class has one is taken
(`#!case DclConstClassWithConstructor`).  An `extern const int d;` in a block only names an object
defined elsewhere, and needs no initialiser (`#!case InitConstExternInBlock`), where a
`const int d;` there does (`#!case InitConstInBlockRefused`).

### Direct and copy initialisation

<!-- tests DclDirectAndCopyInitialisation DclCopyInitialisationExplicitRefused
DclCopyInitialisationTwoConversionsRefused DclParenthesesTooManyForScalarRefused
DclParenthesesCommaForScalar DclCopyFromRepeatedBaseRefused DclCopyFromPrivateBaseRefused
DclReturnCopyRepeatedBaseRefused DclAggregateParenthesesRefused -->

What an initialiser that isn't a list does depends on the type initialised ([dcl.init] p17):

- A class from an object of the class, or of a class derived from it, or by direct initialisation:
  a constructor is chosen by overload resolution and called with the expressions.  `FromInt b(2)`,
  `FromInt c = FromInt(3)`, `Explicit x(6)`, and `Wrapper w2(2)`, which converts 2 to the
  `FromInt` its constructor takes.
- A class by copy initialisation from another type: the value is converted by one user-defined
  conversion, a converting constructor or a conversion function, which isn't `explicit`:
  `FromInt a = 1`, `Take(10)` and `return 9;` from a function returning `FromInt`.
- Not a class, from an object of a class: its conversion function: `int fromObject = t`,
  `int direct(t)`, `long widened = t` with a conversion to `int`.
- Otherwise the value converted by standard conversions: `int i(3.9)` and `int j = 3.9` are 3,
  `bool flag = 5` is `true` (`#!case DclDirectAndCopyInitialisation`).

Refused: copy initialisation by an `explicit` constructor, `Explicit e = 1`
(`#!case DclCopyInitialisationExplicitRefused`); two user-defined conversions in one copy
initialisation, `Wrapper w = 1` through `FromInt`
(`#!case DclCopyInitialisationTwoConversionsRefused`);
an object made from a derived class's object through a base it has twice, as a variable or a
returned value (`#!case DclCopyFromRepeatedBaseRefused`, `#!case DclReturnCopyRepeatedBaseRefused`),
or through a private base (`#!case DclCopyFromPrivateBaseRefused`).

A scalar is given one expression: `int x(1, 2)` is refused
(`#!case DclParenthesesTooManyForScalarRefused`), and `int x((1, 2))`, a comma expression in its own
brackets, is 2 (`#!case DclParenthesesCommaForScalar`).  A class isn't given a list in brackets
for its members: `P q(1, 2)` of an aggregate is refused, as C++14 refuses it
(`#!case DclAggregateParenthesesRefused`).

## Aggregates

<!-- tests DclAggregates DclAggregateTooManyRefused DclArrayTooManyRefused
DclAggregateWithBaseRefused DclAggregateWithConstructorRefused DclAggregatePrivateMemberRefused
DclAggregateReferenceMissingRefused AggregateMemberInitialisers BraceInitialisation
BracedTemporaryArgument AggregateReferenceNumber AggregateReferenceConverted
AggregateReferenceBraces AggregateReferenceFunction AggregateReferenceString
AggregateReferenceBitField AggregateReferenceArgument AggregateReferenceVirtual
AggregateReferenceLvalueRefused AggregateReferenceConstRefused AggregateReferenceRvalueRefused -->

An aggregate is an array, or a class with no user-provided constructors, no private or protected
non-static data members, no bases and no virtual functions ([dcl.init.aggr] p1).  C++14 lets it have
default member initialisers (`#!case AggregateMemberInitialisers`).  A class with a base
(`#!case DclAggregateWithBaseRefused`), a constructor (`#!case DclAggregateWithConstructorRefused`)
or a private member (`#!case DclAggregatePrivateMemberRefused`) isn't one, so a list in braces for
its members is refused.

A list in braces gives the values of an aggregate's elements, or of its non-static data members in
the order they are declared, each copy initialised from its expression (p2): `P full = { 1, 2 }`,
`S s{1, 2}`, `S{1, 2}` as an argument (`#!case BraceInitialisation`,
`#!case BracedTemporaryArgument`).  A static member and an unnamed bit-field aren't members for this
(p5), so the list's values pass them over.  An array of unknown bound has as many elements as its
list gives (p4): `P pa[] = { { 1, 2 }, { 3, 4 }, { 5 } }` has three (`#!case DclAggregates`).

More values than elements is refused (p6, `#!case DclAggregateTooManyRefused`,
`#!case DclArrayTooManyRefused`).  Fewer is taken (p7): each member left is given its default member
initialiser, which may name the members before it (`int b = a + 1`), or, without one, is initialised
from an empty list, so zero for a scalar: `P partial = { 1 }` leaves `b` 0, `int a[5] = { 1, 2 }`
leaves three zeros, and `{ 10 }` for `struct { int a; int b = a + 1; }` makes `b` 11
(`#!case DclAggregates`, `#!case DclAggregateElision`).  A reference member must be given a value,
so `{ 1 }` for `struct { int i; int& r; }` is refused (p9,
`#!case DclAggregateReferenceMissingRefused`).  An empty class member is given `{ }`
(`#!case DclAggregates`).

A multidimensional array's values go a row after another, the last index changing fastest (p10):
`int m[2][3] = { 1, 2, 3, 4 }` puts 4 in `m[1][0]` (`#!case DclAggregateElision`).  An array of
arrays of a class, global, static or `thread_local`, is made so too, each element as the class's
objects are: from its values, by its constructor, or zero filled
(`#!case Diff01ArrayOfArraysOfClass`, `#!case Diff01ArrayOfArraysConstructed`,
`#!case Diff01LocalArrayOfArraysOfClass`).

A reference member of an aggregate binds as a reference that is a variable does
([References](#binding-references), [`CCPP65TypeChecker::InitialiseReference`]): a `const int&` to a
number (`#!case AggregateReferenceNumber`), to a converted value or an `int&&` to a number
(`#!case AggregateReferenceConverted`), to an aggregate made from a list of its own
(`#!case AggregateReferenceBraces`), to a function (`#!case AggregateReferenceFunction`), to a
string literal's array (`#!case AggregateReferenceString`), to a copy of a bit-field
(`#!case AggregateReferenceBitField`), and to a derived class's temporary
(`#!case AggregateReferenceVirtual`), in an argument too (`#!case AggregateReferenceArgument`).  The
temporary lives as long as the aggregate ([Special Member Functions](special.md#temporary-objects)).
An `int&` isn't bound to a number (`#!case AggregateReferenceLvalueRefused`) or a `const int`
(`#!case AggregateReferenceConstRefused`), nor an `int&&` to a variable
(`#!case AggregateReferenceRvalueRefused`).

An aggregate of static storage, `static A a = { S(1) };` or a global, keeps such a temporary in
static storage of its own ([Special Member Functions](special.md#temporary-objects)).

### Brace elision

<!-- tests DclAggregateElision DclAggregateTooManyElidedRefused DclAggregateTooManyNestedRefused -->

A member that is itself an aggregate may have its braces left out ([dcl.init.aggr] p11).  Then it
takes as many values from the list as it has elements, and the rest go on to the members after it:
`Nested elided = { 1, 2, 3, 4, 5, 6, 7 }` fills `p`, `c` and both of `q`,
`P flat[] = { 1, 2, 3, 4 }` has two elements, and `Nested arr[2]` with nine values fills `arr[0]`
and the first two of `arr[1]` (`#!case DclAggregates`, `#!case DclAggregateElision`).  Braces may
be left out at one level and written at another, as in
`Deep e = { { p, 3, MakeP(), 6, 7 }, { 'x', 'y' }, 8 }`.

An expression that can initialise the member itself does, with no elision (p12): in
`Deep d = { 1, 2, 3, 4, 5, 6, 7, "abc", p }` the string fills `name` and `p` fills `last`
(`#!case DclAggregateElision`).  With braces left out, values beyond what all the elements take
are refused as more than the aggregate has (`#!case DclAggregateTooManyElidedRefused`,
`#!case DclAggregateTooManyNestedRefused`).

### Unions

<!-- tests DclUnionTwoValuesRefused ClassUnionInitialiser -->

A list in braces for a union gives its first member's value, and only that: `U u = { 65 }` sets
`u.i` (`#!case ClassUnionInitialiser`, `#!case DclAggregates`), and `U u = { 1, 2 }` is refused
([dcl.init.aggr] p15, `#!case DclUnionTwoValuesRefused`).  A union inside another aggregate may
have its braces left out: `HasUnion hu = { 65, 2 }` gives `u.i` 65 and `v` 2 (p16,
`#!case DclAggregateElision`).

### Designators

<!-- tests DclDesignatorsRefused -->

C++14 has no designated initialisers.  `P p = { .a = 1, .b = 2 }` is refused
(`#!case DclDesignatorsRefused`); C99's
designators and C++20's aren't taken, in C sources either.

## Character arrays

<!-- tests DclCharacterArrays DclCharacterArrayTooLongRefused DclCharacterArrayWideMismatchRefused
DclWideArrayNarrowStringRefused DclIntArrayFromStringRefused -->

An array of `char`, `signed char` or `unsigned char` may be initialised from a narrow string
literal, a `wchar_t` array from an `L` literal, `char16_t` from `u` and `char32_t` from `U`; the
string may be in braces ([dcl.init.string] p1).  Its characters fill the elements, its zero too,
and an array of unknown bound has the string's length and the zero: `char a[] = "abc"` is 4 bytes,
`char c[] = { "xyz" }` too, and `const char e[] = "a" "b" "c"` is the joined string's 4.  Elements
the string doesn't reach are zero (p3): `char b[6] = "ab"` ends in four zeros, `char32_t U[3] = U""`
is three (`#!case DclCharacterArrays`).  The array is a copy, which the program may change.

Refused: a string with more characters than the array, its zero counted: `char a[3] = "abc"` (p2,
`#!case DclCharacterArrayTooLongRefused`), which C takes and the compiler takes in a C source
([Extensions](extensions.md#c-sources)); a string of the wrong kind, `char a[] = L"abc"` or
`wchar_t a[] = "abc"` (`#!case DclCharacterArrayWideMismatchRefused`,
`#!case DclWideArrayNarrowStringRefused`); and a string for an array that isn't of characters,
`int a[] = "abc"` (`#!case DclIntArrayFromStringRefused`).

## Binding references

<!-- tests DclReferenceBinding DclReferenceToRvalueRefused DclReferenceToOtherTypeRefused
DclReferenceXvalueRefused DclReferenceXvalueMemberRefused
DclReferenceDropsConstRefused DclRvalueReferenceToLvalueRefused DclReferenceToBitFieldRefused
DclReferenceToCallValueRefused DclReferenceToEnumRefused DclReferenceToOtherCharRefused
DclConstReferenceToBitField ReferenceToValue RvalueBindsVariable RvalueLocal RvalueMember
RvalueReturn NamedRvalueIsLvalue ReferenceResultRead TemporaryToConstReference -->

A reference is bound once, when it is initialised, and is never made to refer to anything else;
assigning to it assigns to what it refers to ([dcl.init.ref] p2).  Its initialiser may be left out
only where [References](#references) says (p3).  A reference's type is *reference-related* to
another when they are the same, or it is a base of the other, whatever their `const` and `volatile`;
*reference-compatible* when also the reference's type has at least the qualifiers of the other's
(p4).

A reference to `T` is bound to an expression of type `U` like this ([dcl.init.ref] p5):

1. An lvalue reference to an lvalue that is reference-compatible binds directly to it:
   `int& ri = i`, `B& rb = d` to `d`'s base, `const B& crb = d`, `const int& chain = ri`,
   `const volatile int& cv = i`.  So do references to arrays and functions:
   `int (&ra)[2] = a`, `const int (&cra)[2] = a`, `int (&rf)() = Value`
   (`#!case DclReferenceBinding`).
2. An lvalue reference to a class's object whose conversion function gives such an lvalue binds to
   what it gives ([Through conversion functions](#through-conversion-functions)).
3. Otherwise an lvalue reference must be to `const` and not `volatile`, or be an rvalue reference.
   An rvalue reference-compatible with it, a temporary or a member of one, binds directly; and
   anything else is converted to a temporary of `T`, which the reference binds to.
   `const int& toTemporary = 5`, `const long& widened = i` (a `long` copy of `i`),
   `const int& fromCall = Value()`, `int&& rvalue = 7`, `int&& fromSum = i + 1`, and
   `int&& moved = static_cast<int&&>(i)`, which is bound to `i` itself
   (`#!case DclReferenceBinding`, `#!case RvalueLocal`, `#!case TemporaryToConstReference`).

So these are refused:

| Binding | Why | Case |
|---|---|---|
| `int& r = 5;`, `int& r = Value();`, `f(3)` to an `int&` | An lvalue reference to non-`const` binds to an lvalue | `#!case DclReferenceToRvalueRefused`, `#!case DclReferenceToCallValueRefused`, `#!case ReferenceToValue` |
| `int& r = static_cast<int&&>(i);`, `int& r = static_cast<S&&>(s).v;` | An xvalue isn't an lvalue, though it has a place | `#!case DclReferenceXvalueRefused`, `#!case DclReferenceXvalueMemberRefused` |
| `long& r = i;`, `int& r = e;` of an enum, `signed char& r = c;` of a `char` | Not reference-related: `char` and `signed char` are different types | `#!case DclReferenceToOtherTypeRefused`, `#!case DclReferenceToEnumRefused`, `#!case DclReferenceToOtherCharRefused` |
| `int& r = i;` of a `const int i` | The reference has fewer qualifiers | `#!case DclReferenceDropsConstRefused` |
| `int&& r = i;` of a variable | An rvalue reference doesn't bind to an lvalue | `#!case DclRvalueReferenceToLvalueRefused`, `#!case RvalueBindsVariable` |
| `int& r = s.b;` of a bit-field | Nothing points into a bit-field | `#!case DclReferenceToBitFieldRefused` |

A `const int&` bound to a bit-field binds to a temporary copy of its value, so changing the
bit-field after leaves the reference as it was (`#!case DclConstReferenceToBitField`).

A named rvalue reference is an lvalue: in `int h(int&& x)`, `f(x)` calls the `int&` overload
(`#!case NamedRvalueIsLvalue`).  A function returning `int&&` gives an xvalue a reference binds to,
`int&& r = f()` reaching `g` (`#!case RvalueReturn`), and a member of an rvalue is an rvalue:
`f(Move(s).v)` and `f(make().v)` call the `int&&` overload (`#!case RvalueMember`).  A call
returning a reference is an lvalue of what it refers to, whose value is read where a value is
wanted: `int x = v.at(1)`, `long m = same()`, and a reference to a pointer followed by `*ptr()`
(`#!case ReferenceResultRead`).

### Through conversion functions

<!-- tests DclReferenceConversionFunction DclReferenceConversionResults -->

An object of a class with a conversion function to an lvalue reference may bind a reference to
what the function gives ([dcl.init.ref] p5, [over.match.ref] p1).  With `operator int&()` and
`operator A&()`, `int& ri = w` and `A& ra = w` refer to `w`'s members, and assigning through them
changes `w` (`#!case DclReferenceConversionFunction`).

The same happens for (`#!case DclReferenceConversionResults`):

- a reference parameter: `TakeI(w)` changes `w.v`;
- a reference to a base of the type given: `A& ra = w` from `operator B&()`;
- a `const` object's `const` conversion: `const long& rl = cw`;
- a returned reference: `GiveI(w) = 4`.

A conversion function giving a value instead binds a `const` or rvalue reference to a temporary of
it: `const int& rc = n` and `int&& rr = n` from `operator int()`.  An `int&&` bound to a `short`
is to a converted temporary, so assigning through it leaves the `short` as it was
(`#!case DclReferenceConversionResults`).

### Bases

<!-- tests DclReferenceToRepeatedBaseRefused DclReferenceToPrivateBaseRefused
DclReferenceArgumentRepeatedBaseRefused DclReferenceToBaseFromUnrelatedRefused -->

A reference to a base binds to a derived class's object only through a base it has once, and that
the code may reach ([dcl.init.ref] p4): `A& r = d` where `D` has `A` through both `B` and `C` is
refused, as a variable or a parameter (`#!case DclReferenceToRepeatedBaseRefused`,
`#!case DclReferenceArgumentRepeatedBaseRefused`); so is `const A& r = p` through a private base
(`#!case DclReferenceToPrivateBaseRefused`).  A reference to an unrelated class is refused, even to
`const`, unless a conversion makes one (`#!case DclReferenceToBaseFromUnrelatedRefused`).

### Temporaries and their lifetime

<!-- tests DclReferenceTemporaryKept -->

A temporary a reference is bound to lives as long as the reference ([dcl.init.ref] p6,
[class.temporary] p5), as does the whole temporary when the reference is bound to a member of it:

- `const T& kept = T(3)` and `T&& alsoKept = T(4)` are destroyed at the end of their block, not of
  their statement (`#!case DclReferenceBinding`); so are `const int& k = S(5).m`, a `const S&` bound
  to a function's returned object, and one bound to `c ? S(1) : S(2)`
  (`#!case DclReferenceTemporaryKept`).
- A `D` temporary bound to `const B&` or `B&&` is kept whole and destroyed as a `D`.
- One bound to an aggregate's reference member lives as long as the aggregate, and one bound to a
  reference member by a constructor's member initialiser until the constructor returns.  One bound
  to a reference parameter lives until the call's full expression ends, and one bound to a returned
  reference isn't kept ([Special Member Functions](special.md#temporary-objects)).

## List initialisation

<!-- tests DclListInitialisation DclListTooManyForScalarRefused DclListExplicitCopyRefused
DclListNoConstructorRefused DclListEmptyNoDefaultRefused DclInitListReferenceBinds BraceConstructor
BracedListArgument -->

A list in braces initialises in every place an initialiser may be written ([dcl.init.list] p1):
a variable (`int a{ 5 }`, `int b = { 6 }`), a `new` expression (`new int{ 12 }`), a `return`
(`return { 3, 4 }`), a function's argument (`SumP({ 1, 2 })`), a temporary (`P{ 5, 6 }`,
`int{ 3 }`), the right of an assignment (`a = { 9 }`, `p = { 7, 8 }`), a member initialiser and a
default member initialiser (`#!case DclListInitialisation`, `#!case BracedListArgument`).
Written after `=`, or as an argument or returned, it is copy list initialisation; otherwise direct.

What a list does depends on the type it initialises ([dcl.init.list] p3), in this order:

1. An aggregate takes it as its members' values ([Aggregates](#aggregates)): `P p{ 1, 2 }`,
   `int arr[]{ 1, 2, 3 }`.
2. An empty list for a class with a default constructor value initialises it: `C none{ }`
   (`#!case DclListInitialisation`); for a class with neither a default constructor nor an
   initializer-list constructor it is refused (`#!case DclListEmptyNoDefaultRefused`).
3. A `std::initializer_list<E>` is made from it ([below](#stdinitializer_list)).
4. Another class is made by a constructor, chosen by overload resolution with the list's values as
   its arguments, a constructor taking a `std::initializer_list` first: `C two{ 8, 9 }`,
   `C copy = { 2, 3 }`, `return { 5, 6 }` and `ValueOf({ 4, 5 })` all call `C(int, int)`
   (`#!case DclListInitialisation`, `#!case BraceConstructor`).  No constructor taking the values is
   refused (`#!case DclListNoConstructorRefused`), and copy list initialisation by an `explicit`
   constructor is refused (`#!case DclListExplicitCopyRefused`).
5. A list of one value initialises from that value, where the type isn't a class or is a reference
   that can bind to the value: `double d{ 1.5 }`, `long widened{ a }`.  A reference is then bound to
   the value itself: `int& lr{x}`, `const int& lc{x}`, `B& b{d}` to `d`'s base and `int (&ra)[3]{a}`
   refer to `x`, `d` and `a`; a global `int& gr{gx}` and `auto&` do so too.
6. Another reference binds to a temporary made from the list: `const long& ll{x}` holds a copy of
   `x` (`#!case DclInitListReferenceBinds`).  A temporary of a class is made as an object of it is
   ([below](#references-from-lists)).
7. An empty list for anything else value initialises it: `int c{ }` is 0, `int* null{ }` null.
8. Anything else is refused: `int x{ 1, 2 }` (`#!case DclListTooManyForScalarRefused`).

### References from lists

<!-- tests DclReferenceFromList* TestCPPDclReferenceToListRefused -->

A reference to a class binds to a temporary made from the list ([dcl.init.list] p3):

- from an aggregate's values at namespace scope, `const P& g = { 3, 4 };`
  (`#!case DclReferenceFromListGlobal`);
- as a local, by an rvalue reference, and from an empty list (`#!case DclReferenceFromListLocal`);
- by a constructor (`#!case DclReferenceFromListConstructor`);
- for a `constexpr` reference and a static local (`#!case DclReferenceFromListConstexpr`).

A list of one object of the class binds to the object itself (`#!case DclReferenceFromListObject`).
A reference that is neither `const` nor `&&` is refused
(`#!case DclReferenceFromListNotConstRefused`), and so is too long a list
(`#!case DclReferenceFromListTooLongRefused`).

The compiler refuses a reference to an array bound to a list, `const int (&a)[2] = { 3, 4 }`, which
C++14 binds to a temporary array (`#!case TestCPPDclReferenceToListRefused`).

### std::initializer_list

<!-- tests InitializerList InitializerListPreferred InitializerListRangeFor InitializerListForms
DclInitListObjectsDestroyed -->

A constructor whose first parameter is a `std::initializer_list<E>`, or a reference to one, and
whose other parameters all have default arguments, is an initializer-list constructor
([dcl.init.list] p2).  A list in braces calls one before any other constructor
(`#!case InitializerListPreferred`, `#!case InitializerListForms`):

- `V b{ 1, 2 }` calls `V(std::initializer_list<int>)`, where `V a(1, 2)` calls `V(int, int)`;
- a class without one, `W c{ 1, 2 }`, takes the other constructor;
- an empty list calls the default constructor, `D a{}`; a class without a default constructor
  gets its initializer-list constructor with an empty list, `V d{}`.

A function taking a `std::initializer_list` is called with a list (`sum({ 1, 2 })`), and a
range-based `for` and `auto l = { 4, 5 }` make one (`#!case InitializerList`,
`#!case InitializerListRangeFor`).  `auto x{5}` is an `int` (`#!case InitializerListForms`), as
C++17 has it (N3922), where N4140 makes it a `std::initializer_list<int>`; `auto x{1, 2}` is
refused.

`std::initializer_list` isn't built in: a list that would make one, `auto l = { 1, 2 }` or
`for (int x : { 1, 2, 3 })`, is refused unless the program has declared `std::initializer_list`,
as `<initializer_list>` does (p2).

The `std::initializer_list` refers to an array of `E` whose elements are copy initialised from the
list's values, which mustn't narrow (p5).  The array lives as a temporary of its full expression,
or as long as the `std::initializer_list` variable it initialises (p6).  The objects made for
`Sum({ D(1), D(2) })` are destroyed when the call's statement ends, and those of a local
`std::initializer_list` at the end of its block (`#!case DclInitListObjectsDestroyed`).

Where the array is put and the layouts of `std::initializer_list` the compiler fills are on
[Objects at Run Time](objects.md#stdinitializer_list).

### Narrowing

<!-- tests DclListNarrowing* DclGlobalArrayNarrowingRefused NarrowingVariable NarrowingFloating
NotNarrowing TestCPPDclNarrowingByProcessor TestCPPDclNarrowingInArguments -->

A value in braces mustn't be narrowed by the conversion to the type it initialises
([dcl.init.list] p3, p7).  A narrowing conversion is one of:

- a floating point value to an integer type: `int x{ 2.5 }` (`#!case DclListNarrowingDoubleRefused`,
  `#!case NarrowingFloating`);
- a `double` or `long double` to a smaller floating type, unless the value is a constant in that
  type's range: `float f{ d }` (`#!case DclListNarrowingToFloatRefused`);
- an integer to a floating type, unless the value is a constant the type holds: `float f{ big }`
  (`#!case DclListNarrowingIntToFloatRefused`), where `float fromInt{ 16 }` is taken;
- an integer to an integer type that can't hold every value of the source's type, unless the value
  is a constant the type holds: `int x{ l }` of a `long long`
  (`#!case DclListNarrowingVariableRefused`), `char c{l}` of a `long` (`#!case NarrowingVariable`),
  `unsigned char c{ 300 }` (`#!case DclListNarrowingConstantRefused`), `unsigned int u{ -1 }`
  (`#!case DclListNarrowingNegativeRefused`).  `char fits{ k }` of a `const int k = 100` and
  `unsigned char fromConstant{ 200 }` are taken (`#!case DclListInitialisation`), and so are
  `char c{65}`, `S s{66, 3}` and `long l{c}` (`#!case NotNarrowing`).

The rule is checked on a variable, a scalar argument, `new`, an assignment, a member initialiser,
a default member initialiser, each value of an aggregate's list, a global array's too, and each
element of a `std::initializer_list` (`#!case DclListNarrowingInAggregateRefused`,
`#!case DclListNarrowingArgumentRefused`, `#!case DclGlobalArrayNarrowingRefused`).  Conversions
inside the values aren't checked, only the last one to the element: `{ f(2.0) }` with an
`int f(int)` is taken.  A narrowing is refused with *"The conversion could lose some of the value,
which an initialiser in braces may not"*; a C source has no such rule
([Extensions](extensions.md#c-sources)).

Whether an integer conversion narrows depends on the processor, as `int` is 16 bits on the W65C816
and 32 on the 65C64 (`#!case TestCPPDclNarrowingByProcessor`):

| In braces | W65C816 | 65C64 |
|---|---|---|
| `int x{ l }` of a `long` | Refused | Taken: the same 32 bits |
| `int x{ u }` of an `unsigned short` | Refused | Taken |
| `int i{ 70000 }` | Refused | Taken |
| `int x{ l }` of a `long long` | Refused | Refused |

[`CCPP65TypeChecker::Narrows`] decides, by the two types' sizes and signedness and, for a constant,
its value.  It is short of C++14's rule in these places, all taken where C++14 refuses them:

- A constructor's arguments in braces aren't checked: `C c{ 2.5 }`, `C{ 2.5 }`, `C c = { 1, 2.5 }`
  and `Take({ 2.5 })` with `C(int)` or `C(int, int)` are taken
  (`#!case TestCPPDclNarrowingInArguments`).
- A `return` of a list in braces isn't checked: `return { d };` from a function returning `int`
  ([Statements](statements.md#where-the-compiler-differs)).
- An enumeration's values aren't checked, nor conversions to `bool`: `char c{A}` with an enumerator
  `A` of 300, and `bool b{2}`, are taken.
- A constant converted to a floating type is never narrowing: `float f{ 1e300 }`, out of `float`'s
  range, and `float f{ 16777217 }`, which a `float` can't hold exactly, are taken.

The compiler can warn of an integer narrowed outside braces too (`mbWarnNarrowing`, off), on
[Diagnostics](diagnostics.md#warnings).

## Order of initialisers

<!-- tests DclInitialisationFirstToLast DclListOrderVariable DclListOrderCopy DclListOrderTemporary
DclListOrderMembers DclListOrderReturn DclListOrderArgument DclListOrderBase DclListOrderArray
DclListOrderVariadic DclListOrderObjects DclListOrderPack DclListOrderConverted
DclListOrderInAggregate DclListOrderNested DclListOrderStatic ListElementThrows -->

A declaration's declarators are initialised one after another, first to last, each before the next
is declared, so `int a = N(1), b = N(2) + a` calls `N(1)` first and gives `b` the new `a`
([dcl.decl] p3).  The values of a list in braces are worked out first to last, each with its side
effects before the next ([dcl.init.list] p4).  The compiler does so for an aggregate, its members
made in order and destroyed the last first, and for a `std::initializer_list`'s array
(`#!case DclInitialisationFirstToLast`).

A list in braces that calls a constructor is worked out the same way, though its values are the
constructor's arguments: in `C d{ N(1), N(2) }` `N(1)` is called first, on both processors
([`CCPP65IRFrontEnd::GatherArguments`]).  It is so in each place a list may be:

- a variable's, `T t{...}` (`#!case DclListOrderVariable`) and `T t = {...}`
  (`#!case DclListOrderCopy`), one with static storage (`#!case DclListOrderStatic`), and each
  element's of an array (`#!case DclListOrderArray`) or member's of an aggregate
  (`#!case DclListOrderInAggregate`);
- a temporary's, `T{...}` (`#!case DclListOrderTemporary`), an argument's
  (`#!case DclListOrderArgument`) and a `return`'s (`#!case DclListOrderReturn`);
- a member's (`#!case DclListOrderMembers`) or a base's (`#!case DclListOrderBase`) in a
  constructor.

Each element is worked out and converted to its parameter's type (`#!case DclListOrderConverted`),
one for `...` too (`#!case DclListOrderVariadic`), before the next.  A pack's are in its order
(`#!case DclListOrderPack`), and a list within an element is worked out with that element
(`#!case DclListOrderNested`).  Objects made for the elements are destroyed the last first
(`#!case DclListOrderObjects`), and an element that throws keeps those after it from being worked
out (`#!case ListElementThrows`).

The arguments of `C c(N(1), N(2))`, in parentheses, are a call's, whose order C++14 leaves open: the
last is worked out first ([Expressions](expressions.md#order-of-evaluation)).

## Left to the implementation

<!-- tests TestCPPDclReferenceMemberSize -->

What clause 8 leaves to the implementation, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [dcl.ref] p4 | Whether a reference takes storage | A reference member is a pointer's 4 bytes: `sizeof` of `struct R { int& r; }` is 4 on both ([Data Layout](data.md#pointers-and-references), `#!case TestCPPDclReferenceMemberSize`) |
| Annex B | The largest array (a limit of the implementation) | [Largest array](#largest-array) |
| [dcl.fct.default] p9 | The order default arguments are worked out in | The last first, before the arguments given ([Expressions](expressions.md#order-of-evaluation)) |
| [dcl.fct.def.general] p8 | `__func__`'s string, and whether it has an address of its own | [Extensions](extensions.md#function-name-__func__-and-its-family) |
| [dcl.init] p12 | The value of an automatic object not initialised (indeterminate) | What its frame's bytes held |
| [dcl.init.list] p6 | Whether a list's array is in read-only memory | It is made in the frame at run time ([Objects at Run Time](objects.md#stdinitializer_list)) |

## Where the compiler differs

<!-- tests TestCPPDclTakenByTheCompiler TestCPPDclUnknownBoundPointerRefused -->

The compiler accepts these, which C++14 refuses:

- Narrowing conversions in braces in a constructor's arguments, a `return`, from an enumeration,
  to `bool`, and of constants converted to a floating type ([Narrowing](#narrowing)).
- A class defined in a parameter's type, `int f(struct T { int a; } t)` ([dcl.fct] p9,
  `#!case TestCPPDclTakenByTheCompiler`).
- A default argument on a pointer to a function's parameter
  ([Default arguments](#default-arguments)).
- A scoped enumerator as an array's bound, `int a[E::B]`, and a pointer to an array of an abstract
  class, `A (*q)[2]` ([dcl.array] p1, `#!case TestCPPDclTakenByTheCompiler`).

It refuses these, which C++14 takes:

- A pointer or a reference to an array of unknown bound, `extern int a[]; int (*p)[] = &a;`
  ([dcl.array] p3, `#!case TestCPPDclUnknownBoundPointerRefused`).
- A reference to an array bound to a list in braces ([List initialisation](#list-initialisation)).

It follows later rules that g++ follows too, on purpose:

- `auto x{5}` is an `int`, as in C++17 (N3922).
- A default argument may name a local or an earlier parameter where it isn't evaluated (CWG 2082,
  `#!case DclDefaultArgumentUnevaluatedLocal`).

## Not supported

- Variable length arrays, a g++ extension: an array's bound must be a constant.
- Designated initialisers ([Designators](#designators)).
