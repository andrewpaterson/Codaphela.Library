# Template Argument Deduction

A function template's instance is named by the template's name with its arguments given, deduced
from a call or from the type it is converted to, or taken from the parameters' defaults; every
parameter must end up with an argument ([temp.fct.spec] p1, [temp.deduct] p1).

Templates themselves are on [Templates](templates.md), which ends with where the compiler differs
from C++14; how an instance is ranked against other functions is on [Overloading](overloading.md).

## Explicit arguments

<!-- tests TempExplicitArguments TempExplicitArgumentsTooManyRefused TempNamesOperatorSpecialisation
TempNamesOperatorCall TempNamesOperatorFriend TempNamesOperatorInstantiation
TempNamesOperatorInlineNamespace
TempNamesOperatorNoTemplateRefused TempNamesOperatorFriendRefused -->

Arguments written after the name are the template's first parameters'; the rest are deduced, or
take their defaults ([temp.arg.explicit] p2, p3).  `#!case TempExplicitArguments` shows each:

- `F<char>(2)` gives `T` and deduces `U`;
- `F<char, long>(2)` gives both;
- `Make<int>()` gives the one that no argument could;
- `G<>(16)` deduces all.

A function argument whose parameter's type was given explicitly is converted to it, as a function's
argument is when the function isn't a template: `G<int>(2.7)` is 2 ([temp.arg.explicit] p6).  More
explicit arguments than the template has parameters make it no candidate, and a call with no other
candidate is refused ([temp.deduct] p2, `#!case TempExplicitArgumentsTooManyRefused`).  `<>` names
the template's instance where a function that isn't a template would be chosen: `Max<>(1, 2)` calls
the template ([temp.arg.explicit] p4, `#!case TempOverloadResolution`).

An operator's name takes arguments as any other template's does ([temp.names] p1), as do
`operator()`, `operator[]` and a literal operator's.  After `operator<` and `operator<<` a space
goes before them, `operator< <int>`.

- It is called by the name: `operator+<int>(v, 4)`, `m.operator()<short>(5)`,
  `s.template operator+<short>(5)` where `s` depends on a parameter, and `operator"" _n<'a', 'b'>()`
  (`#!case TempNamesOperatorCall`).
- It is named so in an explicit specialisation (`#!case TempNamesOperatorSpecialisation`), of an
  inline namespace's from outside it too (`#!case TempNamesOperatorInlineNamespace`), an explicit
  instantiation (`#!case TempNamesOperatorInstantiation`) and a friend,
  `friend int operator+<>(V<int>, int);` among them (`#!case TempNamesOperatorFriend`).
- One of an operator that is no template is refused (`#!case TempNamesOperatorNoTemplateRefused`),
  and so is a friend whose type no instance for the arguments has
  (`#!case TempNamesOperatorFriendRefused`).

## Deduction from a call

<!-- tests TempDeductionFromCall TempDeductionFromCallArrayReference TempDeductionConflictRefused
TempDeductionBracedListRefused TempDeductionInitializerList TestCPP65IRConstDeduction
TestCPPDeduction ArrayBoundDeduced TempDeductionConflictPointerAndInteger
TempDeductionConflictPointerAndIntegerRefused TempDeductionReferenceToPointer
TempDeductionReferenceToPointerChosen TempDeductionReferenceToPointerRefused
TempDeductionOverloadSet TempDeductionOverloadSetStatic TempDeductionOverloadSetRefused
TempPackPattern* TempPackNotLastRefused TempPackOneOfListRefused TempDeduceAlias* -->

Each function parameter whose type names a template parameter is compared with its argument's type,
and the template parameters deduced so that the two are the same ([temp.deduct.call] p1, p4,
`#!case TestCPPDeduction`).  Before the comparison ([temp.deduct.call] p2, p3):

- when the parameter isn't a reference, an array argument is its first element's pointer, a function
  its pointer, and the argument's top-level `const` and `volatile` are dropped: `Val(T)` from an
  `int[2]` gives `int*`, `Fn(T)` from a function `int (*)(int)`, `NoConst(T)` from a `const int`
  gives `int` (`#!case TempDeductionFromCall`);
- a parameter's own top-level qualifiers are ignored, and a reference parameter is compared as the
  type it refers to, so `const` stays on the argument: `Ref(T&)` from a `const int` gives
  `const int`, `ByConstReference(const T&)` gives `int` (`#!case TestCPP65IRConstDeduction`); an
  array stays an array, `Ref(T&)` from an `int[3]` giving `int[3]` and `ConstRef(const T&)` from a
  `const int[2]` `int[2]`, so `Swap(T&, T&)` and `Swap(T (&)[N], T (&)[N])` both take two arrays,
  and the second, more specialised, is called, as `ByValue(T (&)[N])` is before `ByValue(T)`
  (`#!case TempDeductionFromCallArrayReference`);
- so a reference to a pointer, `T*&`, `T* const&` or `T*&&`, takes `T` from what the argument points
  to: `Swap(T*&, T*&)` from two `int*` gives `int` (`#!case TempDeductionReferenceToPointer`).
  `T*&` is more specialised than `T&` and is called for a pointer
  (`#!case TempDeductionReferenceToPointerChosen`); an array has no pointer to take it from
  (`#!case TempDeductionReferenceToPointerRefused`);
- a forwarding reference, `T&&` with `T` the function template's own parameter, from an lvalue
  makes `T` an lvalue reference ([Forwarding references](#forwarding-references)).

The argument's type may differ from the parameter's after deduction in three ways only
([temp.deduct.call] p4):

- A reference parameter may refer to a more qualified type than the argument,
  `ByConstReference(const T&)` from an `int` giving `int`.
- A pointer argument may need a qualification conversion, `ByConstPointer(const T*)` from an `int*`
  giving `int`.
- The argument may be of a class derived from the parameter's class template instance, `Base(B<T>&)`
  from a `D : B<long>` giving `long` (`#!case TempDeductionFromCall`, `#!case TestCPPDeduction`).

<!-- tests TempDeduceTwoBases* TempDeduceOneBaseTwice -->

A class with two bases that are different instances of the template, `D : B<int>, B<long>`, deduces
nothing ([temp.deduct.call] p5, [`CCPPDeduction::FindInstance`]): the call is refused
(`#!case TempDeduceTwoBasesRefused`), given a pointer too
(`#!case TempDeduceTwoBasesPointerRefused`), unless there is another function to call or the
arguments are written, `F<int>(d)` (`#!case TempDeduceTwoBasesOther`).  One virtual base reached
twice is one, and a base's own bases aren't looked at, so `D : Q<int, char, long>` deduces all three
where `Q<int, char, long>` derives from `Q<char, long>` (`#!case TempDeduceOneBaseTwice`).

An array bound is deduced through a reference to an array, `len(T (&)[N])` with `N` an
`unsigned long` (`#!case ArrayBoundDeduced`).

A parameter written through an alias, `const Al<T>&` or `Al<T>*` with
`template<class T> using Al = B<T>;`, is deduced as the instance the alias names, from an object of
a class derived from it too (`#!case TempDeduceAliasFromDerived`), though another of its bases is
another template's (`#!case TempDeduceAliasFromOneBase`).  Two bases that are instances of it deduce
nothing ([temp.deduct.call] p5, `#!case TempDeduceAliasTwoBasesRefused`), nor does a pointer to a
pointer (`#!case TempDeduceAliasPointerToPointer`).

<!-- tests TempAliasOfAlias* TempAliasReference* TempAliasForwardingReference TempAliasSpecialisation* -->

An alias of an alias is followed to the type it names in the end ([temp.alias] p2,
[`CCPPPatternMatch::MatchAlias`]):

- A class, a pointer, a pointer to a function, and arguments in another order, with
  `using Sw = P<U, T>;` and `using S1 = Sw<T, char>;` (`#!case TempAliasOfAliasDeduced`).  An
  argument that no `T` makes the type of deduces nothing
  (`#!case TempAliasOfAliasOtherRefused`).
- A parameter the type doesn't show is left for another of the function's parameters to deduce
  (`#!case TempAliasOfAliasNotShown`).
- An alias may be a reference, `using Rf = const B<T>&;`, and takes what a reference takes: a class
  derived from `B<T>`, and an array as it is (`#!case TempAliasReferenceDeduced`), but not a `const`
  object where it isn't `const` (`#!case TempAliasReferenceConstRefused`).
- `R<T>` with `using R = T&&;` is a forwarding reference, and so is `Id<T>&&` with `using Id = T;`
  (`#!case TempAliasForwardingReference`).
- A partial specialisation written with an alias, `X<Al<T>>`, is the one of the type the alias names
  (`#!case TempAliasSpecialisation`).  What the alias's type doesn't show must still be a type, the
  `typename T::type` of `X<T, Void<typename T::type>>` (`#!case TempAliasSpecialisationVoid`).

A parameter deduced from two arguments takes one type from both: `F(T, T)` called with an `int` and
a `long` deduces nothing and is refused ([temp.deduct.type] p2,
`#!case TempDeductionConflictRefused`).  `g(T* p, T t)` with an `int**` and `0` deduces `T` as
`int*` and as `int`, which is no deduction: the template isn't a candidate, `g(...)` is called
(`#!case TempDeductionConflictPointerAndInteger`), and with no other candidate the call is refused
(`#!case TempDeductionConflictPointerAndIntegerRefused`).

A braced list deduces nothing for a parameter `T`, and the call is refused
(`#!case TempDeductionBracedListRefused`); for a parameter `std::initializer_list<T>` it deduces `T`
from its elements, which are all of one type ([temp.deduct.call] p1,
`#!case TempDeductionInitializerList`).  An argument with nothing to deduce in its parameter is
converted to it as any function's is.

An overloaded function's name, `f`, `&f` or `&Class::f`, is the one overload its parameter can be
deduced from ([temp.deduct.call] p6): `F(bool (M::*)())` from `&B::T` takes `T()` and not
`T(unsigned)` (`#!case TempDeductionOverloadSet`), or a static member function, for a parameter that
is a pointer to a function (`#!case TempDeductionOverloadSetStatic`).  With two such overloads
nothing is deduced, and `F(R (*)(A))` from a `g(int)` and a `g(char*)` is refused
(`#!case TempDeductionOverloadSetRefused`).  [`CCPPDeduction::OverloadFor`] tries each overload.

A function parameter pack that is the last parameter takes the arguments left, and its pattern is
compared with each ([temp.deduct.call] p1, [`CCPPDeduction::DeducePack`]).  The pattern may be any
that a single parameter's type may be: `A*...` called with an `int*` and a `const char*` makes `A`
`int` and `const char`, and `A**`, `const Box<A>&`, `A (&)[3]`, `R (*)(int)` and `A X::*` are the
same (`#!case TempPackPatternDeduced`).  It may deduce several packs together, one of values among
them, `Pair<A, B>...` and `T (&...)[N]`; and `Tuple<H, T...>` or `Tuple<T*...>` takes an instance's
list (`#!case TempPackPatternSeveral`).  Arguments written for the pack are its first elements, and
the rest are deduced ([temp.arg.explicit] p9, `#!case TempPackPatternExplicit`).  Refused are:

- an argument that isn't of the pattern, `F(&i, 3)` (`#!case TempPackPatternMismatchRefused`), or
  whose `const` the pattern doesn't take (`#!case TempPackPatternConstRefused`);
- a parameter beside the pack that two arguments make different, the `T` of `T A::*...`
  (`#!case TempPackPatternConflictRefused`), and a pack deduced from two places that aren't the same
  (`#!case TempPackPatternTwiceRefused`);
- an argument for a pack that isn't the last parameter, which isn't deduced
  (`#!case TempPackNotLastRefused`);
- a list of two for `Tuple<T>` (`#!case TempPackOneOfListRefused`).

## Forwarding references

<!-- tests TempRvalueParameter* ForwardingDeduction ForwardingCopies PerfectForwarding ForwardingPack
TestCPP65ForwardingReferences -->

A parameter `T&&`, with `T` the function template's parameter and no `const`, is a forwarding
reference: from an lvalue of type `A`, `T` is `A&`, so the parameter is `A&` by reference
collapsing; from an rvalue, `T` is `A` and the parameter `A&&` ([temp.deduct.call] p3,
`#!case ForwardingDeduction`).  So `T x = t;` in it copies an rvalue argument and binds a reference
to an lvalue one (`#!case ForwardingCopies`).  `Forward<T>(t)`, a cast to `T&&`, passes the argument
on as it was given, an lvalue, a `const` lvalue or an rvalue each reaching its own overload
(`#!case PerfectForwarding`), and a pack of them, `P(Forward<A>(a)...)`, passes each argument on as
its own (`#!case ForwardingPack`).

`B<T>&&` and `T*&&` are no forwarding references: they take a temporary and not a named object
([dcl.init.ref] p5, [`CCPP65TypeChecker::ParameterArguments`]), which goes to an overload taking
`const B<T>&` if there is one (`#!case TempRvalueParameter`).  Else the call is refused
(`#!case TempRvalueParameterNamedRefused`, `#!case TempRvalueParameterPointerRefused`), a member
function's and a constructor's too (`#!case TempRvalueParameterMemberRefused`,
`#!case TempRvalueParameterConstructorRefused`).  So `F(b)` is refused where `b` is such a parameter
itself (`#!case TempRvalueParameterPassedOnRefused`).

`#!case TestCPP65ForwardingReferences` passes every kind of argument through `Args&&... args`, as
a class's `Init` called by a function template would be, and checks each gives what C++ gives:
lvalues and `const` lvalues, literals, results of calls, enumerators, string literals (taking
the `const char*` overload), arrays and functions (decaying where the final parameter is a
pointer), objects by value, by reference and by `const` reference, temporaries (destroyed at the
end of the full-expression), empty packs, two layers of forwarding, member templates, and
reference collapsing.  A function that isn't a template still refuses an rvalue for a reference
that isn't `const`, and an array for a reference to a pointer.

## Deduction from a type

<!-- tests TempDeductionFromTypes TempTemplateDeduced* TempFunctionReferenceDeduced TempDeduceTemplateTemplate
TempPackInFunctionTypeConflictRefused TempPackInFunctionTypesConflictRefused
TempDeductionNonDeducedContext
TempDeductionNonDeducedRefused TempDeductionTemplateArgumentForm
TempDeductionTemplateArgumentFormRefused TempDeductionPartialSpecialisationInstance
TempDeductionPartialSpecialisationInstanceRefused TempDeductionPointerForms TempDeductionNested*
TempDeductionConstArgument* -->

A parameter's type is taken apart along the argument's: `T` may be deduced from inside a pointer,
reference, array, function type, pointer to member or template instance ([temp.deduct.type] p8,
`#!case TempDeductionFromTypes`):

| Parameter | Argument | Deduced |
|---|---|---|
| `const char (&)[N]` | `"abc"` | `N` is 4 |
| `R (*)(A)`, `R (&)(A)` | `long Fn(char)` | `R` is `long`, `A` is `char` |
| `const Arr<T, N>&` | `Arr<int, 3>` | `T` is `int`, `N` is 3 |
| `M C::*` | `&S::m` | `C` is `S`, `M` is `int` |
| `T (&)[N]` | `double[2][3]` | `T` is `double[3]`, `N` is 2 |
| `C<T>&`, `template<class> class C` | `V<int>` | `C` is `V`, `T` is `int` |
| `C* p, int (C::*f)()` | `&s, &S::M` | `C` is `S` |

A template template parameter is deduced from an instance: `Get(C<T>& c)` from a `V<int>` gives `C`
as `V`, and `Rebind` returns `C<T*>` (`#!case TempDeduceTemplateTemplate`).  It is deduced from an argument
that is a template too, `C` of `F(Of<C>)` from an `Of<V>`, and so is a pack
(`#!case TempTemplateDeducedFromArgument`); two that differ are no deduction
(`#!case TempTemplateDeducedTwoRefused`).  A non-type parameter
deduced from an instance, `Count(A<N>& a)`, takes the instance's value (`#!case TestCPPDeduction`).
A reference to a function takes the function or what a pointer to one points to, and `T&` of a
function makes `T` the function's type (`#!case TempFunctionReferenceDeduced`).  A pack in a
function type, `R (*)(P...)`, takes the rest of the function's parameters; if it is deduced twice,
`C(R (*r)(P...), P... p)`, the two must be the same types
(`#!case TempPackInFunctionTypeConflictRefused`, `#!case TempPackInFunctionTypesConflictRefused`).

The forms may be combined ([`CCPPDeduction::PatternArgument`]): a reference to such a pointer,
`R (*&)(int)` or `T S::*&`, one that is `const`, `R (*const&)(int)`, and in a class template's
member template the class's own parameter, `R (*)(X)`.  `R (*)(void)` is `R (*)()`, in a
specialisation's arguments too (`#!case TempDeductionPointerForms`).

An argument's template arguments are compared with the parameter's form: `A<T*>` from an `A<int*>`
gives `T` as `int`, and from an `A<int>` deduces nothing, refused when there is no other candidate
([temp.deduct.type] p9, `#!case TempDeductionTemplateArgumentForm`,
`#!case TempDeductionTemplateArgumentFormRefused`).  The form may be another instance,
`F(Q<B<T> >)`, as deep as it goes, with types, values, templates and packs in it
(`#!case TempDeductionNestedArguments`), or `const`: `Q<const T>` from a `Q<const int>` gives `int`
(`#!case TempDeductionConstArgument`) and from a `Q<int>` nothing
(`#!case TempDeductionConstArgumentRefused`).  A class derived from `B<int>` isn't of the form `B<T>` there
(`#!case TempDeductionNestedDerivedRefused`), and two that differ deduce nothing
(`#!case TempDeductionNestedTwoRefused`).  An instance of a partial specialisation is the
class template's instance for its arguments: `S<int*>` deduces `S<T>`'s `T` as `int*` and `S<T*>`'s
as `int`, and of two templates taking `S<T>*` and `S<T*>*` the second is more specialised
(`#!case TempDeductionPartialSpecialisationInstance`); a second parameter `T` then must agree, and a
literal `1` doesn't (`#!case TempDeductionPartialSpecialisationInstanceRefused`).

A template parameter that appears only in a qualifier, `typename Id<T>::Type`, isn't deduced there:
a non-deduced context ([temp.deduct.type] p4, p5).  It is deduced from another parameter,
`F(T a, typename Id<T>::Type b)`, or given, `G<int>(2.5)`, and the argument is then converted to the
type (`#!case TempDeductionNonDeducedContext`); with neither the call is refused
(`#!case TempDeductionNonDeducedRefused`).  The expression in a `decltype` and a non-type argument
that is an expression of a parameter are non-deduced too.

## Conversion function templates

<!-- tests TempConversionFunctionTemplateDeduction -->

A conversion function template's argument is deduced from the type converted to ([temp.deduct.conv]
p1): `char c = s;` calls `operator char`, `long l = s;` `operator long`, `double d = s;`
`operator double` (`#!case TempConversionFunctionTemplateDeduction`).  A member function that isn't
a template, and takes the argument as it is, is chosen before a member template; the template's
instance is used for an argument the function doesn't take, as `s * &i` with `operator*(int)` and
`template<class T> operator*(T*)` (`#!case TestCPP65GeneratorDependentMembers`).

## SFINAE

<!-- tests TempSfinae TempSfinaeBodyErrorRefused Sfinae SfinaeMemberDetection SfinaeDefaultArgument
TempSfinaeDefaultedParameter -->

Once the arguments are deduced, they are put into the function's type and the template's parameters'
defaults.  If that gives a type or expression that would be an error, deduction fails and the
template is no candidate for the call; that is no error ([temp.deduct] p8, `#!case TempSfinae`).
These failures are soft, each passing the template over:

| Where | Example | Case |
|---|---|---|
| A parameter's type | `F(typename T::Type)` for a `T` with no `Type` | `#!case TempSfinae` |
| The type of a parameter left to its default argument | `F(T t, typename T::X* = 0)`, `F(T t, decltype(t.m)* = 0)` | `#!case TempSfinaeDefaultedParameter` |
| The return type | `typename EnableIf<sizeof(T) == 1, int>::Type G(T)` | `#!case Sfinae` |
| A trailing return type | `auto H(T t) -> decltype(t.m, 8)` | `#!case TempSfinae` |
| A default template argument | `class = typename EnableIf<(sizeof(T) > 1)>::Type` | `#!case SfinaeDefaultArgument` |
| An explicit argument's type | `test<T>(0)` with `int U::*` for a `U` that is no class | `#!case SfinaeMemberDetection` |
| A partial specialisation's pattern | `HasType<T, Void<typename T::Type>>` | `#!case TempSpecialisationNonDeduced` |

An error in the function's body is no substitution failure: it is found when the instance is made,
after the template was chosen, and is an error (`#!case TempSfinaeBodyErrorRefused`).

The compiler tries the template's type with its diagnostics held back, and any error in that trial
is a soft failure: also one that C++14 makes a hard error, outside the immediate context of the
substitution, such as a `static_assert` failing in a class template instance the return type names
([Where the compiler differs](templates.md#where-the-compiler-differs)).  One error C++14 makes soft
is hard: an array bound that is zero or negative in a parameter's type is refused.

### Access

<!-- tests TempAccessParameter TempAccessSizeof TempAccessArrayBound TempAccessDecltypeCall
TempAccessDecltypeStatic TempAccessRepeated TempAccessOverloads TempAccessEnum
TempAccessClassTemplate TempAccessDetection TempAccessConstructor TempAccessCopyConstructor
TempAccessPartialSpecialisation TempAccessDefaultArgument TempAccessDefaultConstant
TempAccessConstructorTemplate TempAccessAlias TempAccessPrivateBase TempAccessUsingDeclaration
TempAccessFriendTemplate TempAccessFriendReturn TempAccessMemberTemplate TempAccessProtected
TempAccessCaller TempAccessCallerDefault TempAccessUnnamedType TempDecltypeMember
TempDecltypeMemberMissing TempAccessFriendInstance TempAccessNoOtherRefused
TempAccessReturnRefused TempAccessAddressRefused TempAccessInstantiationRefused
TempAccessInstanceMemberRefused TempAccessInstanceConstantRefused
TempAccessDecltypeMemberRefused -->

A member that may not be named is a substitution failure too ([temp.deduct] p8,
[`CCPPAccess::Refused`]): with `class A { struct P { }; };`, `f<A>(0)` passes
`template<class T> int f(typename T::P* p)` over (`#!case TempAccessParameter`).  It may be named
anywhere in the declaration:

- In a parameter: a type, an enum (`#!case TempAccessEnum`), a class template
  (`#!case TempAccessClassTemplate`), a static member in `sizeof` (`#!case TempAccessSizeof`), or a
  constant in an array's bound or a template's argument (`#!case TempAccessArrayBound`); of one of
  two overloads (`#!case TempAccessOverloads`), or of a constructor
  (`#!case TempAccessConstructorTemplate`).
- In what the function returns or in a template parameter's default
  (`#!case TempAccessDefaultArgument`, `#!case TempAccessDefaultConstant`).
- In `decltype`: a member function called (`#!case TempAccessDecltypeCall`), a static member
  (`#!case TempAccessDecltypeStatic`), a default constructor (`#!case TempAccessConstructor`) or a
  copy constructor (`#!case TempAccessCopyConstructor`).
- In an alias template the declaration names (`#!case TempAccessAlias`), and in a partial
  specialisation's pattern (`#!case TempAccessPartialSpecialisation`).

So a trait can ask whether a class has a public `type` (`#!case TempAccessDetection`), and each call
with the same arguments gets the same answer (`#!case TempAccessRepeated`).  A type is as private as
the base it comes from (`#!case TempAccessPrivateBase`) or the `using` declaration that brings it
(`#!case TempAccessUsingDeclaration`).  An object of a private type may still be passed, and its
public members used (`#!case TempAccessUnnamedType`).

What names the member is the template, not the function that calls it (`#!case TempAccessCaller`,
`#!case TempAccessCallerDefault`).  A template that is a friend may name it
(`#!case TempAccessFriendTemplate`, `#!case TempAccessFriendReturn`), and so may a member template
of the class (`#!case TempAccessMemberTemplate`), one of a derived class for a protected member
(`#!case TempAccessProtected`), and an instance of a friend class template
(`#!case TempAccessFriendInstance`).

With no other function to call, the call is refused (`#!case TempAccessNoOtherRefused`,
`#!case TempAccessReturnRefused`), as are the address of the instance
(`#!case TempAccessAddressRefused`) and its explicit instantiation
(`#!case TempAccessInstantiationRefused`).  Outside a declaration the arguments are being put into,
a private member is an error: in a class template's instance
(`#!case TempAccessInstanceMemberRefused`, `#!case TempAccessInstanceConstantRefused`), or in a
function's body (`#!case TempAccessDecltypeMemberRefused`).

`decltype(T::m)` names a member that isn't static with no object, as it isn't evaluated
([expr.prim.general] p13, `#!case TempDecltypeMember`), and a `T` with no `m` is a substitution
failure (`#!case TempDecltypeMemberMissing`).

## Overload resolution

<!-- tests TempOverloadResolution TemplateOrFunction -->

Each function template of the called name whose arguments are deduced gives one candidate, its
instance.  The instance competes with the functions that aren't templates and with the other
templates' instances; a template whose deduction fails gives none ([temp.over] p1).  With
`template<class T> int Max(T, T)` and `Max(int, int)` (`#!case TempOverloadResolution`):

- `Max('a', 'b')` calls the template with `T` as `char`, which fits better than `Max(int, int)`;
- `Max(1, 'b')` deduces nothing, and calls `Max(int, int)`;
- `Max(1, 2)` fits both as well, and the function that isn't a template is chosen
  ([over.match.best] p1).

The instance is chosen when it converts one argument better and none worse:
`f(const void* p, unsigned n)` is called with an `unsigned`, and the template
`f(const void* p, T n)` with an `int` (`#!case TemplateOrFunction`).  How conversions are ranked is
on [Overloading](overloading.md).
