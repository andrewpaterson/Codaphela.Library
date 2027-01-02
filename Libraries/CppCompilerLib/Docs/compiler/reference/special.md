# Special Member Functions

C++14's clause 12: constructors; temporary objects; conversions by constructors and conversion
functions; destructors; a class's own `operator new` and `operator delete`; how bases and members
are initialised; what an object is while it is made and destroyed; copying and moving; and
inheriting constructors.  Each rule is given in this page's own words with its N4140 section; then
what N4140 leaves to the implementation and the compiler's answer; where the compiler differs from
C++14; and what it doesn't support.

What the compiler builds to make these work (vtables and construction vtables, the deleting
destructor and the count `new[]` keeps) is on [Objects at Run Time](objects.md); where bases and
members are in the object on [Data Layout](data.md).  How an object is passed and returned by value,
who makes and who destroys it, is on [Calling Conventions](calling.md#objects-passed-by-value).
Unions with members that have constructors are on [Classes](classes.md#members-with-constructors);
virtual bases' construction on
[Derived Classes](derived.md#making-copying-and-destroying-virtual-bases); `= default` and
`= delete` on [Declarators](declarators.md#default); and `new` and `delete` themselves on
[Casts, typeid, new and delete](casts-and-memory.md#new).

Every case on this page returns the same value on both processors.

## Special member functions

<!-- tests SpecialMemberRulesKept -->

The default constructor, the copy and move constructors, the copy and move assignment operators
and the destructor are the *special member functions*: when a class doesn't declare one, and the
program needs it, the compiler declares and defines it ([special] p1).  The compiler's own are
`inline` and `public`, and they may be named, called and have their address taken as the program's
are ([special] p2).  The program's special member functions obey access as any member does
([special] p4, [Member Access Control](access.md)).

A class's *potentially constructed subobjects* are its non-static data members, its direct bases
that aren't virtual and, unless it is abstract, its virtual bases ([special] p5).  Whether the
compiler's special member functions are deleted, or trivial, depends on them.

What the refusals in the sections below leave allowed works: a reference and a `const` member given
values by a constructor's member initialisers; a `const` member with a default member initialiser;
a delegating constructor; an `explicit` conversion function used as a condition; `~S(void)`; an
aggregate with a reference and a `const` member; a class whose member can only be moved being
moved; and one whose copy constructor is the program's though its member can't be copied
(`#!case SpecialMemberRulesKept`).

## Constructors

<!-- tests SpecialConstructorVirtualRefused SpecialConstructorStaticRefused
SpecialConstructorReturnTypeRefused TestCPP65IRConstructors -->

A constructor is declared with its class's name and a parameter list.  It has no name of its own,
so name lookup never finds it; a functional notation conversion, `S(1, 2)`, makes an object with it
([class.ctor] p1, p2).  The only specifiers a constructor's declaration may have are `friend`,
`inline`, `explicit` and `constexpr` ([class.ctor] p1): a `virtual` or a `static` constructor is
refused (`#!case SpecialConstructorVirtualRefused`, `#!case SpecialConstructorStaticRefused`), and
so is one with a return type, `int S()` (`#!case SpecialConstructorReturnTypeRefused`).

A constructor makes its object in this order: the bases, then the members, then its body runs
([class.base.init] p11, [order of initialisation](#order-of-initialisation)).  An object
`S(...)` made in an expression has no name; how long it lives is in
[Temporary objects](#temporary-objects) ([class.ctor] p9, p10).  `#!case TestCPP65IRConstructors`
shows the order a base, a member and the constructor's body run in, and the destructors after
them in the reverse order; it also checks objects destroyed by `return`, `break` and `continue`;
temporaries in a `for` statement's step and a `switch`'s condition; `new` and `delete` through a
virtual destructor; and placement `new`.

C++14 refuses `return 5;` in a constructor ([class.ctor] p8); the compiler accepts it and throws
the value away ([Statements](statements.md)).

### Default constructors

<!-- tests SpecialImplicitDefaultConstructor SpecialDefaultConstructorReferenceRefused
SpecialDefaultConstructorConstRefused SpecialDefaultConstructorMemberRefused
SpecialDefaultConstructorBaseRefused SpecialDefaultConstructorArrayMemberRefused
SpecialDefaultConstructorInnerPartRefused SpecialDefaultConstructorDeletedMemberRefused
SpecialDefaultConstructorPartsKept SpecialNoImplicitDefaultRefused SpecialDefaultedConstructor
SpecialDefaultedConstructorZeroed
SpecialConstexprImplicitConstructor TrivialConstructor* TrivialClassDefaulted TrivialClassDeleted
SpecialPartDeletedDestructorNewRefused -->

A *default constructor* is one that can be called with no arguments: no parameters, or defaults for
all of them ([class.ctor] p4).  A class that declares no constructor at all gets one from the
compiler.  It does what a constructor with no member initialisers and an empty body would: members
with constructors are made by their default constructors, members with default member initialisers
from those, and other members are left as default initialisation leaves them
([class.ctor] p5, `#!case SpecialImplicitDefaultConstructor`).  `S()` and `S{}` value initialise:
the other members are zero ([dcl.init] p8, the same case).

A class that declares any constructor gets no default constructor from the compiler, so `S s;` with
only `S(int)` is refused (`#!case SpecialNoImplicitDefaultRefused`).  `S() = default;` asks for the
compiler's one beside the program's others (`#!case SpecialDefaultedConstructor`), so `S()` and `S{}` zero
the object there too ([`CCPPClass::IsZeroedFirst`], `#!case SpecialDefaultedConstructorZeroed`).  One
defined `= default` after the class is the program's ([dcl.fct.def.default] p5), and they don't.

The compiler's default constructor is deleted, and making an object with it refused, when it
couldn't make every part ([class.ctor] p4):

| The class has | Refused |
|---|---|
| a reference member without a default member initialiser | `#!case SpecialDefaultConstructorReferenceRefused` |
| a `const` member without a default member initialiser, of a type without a default constructor the program wrote (`const int k;`) | `#!case SpecialDefaultConstructorConstRefused` |
| a member, or an array member's elements, of a class without a default constructor | `#!case SpecialDefaultConstructorMemberRefused`, `#!case SpecialDefaultConstructorArrayMemberRefused` |
| a base without one | `#!case SpecialDefaultConstructorBaseRefused` |
| a member whose class's own default constructor is deleted, by these rules or `= delete` | `#!case SpecialDefaultConstructorInnerPartRefused`, `#!case SpecialDefaultConstructorDeletedMemberRefused` |
| a union member whose default constructor isn't trivial, and no constructor of its own | [Classes](classes.md#members-with-constructors) |

A part made some other way doesn't delete it: a member whose constructor has defaults for all its
parameters, one with a default member initialiser, a base or member whose class's constructor makes
its own parts, and parts whose classes have compiler-made default constructors
(`#!case SpecialDefaultConstructorPartsKept`).

It is deleted too when a part's destructor is deleted or can't be reached ([class.ctor] p4,
[below](#a-part-that-cant-be-destroyed)): with `struct M { ~M() = delete; }; struct S { M m; };`,
`new S` is refused (`#!case SpecialPartDeletedDestructorNewRefused`).  One declared `= default` is
deleted by all these rules as one that isn't declared is ([`CCPPBinder::IsDefaultDeleted`],
`#!case SpecialPartDestructorDefaultedRefused`), and `__is_constructible` says so
(`#!case SpecialPartsDestroyedTraits`).

The compiler's default constructor is `constexpr` when a constructor the program wrote doing the
same could be: `constexpr P p = P();` of a class whose members have constant default member
initialisers is a constant (`#!case SpecialConstexprImplicitConstructor`).

A default constructor is *trivial* when the compiler wrote it and it has nothing to do: the class
has no virtual functions or virtual bases, no default member initialisers, and its bases and class
members have trivial default constructors too ([class.ctor] p4,
[`CCPPClass::HasTrivialDefaultConstructor`]).  A trivial one runs no code.

One that is `= default` in its class is as trivial as one the class doesn't declare, whatever other
constructors there are (`#!case TrivialConstructorDefaulted`); `#!case TrivialConstructorParts` has
the virtual functions, initialisers, bases and members that make one not trivial.  One declared in
the class and `= default` after it is the program's own, so it isn't trivial
(`#!case TrivialConstructorDefaultedAfter`).  A template's instances are as other classes, and a
private one is trivial too (`#!case TrivialConstructorInstances`).  A class with a trivial default
constructor that is trivially copyable is a trivial class ([class] p6,
`#!case TrivialClassDefaulted`), a deleted constructor counting as a trivial one
(`#!case TrivialClassDeleted`).  The traits that ask are on [Extensions](extensions.md#type-traits).

### Members a constructor leaves alone

<!-- tests TestCPPSpecialArrayMemberZeroed -->

A member that a constructor doesn't initialise, and whose type has no constructor, has an
indeterminate value ([class.base.init] p8).  The compiler leaves such a member as the memory held
it, but for a member that is an array of scalars, which every constructor that runs zeroes: with
`struct S { int a[3]; int x; S() { } };` made where the memory held 7s, `a` is zeros and `x` is
still 7 (`#!case TestCPPSpecialArrayMemberZeroed`).  A constructor the compiler wrote or one that is
`= default` does the same; a class whose default constructor is trivial runs nothing, so its arrays
aren't zeroed.  The zeroing costs the array's size in time each time an object is made.

## Temporary objects

<!-- tests SpecialUnnamed* SpecialTemporaryLifetime TemporariesDestroyed TemporariesReverseOrder
ConditionalTemporaryOrder SpecialTemporaryBoundToReference ReferenceBoundToTemporary
SpecialTemporaryOfReferenceCall ReferenceMemberAndGlobal ReferenceTemporaryScopes
GlobalReferenceTemporaries StaticObjectTemporary* AggregateReferenceTemporary*
MemberReferenceTemporary* ArrayDefaultArgumentTemporaries* TestCPPSpecialArgumentTemporaries -->

A temporary object of a class is made when a reference is bound to a prvalue, a prvalue is
returned, a conversion makes a prvalue, an exception is thrown, and by some initialisations
([class.temporary] p1).  When a copy or move of one is left out
([copy elision](#copy-elision)), what the left out copy would need must still be allowed: its
constructor and the destructor must be accessible and not deleted (the same paragraph).

So must the destructor of every object that has no name, where it is made
([`CCPPBinder::ReachesDestructor`]).  With a private or deleted `~X()`, these are refused:

- `X();` (`#!case SpecialUnnamedPrivateDestructorRefused`,
  `#!case SpecialUnnamedDeletedDestructorRefused`) and `const X& r = X();`
  (`#!case SpecialUnnamedReferenceRefused`);
- an argument for a parameter of type `X` (`#!case SpecialUnnamedArgumentRefused`);
- a call of a function that returns an `X` (`#!case SpecialUnnamedResultRefused`), and
  `return X();` in one (`#!case SpecialUnnamedReturnRefused`).

The class's own functions and its friends may do each of them, `new X` may be written anywhere, and
the call that is `decltype`'s whole operand makes no object (`#!case SpecialUnnamedDestroyed`).

A temporary is destroyed as the last step of the full expression it was made in, an exception
leaving that expression too ([class.temporary] p3).  `make().v() + T().v()` has destroyed both by
the next statement (`#!case TemporariesDestroyed`), and `T(3).Get()` is destroyed after the whole
initialiser it is in is worked out (`#!case SpecialTemporaryLifetime`).

Temporaries of one full expression are destroyed in the reverse of the order they were made
([class.temporary] p5).  `f(S(T(1)))` destroys the `S`, then the `T`
(`#!case TemporariesReverseOrder`), also in an operand of `?:` that is worked out only sometimes
(`#!case ConditionalTemporaryOrder`).  A call's arguments are worked out last first
([Calling Conventions](calling.md#arguments)), so `Sum(T(1), T(2))` makes `T(2)` first and destroys
`T(1)` first (`#!case TestCPPSpecialArgumentTemporaries`).

A `for` statement's step and a `switch`'s condition are full expressions of their own
(`#!case TestCPP65IRConstructors`).

A temporary bound to a reference lives as long as the reference; so does the whole temporary when
the reference is bound to a part of it ([class.temporary] p5).  `const T& a = T(1)`,
`T&& b = T(2)` and `const T& c = H(3).t` keep their temporaries until the block ends
(`#!case SpecialTemporaryBoundToReference`), as do `const S& r = make()` and `const int& i = 4`
(`#!case ReferenceBoundToTemporary`).

A derived class's temporary bound to a reference to its base is kept whole and destroyed as the
derived class.  The kept temporaries are destroyed with the other objects of their block, the last
made first, and one in a loop's body each time round (`#!case ReferenceTemporaryScopes`).

A namespace scope reference bound to a temporary keeps it to the end of the program:
`const S& g1 = make();`, `const S& g2 = 4;` (made by `S(int)`), `const S& g3 = D();` and
`const long& g4 = 7;` (`#!case GlobalReferenceTemporaries`).  A reference member bound by a
constructor to its parameter refers to what the argument was (`#!case ReferenceMemberAndGlobal`).

A temporary bound to an aggregate's reference member by its list lives as long as the aggregate
([class.temporary] p5): `A a = { S(1), 2 };` with a `const S& s` member keeps the `S` until the
block ends (`#!case AggregateReferenceTemporary`), and it is destroyed with the block's other
objects, the last made first (`#!case AggregateReferenceTemporaryOrder`).  It is so:

- for an aggregate in another (`#!case AggregateReferenceTemporaryNested`), and for each element of
  an array (`#!case AggregateReferenceTemporaryArray`);
- each time round a loop (`#!case AggregateReferenceTemporaryLoop`), and where a `return` leaves the
  block (`#!case AggregateReferenceTemporaryReturn`);
- in a template (`#!case AggregateReferenceTemporaryInstance`);
- for a derived class's temporary bound to a base (`#!case AggregateReferenceTemporaryBase`);
- for an aggregate that is itself a temporary a reference keeps
  (`#!case AggregateReferenceTemporaryBound`).

The initialiser's other temporaries go at its end (`#!case AggregateReferenceTemporaryOthers`).  An
aggregate made in an expression goes at the expression's end with what it keeps
(`#!case AggregateReferenceTemporaryExpression`), and one made by `new` keeps nothing past the full
expression, so its reference dangles (`#!case AggregateReferenceTemporaryNew`).

An aggregate of static storage keeps the temporary in static storage of its own, beside it
([`CCPP65IRFrontEnd::StaticTemporary`]) and labelled for it ([Names](names.md)).  Each object has
its own (`#!case StaticObjectTemporaryOwnStorage`).  The aggregate may be:

- a global (`#!case StaticObjectTemporary`), `const` or not (`#!case StaticObjectTemporaryConst`),
  or a `thread_local` (`#!case StaticObjectTemporaryThread`);
- a static member (`#!case StaticObjectTemporaryMember`), a class template's too
  (`#!case StaticObjectTemporaryTemplate`);
- a static local (`#!case StaticObjectTemporaryLocal`), whose temporary is made once with it
  (`#!case StaticObjectTemporaryOnce`), an inline function's or a template's too
  (`#!case StaticObjectTemporaryInline`);
- an aggregate in another (`#!case StaticObjectTemporaryNested`), or an element of an array
  (`#!case StaticObjectTemporaryArray`).

The temporary may be:

- bound to another temporary (`#!case StaticObjectTemporaryTwice`);
- made from a list (`#!case StaticObjectTemporaryAggregate`), at run time
  (`#!case StaticObjectTemporaryRunTime`) or by a conversion function
  (`#!case StaticObjectTemporaryConversion`);
- of a derived class (`#!case StaticObjectTemporaryBase`) or one with a vtable
  (`#!case StaticObjectTemporaryVirtual`);
- written through an `int&&` (`#!case StaticObjectTemporaryRvalue`).

One with a destructor is destroyed after the aggregate, when the program ends
(`#!case StaticObjectTemporaryDestroyed`, `#!case StaticObjectTemporaryLocalDestroyed`,
`#!case StaticObjectTemporaryManyDestroyed`).

A `constexpr` aggregate's temporary is part of the constant
(`#!case StaticObjectTemporaryConstexpr`), a `static constexpr` local's too
(`#!case StaticObjectTemporaryLocalConstexpr`), and its address is a constant
(`#!case StaticObjectTemporaryConstexprAddress`).  A `constexpr` local that isn't `static` can't be
bound to one, as its address is no constant (`#!case StaticObjectTemporaryLocalConstexprRefused`).

A temporary bound to a reference member by a constructor's member initialiser lives until the
constructor returns ([class.temporary] p5, `#!case MemberReferenceTemporary`), by a `return` in its
body too (`#!case MemberReferenceTemporaryReturn`), and so does a temporary number
(`#!case MemberReferenceTemporaryScalar`).  A base's constructor's goes before the derived class's
body (`#!case MemberReferenceTemporaryBase`), and a delegated constructor's before the body of the
one that delegates (`#!case MemberReferenceTemporaryDelegated`).  The reference dangles once the
constructor has returned.

The temporaries of the default arguments of the constructor that makes an array's element are
destroyed before the next element is made ([class.temporary] p4,
`#!case ArrayDefaultArgumentTemporaries`), in an array made by `new`
(`#!case ArrayDefaultArgumentTemporariesNew`) and in a member
(`#!case ArrayDefaultArgumentTemporariesMember`).

An exception thrown while any of these temporaries is kept destroys it.  It may be thrown:

- by an aggregate's next value (`#!case AggregateReferenceTemporaryThrow`) or in its block
  (`#!case AggregateReferenceTemporaryThrowBody`);
- in the constructor's body (`#!case MemberReferenceTemporaryThrow`) or by its next member
  initialiser, where its handler finds them gone (`#!case MemberReferenceTemporaryTryBlock`);
- by an array's element (`#!case ArrayDefaultArgumentTemporariesThrow`,
  `#!case ArrayDefaultArgumentTemporariesNewThrow`).

A temporary bound to a reference parameter lives until the call's full expression ends, and one
bound to the value a `return` gives isn't kept ([class.temporary] p5).

A local reference given what a call returns by reference, `const T& r = Pass(T(5));` with
`const T& Pass(const T&)`, or `const S& r = Maker().Get();`, is bound to no temporary of its
initialiser: each one made for the call is destroyed at the initialiser's end, as any
full-expression's are, and where the function returned its own argument the reference dangles, as
C++14 has it (`#!case SpecialTemporaryOfReferenceCall`).

## Conversions

<!-- tests SpecialTwoUserConversionsRefused SpecialUserThenStandardConversion
SpecialConversionHidesSameTypeOnly TestCPPSpecialConversionsTaken -->

A class's constructors and its conversion functions convert values to and from it: these are the
*user-defined conversions*.  They are used for implicit conversions, for initialisation and for
explicit conversions ([class.conv] p1), only where one is unambiguous, and access is checked after
the choice is made ([class.conv] p2).

At most one user-defined conversion is applied to a value implicitly ([class.conv] p4): `Take(1)`
with `Take(B)`, `B(A)` and `A(int)` would need two and is refused
(`#!case SpecialTwoUserConversionsRefused`).  Standard conversions may come before and after it:
`Get(m)` with `long Get(long)` and `M::operator short()` converts `m` to `short`, then to `long`
(`#!case SpecialUserThenStandardConversion`, [Overloading](overloading.md)).

A derived class's conversion function hides a base's only when the two convert to the same type
([class.conv] p5): with `X::operator int()` and `Y : X` with `operator long()`, `int a = y` uses
`X`'s and `long b = y` `Y`'s, and in a class `Z : X` with its own `operator int()` that one hides
`X`'s (`#!case SpecialConversionHidesSameTypeOnly`).  Where the two are equally good, C++14 refuses
the conversion as ambiguous; the compiler takes one: `if (y)` with `X::operator int()` and
`Y::operator char()` is accepted (`#!case TestCPPSpecialConversionsTaken`).

### Conversion by constructor

<!-- tests SpecialConvertingConstructor ConvertingConstructors SpecialAssignThroughExplicitRefused
SpecialExplicitCopyInitialisationRefused SpecialExplicitArgumentRefused ExplicitConstructorImplicit
SpecialExplicitDirect SpecialExplicitDefaultConstructor -->

A constructor declared without `explicit` is a *converting constructor*: it converts its
parameters' types to its class ([class.conv.ctor] p1).  One taking a single argument converts in a
copy initialisation (`N a = 4;`), for an argument (`Get(5)` with `Get(N)`) and for an assignment
(`a = 6;`), through a temporary (`#!case SpecialConvertingConstructor`).  So does one from a
`const char*`, one to a class whose constructor takes another class, and a `return 4;` from a
function returning the class (`#!case ConvertingConstructors`).  A copy or move constructor that
isn't `explicit` converts too ([class.conv.ctor] p3).

An `explicit` constructor makes objects only where direct initialisation or a cast is written
([class.conv.ctor] p2): `N a(4)` and `static_cast<N>(5)` (`#!case SpecialExplicitDirect`), not
`N a = 4;` (`#!case SpecialExplicitCopyInitialisationRefused`), an argument
(`#!case SpecialExplicitArgumentRefused`, `#!case ExplicitConstructorImplicit`) or the temporary of
an assignment (`#!case SpecialAssignThroughExplicitRefused`).  An `explicit` default constructor
still default and value initialises: `Z a;`, `Z b{};` and `Z c = Z();`
(`#!case SpecialExplicitDefaultConstructor`).

### Conversion functions

<!-- tests SpecialConversionFunction ConversionFunctions SpecialExplicitConversionFunction
ExplicitConversionOperator SpecialExplicitConversionCopyInitialisationRefused
SpecialConversionFunctionReturnTypeRefused SpecialConversionFunctionParameterRefused
SpecialConversionFunctionTemplate SpecialConversionToBaseNeverUsed SpecialConversionFunctionVirtual
SpecialConversionTemplateNamed SpecialConversionTemplateNamedTypes
SpecialConversionTemplateNamedFunction SpecialConversionTemplateNamedPlaces
SpecialConversionTemplateNamedReferences SpecialConversionTemplateNamedDependent
SpecialConversionNamedOtherRefused SpecialConversionTemplateNamedNoneRefused
SpecialConversionTemplateNamedConstRefused SpecialConversionNamedConst
SpecialConversionNamedConstRefused SpecialConversionNamedVolatile SpecialConversionNamedReference
SpecialConversionTemplateNamedConst SpecialConversionTypeOfClass SpecialConversionTypeOfInstance
SpecialConversionTypeNamed SpecialConversionToMemberPointer SpecialConversionTypeOfOtherClassRefused
SpecialConversionTypeNotDeclaredRefused -->

A member function `operator T()` is a *conversion function*: it converts its class to `T`
([class.conv.fct] p1).  It has no return type written and no parameters: `int operator int()` and
`operator int(int)` are refused (`#!case SpecialConversionFunctionReturnTypeRefused`,
`#!case SpecialConversionFunctionParameterRefused`).

It converts for an initialisation, an operand of arithmetic and an argument
(`#!case SpecialConversionFunction`).  `T` may be a class, a reference (`operator int&()` binds
`int& r = b` to the member it returns) or a pointer (`#!case ConversionFunctions`), to a member too:
`operator int B::*()` (`#!case SpecialConversionToMemberPointer`).

The type in a conversion function's qualified name, `A::operator I`, is looked for in the class
first, then where the name is written ([class.qual] p1, [basic.lookup.classref] p7).  So with
`typedef int I;` in `A`, private or not, `A::operator I() { ... }` defines `A`'s `operator int`
outside it (`#!case SpecialConversionTypeOfClass`), and so for a class template's
(`#!case SpecialConversionTypeOfInstance`).  `&A::operator I`, `a.A::operator I()` and
`friend A::operator I();` name it too (`#!case SpecialConversionTypeNamed`).  A type of another
class isn't found (`#!case SpecialConversionTypeOfOtherClassRefused`), and `A`'s `I` hides one
outside it (`#!case SpecialConversionTypeNotDeclaredRefused`).

A conversion to the class itself, to a base of it or to `void` is never used: `B c = x;` with
`X : B` and `X::operator B()` copies `x`'s `B` part, as do `B d(x)` and `e = x`; only
`x.operator B()` calls it (`#!case SpecialConversionToBaseNeverUsed`).

A conversion to a class derived from the one initialised makes a temporary of the derived class.

- `K3 o = k` with `operator K4()`, `K4 : K3`, copies or moves the temporary's `K3` part to `o`
  ([dcl.init] p17, 17.6.2).
- `const K3& r = k` binds to that part of it, which lasts as long as `r` ([dcl.init.ref] p5,
  5.2.1.2).
- `(K4)k`, `static_cast<K4>(k)`, `K4(k)` and `K4 d(k)` take `K4`'s copy or move constructor,
  declared or the compiler's, with what `operator K4()` returns ([dcl.init] p17, 17.6.1), unless a
  constructor of `K4`'s own takes `k`.  The result is made in place, as `K4 d = k` makes it, the
  copy being one C++14 lets a compiler leave out.

Findings 17, 19 and 22 of [differential testing](../design/differential.md#findings) have the cases.

Conversion functions are inherited and may be virtual ([class.conv.fct] p4, p5): `int i = rv;`
through a `V&` to a `W` calls `W`'s, and `int j = u;` of a `U` that doesn't declare one calls
`V`'s (`#!case SpecialConversionFunctionVirtual`).  A conversion function template,
`template<class T> operator T()`, converts to each type asked for (`int`, `long`, `char`,
`double`), in a cast and in `x.operator long()` ([temp.mem] p5,
`#!case SpecialConversionFunctionTemplate`).

A conversion function template's instance is called by its name as a function is, `a.operator int()`
(`#!case SpecialConversionTemplateNamed`):

- The template's arguments are deduced from the type named, exactly: of `operator T()` and
  `operator T*()`, `a.operator int*()` is the second, the more specialised
  (`#!case SpecialConversionTemplateNamedTypes`), and `a.operator int&()` is `operator T&()`'s
  (`#!case SpecialConversionTemplateNamedReferences`).
- A function to the type is taken before a template's instance
  (`#!case SpecialConversionTemplateNamedFunction`).
- It may be called on `this`, through a pointer, of a base and qualified
  (`#!case SpecialConversionTemplateNamedPlaces`), and name a type of the template it is called in
  (`#!case SpecialConversionTemplateNamedDependent`).

A type the class has no conversion function to is refused, with functions to other types
(`#!case SpecialConversionNamedOtherRefused`) or a template with no such instance
(`#!case SpecialConversionTemplateNamedNoneRefused`).  So is a call on a `const` object of one that
isn't `const`, a function (`#!case SpecialConversionNamedConstRefused`) or a template
(`#!case SpecialConversionTemplateNamedConstRefused`).

Of functions to one type the one called is chosen by the object, as any member function's overload
is: `const` or not (`#!case SpecialConversionNamedConst`), of templates too
(`#!case SpecialConversionTemplateNamedConst`), `volatile`
(`#!case SpecialConversionNamedVolatile`), and `&` or `&&`
(`#!case SpecialConversionNamedReference`).

The object converted is the function's `this`, so a `const` object (and `*this` in a `const` member
function) is converted only by `const` conversion functions.  `K4 k = o`, `int i = o`, `if (o)`,
`const K1& r = o` and `f(o)` are refused for a `const` `o` whose function isn't `const`.  With
`operator K4()` and `operator K4() const`, a `const` object takes the second and another the first
([over.match.funcs] p4; finding 25 of [differential testing](../design/differential.md#findings)).

A conversion function may be `explicit`; it is then used only for direct initialisation and the
casts ([class.conv.fct] p2), and where a value is converted to `bool` as a condition ([conv] p4):
`if (b)`, `!B{0}` and `static_cast<bool>(b)` (`#!case SpecialExplicitConversionFunction`), and
`s ? 1 : 0` (`#!case ExplicitConversionOperator`); `bool x = b;` is refused
(`#!case SpecialExplicitConversionCopyInitialisationRefused`).  A direct initialisation of a
non-class type by one, `bool t(e);`, is taken
([Standard Conversions](conversions.md#conversion-sequences)).

C++14 refuses a `static` conversion function ([class.conv.fct] p6); the compiler accepts one
(`#!case TestCPPSpecialConversionsTaken`).  A conversion function to the class's own type,
`operator X()` in `X`, isn't parsed ("Expected an operator"); C++14 takes the declaration, though it
is never used.

## Destructors

<!-- tests SpecialDestructorParameterRefused SpecialDeletedDestructorRefused
SpecialDestructorCallDeletedRefused SpecialDestructorCallDeletedSubstitution -->

A destructor is declared as `~` and its class's name, with no parameters ([class.dtor] p1):
`~S(int)` is refused (`#!case SpecialDestructorParameterRefused`); `~S(void)` is taken.  A class
that declares none gets one from the compiler, `inline` and `public` ([class.dtor] p4), which
destroys the bases and members.  It is deleted when it can't destroy one of them
([below](#a-part-that-cant-be-destroyed)).  C++14 deletes it when a union member's isn't trivial
too ([class.dtor] p5), which the compiler doesn't ([Classes](classes.md#members-with-constructors)).
It is *trivial* when the compiler wrote it, it isn't virtual, and the bases' and class members' are
trivial (the same paragraph); a trivial destructor runs no code.

A destructor that is deleted or can't be reached where an object would be destroyed refuses the
program ([class.dtor] p11): `S s;` with `~S() = delete;` (`#!case SpecialDeletedDestructorRefused`),
and `p->~SGone()` (`#!case SpecialDestructorCallDeletedRefused`).  In a template's argument
deduction such a call is a failure, not an error, so a trait can ask whether a class can be
destroyed: `decltype(Ref<T>().~T())` picks a partial specialisation for a class with a public
destructor, and not for one whose destructor is deleted or private
(`#!case SpecialDestructorCallDeletedSubstitution`, [SFINAE](templates-deduction.md#sfinae)).

### A part that can't be destroyed

<!-- tests SpecialPartsDestroyed* SpecialPartPrivateDestructorRefused
SpecialPartBasePrivateDestructorRefused SpecialPartInnerDestructorRefused SpecialPartDestructor* -->

A class's destructor is deleted when the destructor of a member, of a base, or of a virtual base of
a class that isn't abstract, is deleted or can't be reached from the class ([class.dtor] p5,
[`CCPPBinder::IsDestructorDeleted`]): `struct Y { X x; };` with a private `~X()`.  `Y y;` is then
refused (`#!case SpecialPartPrivateDestructorRefused`,
`#!case SpecialPartBasePrivateDestructorRefused`), as is `delete p` of a `Y*`
(`#!case SpecialPartDestructorDeleteRefused`).  A class with a member of such a class is as it is
(`#!case SpecialPartInnerDestructorRefused`), and so is a template's instance
(`#!case SpecialPartDestructorInstanceRefused`).

A constructor the program writes destroys the members it made when a later one throws, and a
destructor destroys them all, so either is refused in such a class ([class.base.init] p10,
[class.dtor] p8, [`CCPPFunctionDeclarer::CheckPartsDestroyed`],
`#!case SpecialPartDestructorConstructorRefused`, `#!case SpecialPartDestructorDestructorRefused`).
One that would be deleted isn't defined `= default` after its class ([dcl.fct.def.default] p5,
`#!case SpecialPartDestructorDefaultedAfterRefused`).

A base's `protected` destructor is reached, and one of a class that befriends this one.  A static
member and an anonymous union's members aren't destroyed with the object, and a class none of whose
objects is made or destroyed may have any member (`#!case SpecialPartsDestroyedReached`).

### When a destructor runs, and the order

<!-- tests SpecialDestructionOrder ImplicitDestructorOrder SpecialArrayDestroyedLastFirst
ArraysOfObjects -->

A destructor runs for an object of static storage duration at the program's end
([Start-up and Exit](startup.md)); for an automatic object when its block is left, by any way out,
`return`, `break` and `continue` too; for a temporary when its life ends; and for an object made
by `new` when `delete` is given it ([class.dtor] p11, `#!case TestCPP65IRConstructors`).

It runs its body, then destroys the class's members, the last declared first, then its direct
bases, the last first, and, for the complete object's class only, its virtual bases
([class.dtor] p8): `S : B1, B2` with members `a` and `b` runs `~S`, `~b`, `~a`, `~B2`, `~B1`
(`#!case SpecialDestructionOrder`, `#!case ImplicitDestructorOrder`).  These calls are as if
qualified: an override in a more derived class isn't called.  An array's elements are destroyed
the last first (`#!case SpecialArrayDestroyedLastFirst`), and a local array of objects is made and
destroyed whole (`#!case ArraysOfObjects`).  Virtual bases are on
[Derived Classes](derived.md#making-copying-and-destroying-virtual-bases).

### Virtual destructors

<!-- tests SpecialPureVirtualDestructor DerivedVirtualDestructor -->

A destructor may be virtual or pure virtual ([class.dtor] p9).  A class whose base has a virtual
destructor has a virtual destructor, its own or the compiler's, and `delete` through a pointer to
the base runs the derived class's, then the base's (`#!case DerivedVirtualDestructor`).  A pure
virtual destructor must still be defined, as each derived class's destructor calls it:
`A::~A() { }` after `virtual ~A() = 0;` (`#!case SpecialPureVirtualDestructor`).  How the vtable
holds a virtual destructor and the deleting destructor `delete` calls is on
[Objects at Run Time](objects.md#function-entries).

### Calling a destructor

<!-- tests SpecialExplicitDestructorCall ExplicitDestructor TestCPP816DestructorCalls -->

A destructor may be called by name, `p->~S()`, `(*p).~S()` or `p->S::~S()`, usually for an object
made by placement `new` ([class.dtor] p13, p14, `#!case ExplicitDestructor`).  Called through a
pointer to a base with a virtual destructor, the most derived class's runs; a qualified call runs
the class named.  For a class whose destructor is trivial the call does nothing
(`#!case TestCPP816DestructorCalls`).  A union's member with a destructor is destroyed this way
(`#!case SpecialExplicitDestructorCall`).  After the call the object no longer exists: calling it
again, or leaving the block of an automatic object destroyed so, is undefined ([class.dtor] p15).
`~` written on a scalar type is a pseudo destructor call ([Expressions](expressions.md)).

## A class's operator new and delete

<!-- tests SpecialClassOperatorNew SpecialClassOperatorNewArray
SpecialVirtualDestructorDeleteOperator SpecialSizedClassDelete
SpecialClassOperatorNewHidesGlobalRefused TestCPPSpecialVirtualDeleteTaken
SpecialClassOperatorNewReached SpecialClassOperatorNewPrivateRefused
SpecialClassOperatorNewArrayPrivateRefused SpecialClassOperatorNewProtectedRefused
SpecialClassOperatorDelete*PrivateRefused SpecialNewOperatorDeletePrivateRefused
SpecialNewPlacementDeletePrivateRefused SpecialDeletedOperatorDelete*
SpecialVirtualDestructorPrivateDeleteRefused SpecialVirtualDestructorTwoDeletesRefused -->

A class may declare its own `operator new`, `operator delete`, `operator new[]` and
`operator delete[]`.  Each is a static member, whether or not `static` is written
([class.free] p1, p5).  `new S` and `delete p` of the class use its own; other types, and
`::new` and `::delete`, use the global ones (`#!case SpecialClassOperatorNew`); `new S[3]` and
`delete[] p` its array forms (`#!case SpecialClassOperatorNewArray`).  A class's `operator new`
hides the global one: with only `operator new(size_t, void*)` declared, `new B` is refused
([class.free] p2's example, `#!case SpecialClassOperatorNewHidesGlobalRefused`).

`delete` through a pointer to a base whose destructor is virtual uses the `operator delete` of the
object's own class, found where its destructor is defined ([class.free] p4, p6,
`#!case SpecialVirtualDestructorDeleteOperator`).  A class's `operator delete` with a second
[`size_t`] parameter is given the object's size (`#!case SpecialSizedClassDelete`).  Which function
is called, and the sizes, in full: [Casts, typeid, new and delete](casts-and-memory.md#delete).

They have their class's access as other members do ([class.free] p6).  The class's own members and
friends use private ones (`#!case SpecialClassOperatorNewReached`); elsewhere `new S`
(`#!case SpecialClassOperatorNewPrivateRefused`), `new S[2]`
(`#!case SpecialClassOperatorNewArrayPrivateRefused`), `delete p`
(`#!case SpecialClassOperatorDeletePrivateRefused`) and `delete[] p`
(`#!case SpecialClassOperatorDeleteArrayPrivateRefused`) are refused, and so with protected ones
(`#!case SpecialClassOperatorNewProtectedRefused`).  Two rules say which `operator delete` is asked
for:

- `delete p` asks for that of the class `p` points to, though its destructor is virtual and another
  class's frees the object ([`CCPPBinder::ReachesDeallocation`],
  `#!case SpecialClassOperatorDeleteVirtualPrivateRefused`).
- `new` asks for the one that would free the memory if the constructor threw, as well as for the
  `operator new` ([expr.new] p18, [`CCPPBinder::ReachesAllocation`]): the class's own
  (`#!case SpecialNewOperatorDeletePrivateRefused`), or a placement one with the same arguments
  (`#!case SpecialNewPlacementDeletePrivateRefused`).

A deleted one can't be used: `delete p` is refused ([dcl.fct.def.delete] p2,
`#!case SpecialDeletedOperatorDeleteRefused`), and `delete[] p` for a deleted `operator delete[]`
(`#!case SpecialDeletedOperatorDeleteArrayRefused`).  `::delete p` doesn't ask for it, and nor does
`new S` (`#!case SpecialDeletedOperatorDeleteUnused`).

A virtual destructor frees the object when `delete` calls it, so its class must have an
`operator delete` that it can use, whether or not anything is deleted ([class.dtor] p12).  One that the
program defines is refused where the function is deleted
(`#!case SpecialDeletedOperatorDeleteVirtualRefused`,
`#!case SpecialDeletedOperatorDeleteOutsideRefused`) or is found in two bases
(`#!case SpecialVirtualDestructorTwoDeletesRefused`).  One that the compiler writes is deleted, so an
object of a class whose base has a private one can't be destroyed
(`#!case SpecialVirtualDestructorPrivateDeleteRefused`).

As they are static, C++14 refuses a virtual one ([class.free] p6); the compiler accepts
`virtual void operator delete(void*)` (`#!case TestCPPSpecialVirtualDeleteTaken`).

## Initialisation

<!-- tests SpecialArrayOfObjects -->

An object of a class is initialised as [Declarators](declarators.md#initialisers) says: with no
initialiser or `()`, by its default constructor or value initialisation; with arguments in
parentheses, by the constructor they choose; with `=` and a value, by copy initialisation; with a
list in braces, by list initialisation ([class.init] p1, p2, [class.expl.init] p1, p2).  The
elements of an array of objects are made in order of their index, each by the constructor its
initialiser chooses, and those without one by the default constructor ([class.init] p3):
`E a[3] = { 5, 6 };` makes two with `E(int)` and the third with `E()`
(`#!case SpecialArrayOfObjects`).

### Member initialisers

<!-- tests MemberInitialisers SpecialMemInitialiserArray* SpecialMemInitialiserNotMemberRefused
SpecialMemInitialiserTwiceRefused SpecialMemInitialiserOverDefault SpecialMemInitialiserUsesEarlier
ParameterNamedAsMember SpecialReferenceMemberUninitialisedRefused
SpecialConstMemberUninitialisedRefused ClassUnionConstructorMakesNamedMember
SpecialPackAndTypedefBaseInitialisers TestCPPSpecialBaseNamedTwoWays SpecialUncalled*
SpecialMemInitialiserBaseZeroed
SpecialInitAnonymousUnion* SpecialInitBaseAnonymousUnionRefused -->

A constructor's definition may list, after `:`, initialisers of its direct bases, its virtual
bases and its non-static data members, each with arguments in parentheses or a list in braces
([class.base.init] p1).  Each is a direct initialisation of its part, and a full expression of its
own ([class.base.init] p7).

- A name in the list is looked up in the class first; it must name a non-static data member, a
  direct or virtual base, or the class itself: `S() : b(1)` without a `b` is refused
  ([class.base.init] p2, `#!case SpecialMemInitialiserNotMemberRefused`).  A base may be named by a
  typedef of it, and `M(v)...` initialises each base of a pack expansion ([class.base.init] p3,
  p16, `#!case SpecialPackAndTypedefBaseInitialisers`).  `M()` and `M{}` zero a base whose class has no
  default constructor of its own ([dcl.init] p8, `#!case SpecialMemInitialiserBaseZeroed`).
- A part named twice is refused ([class.base.init] p5, `#!case SpecialMemInitialiserTwiceRefused`).
  C++14 refuses a name that is both a direct base and a virtual base of a base ([class.base.init]
  p4); the compiler accepts it (`#!case TestCPPSpecialBaseNamedTwoWays`).
- A member's initialiser replaces its default member initialiser, which isn't worked out at all
  (`#!case SpecialMemInitialiserOverDefault`, [class.base.init] p9).  Members neither names are
  initialised by their default member initialisers, or default initialised
  ([class.base.init] p8, `#!case MemberInitialisers`).  A reference member, and a `const` member of
  a type without a default constructor the program wrote, must be initialised by one or the other:
  `S() { }` is refused for `int& r;` and for `const int k;`
  (`#!case SpecialReferenceMemberUninitialisedRefused`,
  `#!case SpecialConstMemberUninitialisedRefused`).
- An array member takes a list in braces, `t{3, 5}`, a string, or nothing, `t()`, which zeroes it
  (`#!case SpecialMemInitialiserArray`).  Values in parentheses, `t(3, 5)`, are refused
  ([dcl.init] p17, [`CCPPFunctionDeclarer::CheckMemberInitialisers`],
  `#!case SpecialMemInitialiserArrayObjectsRefused`,
  `#!case SpecialMemInitialiserArrayNumbersRefused`,
  `#!case SpecialMemInitialiserArrayInstanceRefused`).
- A union's constructor initialises at most one member, the one it names, and none if it names none
  ([class.base.init] p8, `#!case ClassUnionConstructorMakesNamedMember`).
- A member of an anonymous union is named as any member is, and is initialised in its place among
  the class's members, a default member initialiser of its union left out ([class.base.init] p2,
  [`CCPPClass::FindOwnField`], `#!case SpecialInitAnonymousUnionMember`).  One with a constructor is
  made by it (`#!case SpecialInitAnonymousUnionObject`); a list in braces and a constant expression
  take one too (`#!case SpecialInitAnonymousUnionListed`).  Two members of one union
  (`#!case SpecialInitAnonymousUnionTwoRefused`) and a base's union's member
  (`#!case SpecialInitBaseAnonymousUnionRefused`) are refused.
- The initialisers' expressions are worked out in the constructor's scope: a parameter hides the
  member of its name, so `S(int v) : v(v)` gives the member the parameter, and `this->v` names the
  member ([class.base.init] p13, `#!case ParameterNamedAsMember`).  An initialiser may use the
  members made before it: `a(x), b(a * 2)` (`#!case SpecialMemInitialiserUsesEarlier`).

Each is checked against its part's type whether or not anything calls the constructor
([`CCPPCheck::CheckMemberInitializer`]), so the IDE says of it what a build would.  Refused are `p(5)`
for an `int* p` (`#!case SpecialUncalledListOtherTypeRefused`), `n{4.5}` for an `int n`, which narrows
(`#!case SpecialUncalledListNarrowsRefused`), and an object's or a base's arguments that none of its
constructors takes (`#!case SpecialUncalledListNoConstructorRefused`) or that only a private one does
(`#!case SpecialUncalledListPrivateBaseRefused`).  A virtual base, an array, a reference, a bit-field and
a pack of bases are taken (`#!case SpecialUncalledListTakes`).

Each part that the constructor doesn't name is asked for too, called or not ([class.base.init] p8,
[`CCPPBinder::MakesPart`]).  `Y() { }` is refused where a member has only an `X(int)`
(`#!case SpecialUncalledLeftOutMemberRefused`, `#!case SpecialUncalledLeftOutOutsideRefused`) or a
private default constructor (`#!case SpecialUncalledLeftOutPrivateRefused`), and so for an array's
elements (`#!case SpecialUncalledLeftOutArrayRefused`), a base
(`#!case SpecialUncalledLeftOutBaseRefused`) and a virtual base of a base
(`#!case SpecialUncalledLeftOutVirtualBaseRefused`).  A constructor that is only declared, and a class
template's that isn't used, aren't asked (`#!case SpecialUncalledLeftOutTaken`).

Calling a member function, or using `typeid` or `dynamic_cast` on the object, in an initialiser
before the bases are all made is undefined ([class.base.init] p14).

### Order of initialisation

<!-- tests SpecialMemInitialiserOrder BaseInitialisationOrder SpecialVirtualBasesFirst
SpecialVirtualBaseMostDerived -->

A constructor that doesn't delegate makes the object in this order, whatever the order of its
member initialisers ([class.base.init] p11):

1. For the complete object's class only, the virtual bases, in the order a depth first, left to
   right walk of the bases meets them.
2. The direct bases, in the order they are written in the class's base list.
3. The non-static data members, in the order they are declared.
4. The constructor's body.

`S() : b(2), a(1)` makes the base, then `a`, then `b` (`#!case SpecialMemInitialiserOrder`);
`C() : B(2), A(1), c(a + b)` makes `A` before `B` (`#!case BaseInitialisationOrder`); `D : A, B`
with `B : virtual V` makes `V`, `A`, `B`, then `D` (`#!case SpecialVirtualBasesFirst`).  The
destructor undoes them in the reverse order ([destructors](#when-a-destructor-runs-and-the-order)).

A virtual base is made by the constructor of the complete object's class: an initialiser for it in
a base class's constructor is ignored when that class is a base of another
([class.base.init] p7, p11).  `D() : V(3)` gives `D`'s `V` 3 though `A` and `B` name `V(1)` and
`V(2)`, and `E` that names none gets `V`'s default (`#!case SpecialVirtualBaseMostDerived`).  More
on [Derived Classes](derived.md#making-copying-and-destroying-virtual-bases).

### Delegating constructors

<!-- tests DelegatingConstructor SpecialDelegatingConstructor SpecialDelegatingWithOthersRefused
TestCPP816DelegatingConstructors TestCPPSpecialDelegatesToItself -->

A constructor whose member initialiser names its own class delegates to the constructor that
initialiser chooses, the *target* ([class.base.init] p6).  That initialiser must be the only one:
`S() : S(1), a(2)` is refused (`#!case SpecialDelegatingWithOthersRefused`).  The target makes the
whole object, and the delegating constructor's body runs after it returns; delegations may chain,
and the object is made, so its destructor runs, once the constructor that doesn't delegate returns
(`#!case SpecialDelegatingConstructor`, `#!case DelegatingConstructor`).  A delegation in a class
with a base, a virtual function and a default member initialiser works on both processors
(`#!case TestCPP816DelegatingConstructors`); one in a class with a virtual base is on
[Derived Classes](derived.md#making-copying-and-destroying-virtual-bases).

A constructor that delegates to itself, directly or through others, is ill-formed with no
diagnostic required ([class.base.init] p6): the compiler accepts `S(int x) : S(x + 1) { }` without
a word, and so two constructors that delegate to each other; g++ refuses both
(`#!case TestCPPSpecialDelegatesToItself`).

## Construction and destruction

<!-- tests SpecialVirtualCallInConstructor SpecialDynamicCastInConstructor
VirtualBaseTypeidInConstruction -->

Using an object's non-static members or bases before its constructor starts, or after its
destructor ends, is undefined ([class.cdtor] p1, p3).  While a constructor or destructor runs, and
in what it calls, the object is of the constructor's or destructor's class:

- A virtual call on the object calls the final overrider in that class, not one in a class derived
  from it, whose part isn't made yet or is already destroyed ([class.cdtor] p4): `B`'s constructor
  and destructor call `B::Id` when a `D` is made and destroyed
  (`#!case SpecialVirtualCallInConstructor`).
- `typeid` of the object gives that class, and `dynamic_cast` treats it as a complete object of that
  class ([class.cdtor] p5, p6): in `B`'s constructor `dynamic_cast<D*>(this)` is null
  (`#!case SpecialDynamicCastInConstructor`); with a virtual base, `typeid(*a)` in `B`'s
  constructor is `B` and in `D`'s `D` (`#!case VirtualBaseTypeidInConstruction`).

The compiler does this by storing the class's vtable, or a construction vtable, in each vtable
pointer as each constructor and destructor starts ([Objects at Run Time](objects.md#virtual-bases)).
A pure virtual function called this way stops the program in the runtime's `R_Pure`.

## Copying and moving

<!-- tests SpecialImplicitCopy SpecialImplicitCopyCallsMembers ImplicitCopyAndAssign ArrayMemberCopy
CopyKeepsDerivedVtable MoveConstructor SpecialCopyConstructorWithDefault SpecialCopyPart*
SpecialAssignPartVolatile
SpecialConstructorTemplateNeverCopies TestCPPSpecialCopyByValueTaken -->

An object of a class is copied or moved by initialisation, an argument and a returned value too,
and by assignment; the constructor or assignment operator doing it is the class's copy or move
constructor or assignment ([class.copy] p1).

- A *copy constructor* of `X` is one, not a template, whose first parameter is `X&`, `const X&`,
  `volatile X&` or `const volatile X&` and whose other parameters have defaults ([class.copy] p2):
  `X(const X& o, int k = 1)` copies `X b = a;`, an argument and a returned parameter
  (`#!case SpecialCopyConstructorWithDefault`).  A *move constructor* is the same with `X&&`
  ([class.copy] p3).  A constructor template is never used to copy: `S a(g)` with
  `template<class T> S(T)` copies with the copy constructor ([class.copy] p6,
  `#!case SpecialConstructorTemplateNeverCopies`).  C++14 refuses a constructor whose only parameter
  is `X` itself, `S(S s)` ([class.copy] p6); the compiler accepts it
  (`#!case TestCPPSpecialCopyByValueTaken`).
- A *copy assignment* is an `operator=`, not a template, with one parameter of `X`, `X&` or a
  `const` or `volatile` `X&`; a *move assignment* one of `X&&` ([class.copy] p17, p19).

The copy constructor the compiler writes copies each base and member in the order a constructor
makes them, an array element by element, and its copy assignment assigns them in the same order.
Each class part is copied by its own copy constructor or assignment, as if qualified, and each
scalar by its bytes ([class.copy] p15, p28, `#!case SpecialImplicitCopy`,
`#!case SpecialImplicitCopyCallsMembers`, `#!case ImplicitCopyAndAssign`).  An array member's
elements of a class are each copied by the class's copy constructor (`#!case ArrayMemberCopy`).

Where the part's class declares several, the one that best takes the part as it is there is called
([`CCPPBinder::PartCopier`], [`CCPPBinder::PartAssigner`]).  The part of an object copied by
`X(const X&)` is `const` unless it is `mutable`, so `V(const V&)` copies it, and not `V(V&)`, whichever
is declared first (`#!case SpecialCopyPartConst`).  A `volatile` member is copied by
`V(const volatile V&)` and moved by `V(volatile V&&)` (`#!case SpecialCopyPartVolatile`), and assigned
by an `operator=` that is `volatile` itself (`#!case SpecialAssignPartVolatile`).  `noexcept` asks the
same ones (`#!case SpecialCopyPartNoexcept`).

A part whose copy assignment takes its object by value, `operator=(X)`, is given a copy of the
source's part made for the call.  In a move assignment the copy is moved from the source's part,
when `X` declares a move constructor.  The copy is destroyed after the call, or by the function
called when it is passed in pieces rather than by its address (finding 23 of
[differential testing](../design/differential.md#findings)).

A class's move constructor and move assignment do the same, moving each part that has a move
([class.copy] p15, p28).  A union's copy copies its bytes ([class.copy] p16, p29), but the
compiler runs each member's copy constructor when members have them
([Classes](classes.md#members-with-constructors)).

Copying an object doesn't change the copy's class: a copy of a `C` made from a `C` keeps `C`'s
vtable (`#!case CopyKeepsDerivedVtable`), and assigning to a base part through a pointer leaves the
object's vtable as it was ([assignment](#assignment)).  `S c(Move(a))` calls the move constructor
and `S b(a)` the copy (`#!case MoveConstructor`).

### Which the compiler declares

<!-- tests SpecialMoveDeletesCopyRefused SpecialMoveAssignDeletesCopyAssignRefused MoveOnlyCopied
SpecialCopyDeclaredNoImplicitMove SpecialImplicitMove ImplicitMove SpecialCopyDeletedByMemberRefused
SpecialAssignDeletedByReferenceRefused SpecialAssignDeletedByConstRefused
SpecialCopyNonConstFromConstRefused SpecialCopyDeletedByPrivateCopyRefused
SpecialCopyDeletedByPrivateBaseCopyRefused SpecialCopyDeletedByMemberArrayRefused
SpecialCopyDeletedByAmbiguousCopyRefused SpecialCopyDeletedByDeletedDestructorRefused
SpecialCopyDeletedByPrivateDestructorRefused SpecialCopyDeletedByProtectedMemberCopyRefused
SpecialCopyDeletedInnerPartRefused SpecialCopyDeletedPassedByValueRefused
SpecialCopyDeletedReturnedRefused SpecialCopyDeletedInstanceRefused SpecialCopyDeletedNotCopied
SpecialCopyByFriendProtectedBaseAndEnclosing SpecialAssignDeletedByPrivateAssignRefused
SpecialAssignDeletedByPrivateBaseAssignRefused SpecialAssignDeletedByAmbiguousAssignRefused
SpecialAssignDeletedByDeletedAssignRefused SpecialAssignDeletedByProtectedMemberAssignRefused
SpecialAssignDeletedByConstObjectMemberRefused SpecialAssignConstMemberWithConstAssign
SpecialDeletedMovePassedOver SpecialMoveOnlyMemberMoved SpecialMoveOnlyMemberCopyAssignRefused
SpecialCopyFromNonConstMember SpecialCopyConstFromNonConstMemberRefused
SpecialAssignConstFromNonConstMemberRefused TestCPPSpecialVolatileMemberTrivial
SpecialTemplateMoves* SpecialTemplateCopiesNoLvaluePart SpecialCopyVolatile*
SpecialAssignVolatileRefused SpecialAssignToVolatileRefused SpecialTrivially* -->

What C++14 says ([class.copy] p7, p9, p18, p20):

| The class declares | Copy constructor | Move constructor | Copy assignment | Move assignment |
|---|---|---|---|---|
| none of these | the compiler's | the compiler's | the compiler's | the compiler's |
| a move constructor or move assignment | deleted | its own, or none | deleted | its own, or none |
| a copy constructor | its own | none | the compiler's | none |
| a copy assignment | the compiler's | none | its own | none |
| a destructor | the compiler's | none | the compiler's | none |

So a class that declares a move constructor can't be copied: `S b(a)` is refused
(`#!case SpecialMoveDeletesCopyRefused`, `#!case MoveOnlyCopied`), nor, with a move assignment,
assigned from an lvalue (`#!case SpecialMoveAssignDeletesCopyAssignRefused`).  Where a class has
no move constructor, an rvalue is copied: `S b(static_cast<S&&>(a))` with only a copy constructor
calls it (`#!case SpecialCopyDeclaredNoImplicitMove`).  The compiler's move constructor moves each
member by the member's own move constructor; its copy constructor still copies an lvalue
(`#!case SpecialImplicitMove`, `#!case ImplicitMove`, which moves and copies members both by
construction and assignment).

The compiler follows the table's "none" both where it checks a program
([`CCPPBinder::IsMoveDeleted`]) and where it makes the code: a class with no move constructor, or
no move assignment, by the table ([`CCPPClass::HasMoveConstructor`],
[`CCPPClass::HasMoveAssignment`]), is copied part by part where a move is asked for.  So with a
member `M` that has both a copy and a move constructor, `struct S { M m; ~S() { } };` moved,
`S b(static_cast<S&&>(a))` or `b = static_cast<S&&>(a)`, copies `m` (findings 32 and 33 of
[differential testing](../design/differential.md#findings)).

A constructor template is never a copy or a move constructor ([class.copy] p6), but is a candidate
beside them.  So an rvalue of a class with no move constructor, or a `const` one, is made by a
`template<class T> U(T&&)`, which takes it better than `U(const U&)` does ([over.ics.rank] p3,
[`CCPPOverloads::InstanceCopies`]): in a declaration, a `new`, a `return` and an argument
(`#!case SpecialTemplateMovesRvalue`), and where the compiler's constructor moves a base, a member or an
array's elements (`#!case SpecialTemplateMovesPart`), a deleted copy constructor or not
(`#!case SpecialTemplateMovesWhereCopyDeleted`).  A private one that is chosen is refused
(`#!case SpecialTemplateMovesPrivateRefused`).  An lvalue part, a class whose move constructor is
declared and a `template<class T> U(const T&)` are copied as before
(`#!case SpecialTemplateCopiesNoLvaluePart`).

The compiler's copy constructor takes a `const X&` and its `operator=` is no `volatile` object's
([class.copy] p8, p18), so neither copies a `volatile` object: `volatile S a; S b(a);` is refused
(`#!case SpecialCopyVolatileRefused`), as are `b = a` (`#!case SpecialAssignVolatileRefused`) and
`a = b` (`#!case SpecialAssignToVolatileRefused`), and one passed by value
(`#!case SpecialCopyVolatileArgumentRefused`), returned (`#!case SpecialCopyVolatileReturnedRefused`)
or copied into a base (`#!case SpecialCopyVolatilePartRefused`).  [`CCPPBinder::CopierTakes`] and
[`CCPP65TypeChecker::AssignsFrom`] ask it, and the type traits say the same
(`#!case SpecialCopyVolatileTraits`).  A class that declares a constructor or an `operator=` for a
`volatile` object is copied by that, and a `volatile` number in a class is copied as any other
(`#!case SpecialCopyVolatileMember`).

The compiler's copy constructor is deleted when a part, a base or a member that is an object,
can't be copied by it ([class.copy] p11): the part's copy constructor is deleted, can't be reached
from the class, or is ambiguous, or the part's destructor is deleted or can't be reached, or the
member is an rvalue reference.  [`CCPPBinder::CopiesParts`] asks each part, and
[`CCPPBinder::FindCopier`] says what the part's class has for it: the constructor it declares that
best takes the object, none, or two that take it as well as each other.  So `S b(a)` is refused for:

| Part | Case |
|---|---|
| A member whose copy constructor is deleted | `#!case SpecialCopyDeletedByMemberRefused` |
| A member whose copy constructor is private | `#!case SpecialCopyDeletedByPrivateCopyRefused` |
| An array of such members | `#!case SpecialCopyDeletedByMemberArrayRefused` |
| A `volatile` member of a class with no copy constructor for one | `#!case SpecialCopyVolatileMemberRefused` |
| A base whose copy constructor is private, the idiom of a class that isn't copied | `#!case SpecialCopyDeletedByPrivateBaseCopyRefused` |
| A member with `M(const M&, int = 0)` and `M(const M&, long = 0)` | `#!case SpecialCopyDeletedByAmbiguousCopyRefused` |
| A member whose destructor is deleted | `#!case SpecialCopyDeletedByDeletedDestructorRefused` |
| A member whose destructor is private | `#!case SpecialCopyDeletedByPrivateDestructorRefused` |
| A member whose own copy constructor is deleted by one of its parts | `#!case SpecialCopyDeletedInnerPartRefused` |

It is the copy that is refused, wherever it is made: an argument passed by value
(`#!case SpecialCopyDeletedPassedByValueRefused`), a returned object
(`#!case SpecialCopyDeletedReturnedRefused`), or in a class template's instance
(`#!case SpecialCopyDeletedInstanceRefused`).  A class with such a part whose objects are never
copied is compiled (`#!case SpecialCopyDeletedNotCopied`).

Whether a part's member can be reached is asked of the class being copied, as a member function of
it would be ([`CCPPAccess::ClassReaches`]): a private copy constructor, copy assignment or
destructor is reached by a class that is a friend of the part's class or that the part's class is
nested in, and a base's protected ones are reached for the base part of a derived object
(`#!case SpecialCopyByFriendProtectedBaseAndEnclosing`).  A protected one isn't reached for a member
that is an object of the base ([class.protected] p1;
`#!case SpecialCopyDeletedByProtectedMemberCopyRefused`,
`#!case SpecialAssignDeletedByProtectedMemberAssignRefused`).

The compiler's copy assignment is deleted for a `const` member of a type that isn't a class, a
reference member, or a part that can't be assigned ([class.copy] p23;
[`CCPPBinder::IsAssignmentDeleted`]).  `a = b` is refused with a reference member
(`#!case SpecialAssignDeletedByReferenceRefused`), with `const int k;`
(`#!case SpecialAssignDeletedByConstRefused`), and with a part whose copy assignment is private
(`#!case SpecialAssignDeletedByPrivateAssignRefused`,
`#!case SpecialAssignDeletedByPrivateBaseAssignRefused`), deleted
(`#!case SpecialAssignDeletedByDeletedAssignRefused`) or ambiguous, an `operator=(M)` beside an
`operator=(const M&)` (`#!case SpecialAssignDeletedByAmbiguousAssignRefused`).  A `const` member
that is an object is assigned by a `const` `operator=` of its class: with one the class is assigned
(`#!case SpecialAssignConstMemberWithConstAssign`), and without one its copy assignment is deleted
(`#!case SpecialAssignDeletedByConstObjectMemberRefused`).  g++ 13 refuses the first, "non-static
const member, cannot use default assignment operator"; clang 18 takes it.

A move that the compiler would write but can't, as a part can't be moved, is deleted, and a deleted
move is left out of overload resolution: the rvalue is copied instead ([class.copy] p11, p23).  So
`C b(static_cast<C&&>(a))` with a member whose move constructor is private and whose copy
constructor is public copies the member, and `c = static_cast<C&&>(b)` assigns it by its copy
assignment (`#!case SpecialDeletedMovePassedOver`).  [`CCPPBinder::MovesParts`] says whether an
rvalue of a class is moved part by part; the code is made by the same answer.  A class whose member
can only be moved is moved and move assigned by what the compiler writes, though its copy assignment
is deleted: `b = static_cast<D&&>(a)` is taken (`#!case SpecialMoveOnlyMemberMoved`) and `a = b`
refused (`#!case SpecialMoveOnlyMemberCopyAssignRefused`).

The compiler's copy constructor takes `const X&` when every class part's copy constructor takes a
`const` reference, and `X&` otherwise ([class.copy] p8); the copy assignment the same ([class.copy]
p18; [`CCPPBinder::CopiesFromConst`]).  A class whose only copy constructor takes `X&` can't copy a
`const X`: the compiler refuses that (`#!case SpecialCopyNonConstFromConstRefused`).  A class whose
member's copy constructor takes `M&` is copied and assigned from an object that isn't `const`
(`#!case SpecialCopyFromNonConstMember`), and not from a `const` one
(`#!case SpecialCopyConstFromNonConstMemberRefused`,
`#!case SpecialAssignConstFromNonConstMemberRefused`).

A copy or move constructor or assignment is *trivial* when the compiler wrote it (or it is
`= default` in the class), the class has no virtual functions and no virtual bases, and each part's
is trivial ([class.copy] p12, p25).  The compiler copies a trivially copyable class by its bytes.
C++14 also counts a `volatile` member as making the copy non-trivial; the compiler doesn't
(`__is_trivially_copyable` of a class with a `volatile int` is true,
`#!case TestCPPSpecialVolatileMemberTrivial`).  The traits are on [Extensions](extensions.md).
`__is_trivially_constructible` and `__is_trivially_assignable` ask it of the function that is called
([`CCPPBinder::CopiesTrivially`], [`CCPPBinder::CopiesPartsTrivially`]): `T` isn't made trivially from a
`T&` where `T(T&)` or a `template<class U> T(U&&)` takes it, and is from a `T` by a `T(T&&) = default;`
beside a copy constructor the program writes (`#!case SpecialTriviallyConstructible`,
`#!case SpecialTriviallyAssignable`).

### Assignment

<!-- tests SpecialSelfAssignment SpecialCopyAssignmentResult AssignToBaseSubobject
AssignMembersToBaseSubobject MoveAssignment SpecialImplicitAssignmentAddress* SpecialAssignBeside*
SpecialAssignByName* SpecialAssignConverted SpecialAssignTemplateWhereBetter
SpecialAssignPartByTemplate SpecialAssignDeletedBesideTemplateRefused
SpecialAssignDeletedTemplateBetter SpecialAssignTriviallyTrait -->

The compiler's copy and move assignment return the object assigned to, as `X&`
([class.copy] p22): `a = b = c` assigns `c` to both, and `&(a = b)` is `&a`
(`#!case SpecialCopyAssignmentResult`).  It assigns the bases first, in the order of the base list,
then the members in the order they are declared ([class.copy] p28); an object assigned to itself
keeps its value (`#!case SpecialSelfAssignment`).  Whether a virtual base is assigned more than once
C++14 leaves open; the compiler assigns it once
([Derived Classes](derived.md#making-copying-and-destroying-virtual-bases)).

Assigning through a pointer to a base, `*p = y` with `p` pointing into a `D`, assigns the base's
parts only and leaves the object's vtable pointers alone, so the object is still a `D`
(`#!case AssignToBaseSubobject`), also when the base's members have assignments of their own
(`#!case AssignMembersToBaseSubobject`).  A class with copy and move assignment calls the copy for
an lvalue and the move for an rvalue, a returned object too (`#!case MoveAssignment`).
`K1::operator=(o)` in a member of a class derived from `K1`, or `x.K1::operator=(o)`, with `K1`
declaring no `operator=`, names the compiler's, which hides any of its bases' ([class.copy] p18,
p24): it assigns the object's `K1` part, as `static_cast<K1&>(*this) = o` does (finding 20 of
[differential testing](../design/differential.md#findings)).

The copy and the move assignment the compiler declares are candidates beside the class's own
`operator=`s ([class.copy] p18, p20; [`CCPPOverloads::GetImplicitAssignments`]).  With only
`S& operator=(int)` declared, `a = b` of two `S`s copies, wherever the object is
(`#!case SpecialAssignBesideAnotherAssignment`), and a `const` one is refused
(`#!case SpecialAssignBesideAnotherConstRefused`).  What is assigned is converted for them as any
argument is, by a constructor or from a list, where no other `operator=` takes it
(`#!case SpecialAssignConverted`).  `noexcept(a = b)` and `__is_trivially_assignable` are about the one
that is called (`#!case SpecialAssignBesideAnotherNoexcept`, `#!case SpecialAssignTriviallyTrait`).

An `operator=` template is called only where its instance is better.  `S& operator=(T&&)` takes an `S`
that isn't `const`, and an rvalue of a class with no move assignment; `S& operator=(const T&)` is never
better than the copy assignment (`#!case SpecialAssignTemplateWhereBetter`).  A member or base that is
moved is assigned the same way ([`CCPPBinder::MovingAssignment`], `#!case SpecialAssignPartByTemplate`).
A copy assignment that is deleted is still chosen where the template is no better, and refused
(`#!case SpecialAssignDeletedBesideTemplateRefused`, `#!case SpecialAssignDeletedTemplateBetter`).

They are called by name too: `a.operator=(b)`, `a.S::operator=(b)`, `p->operator=(b)`, and
`operator=(b)` in a member function, each an lvalue (`#!case SpecialAssignByNameBesideAnotherAssignment`).
The class's own hides its bases', so two bases that each have an `operator=` don't make the name
ambiguous (`#!case SpecialAssignByNameHidesBases`).

An assignment the compiler declares has an address as any member function has: `&X::operator=`, for
an `X& (X::*)(const X&)` the copy's and for an `X& (X::*)(X&&)` the move's, of a union, of a class
template's instance, of one `= default`, and beside an `operator=(int)` of the class's own
(`#!case SpecialImplicitAssignmentAddress`).  The function is written then
([`CCPPFunctionDeclarer::ImplicitAssignment`]), and assigns as `=` does
(`#!case SpecialImplicitAssignmentAddressParts`).  It is refused:

- without a target, as the copy and the move are two overloads
  (`#!case SpecialImplicitAssignmentAddressNoTargetRefused`);
- for an assignment that is deleted, a `const` member's
  (`#!case SpecialImplicitAssignmentAddressDeletedRefused`) or a class's with a move constructor
  (`#!case SpecialImplicitAssignmentAddressMoveRefused`), or that is private
  (`#!case SpecialImplicitAssignmentAddressPrivateRefused`);
- for a base's `operator=`, which the class's own hides
  (`#!case SpecialImplicitAssignmentAddressBaseRefused`).

### Copy elision

<!-- tests SpecialElidedCopyStillCallable SpecialElidedReturnPrivateCopyRefused
SpecialElidedReturnDeletedCopyRefused SpecialElidedReturnDeletedMoveRefused
SpecialElidedInitialiserDeletedCopyRefused SpecialReturnGlobalPrivateCopyRefused
SpecialReturnLocalMoved SpecialMoveOnlyReturned MoveOnlyReturned ReturnedObjects
TestCPPSpecialCopyElision -->

C++14 lets an implementation leave out a copy or move of an object, even when the constructor and
destructor do something the program can see ([class.copy] p31): the object copied from and the one
copied to are then one object, destroyed when the later of the two would have been.  It may leave
out the copy of a temporary to an object of the same class, the copy of a named local into the value
a `return` gives, and two copies of exceptions ([Exception Handling](exceptions.md)).  Which copies
are left out C++14 leaves open.  The compiler's answer, on both processors, is this table, and is
kept on purpose: it doesn't do the named return value optimisation, and it moves the temporary of a
direct initialisation and a temporary written in braces, where g++ leaves those copies out too
(`#!case TestCPPSpecialCopyElision` counts the copies and moves of each row but the last):

| The copy | Left out |
|---|---|
| `T x = T(args);`, `T x = f();` with `f` returning `T`, `T x = c ? T(1) : T(2);` | yes: the object is made in `x` |
| `return T(args);`, `return f();`, `return { args };` | yes: made where the caller's result is |
| an argument by value from `T(args)`, `f()`, `{ args }` or a value a converting constructor takes | yes: made in the parameter |
| `return local;` (the named return value) | no: the local is moved, or copied when the class has no move |
| `return parameter;` | no: moved, or copied (C++14 doesn't allow leaving it out) |
| `T x(T(args))`, `T x(f())`, `T x{ T(args) }`, `new T(T(args))` | no: the temporary is moved, or copied |
| a temporary written in braces, `T x = T{ args };`, `return T{ args };`, `F(T{ args })` | no: moved, or copied |
| `T x = static_cast<T>(T(args));` | no: the temporary is moved into a second one, which is moved into `x` |
| a cast's result, `T x((T)t)`, `T x(static_cast<T>(t))`, an argument `F(static_cast<T>(t))` | no: the temporary the cast makes is moved, or copied (finding 24 of [differential testing](../design/differential.md#findings)) |

Where calls return objects, the caller passes the address to make the result at: the temporary's, or
the object initialised ([Calling Conventions](calling.md#objects-returned-by-value)).  One case
returns an object both into a declaration and into an assignment, which needs a temporary
(`#!case ReturnedObjects`).

A copy left out must still be one that could be made: the constructor it would call must be
accessible and not deleted ([class.temporary] p1, [class.copy] p31).  The compiler checks this in
[`CCPP65TypeChecker::ElidedCopy`]:

- `return N();` and `N n = N();` are refused when `N`'s copy constructor is private or deleted and
  it has no move (`#!case SpecialElidedReturnPrivateCopyRefused`,
  `#!case SpecialElidedReturnDeletedCopyRefused`,
  `#!case SpecialElidedInitialiserDeletedCopyRefused`).
- A temporary is an rvalue, so a move constructor is chosen for it, a deleted one too, though a copy
  constructor would do (`#!case SpecialElidedReturnDeletedMoveRefused`).
- A class with a private copy constructor and a public move constructor is returned and initialised
  from temporaries (`#!case SpecialElidedCopyStillCallable`).

A `return` of a local, or a parameter, of the function's class first chooses the constructor as if
the local were an rvalue; only if that finds no constructor taking an rvalue reference to the class
is it chosen as an lvalue ([class.copy] p32).  So a returned local is moved, never copied, when the
class has a move constructor (`#!case SpecialReturnLocalMoved`), and a local of a class that can
only be moved can be returned (`#!case SpecialMoveOnlyReturned`, `#!case MoveOnlyReturned`).  An
object that isn't a local, a global for one, is copied: `return g;` with a private copy constructor
is refused (`#!case SpecialReturnGlobalPrivateCopyRefused`).

## Inheriting constructors

<!-- tests InheritedConstructor InheritingConstructors SpecialInheritingConstructors
SpecialInheritingDefault SpecialInheritingCopyNotInheritedRefused SpecialInheritingExplicitRefused
SpecialInheritingConstexpr SpecialInheritingConstBelowNotHidden
SpecialInheritingBaseNoDefaultRefused SpecialInheritingMemberNoDefaultRefused
TestCPPSpecialInheritingAccess SpecialInheritedByTypedefName SpecialInheritedWithTypename*
SpecialInheritedIndirectBaseRefused -->

`using B::B;` in a class derived from `B` inherits `B`'s constructors ([class.inhctor] p1, p3): the
class gets a constructor for each of `B`'s that takes the same parameters, calls `B`'s with them and
makes the rest of the object as its default constructor would, members by their default member
initialisers (`#!case InheritedConstructor`, `#!case InheritingConstructors`,
`#!case SpecialInheritingConstructors`).  A constructor with defaults gives one for each number of
arguments it may be called with: `D d(1)` and `D e(2, 3)` from `B(int x, int y = 7)`
(`#!case SpecialInheritingConstructors`).

The base may be named by a typedef, an alias or a template parameter, and its constructors are then
named by that name again or by the class's own: `using T::T;` and `using T::B;` with `typedef B T;`,
and `using P::P;` in `template<class P> struct F : P` ([class.qual] p2,
`#!case SpecialInheritedByTypedefName`).  `using typename B<T>::B;` names them too
(`#!case SpecialInheritedWithTypename`, `#!case SpecialInheritedWithTypenameIndirectRefused`).  It must be a
direct base: with `B` derived from `A` and `D`
from `B`, `using A::A;` in `D` is refused ([namespace.udecl] p3,
`#!case SpecialInheritedIndirectBaseRefused`).

Not inherited ([class.inhctor] p3):

- `B`'s default constructor, copy constructor and move constructor.  `D` keeps its own default
  constructor, the compiler's (`#!case SpecialInheritingDefault`), and its own copies: `D d(b)` from
  a `B` is refused (`#!case SpecialInheritingCopyNotInheritedRefused`).  `D d;` is refused when `B`
  has no default constructor (`#!case SpecialInheritingBaseNoDefaultRefused`), and `D d(1.0)` when a
  member of `D` has none (`#!case SpecialInheritingMemberNoDefaultRefused`).
- One with the same parameters as a constructor `D` declares.  Only the same parameters count:
  `D(const int*)` doesn't stand in for `B(int*)`, so `D d(p)` with an `int* p` calls the inherited
  one (`#!case SpecialInheritingConstBelowNotHidden`).

An inherited constructor is `explicit` and `constexpr` as `B`'s is ([class.inhctor] p2, p3):
`D d = 1;` is refused for an `explicit B(int)` (`#!case SpecialInheritingExplicitRefused`), and a
`constexpr D d(3)` is a constant (`#!case SpecialInheritingConstexpr`).
[`CCPPClasses::InheritConstructors`] writes them.

The compiler differs from [class.inhctor] in these:

- An inherited constructor is public whatever its access in `B`: `D d(3)` with `B(int)` private is
  accepted, and one that is deleted in `B` fails at link, on its missing label, instead of being
  refused ([class.inhctor] p4, `#!case TestCPPSpecialInheritingAccess`).
- A class inherits from one base only: with `using B1::B1; using B2::B2;` the second replaces the
  first (C++14 refuses the pair when both declare a constructor with the same parameters,
  [class.inhctor] p7; a constructor `D` declares itself with those parameters is taken, as C++14
  does).
- The defaults are kept on the inherited constructor, rather than one constructor made for each
  number of arguments; calls find the same constructor.

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [class.copy] p31 | Which copies and moves are left out | The table in [copy elision](#copy-elision): temporaries of the class initialising an object of it with `=`, returned or passed; not a named return value, a direct initialisation from a temporary, or a braced temporary |
| [class.temporary] p2 | Whether an argument or result is made in a temporary first | Made in place where the copy is left out (the same table) |
| [class.base.init] p8 | The value of a member a constructor doesn't initialise | What the memory held, but an array of scalars is zeroed |
| [class.copy] p28 | Whether a virtual base is assigned more than once by the compiler's assignment | Once |
| [class.base.init] p6 | A constructor that delegates to itself (no diagnostic required) | Accepted without a diagnostic |
| [class.cdtor] p1, p3, [class.base.init] p14 | Using a part of an object before it is made or after it is destroyed (undefined) | What the memory holds; virtual calls follow the vtable pointer as it is then |

## Where the compiler differs

The compiler differs from C++14 in this clause in these places, each said in its section:

- It accepts what C++14 refuses:
  - a constructor returning a value ([constructors](#constructors));
  - making an object whose part has a deleted destructor (refused only at link, or not at all with
    `new`) ([default constructors](#default-constructors));
  - a member initialiser naming a class that is both a direct and a virtual base, and two
    equally good conversion functions of a base and a derived class
    ([member initialisers](#member-initialisers), [conversions](#conversions));
  - a `static` conversion function ([conversion functions](#conversion-functions)), and a
    `virtual` class `operator delete` ([a class's operator new and
    delete](#a-classs-operator-new-and-delete));
  - a constructor `S(S)` ([which the compiler declares](#which-the-compiler-declares));
  - an inherited constructor that is private or deleted in the base, and two using-declarations
    inheriting constructors with the same parameters ([inheriting
    constructors](#inheriting-constructors));
  - copying or destroying a union whose member's copy constructor or destructor isn't trivial
    ([Classes](classes.md#members-with-constructors)).
- It refuses what C++14 takes:
  - a conversion function to its own class ([conversion functions](#conversion-functions));
  - the first base's constructors, when two using-declarations inherit from two bases ([inheriting
    constructors](#inheriting-constructors));
  - copying an object with a member whose class writes its move constructor and declares its copy
    `= default`, and assigning one the same with its `operator=`s (tried).
- It gives other results:
  - a constructor zeroes a member array of scalars it leaves alone
    ([members a constructor leaves alone](#members-a-constructor-leaves-alone));
  - a member that is an array of more than one dimension is copied and assigned by its bytes, whatever
    its class's constructor or `operator=` does (tried);
  - a member that isn't `const` where it is copied from isn't copied by its class's constructor
    template, which may take it better than its copy constructor does; a `volatile` one is refused
    (tried);
  - `__is_trivially_copyable` is true for a class with a `volatile` member
    ([which the compiler declares](#which-the-compiler-declares)).

## Not supported

- Inheriting constructor templates: `using B::B;` leaves out `B`'s constructor templates, so a call
  that needs one is refused.
