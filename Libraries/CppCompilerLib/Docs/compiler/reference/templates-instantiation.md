# Template Instantiation

How a name in a template is looked up, where it is defined and where it is instantiated; which
instances the compiler makes by itself, and which an explicit instantiation asks for; and explicit
specialisations, which take an instance's place ([temp.res], [temp.spec]).  Templates themselves are
on [Templates](templates.md), which ends with what C++14 leaves to the implementation in this clause
and where the compiler differs from it.

## Name resolution

A name in a template is dependent when what it means depends on the template's parameters: a
type made from them, an expression whose type or value depends on them, a call one of whose
arguments does ([temp.dep] p1).  A name that isn't dependent is looked up, and bound, where the
template is defined; a dependent one is looked up again where the template is instantiated
([temp.res] p10, [temp.dep.res] p1).

### typename

<!-- tests TempResTypename TempResTypenameRequiredRefused DependentTypename
TempTypenameConstructsObject TempDependentStaticFunction TempDependentStaticFunctionOverloaded
TempInstanceBaseType TempInstanceBaseTypeDeeper TempInstanceBaseTypeOrValue
TempInstanceBaseTypeNoneRefused TempDependentBaseTypeNoTypenameRefused TempTypename* -->

A qualified name whose qualifier depends on a parameter isn't taken as a type unless `typename` is
written before it: `T::I x = 1;` is refused, as `T::I` is taken as a value ([temp.res] p2, p3,
`#!case TempResTypenameRequiredRefused`), and `typename T::I` is a type (`#!case TempResTypename`,
`#!case DependentTypename`).  `typename` isn't needed where only a type can be: a base, a
constructor's initialiser of a base ([temp.res] p5), nor for a member of the current instantiation,
`A::Type` in `A`'s own members ([temp.dep.type] p1).  It may be written outside a template too,
`typename S::I i = 8;` (`#!case TempResTypename`).

It is needed where nothing but a type could be written as well: for a data member's type, `D<T>::type n;`
(`#!case TempTypenameMemberRefused`, `#!case TempTypenameParameterMemberRefused`), a static member's
(`#!case TempTypenameStaticMemberRefused`), a function's result and parameters
(`#!case TempTypenameResultRefused`, `#!case TempTypenameArgumentRefused`,
`#!case TempTypenameFunctionResultRefused`), a typedef's (`#!case TempTypenameTypedefRefused`) and a
template parameter's (`#!case TempTypenameTemplateParameterRefused`).  C++20 takes most of these without
it; the compiler keeps C++14's rule.  A base, and a class after its key, are types without it
(`#!case TempTypenameWritten`).

The current instantiation is the class template being defined, or its partial specialisation, with its own
parameters in their order: `A<T>` in `A`, whatever the definition of a member outside it calls them
(`#!case TempTypenameNotNeeded`).  `A<T*>` in `A` is another instance
(`#!case TempTypenameOtherInstanceRefused`).  A class that `A` declares isn't the current instantiation outside
its own members, so `In::X` in `A` needs `typename` (`#!case TempTypenameOfMemberClassRefused`), and a typedef
is what it names (`#!case TempTypenameOfTypedefRefused`).  The result of a member defined outside its class
comes before the name that says whose member it is, and needs it: `typename A<T>::In A<T>::F()`
(`#!case TempTypenameOutsideResultRefused`).  The parser asks all of this in
[`CCPPParser::NeedsTypename`]; the types of a system header aren't asked.

An instance whose arguments depend on nothing needs no `typename`, a type it has from a base too:
with `template<class T> struct D : S<T> { };`, `D<int>::type n;` where `type` is `S<T>`'s
(`#!case TempInstanceBaseType`), through more bases, a base that is a parameter or a pack's, and in
another template (`#!case TempInstanceBaseTypeDeeper`).  The parser finds what the name is in the base's
template, the arguments put in ([`CCPPParser::InstanceBaseType`]).  Where a specialisation of the base
gives the name to a value, that instance's is the value: `D<int*>::type * p` multiplies
(`#!case TempInstanceBaseTypeOrValue`).  A name no base has is refused
(`#!case TempInstanceBaseTypeNoneRefused`), and `D<T>::type n;` in a template of `T` still needs
`typename` (`#!case TempDependentBaseTypeNoTypenameRefused`).

In an expression `typename T::X` begins an object of the type: `typename T::X()`,
`typename T::X(a)` and `typename T::X{a}`, the parentheses being the object's initialiser and
never a function's declarator ([expr.type.conv] p1, `#!case TempTypenameConstructsObject`).

`T::k` may be a static member function in an instance, and is then the function wherever it is
named, though no type is wanted of it: `auto p = T::k;` is a pointer to it and `auto& r = T::k;` a
reference, a template's `F f` or `F& f` is deduced from it, and `decltype(T::k)` is its type, `int(int)`,
and `decltype((T::k))` `int(&)(int)` (`#!case TempDependentStaticFunction`).  One that is overloaded has
no type of its own, which takes a function template with `decltype(T::k)` out of the call
(`#!case TempDependentStaticFunctionOverloaded`).

### Locally declared names

<!-- tests TempLocalInjectedClassName TempLocalMemberHidesParameter
TempLocalParameterHidesNamespaceName TempLocalOutsideMemberOwnParameters
TempLocalClassParameterNameOutsideRefused TempLocalEnclosingParameterNameOutsideRefused
TestCppParserOutsideMemberTemplateParameters -->

In a class template, its name alone is the current instance, `A` meaning `A<T>`; with arguments
it names an instance, `A<char>` being `::A<char>`; and as an argument of a template template
parameter it is the template, `Use<A>` ([temp.local] p1-p3, `#!case TempLocalInjectedClassName`).

In a member defined outside its class template, a member's name hides a template parameter of
the same name: in `template<class B> int A<B>::F() { B b; ... }`, `B` is the member class `A::B`,
not the parameter ([temp.local] p7, `#!case TempLocalMemberHidesParameter`).  The parameter in its
turn hides a name of the namespace the class template is in, and a global: in
`template<class C> int N::B<C>::f(C) { C b; ... }`, `C` is the parameter, not `N::C`
([temp.local] p8, `#!case TempLocalParameterHidesNamespaceName`).

The template parameters of such a definition are its own.  The names the class template gives its
parameters end with its declaration ([basic.scope.temp] p2, p3), so they mean nothing in a member
defined outside it: with `template<class X> struct S`, an `X` in `template<class T> int S<T>::F()`
is refused as not declared (`#!case TempLocalClassParameterNameOutsideRefused`), and so is an
enclosing class template's name for its parameter in a member of its member class
(`#!case TempLocalEnclosingParameterNameOutsideRefused`).  A member of a partial specialisation may
then name a parameter as the primary template names another: with `template<class T> struct S` and
`template<template<class...> class T, class... A> struct S<T<A...>>`, `T<A...>` in the
specialisation's member defined outside it is an instance of the template template parameter
(`#!case TempLocalOutsideMemberOwnParameters`).  [`CCPPScope::Find`] searches the class and the
classes it is in ([`CCPPScope::FindInClasses`]), then the definition's template parameters, then the
namespaces the class is in (`#!case TestCppParserOutsideMemberTemplateParameters`).

### Dependent bases

<!-- tests TempResDependentBase TempResDependentBaseNotFoundRefused -->

A base that depends on a template parameter isn't looked in by an unqualified name, in the
template's definition or its instances ([temp.dep] p3).  A base's member is named through `this->v`
or qualified, `B<T>::w`; `v` alone finds what is outside the class where the template is defined, a
global `v`, not the base's (`#!case TempResDependentBase`), and when there is nothing outside it is
refused (`#!case TempResDependentBaseNotFoundRefused`).  A using-declaration, `using B<T>::v;`,
brings the base's member into the class, and then `v` names it.

### A class template's own members, named through it

<!-- tests ClassTemplateMemberOfOwnType ClassTemplateMemberOf*Refused
ClassTemplateBaseOfTypeOfDerivedRefused -->

A type a class template declares may be named through it, `C::In k;` or `typename C<T>::type k;`, in
its own members, a member class's and a partial specialisation's, and so may one a base declares
(`#!case ClassTemplateMemberOfOwnType`).  The instance is being laid out then, and has the members
declared so far ([`CCPPNames::KnownMember`], [`CCPPClass::IsDeclaredSoFar`]).  A type it declares
later is refused (`#!case ClassTemplateMemberOfLaterTypeRefused`), from an instance that is one of
its members (`#!case ClassTemplateMemberOfTypeOfClassBeingMadeRefused`) or its base
(`#!case ClassTemplateBaseOfTypeOfDerivedRefused`) too.

### Bases that are instances

<!-- tests TempInstanceBaseTypedef TempInstanceBaseEnum TempInstanceBaseClass TempInstanceBaseStatic
TempInstanceBaseInTemplate TempInstanceBaseMemberClass TempInstanceBasePartial
TempInstanceBasesAmbiguousRefused TempInstanceBaseExplicit TempInstanceBasePartialMembers
TempInstanceBaseSpecialisedHides TempInstanceBaseDependentSpecialised TempInstanceBaseNested
TempInstanceBaseNoSuchMemberRefused TempInstanceBaseSpecialisedAmbiguousRefused -->

```cpp
template<class T> struct A { typedef T X; };
struct D : A<char> { X y; X F(X x); };
```

A base that is an instance and depends on no parameter is looked in by a name alone, which is then
that instance's member: `X` is `char`.  It is so in the class's body, its functions wherever they
are defined, a class derived from it, a local class and a lambda (`#!case TempInstanceBaseTypedef`);
for a member enumeration and its enumerators (`#!case TempInstanceBaseEnum`), a nested class and a
member template of any kind (`#!case TempInstanceBaseClass`), and a static member or constant
(`#!case TempInstanceBaseStatic`).  The class may itself be a template or a specialisation of one,
if the base is the same for all its arguments (`#!case TempInstanceBaseInTemplate`); and the base
may be an instance's nested class (`#!case TempInstanceBaseMemberClass`) or an instance of a partial
specialisation, whose member of the name it then is (`#!case TempInstanceBasePartial`).  A name that
two different instances give is ambiguous ([class.member.lookup] p6), though the template declares
it once (`#!case TempInstanceBasesAmbiguousRefused`).

The parser finds the template's member; the instance is the one among the bases of the classes the
name is written in, outwards ([`CCPPNames::BaseInstance`], [`CCPPNames::SurroundingClass`]), whose
bindings the member is then worked out with.

The name may be one that only a specialisation declares, explicit
(`#!case TempInstanceBaseExplicit`) or partial (`#!case TempInstanceBasePartialMembers`):

```cpp
template<class T> struct A { typedef T X; };
template<class T> struct A<T*> { typedef T Y; };
struct E : A<char*> { Y y; };
```

The base's member hides what is declared outside the class.  Where the specialisation the base is of
has no such member, the name is what is declared outside, though another specialisation has one
(`#!case TempInstanceBaseSpecialisedHides`), and is refused if nothing is
(`#!case TempInstanceBaseNoSuchMemberRefused`).  One that another base has too is ambiguous
(`#!case TempInstanceBaseSpecialisedAmbiguousRefused`).  A base that depends on a parameter isn't
looked in ([temp.dep] p3); an instance of the class that has it is
(`#!case TempInstanceBaseDependentSpecialised`).  A nested class's members, wherever they are
defined, look in the bases of the class around it, and a base may be a specialisation's nested class
or an instance of its member template (`#!case TempInstanceBaseNested`).

A base whose arguments are written as an explicit specialisation's are, `A<long>`, has that
specialisation's members for the parser ([`CCPPParser::NamedMembers`]).  Which specialisation any
other arguments choose isn't known until the instance is made, so the parser takes such a name for
what a specialisation declares, or what it finds outside the class, and keeps it
([`CCPPParser::BaseMember`]); it is bound before the declaration it is in is worked on
([`CCPPNames::BindBaseMembers`]).  A header's declaration with such a name is parsed in each unit,
not read as it was parsed before.

### Dependent typedefs as bases

<!-- tests TempDependentTypedefBase -->

A base named by a dependent typedef, `Cond<B, One, Two>::type` or `I<T>::type`, is the class it
names in each instance ([temp.dep.type] p8, `#!case TempDependentTypedefBase`).

### Two-phase lookup

<!-- tests TempResNonDependentBoundAtDefinition TempResDependentOrdinaryLookupRefused
TemplateLateLookup TempResNonDependentErrorRefused TempResDependentErrorNotInstantiated
LookupLaterClassTemplate LookupLaterInstanceArguments LookupLaterInstanceOtherNamespace -->

A name that isn't dependent is bound where it is used in the template's definition: `F(1)` in a
template defined after `F(double)` and before `F(int)` calls `F(double)`, whatever is declared
later ([temp.nondep] p1, `#!case TempResNonDependentBoundAtDefinition`).

A dependent call, one whose argument depends on a parameter, finds the functions ordinary lookup
finds where the template is defined, and those argument dependent lookup finds both there and where
it is instantiated ([temp.dep.candidate] p1): `G(t)` with `t` an `N::X` calls an `N::G` declared
after the template (`#!case TempResNonDependentBoundAtDefinition`), and `g(t)` with `t` an `S` calls
a global `g(S)` declared after (`#!case TemplateLateLookup`).  An `int` argument has no associated
namespace, so a `G(int)` declared after the template isn't found and the call is refused
(`#!case TempResDependentOrdinaryLookupRefused`).  With one declared before it, a class template's
functions call that one for an `int` (`#!case LookupLaterClassTemplate`).  An operator is found in
the same way: one declared later in the operand's namespace is
(`#!case LookupLaterInstanceArguments`), and one declared later elsewhere isn't
(`#!case LookupLaterInstanceOtherNamespace`).

A template may be refused though it is never instantiated, if no argument could make it valid; a
dependent error is one only in an instance that is made ([temp.res] p8).  The compiler refuses an
undeclared name that isn't dependent, `Undeclared()` in a template never used
(`#!case TempResNonDependentErrorRefused`).  It takes a member that a dependent object doesn't have,
`t.Missing()`, until an instance using it is made (`#!case TempResDependentErrorNotInstantiated`).

It checks names only.  A template never instantiated whose body has an type error that no
argument could mend is accepted, on purpose: `int* p = 1;`, or a call with too few arguments to a
function that isn't dependent.  [temp.res] p8 requires no diagnostic for these, and the template's
body is checked when an instance is made.  g++ refuses the call with too few arguments and takes
`int* p = 1;`.

### Friends declared in class templates

<!-- tests TempFriendInjectedNotFoundRefused -->

A friend function declared or defined in a class template isn't found by ordinary lookup outside the
class; argument dependent lookup with an instance of the class as an argument finds it
([temp.inject] p2).  `F()` of `friend int F()` defined in `A<T>`, called with no arguments, is
refused (`#!case TempFriendInjectedNotFoundRefused`); `Get(A<char>(2))` finds the friend
`Get(const A&)` (`#!case TempFriends`).

### Point of instantiation

<!-- tests TempFunctionTemplateDefinedLater TestCPPTemplatesInstanceSeesEndOfUnit
TempFunctionTemplateDeclaredAfterDefinition -->

An instance of a function template may be used where only the template's declaration is seen.  It is
then made from the definition that follows ([temp.point] p1, p8): `Early()` calls `Twice(2)`,
`Add(5)` and an operator template, all declared before it and defined after, with the default
arguments their declarations give (`#!case TempFunctionTemplateDefinedLater`,
`#!case TempMemberTemplateDefinedLater`).  When the template is defined,
[`CCPPInstantiator::DefineFunctionTemplate`] queues each instance that was called before.

A function template declared again after its definition is the same template, and its definition
keeps the default arguments the first declaration gave ([temp.over.link] p6, [dcl.fct.default] p4,
`#!case TempFunctionTemplateDeclaredAfterDefinition`).  They still count as the declaration's when
the unit is generated a second time ([Building a program](../inside.md#building-a-program)).

The compiler makes each function template's instances at the end of the unit, with every declaration
of the unit seen: [`CCPPUnit::GenerateQueued`] generates the queued functions after the unit's
declarations.  So a dependent call's argument dependent lookup sees the functions declared before
the end of the unit, also those after the call, which [temp.point] p8 allows.  `Value(t)` in
`Get<N::X>`, used by `Early()`, calls an `N::Value` declared after `Early()`
(`#!case TestCPPTemplatesInstanceSeesEndOfUnit`).  C++14 makes such a program ill-formed, with no
diagnostic required, as the point of instantiation just after `Early()` would find no `Value`; g++
also finds it.

## Implicit instantiation

<!-- tests TempInstMembersOnDemand TempInstMemberUsedRefused TempInstCompleteRequiredRefused
TempInstUncalledMemberNotChecked TempInstCalledOnlyFromUncalledMember
TempInstUnevaluatedCallNotInstantiated TempInstCalledInstanceChecked TempRecursiveSpecialisation
TempInstStaticInClass* TempInstStaticConstexprFloat* TempInstStaticOutside*
TempInstVariableTemplateUsedRefused TempStaticArrayBound TempStaticArrayBoundKnown
TempStaticArrayBoundSpecialised TempStaticArrayBoundLater TempStaticArrayBoundUndefinedRefused
TempStaticArrayBoundElementRefused -->

A class template's instance is made when it must be complete, as when an object or a member of it is
used.  A pointer to it needs only the name, and doesn't make it ([temp.inst] p1): `Bad<int>* p` is
taken where `Bad<int>` would be refused, and `Bad<int> b;` is refused
(`#!case TempInstMembersOnDemand`, `#!case TempInstCompleteRequiredRefused`).

Making the class declares its members, but defines none of its member functions, static data
members' initialisers or default arguments: each is made when it is used ([temp.inst] p1-p3, p11).
So an error in a member function nothing calls, in a static member's initialiser nothing reads, or
in a default argument no call uses is no error (`#!case TempInstMembersOnDemand`,
`#!case TempInstUncalledMemberNotChecked`).  An error in a function that is called is one
(`#!case TempInstMemberUsedRefused`).

An instance's static data member given its value in the class is the same: its initialiser is made,
and checked with the instance's arguments, only where the member is used for its value
([temp.inst] p2).  This holds for a `const` integer member and a `constexpr` floating one alike:

- Unused, an initialiser naming `T::x`, with `T` as `int`, is no error
  (`#!case TempInstStaticInClassUnusedValid`, `#!case TempInstStaticConstexprFloatUnusedValid`).
- Used, it is an error (`#!case TempInstStaticInClassUsedRefused`,
  `#!case TempInstStaticConstexprFloatUsedRefused`).
- Used, an initialiser that is no constant, calling a function that isn't `constexpr`, is an error
  too (`#!case TempInstStaticInClassNotConstantRefused`,
  `#!case TempInstStaticConstexprFloatNotConstantRefused`).
- A valid one is the member's value (`#!case TempInstStaticInClassUsedValid`,
  `#!case TempInstStaticConstexprFloatUsedValid`).

One defined outside the class, `template<class T> int X<T>::s = T::none;`, has its definition made
where the member is used ([temp.inst] p2), in a build and in the IDE's check alike:

- Used, what is wrong in it is an error: a name the argument doesn't have
  (`#!case TempInstStaticOutsideUsedRefused`), one nothing declares, used in a member function that
  is called (`#!case TempInstStaticOutsideNotDependentRefused`), a value of another type
  (`#!case TempInstStaticOutsideTypeRefused`), or a class with no default constructor
  (`#!case TempInstStaticOutsideConstructorRefused`).  Another member's definition that is made uses
  what it names (`#!case TempInstStaticOutsideThroughAnotherRefused`).
- Not used, it isn't made: named only in `sizeof` or in a member function nothing calls
  (`#!case TempInstStaticOutsideUnusedValid`).
- A nested class's member is made the same way (`#!case TempInstStaticOutsideNested`), and so is a
  variable template's instance (`#!case TempInstVariableTemplateUsedRefused`).

A static member that is an array may be declared without its bound, `static const T a[];`, which its
definition gives, `template<class T> const T X<T>::a[] = { 1, 2 };` ([dcl.array] p3,
`#!case TempStaticArrayBound`):

- The member may be used before the definition is seen (`#!case TempStaticArrayBoundLater`), but its
  type is incomplete until then, so `sizeof(X<int>::a)` is refused
  (`#!case TempStaticArrayBoundUndefinedRefused`).
- After it the bound is known: to `sizeof`, a range `for` and a parameter `const T (&)[N]`
  (`#!case TempStaticArrayBoundKnown`, [`CCPPInstantiator::CompleteStaticArray`]).
- An explicit specialisation gives its own (`#!case TempStaticArrayBoundSpecialised`).
- What is wrong in the definition is an error as any other's
  (`#!case TempStaticArrayBoundElementRefused`).

A function template's instance is made when a call that is evaluated needs its definition
([temp.inst] p3).  One called only from a member function that isn't made isn't made either
(`#!case TempInstCalledOnlyFromUncalledMember`), and a call in `sizeof` makes nothing
(`#!case TempInstUnevaluatedCallNotInstantiated`); instances called from a used member function and
from `main` are made and checked (`#!case TempInstCalledInstanceChecked`).  An instance may make
others, as `Fact<N>` uses `Fact<N - 1>`, ended by an explicit specialisation `Fact<0>`
(`#!case TempRecursiveSpecialisation`).  A virtual member function of an instance whose objects are
made is made with the class's vtable.

### Types each instance owns

<!-- tests TempMemberEnumEachInstance TempMemberEnumThroughInstance TempMemberEnumMemberClass
TempMemberEnumOverloads TempMemberEnumOtherInstanceOverload TempMemberEnumOtherInstanceRefused
TempMemberEnumInFunctions TempMemberEnumDecltype TempMemberEnumTemplateArgument
TempLocalEnumEachInstance TempLocalEnumTemplateArgument TempLocalClassEachInstance
TempLocalClassMemberFunctions TempLocalClassNestedTypes TempLocalClassTemplateArgument
TempLocalClassReturned TempLocalClassOtherInstanceRefused -->

A member enumeration of a class template, and one of its member classes, is a type of each
instance's own, with the underlying type the instance's arguments give it: `enum class E : T` is 1
byte in `S<char>` and `sizeof(long)` in `S<long>` ([temp.inst] p1, [dcl.enum] p5,
`#!case TempMemberEnumEachInstance`, `#!case TempMemberEnumMemberClass`).  It and its enumerators
are named through the instance, `S<long>::E::A`, `S<char>::B`, without any other part of the
instance being made (`#!case TempMemberEnumThroughInstance`), and through `decltype` of an object of
it (`#!case TempMemberEnumDecltype`).  Its values may depend on the arguments, and the instance's
static functions return it (`#!case TempMemberEnumInFunctions`).

Two instances' member enumerations are two types: functions taking each overload one another
(`#!case TempMemberEnumOverloads`); one taking `S<char>::K` isn't called with an `S<long>::K`, which
goes to a template instead (`#!case TempMemberEnumOtherInstanceOverload`); converting one to the
other is refused (`#!case TempMemberEnumOtherInstanceRefused`); and each is a template argument of
its own, with an instance of its own (`#!case TempMemberEnumTemplateArgument`).

A class or enumeration local to a function template, or to a class template's member function, is
likewise each instance's own ([class.local] p1): `struct L { T t; }` is 1 byte in `Size<char>`
(`#!case TempLocalClassEachInstance`, `#!case TempLocalEnumEachInstance`).  So:

- Its member functions, static, virtual or naming `T`, are the instance's, and use the instance's
  static locals (`#!case TempLocalClassMemberFunctions`).
- Classes and enumerations nested in it are the instance's (`#!case TempLocalClassNestedTypes`).
- Two instances' local types are two template arguments (`#!case TempLocalClassTemplateArgument`,
  `#!case TempLocalEnumTemplateArgument`).
- A function template declared `auto` returns its instance's own local class
  ([dcl.spec.auto] p2, `#!case TempLocalClassReturned`).
- Initialising one instance's local class from another's is refused
  (`#!case TempLocalClassOtherInstanceRefused`).

## Explicit instantiation

<!-- tests TempExplicitInstantiation TempExplicitInstantiationAllMembersRefused
TempExplicitInstantiationTwiceRefused ExternTemplate TestCPP65GeneratorExternTemplates
TestCPP65GeneratorExternTemplateProject TestCPP816ExternTemplateProject
TempExplicitInstantiationUndefinedRefused TestCPPTemplatesExternTemplateUnlinked
TempExplicitInstantiationVariables TempExplicitInstantiationVariableTwiceRefused
TempExplicitInstantiationStaticNotMemberRefused TestCPPTemplatesExplicitVariableTypeRefused
TempExplicitInstantiationMembers TempExplicitInstantiationMembersOutside
TempExplicitInstantiationMembersSpecial TempExplicitInstantiationMembersNested
TempExplicitInstantiationMembersInstance TempExplicitInstantiationMembersOverloads
TempExplicitInstantiationMembersPrivate TempExplicitInstantiationMembersVariable
TempExplicitInstantiationMembersNoneRefused TempExplicitInstantiationMembersTypeRefused
TempExplicitInstantiationMembersResultRefused TempExplicitInstantiationMembersConstRefused
TempExplicitInstantiationMembersPlainRefused TempExplicitInstantiationMembersTwiceRefused -->

`template` followed by a declaration of an instance makes it ([temp.explicit] p1, p2).  It may be:

- a class template's, `template struct A<int>;`;
- a function template's, its arguments given or deduced, `template int H<char>(char);`,
  `template int H(long);`;
- a class template's member function, `template int B<int>::K();`
  (`#!case TempExplicitInstantiation`);
- a member template's, `template int A::f<int>(int);` or `template int A::f(char);`
  (`#!case TempExplicitInstantiationMembers`);
- a variable template's, `template int gtValue<int>;`;
- a class template's static data member, `template int S<int>::siValue;`
  (`#!case TempExplicitInstantiationVariables`).

A variable's explicit instantiation defines it in the unit whether it is used or not, in a COMDAT
section as an implicit instance is.  The declaration must give the variable's type ([temp.explicit]
p3): `template long gtValue<int>;` is refused, which g++ takes
(`#!case TestCPPTemplatesExplicitVariableTypeRefused`).  An explicit instantiation of a static data
member the class template doesn't have is refused too
(`#!case TempExplicitInstantiationStaticNotMemberRefused`).

A member template's class may be a class template's instance,
`template int S<char>::f<short>(short);` (`#!case TempExplicitInstantiationMembersInstance`), a
class in a namespace or in another class (`#!case TempExplicitInstantiationMembersNested`), and the
template may be private (`#!case TempExplicitInstantiationMembersPrivate`).  It may be defined
outside its class (`#!case TempExplicitInstantiationMembersOutside`), and be a constructor's, an
operator function's or a conversion function's (`#!case TempExplicitInstantiationMembersSpecial`).
Of two that have an instance of the type the more specialised is taken
(`#!case TempExplicitInstantiationMembersOverloads`).  A static data member template's instance is
made in the same way as a variable template's (`#!case TempExplicitInstantiationMembersVariable`).

The declaration's type must be the instance's.  So these are refused: a name the class has no
template of (`#!case TempExplicitInstantiationMembersNoneRefused`), other parameters
(`#!case TempExplicitInstantiationMembersTypeRefused`), another result
(`#!case TempExplicitInstantiationMembersResultRefused`), no `const` where the template has it
(`#!case TempExplicitInstantiationMembersConstRefused`), and a member function that is no template's
(`#!case TempExplicitInstantiationMembersPlainRefused`).

A class's explicit instantiation makes every member that is defined, called or not ([temp.explicit]
p8).  So an error in a member nothing calls is then an error
(`#!case TempExplicitInstantiationAllMembersRefused`), and every function of the instance is written
in the unit's assembly (`#!case TestCPP65GeneratorExternTemplates`).

A specialisation is explicitly instantiated once: two of `H<int>` in a unit are refused ([temp.spec]
p5, `#!case TempExplicitInstantiationTwiceRefused`), and so are two of a variable's
(`#!case TempExplicitInstantiationVariableTwiceRefused`) and a member template's
(`#!case TempExplicitInstantiationMembersTwiceRefused`).  An explicit instantiation of an instance
already made, or of an explicit specialisation declared before it, is taken ([temp.explicit] p5).
The template must be defined: an explicit instantiation of a class template that is only declared is
refused ([temp.explicit] p4, `#!case TempExplicitInstantiationUndefinedRefused`).

`extern template` declares an explicit instantiation without making it: another unit's explicit
instantiation makes the instance's functions, and this unit calls them ([temp.explicit] p2, p10).
The unit then writes none of the instance's functions but those that are `inline`, `constexpr` or
defined in the class.  A vtable that an extern class's constructor writes names its virtual
functions, which are the other unit's.  An explicit instantiation after the `extern template` in the
same unit makes them after all ([temp.explicit] p11, `#!case ExternTemplate`,
`#!case TestCPP65GeneratorExternTemplates`).

With `extern template struct SBox<int>;` and `extern template int Twice<int>(int);`, a unit that
uses them leaves `_SBox__T_i__Get`, `_SBox__T_i__Kind` and `_Twice__T_i__Fi` to be found when it is
linked.  It writes `Thrice<int>` (inline) and `Square<int>` (constexpr) itself.

A unit that declares an `extern template`, linked with no unit that makes the instance, fails to
link: the instance's functions are missing, `_SBox__T_i__Get` and `_Twice__T_i__Fi` on both
processors ([temp.explicit] p11 requires no diagnostic,
`#!case TestCPPTemplatesExternTemplateUnlinked`).

An `extern template` of a variable is taken, but a unit that uses the variable still defines it.  It
defines it in a COMDAT section, which the link makes one with the explicit instantiation's
(`#!case TempExplicitInstantiationVariables`).

The functions of an explicitly instantiated class are written in the order they are defined, as a
class's that isn't a template are, also when one was called before its definition was seen
(`#!case TestCPP65GeneratorExternTemplates`).

`#!case TestCPP65GeneratorExternTemplateProject` (and `#!case TestCPP816ExternTemplateProject` on
the W65C816) is a project of two units sharing a header that declares `extern template` for class
templates with policy classes (`CCounter<SNarrow>`, `CTally<int, SNarrow>`) and two function
templates: one unit uses them, the other explicitly instantiates them.  It links with no missing
names, returns 3377 on both processors, and the link map shows no copy of an instance's function
dropped: the using unit wrote none.  How units that each write an instance share one copy, when
there is no `extern template`, is on [Assembly Output](output.md#what-units-share).

## Explicit specialisation

<!-- tests TempExplicitSpecialisations TempExplicitSpecialisationNoPrimaryMemberRefused
TempExplicitSpecialisationAfterUseRefused TempExplicitSpecialisationOtherNamespaceRefused
TempExplicitSpecialisationDefaultArgumentRefused TempMemberSpecialisationDefaultArgumentRefused
TempStaticMemberExplicitSpecialisation FunctionSpecialisation MemberSpecialisation
TemplateSpecialisedInNamespace TestCPP65IRSpecialisationMembers
TempHeadMissingFunctionRefused TempHeadMissingStaticRefused TempHeadMissingClassRefused
TempHeadMissingNestedMemberRefused TempHeadMissingConstructorRefused
TempHeadMissingConversionRefused TempHeadMissingTypedefRefused
TempHeadMissingMemberTemplateRefused TempHeadMissingMemberClassTemplateRefused
TempHeadMissingFunctionTemplateRefused TempHeadMissingVariableTemplateRefused
TempHeadMissingClassTemplateRefused TempHeadOfSpecialisedClassRefused TempHeadTooManyRefused
TempHeadOfMemberTemplateMissingRefused TempHeadsOfSpecialisedClassMembers
TempHeadAfterParametersRefused
TempSpecialisesMostSpecialised TempSpecialisesConstReference TempSpecialisesInNamespace
TempSpecialisesByReturn TempSpecialisesOperator TempSpecialisesMember
TempSpecialisesDefaultArguments TempSpecialisesNoneRefused TempSpecialisesNoneReturnRefused
TempSpecialisesNoneArgumentsRefused TempSpecialisesNoMemberRefused
TempSpecialisationDeclared TempSpecialisationDeclaredWritten TempSpecialisationDeclaredMember
TempSpecialisationDeclaredMemberTemplate TempSpecialisationDeclaredInstanceTemplate
TempSpecialisationDeclaredTwice TempSpecialisationDeclaredOperator
TempSpecialisationDeclaredNamespace TempSpecialisationDeclaredAddress
TempSpecialisationDeclaredDefault TempSpecialisationDeclaredConstexpr
TempSpecialisationDeclaredSpecial TempSpecialisationDeclaredOverloads
TempSpecialisationDeclaredUnused TempSpecialisationDeclaredAfterUseRefused
TempSpecialisationDeclaredTwiceDefinedRefused TempSpecialisationDeclaredNoneRefused
TempSpecialisationDeclaredStatic TempSpecialisationDeclaredStaticUnused
TempSpecialisationDeclaredStaticTwiceRefused TempSpecialisedInClassClassRefused
TempSpecialisedInClassFunctionRefused TempSpecialisedInClassDeclaredRefused
TempSpecialisedInClassVariableRefused TempSpecialisedInClassTemplateRefused
TempSpecialisedInClassFriendRefused TempInstantiatedInClassRefused TempPartialSpecialisedInClass
TempSpecialisedOutsideClass
TestCPP65GeneratorSpecialisationProject TestCPP816SpecialisationProject -->

`template<>` followed by a declaration gives one instance a definition of its own ([temp.expl.spec]
p1): of a class template, `template<> struct A<int> { ... };`; of a function template, its arguments
given or deduced, `template<> int H<char>(char)`, `template<> int H(long)`; of a class template's
member function, `template<> int B<int>::K()`; of a member template of an instance,
`template<> template<> int B<int>::M<char>(char)`; of a static data member,
`template<> int S<int>::k = 5;`; and of a variable template ([temp.expl.spec] p13-p15,
`#!case TempExplicitSpecialisations`, `#!case FunctionSpecialisation`,
`#!case MemberSpecialisation`, `#!case TempStaticMemberExplicitSpecialisation`).  Other instances
keep the template's definition.

An explicit specialisation of a class template is a class of its own: it has only the members it
declares, and a primary template's member called on it is refused ([temp.expl.spec] p5,
`#!case TempExplicitSpecialisationNoPrimaryMemberRefused`).  Its typedefs and enumerators are its
own, also when named through a typedef of the instance, `C::e` with `typedef A<0> C;`
(`#!case TestCPP65IRSpecialisationMembers`).

An explicit specialisation isn't written among a class's members ([temp.expl.spec] p2): one there is
refused ([`CCPPParser::CheckSpecialisesInNamespace`]), of a class template
(`#!case TempSpecialisedInClassClassRefused`), a function template
(`#!case TempSpecialisedInClassFunctionRefused`, `#!case TempSpecialisedInClassDeclaredRefused`) and
a variable template (`#!case TempSpecialisedInClassVariableRefused`), in a class template that
nothing uses (`#!case TempSpecialisedInClassTemplateRefused`) and of a friend
(`#!case TempSpecialisedInClassFriendRefused`).  Later standards take it.  An explicit instantiation
there is refused as well ([temp.explicit] p3, `#!case TempInstantiatedInClassRefused`).  A member
template's is written after the class (`#!case TempSpecialisedOutsideClass`), and a partial
specialisation may be in it (`#!case TempPartialSpecialisedInClass`).

An explicit specialisation is declared in a namespace that encloses the template: in the template's
own namespace (`#!case TemplateSpecialisedInNamespace`), and not in another
(`#!case TempExplicitSpecialisationOtherNamespaceRefused`, [temp.expl.spec] p2).  It is declared
before any use that would make the instance from the template: one after a call that used the
template's instance is refused ([temp.expl.spec] p6,
`#!case TempExplicitSpecialisationAfterUseRefused`).  An explicit specialisation of a function
template, or of a class template's member function, has no default arguments ([temp.expl.spec] p19,
`#!case TempExplicitSpecialisationDefaultArgumentRefused`,
`#!case TempMemberSpecialisationDefaultArgumentRefused`).  A call to one takes the default arguments
of its template (`#!case TempSpecialisesDefaultArguments`).

Where function templates are overloaded, an explicit specialisation is of the one that has an
instance of its type, with the arguments written and those deduced from its parameters
([temp.deduct.decl] p1, [`CCPPOverloads::DeclaredTemplate`]).  Where several have one, it is of the
most specialised: with `f(T)` and `f(T*)`, `template<> int f(char*)` is of `f(T*)` and
`template<> int f<char*>(char*)` of `f(T)` (`#!case TempSpecialisesMostSpecialised`).  With `f(T&)`
and `f(const T&)`, `const` tells which (`#!case TempSpecialisesConstReference`).  An argument may be
deduced from the type returned alone, `template<> int g()` of `template<class T> T g()`, and a
conversion function's from the type it converts to (`#!case TempSpecialisesByReturn`).  The template
may be in a namespace (`#!case TempSpecialisesInNamespace`), an operator
(`#!case TempSpecialisesOperator`), or a member of a class or of an instance, a constructor among
them (`#!case TempSpecialisesMember`).  An explicit instantiation finds its template in the same
way.

A specialisation that is of none is refused, "The explicit specialisation is of no function template
declared before it" ([temp.deduct.decl] p2): with other parameters
(`#!case TempSpecialisesNoneRefused`), returning another type
(`#!case TempSpecialisesNoneReturnRefused`), not what its written arguments make it
(`#!case TempSpecialisesNoneArgumentsRefused`), or a member
(`#!case TempSpecialisesNoMemberRefused`).

A declaration outside a class begins with one `template<...>` for each part of its name that has
template arguments, outermost first, and with its own if it is a template ([temp.expl.spec] p5, p16,
[temp.mem] p1): the parameters where the part names them, and `template<>` where it is an instance.
None is written for an explicit specialisation, or for what it is a member of
(`#!case TempHeadsOfSpecialisedClassMembers`).  These are refused ([`CCPPTemplateHeads::Check`]):

| Refused | Case |
| --- | --- |
| No `template<>` for a member of an instance: `int A<int>::F() { ... }`, a static member, a nested class | `#!case TempHeadMissingFunctionRefused`, `#!case TempHeadMissingStaticRefused`, `#!case TempHeadMissingClassRefused` |
| A nested class's member, a constructor, a conversion function | `#!case TempHeadMissingNestedMemberRefused`, `#!case TempHeadMissingConstructorRefused`, `#!case TempHeadMissingConversionRefused` |
| One named through a typedef of the instance | `#!case TempHeadMissingTypedefRefused` |
| A member template of an instance with only its own parameters, or one `template<>` for two instances | `#!case TempHeadMissingMemberTemplateRefused`, `#!case TempHeadMissingMemberClassTemplateRefused` |
| No `template<>` for `F<int>`, `V<int>` or `struct A<int>` | `#!case TempHeadMissingFunctionTemplateRefused`, `#!case TempHeadMissingVariableTemplateRefused`, `#!case TempHeadMissingClassTemplateRefused` |
| A member template with only its class template's parameters | `#!case TempHeadOfMemberTemplateMissingRefused` |
| `template<>` for a member of an explicit specialisation, or more of them than there are instances | `#!case TempHeadOfSpecialisedClassRefused`, `#!case TempHeadTooManyRefused` |
| `template<>` after a class template's parameters, `template<class T> template<> struct A<T>::P<char>` | `#!case TempHeadAfterParametersRefused` |

An explicit specialisation of a function template has the instance's own label, so another unit
calling the instance calls it ([Names](names.md#templates)).

A function's explicit specialisation may be declared first and defined later,
`template<> int f(int);` ([temp.expl.spec] p6, `#!case TempSpecialisationDeclared`).  A call after
the declaration calls the specialisation, never the template's instance:

- The function may be a template's, its arguments written
  (`#!case TempSpecialisationDeclaredWritten`) or deduced among overloads
  (`#!case TempSpecialisationDeclaredOverloads`), an operator's
  (`#!case TempSpecialisationDeclaredOperator`) or a namespace's
  (`#!case TempSpecialisationDeclaredNamespace`).
- It may be a class template's member function (`#!case TempSpecialisationDeclaredMember`), a
  constructor, a destructor or a static one (`#!case TempSpecialisationDeclaredSpecial`), or a
  member template's, of a class (`#!case TempSpecialisationDeclaredMemberTemplate`) or of an
  instance (`#!case TempSpecialisationDeclaredInstanceTemplate`).
- It may be declared more than once, and before the template is defined
  (`#!case TempSpecialisationDeclaredTwice`); be `inline`
  (`#!case TempSpecialisationDeclaredAddress`) or `constexpr`
  (`#!case TempSpecialisationDeclaredConstexpr`); and take the template's default arguments
  (`#!case TempSpecialisationDeclaredDefault`).
- One that nothing calls need not be defined (`#!case TempSpecialisationDeclaredUnused`).
- A class template's static member is declared so without an initialiser,
  `template<> int H<long>::s;`, and defined with one, `= 5;`
  (`#!case TempSpecialisationDeclaredStatic`, [temp.expl.spec] p13).  One nothing names need not be
  defined (`#!case TempSpecialisationDeclaredStaticUnused`), and two definitions are refused
  (`#!case TempSpecialisationDeclaredStaticTwiceRefused`).

The declaration is refused as a definition is: after a use that made the template's instance
(`#!case TempSpecialisationDeclaredAfterUseRefused`), or of no template
(`#!case TempSpecialisationDeclaredNoneRefused`).  Two definitions are refused
(`#!case TempSpecialisationDeclaredTwiceDefinedRefused`).

So a header may declare a specialisation that one source file defines.  A unit that only declares it
calls it by its label and writes nothing.  The unit that defines it writes it whether anything there
calls it or not, unless it is `inline` or `constexpr`
([`CCPPInstantiator::DefineDeclaredSpecialisation`]).
`#!case TestCPP65GeneratorSpecialisationProject` and `#!case TestCPP816SpecialisationProject` link
such a header's two units.  One that is called and that no unit defines is a missing name when the
program is linked.

## One definition

<!-- tests TempDefinedOnce
TempDefinedTwiceExplicitClassRefused TempDefinedTwicePartialClassRefused
TempDefinedTwiceExplicitVariableRefused TempDefinedTwicePartialVariableRefused
TempDefinedTwiceVariableRefused TempDefinedTwiceExplicitFunctionRefused
TempSpecialisedTwiceOtherTypeRefused
TempDefinedTwiceMemberRefused TempDefinedTwiceMemberInClassRefused TempDefinedTwiceStaticRefused
TempDefinedTwicePartialMemberRefused TempDefinedTwiceInstanceMemberRefused
TempDefinedTwiceMemberTemplateRefused TempDefinedTwiceMemberTemplateInClassRefused
TempDefinedTwiceInstanceMemberTemplateRefused
TempDefinedTwiceInstanceMemberTemplateSpecialisedRefused TempDefinedTwiceMemberVariableRefused
TempDefinedTwiceNestedMemberRefused TempDefinedTwiceMemberClassMemberRefused
TempDefinedTwiceMemberClassPartialRefused TempDefinedTwiceMemberPartialInClassRefused -->

A specialisation, a member of a class template and a member template are each defined once
([basic.def.odr] p1, [temp.spec] p5).  A second definition is refused: "The class is defined
twice", or the function or the variable.  It is one whatever it calls its template parameters and
its arguments: `B<U*>` and `B<V*>` are one partial specialisation, and `B<char>` is `B<C>` where
`C` is a typedef of `char`.

| Defined twice | Refused |
|---|---|
| A class template's explicit specialisation | `#!case TempDefinedTwiceExplicitClassRefused` |
| Its partial specialisation | `#!case TempDefinedTwicePartialClassRefused` |
| A variable template, its explicit and its partial specialisation | `#!case TempDefinedTwiceVariableRefused` `#!case TempDefinedTwiceExplicitVariableRefused` `#!case TempDefinedTwicePartialVariableRefused` |
| A function template's explicit specialisation, with its arguments written or deduced, or its parameters' types written another way | `#!case TempDefinedTwiceExplicitFunctionRefused` `#!case TempSpecialisedTwiceOtherTypeRefused` |
| A class template's member function, outside the class or in it and outside | `#!case TempDefinedTwiceMemberRefused` `#!case TempDefinedTwiceMemberInClassRefused` |
| Its static data member | `#!case TempDefinedTwiceStaticRefused` |
| A partial specialisation's member, and one instance's | `#!case TempDefinedTwicePartialMemberRefused` `#!case TempDefinedTwiceInstanceMemberRefused` |
| A member function template, outside the class or in it and outside | `#!case TempDefinedTwiceMemberTemplateRefused` `#!case TempDefinedTwiceMemberTemplateInClassRefused` |
| One instance's member function template, and its explicit specialisation | `#!case TempDefinedTwiceInstanceMemberTemplateRefused` `#!case TempDefinedTwiceInstanceMemberTemplateSpecialisedRefused` |
| A member variable template | `#!case TempDefinedTwiceMemberVariableRefused` |
| A member class's member, and a member class template's | `#!case TempDefinedTwiceNestedMemberRefused` `#!case TempDefinedTwiceMemberClassMemberRefused` |
| A member class template's partial specialisation, outside the class or in it | `#!case TempDefinedTwiceMemberClassPartialRefused` `#!case TempDefinedTwiceMemberPartialInClassRefused` |

A declaration before the definition, another overload, and a specialisation for other arguments are
no second definition: `B<const T>` isn't `B<volatile T>`, and `B<const T*>` isn't `B<T* const>`
(`#!case TempDefinedOnce`).  Which it is, [`CCPPTemplateDefinitions`] finds by a key it writes for
each definition: the name, a function's parameters and a member template's own `template<...>` and
the type it returns, with each template parameter named by its place.

g++ 13 takes a second definition of one instance's member function template and uses the last;
clang 18 refuses it, as the compiler does.

## Limits

<!-- tests TestCPPOptionsInstantiationDepth -->

The depth to which instances may make others is left to the implementation ([temp.inst] p17), as is
what an instantiation that never ends does.  The compiler allows 1024: an instance needed by code
that isn't a template's is 1 deep, and one needed by an instance's definition or body one deeper
than it.  A member function of a class template's instance, and a class inside one, is as deep as
the instance.  The compile option [`CCPPCompileOptions::muiInstantiationDepth`] sets another limit,
which no build option or project setting sets yet.  Past it the instance isn't made, and the error
names the instances that needed it, the nearest eight and the first:

```text
Template instances need one another more than 10 deep (the instantiation depth option): an
instance of D, needed by D<9>, needed by D<8>, needed by D<7>, needed by D<6>, needed by D<5>,
needed by D<4>, needed by D<3>, needed by D<2>, ..., needed by D<0>
```

So an instantiation that never ends stops: a class template deriving from its next instance,
`template<int N> struct D : D<N + 1> { };`, a function template calling its next instance,
`F<N + 1>()`, and a member function calling its next instance's
(`#!case TestCPPOptionsInstantiationDepth`).  Recursion that ends is limited by time and memory as
well: 500 levels of a function or a base take a fraction of a second.

A recursion through a class's constant member, `enum { V = 1 + D<N - 1>::V };` or
`static const int V = ...`, is slow: its time and memory grow about fourfold for each level.
Building a program of eight levels takes about 2.4 seconds and 240 MB, and of nine about 9 seconds
and 900 MB (Release, 2026-12-26); five, as `#!case TempRecursiveSpecialisation` has, take under 0.1
seconds.
