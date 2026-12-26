# Templates

C++14's clause 14: templates and their parameters; the names of their specialisations; the
arguments each kind of parameter takes; when two specialisations are the same type; class,
member, variadic, alias and variable templates; friends; partial specialisations; function
templates and how they are ordered; how names in a template are looked up; implicit and explicit
instantiation; explicit specialisation; and how a function template's arguments are deduced.  Each
rule is given in this page's own words with its N4140 section; then what N4140 leaves to the
implementation and the compiler's answer; where the compiler differs from C++14; and what it
doesn't support.

How overload resolution ranks a template's instance against other functions is on
[Overloading](overloading.md); `typedef` and alias declarations on
[Declarations](declarations.md#typedef-and-alias-declarations); local classes on
[Classes](classes.md#local-classes).  The labels a template's instances get are on
[Names](names.md#templates), and how the units of a program share an instance on
[Assembly Output](output.md#what-units-share).

Every case on this page returns the same value on both processors.  Where a case measures a type
(`sizeof(long)`, `sizeof(int)`), the type's size is the processor's: `int` is 2 bytes on the
W65C816 and 4 on the 65C64, `long` 4 on both ([Data Layout](data.md)).

## Template declarations

<!-- tests TempDeclarationInBlockRefused TempLinkageCRefused TempNameUniqueRefused
TempDeclaresOneClassRefused TempDeclaresOneSpecialisationRefused TempDeclaresOneMemberRefused
TempDeclaresOneFunctionRefused TempDeclaresOneStaticRefused TempDeclaresOneInstantiationRefused
TempHeadTooManyParametersRefused
TestCppParserTemplates TestCPPTemplatesExportRefused -->

A template declaration is `template<` a list of template parameters `>` followed by a
declaration: of a class, a function, a variable, an alias, or a member of a class template
([temp] p1).  The declaration declares a class template, a function template, a variable
template or an alias template, or a member of one; its last name is a plain identifier, or for a
specialisation a template's name with arguments.  `template<>` with no parameters starts an
explicit specialisation ([Explicit specialisation](#explicit-specialisation)), and `template`
with no list an explicit instantiation ([Explicit instantiation](#explicit-instantiation))
`#!case TestCppParserTemplates`.

What follows `template` declares one thing ([temp] p3).  A class's definition declares no variable
as well, `template<class T> struct A { ... } x;`, whether it is a template's
`#!case TempDeclaresOneClassRefused`, an explicit specialisation's
`#!case TempDeclaresOneSpecialisationRefused` or a member template's
`#!case TempDeclaresOneMemberRefused`; and a function template
`#!case TempDeclaresOneFunctionRefused`, an explicit specialisation
`#!case TempDeclaresOneStaticRefused` and an explicit instantiation
`#!case TempDeclaresOneInstantiationRefused` have one declarator.  A template has one list of
parameters `#!case TempHeadTooManyParametersRefused`, with its class template's before it if it is
a member defined outside.

A template is declared at namespace scope or in a class only: one in a block is refused
([temp] p2, `#!case TempDeclarationInBlockRefused`).  A template's name has linkage, and a
template never has C linkage: a template in an `extern "C"` block is refused ([temp] p4,
`#!case TempLinkageCRefused`).  A class template's name is the only thing of its name in its
scope: a variable or another class of the same name beside it is refused ([temp] p5,
`#!case TempNameUniqueRefused`).  Function templates of one name overload one another and
functions that aren't templates ([Function templates](#function-templates)).

`export` before a template is no longer C++ (C++11 removed it); the word is reserved and the
compiler refuses it `#!case TestCPPTemplatesExportRefused`.  g++ only warns, and ignores it.

## Template parameters

<!-- tests TempNonTypeParameterKinds TempNonTypeFloatRefused TempNonTypeClassRefused
TempNonTypeNotLvalueRefused TempNonTypeAddressRefused -->

A template parameter is one of three kinds ([temp.param] p1): a type parameter (`class T` or
`typename T`), a non-type parameter declared as a variable is (`int N`, `int* P`), or a template
template parameter (`template<class> class TT`).  Each may be a pack, with `...` before its name
([Variadic templates](#variadic-templates)).  `class` and `typename` mean the same in a type
parameter ([temp.param] p2).

A non-type parameter has one of these types ([temp.param] p4), each shown by
`#!case TempNonTypeParameterKinds`:

| Type | Example |
|---|---|
| An integer or an enumeration | `template<int I>`, `template<E V>` |
| A pointer to an object or a function | `template<int* P>`, `template<int (*F)()>` |
| An lvalue reference to an object or a function | `template<int& R>` |
| A pointer to a member | `template<int S::*M>` |
| `std::nullptr_t` | `template<decltype(nullptr) N>` |

A non-type parameter of a floating point type, a class type or `void` is refused
([temp.param] p7, `#!case TempNonTypeFloatRefused`, `#!case TempNonTypeClassRefused`).  A
top-level `const` on a non-type parameter is ignored: `template<const int I>` is `int I`
([temp.param] p5, `#!case TempDefaultArguments`).  A parameter of an array type is a pointer, and
one of a function type a pointer to the function ([temp.param] p8).

A non-type parameter that isn't a reference is a prvalue: assigning to it is refused
`#!case TempNonTypeNotLvalueRefused`, and so is taking its address
`#!case TempNonTypeAddressRefused` ([temp.param] p6).  A reference parameter is an lvalue of the
object it is bound to, and assigning through it changes that object
`#!case PointerTemplateArgument`.

A template parameter's name can't be declared again in its template: a member named as one of
the template's parameters is refused ([temp.local] p6).

### Template template parameters

<!-- tests TemplateTemplateParameter TestCppParserTemplateTemplateParameter -->

A template template parameter is a template's own parameter list with `class` and a name after
it: `template<template<class> class C, class T> struct Use { C<T> c; };`.  Within the template
the parameter is a class template, given arguments as one is `#!case TemplateTemplateParameter`.
Its own parameters may be named, and it may have a default
`#!case TestCppParserTemplateTemplateParameter`.  What it takes is under
[Template template arguments](#template-template-arguments).

### Default template arguments

<!-- tests TempDefaultArguments TempDefaultBeforeNonDefaultClassRefused TempDefaultRedefinedRefused
TempDefaultForPackRefused TemplateDefaultArgument FunctionTemplateDefaults DefaultTemplateTemplate
TempDefaultOfDeclaration TempDefaultOfFunctionDeclaration TempDefaultOfMemberTemplate
TempDefaultOfFunctionRedefinedRefused TempDefaultOfMemberClassOutsideRefused
TempDefaultOfMemberTemplateOutsideRefused TempDefaultOfMemberOutsideRefused -->

Any kind of parameter but a pack may have a default after `=` ([temp.param] p9): a type, a
constant, or a template for a template template parameter `#!case TempDefaultArguments`.  A
default may name the parameters before it: `template<class T, class U = T*>` and
`template<int I, int J = I + 1>`; `template<class T, class C = Less<T>>` names a class template's
instance `#!case DefaultTemplateTemplate`.  An argument left out takes its parameter's default:
`A<char>` of `template<class T, int N = 4> struct A` is `A<char, 4>`
`#!case TemplateDefaultArgument`, and `H<>` takes every default.  A function template's defaults
are used when the parameter is neither given nor deduced: `template<class T = int> T f()` is
called as `f()` `#!case FunctionTemplateDefaults`.

A default may be given by a later declaration than the first, the defaults of every declaration
being merged ([temp.param] p10): `template<class T, int N> struct L;` then
`template<class T, int N = 16> struct L { ... };` `#!case TempDefaultArguments`.  So is one
that only an earlier declaration gives, or one after the definition, whatever each calls the
parameters `#!case TempDefaultOfDeclaration`, and a function template's
`#!case TempDefaultOfFunctionDeclaration` ([`CCPPInstantiator::DeclaredTemplateDefaults`]).  A default is
given once only: giving one in two declarations is refused, even when the two are the same
([temp.param] p12, `#!case TempDefaultRedefinedRefused`,
`#!case TempDefaultOfFunctionRedefinedRefused`).  A pack has no default
([temp.param] p9, `#!case TempDefaultForPackRefused`).

In a class template or an alias template, every parameter after one with a default has a default
too, or is a pack ([temp.param] p11, `#!case TempDefaultBeforeNonDefaultClassRefused`).  A
function template's parameter with a default may come before one without, as the later ones are
deduced: `template<class T = int, class U> int G(U)` `#!case TempDefaultArguments`.

A member template's default may name its class template's parameters, `template<class U, class V = T>`,
and is given in the class: the member's definition outside it has it too
`#!case TempDefaultOfMemberTemplate`.  A default in the definition outside a class template is refused
([temp.param] p9): a member class template's `#!case TempDefaultOfMemberClassOutsideRefused`, a member
function template's `#!case TempDefaultOfMemberTemplateOutsideRefused`, and one for the class's own
parameters `#!case TempDefaultOfMemberOutsideRefused`.

### Parameter packs

<!-- tests TempPackNotLastClassRefused TempParameterAfterPack -->

A class template's or an alias template's parameter pack is its last parameter
([temp.param] p11): `template<class... T, class U> struct A` is refused
`#!case TempPackNotLastClassRefused`.  A partial specialisation's parameters aren't held to this:
`template<int... I, class... T> struct Tuple<Index<I...>, T...>` has two packs, each deduced
from its own argument `#!case TempPackBases`.

A function template's pack may be followed by other parameters only when they can be deduced from
the function's parameters or have defaults ([temp.param] p11).  The pack takes every explicit
argument from its place on, so with `template<class... T, class U> int F(U)` the call
`F<int, char>(1L)` has `int` and `char` for `T` and deduces `U` as `long`; given no explicit
argument, and not deduced, the pack is empty ([temp.arg.explicit] p3).  A parameter after it takes
what was deduced or else its default, and partial ordering compares such a template as any other:
`template<class... T, class U> int K(U*)` is more specialised than `template<class U> int K(U)`
`#!case TempParameterAfterPack`.  [`CCPPArgumentBinder::BindArguments`] binds them.

## Names of template specialisations

<!-- tests TempNamesClosingAngles TemplateRightAngles TestCppParserNestedTemplateArguments
TempNamesTemplateKeyword TempNamesTemplateKeywordMissingRefused DependentTemplateName
TestCppParserTemplateMemberAccess -->

A template's name followed by `<`, arguments and `>` names a specialisation of it
([temp.names] p1): a class, a function, a variable or, for an alias template, the type it names.
A name is taken as a template's, and the `<` after it as starting arguments, when lookup finds a
template ([temp.names] p3).

The first `>` that isn't nested in parentheses, brackets or another argument list ends the list.
`>>` ends two lists: `A<A<int>>` needs no space `#!case TemplateRightAngles`, and lists nested ten
deep, `A<A<A<...<int>>>>>>>>>>`, parse without the parser trying many readings
`#!case TestCppParserNestedTemplateArguments`.  In parentheses `>` and `>>` are the operators:
`B<(4 > 2)>` and `B<(8 >> 1)>` ([temp.names] p3, `#!case TempNamesClosingAngles`).

When the object before `.` or `->`, or the class before `::`, depends on a template's
parameters, a member template's name after it is written after the keyword `template`:
`t.template F<1>()`, `p->template F<2>()`, `T::template In<int>::G()` and
`typename C::template In<long>` ([temp.names] p4, `#!case TempNamesTemplateKeyword`,
`#!case DependentTemplateName`, `#!case TestCppParserTemplateMemberAccess`).  Without it the
member's name isn't taken as a template's, and the `<` after it is less than: `t.F<1>()` in a
template whose `t` is of type `T` is refused `#!case TempNamesTemplateKeywordMissingRefused`.
Where the object or class doesn't depend on a parameter, `template` isn't needed, and may still
be written ([temp.names] p5).

## Template arguments

<!-- tests TempArgumentTypeIdPreferred TempArgumentsTooManyRefused -->

Each parameter takes an argument of its kind: a type, a constant or address, or a template
([temp.arg] p1).  An argument that could be read as a type or as an expression is a type, whatever
the parameter: `F<int()>()` is the type "function returning `int`", so with
`template<class T> int F()` and `template<int I> int F()` it calls the first
([temp.arg] p2, `#!case TempArgumentTypeIdPreferred`).  More arguments than the template has
parameters is refused, "More template arguments than the template has parameters": `A<int, int>`
of `template<class T> struct A` ([temp.arg] p1, `#!case TempArgumentsTooManyRefused`).  A pack
takes any number of arguments, none included, and `<>` with nothing between is written when every
argument is a default or a pack's ([temp.arg] p4).

### Type arguments

<!-- tests TempArgumentLocalAndUnnamedTypes TempArgumentLocalEnumsOfTwoFunctions LocalTypeArgument
TempArgumentGlobalQualifiedType -->

A type parameter takes any type ([temp.arg.type] p1).  A local class, a local enumeration and a
type without a name are arguments as any other type is: `F(l)` with `l` of a class local to
`main`, and `G(A)` with `A` an enumerator of an unnamed enumeration
`#!case TempArgumentLocalAndUnnamedTypes` `#!case LocalTypeArgument`.  Two functions' local
enumerations of one name are two types, so two arguments and two instances
`#!case TempArgumentLocalEnumsOfTwoFunctions`.  A type named from the global namespace, `::B`, is
the type `B`, as an argument and elsewhere (`Same< ::B, B>`; [basic.lookup.qual] p4,
`#!case TempArgumentGlobalQualifiedType`).

### Non-type arguments

<!-- tests TempNonTypeArguments TempNonTypeStringLiteralRefused TempNonTypeNoLinkageRefused
TempNonTypeSubobjectRefused TempNonTypeNotConstantRefused TempNonTypeNarrowingRefused
TempPointerParameterTypedef
TempValueArgumentExtremes PointerTemplateArgument TempArgumentDependentType*
TempArgumentFunctionOtherTypeRefused -->

What a non-type parameter takes depends on its type ([temp.arg.nontype] p1)
`#!case TempNonTypeArguments` `#!case PointerTemplateArgument`:

| Parameter | Argument |
|---|---|
| An integer or enumeration | A constant expression converted to the parameter's type without narrowing: `A<Two() * 2 - 3>`, `A<E + sizeof(char)>` |
| A pointer to an object | `&g` of an object with linkage, or an array with linkage, its `&` left off (`B<ga>`), or a null pointer (`B<nullptr>`) |
| A pointer to a function | A function with linkage, with or without `&` (`C<F>`, `C<&F>`), or a null pointer |
| A reference | An object or function with linkage (`D<g>`) |
| A pointer to a member | `&S::m` |
| `std::nullptr_t` | `nullptr` |

The parameter's type may be another parameter's, `template<class T, T P>`: the argument is then what
the type given for `T` takes, `&g` for an `int (*)(int)` `#!case TempArgumentDependentTypeFunction`,
and an object, a reference or a member for a pointer or a reference to one
`#!case TempArgumentDependentTypeObject`.  A function of another type isn't converted
`#!case TempArgumentDependentTypeOtherRefused` `#!case TempArgumentFunctionOtherTypeRefused`.

These are refused: a string literal ([temp.arg.nontype] p2,
`#!case TempNonTypeStringLiteralRefused`); the address of an object without linkage, a static local
among them `#!case TempNonTypeNoLinkageRefused`; the address of a subobject, `&ga[1]`
`#!case TempNonTypeSubobjectRefused`; a variable that isn't a constant for an integer parameter
`#!case TempNonTypeNotConstantRefused`; and a constant that doesn't fit the parameter's type, 300
for a `char`, as a converted constant expression doesn't narrow ([expr.const] p3,
`#!case TempNonTypeNarrowingRefused`).

A `long long` parameter takes the type's smallest and largest values, and `unsigned long long`
its largest; each value is an instance of its own, with functions of its own
`#!case TempValueArgumentExtremes`.  A value is written into the instance's label in decimal
([Names](names.md#templates)).

A function given for a pointer parameter is one argument whether it is written `F` or `&F`, so
`K<Fn>` and `K<&Fn>` are one type; functions of one name in two namespaces or a class are
different arguments ([Names](names.md#templates)).  The parameter's type may be written with a
typedef of a pointer or a reference, `template<PF F>` `#!case TempPointerParameterTypedef`.

### Template template arguments

<!-- tests TempTemplateTemplateArguments TempTemplateTemplateDefaultMismatchRefused
TempTemplateParameterStaticMember -->

A template template parameter takes the name of a class template or an alias template
([temp.arg.template] p1): `Size<Box>()` and `Size<Ptr>()` with `template<class T> using Ptr = T*`
`#!case TempTemplateTemplateArguments`.  The argument's parameter list matches the parameter's
exactly, kind for kind, a pack in the parameter matching any number of the argument's
([temp.arg.template] p3): `template<template<class...> class TT>` takes `Pair`, which has two
parameters.  A template with a second parameter that has a default isn't a `template<class> class`:
`Size<Pair>()` is refused `#!case TempTemplateTemplateDefaultMismatchRefused`.  C++17 relaxes this;
the compiler keeps C++14's rule.

An instance of the parameter is a class like any other: `C<A>::V` is its static data member, its
enumerator or its typedef `#!case TempTemplateParameterStaticMember`.

## Type equivalence

<!-- tests TempTypeEquivalence -->

Two names of a class template's specialisations are one type when their template is the same and
their arguments are: the same types, and constants of the same value ([temp.type] p1).
`A<int, 1 + 1>` is `A<int, 2>`, `A<Int, 2>` with `Int` a typedef of `int` is too, and so is
`Al<int>` with `template<class T> using Al = A<T, 2>`; `A<int, 3>` isn't
`#!case TempTypeEquivalence`.  The same holds for functions' and variables' specialisations, which
are one entity, with one label, when their arguments are the same.

## Class templates

<!-- tests TempClassMembersOutside TempMemberEnumDefinedOutside
TempMemberEnumDefinedOutsideClassMadeFirst TempMemberEnumBaseOtherParameterNames
DclEnumScopedDefinedAfterTemplate
TempMemberEnumBaseOtherParameterRefused TempMemberEnumBaseTooSmallRefused
TempMemberEnumSpecialised TempMemberEnumSpecialisedOnly TempMemberEnumSpecialisedScoped
TempMemberEnumSpecialisedOneType TempMemberEnumSpecialisedDefinedRefused
TempMemberEnumSpecialisedTwiceRefused TempMemberEnumSpecialisedOtherBaseRefused
TempMemberEnumSpecialisedNoBaseRefused TempMemberEnumSpecialisedValueRefused
TempMemberEnumSpecialisedTemplatesEnumeratorRefused
TempMemberEnumSpecialisedNotDeclaredRefused TempMemberEnumSpecialisedNoTemplateRefused
TempMemberEnumSpecialisedNoHeaderRefused TempMemberEnumSpecialisedDeclaratorRefused
TempMemberEnumNotDeclaredInClassBodyRefused TempEnumTemplateRefused TemplateStaticMember
TemplateDeclaredBeforeDefined
TypedefOfInstanceQualifier TypedefOfInstanceCall TestCPP65GeneratorDependentMembers
TestCPP65GeneratorArrayTemplate -->

A class template defines a class for each list of arguments: an instance, made when it is first
needed ([Implicit instantiation](#implicit-instantiation)).  A class template may be declared
before it is defined; a pointer to an instance of one only declared is taken, and the instance
is completed once the template is defined `#!case TemplateDeclaredBeforeDefined`.

A member defined outside the class template is written with the template's parameter list, and the
class named with its parameters as arguments ([temp.mem.func] p1, [temp.static] p1,
[temp.mem.class] p1, [temp.class] p3) `#!case TempClassMembersOutside`:

- a member function, `template<class T> int A<T>::F() { ... }`;
- a static data member, `template<class T> int A<T>::s = 2;`;
- a member class, `template<class T> struct A<T>::In { ... };`.

Each instance has its own static data members: `S<int>::count` and `S<char>::count` are two
variables, each initialised by the template's definition `#!case TemplateStaticMember`.

A member enumeration is defined in the class, `enum E : int { Eight = 8 };`
`#!case TempClassMembersOutside`, or declared there and defined outside it
([temp.mem.enum] p1):

```cpp
template<class T> struct A { enum E : int; enum class F : char; static const int k = 5; };
template<class U> enum A<U>::E : int { e1 = 3, e2 = A<U>::k + 1, e3 = sizeof(U) };
template<class U> enum class A<U>::F : char { f1 = 4 };
```

Each instance has the enumeration as its own type, and its enumerators' values are worked out
from the definition with the instance's arguments, bound to the definition's own parameter names
(`U` here): `A<char>::e3` is 1 and `A<char[3]>::e3` is 3
`#!case TempMemberEnumDefinedOutside`, whether the instance's class or its enumeration is named
first `#!case TempMemberEnumDefinedOutsideClassMadeFirst`.  Its underlying type is the one it was
declared with, whatever the definition calls the parameters: `enum E : T;` is defined by
`template<class U> enum A<U>::E : U` `#!case TempMemberEnumBaseOtherParameterNames`, but not with
another of the parameters `#!case TempMemberEnumBaseOtherParameterRefused`; and a value must be one
of the instance's type `#!case TempMemberEnumBaseTooSmallRefused`.  The enumerators aren't declared until
the definition, so the class's own body can't name them
`#!case TempMemberEnumNotDeclaredInClassBodyRefused`; but `E::x` of a scoped one in a member
function is looked for in each instance, so its definition may follow the class template's
`#!case DclEnumScopedDefinedAfterTemplate`.  Only a class template's member enumeration is defined in a template declaration: `template<class T> enum
E { a };` is refused `#!case TempEnumTemplateRefused`.  Its values are folded with the instance's
arguments renamed for the definition ([`CCPPEnums::EnterOutsideBindings`]).  g++ 13 takes the definition,
and its `-pedantic` calls it "an enumeration template"; clang 18 refuses an enumerator that names
the class's static member, "it has not yet been instantiated" (tried).

One instance's member enumeration may be an explicit specialisation ([temp.expl.spec] p1):

```cpp
template<class T> struct A { enum E : int; };
template<> enum A<int>::E : int { e1 = 7 };
template<class T> enum A<T>::E : int { e1 = 3 };
```

`A<int>::e1` is 7 and `A<char>::e1` is 3 `#!case TempMemberEnumSpecialised`.  The specialisation's
enumerators are its own: it may have ones the class template's hasn't
(`#!case TempMemberEnumSpecialisedOnly`), and one of the class template's that it hasn't isn't the
instance's `#!case TempMemberEnumSpecialisedTemplatesEnumeratorRefused`.  It is the type the
instance's members were declared with, whether they or the specialisation are seen first
`#!case TempMemberEnumSpecialisedOneType`, and a scoped enumeration is specialised the same way
`#!case TempMemberEnumSpecialisedScoped`.  The parser gives it a symbol that no lookup in the class
template finds, and the instance is given it ([`CCPPEnums::Specialise`],
[`CCPPClass::FindMemberSymbol`]).  Refused are:

| Refused | Case |
| --- | --- |
| An unscoped one after the class template's is defined: naming `A<int>` defined it ([temp.inst] p2) | `#!case TempMemberEnumSpecialisedDefinedRefused` |
| One specialised already | `#!case TempMemberEnumSpecialisedTwiceRefused` |
| Another underlying type than the instance's, or none given | `#!case TempMemberEnumSpecialisedOtherBaseRefused`, `#!case TempMemberEnumSpecialisedNoBaseRefused` |
| A value that isn't one of its type | `#!case TempMemberEnumSpecialisedValueRefused` |
| An enumeration the class template doesn't declare, or a class's that is no template | `#!case TempMemberEnumSpecialisedNotDeclaredRefused`, `#!case TempMemberEnumSpecialisedNoTemplateRefused` |
| No `template<>` | `#!case TempMemberEnumSpecialisedNoHeaderRefused` |
| A variable declared with it | `#!case TempMemberEnumSpecialisedDeclaratorRefused` |

A scoped enumeration specialised after a use of the class template's enumerators for the instance
is a mistake that C++14 lets a compiler leave unsaid ([temp.expl.spec] p6), as this one does.
g++ 13's `-pedantic` says that ISO C++ doesn't allow such a specialisation, and where the class
template's scoped enumeration is defined first it gives `A<int>::E::e1` the class template's value
(tried).

An instance's members are named through it as a class's are, and depend on its arguments:
`ST<3>::Bits` is 3, a typedef `ST<short>::T` is `short`, and both work in casts, declarations,
array bounds and results `#!case TestCPP65GeneratorDependentMembers`.  A qualified name is walked
from its first part: `W<X>::Type::N`, with `Type` a typedef of `L<T>`, is `L<X>::N`
`#!case TypedefOfInstanceQualifier`, and `W<C>::Type::F()` calls `C::F`
`#!case TypedefOfInstanceCall`.  A member template converting between instances of one class
template, through their typedefs, enumerators and static functions, works as in
`#!case TestCPP65GeneratorDependentMembers`.

BaseLib's array templates ([`CArrayTemplate`], [`CArrayTemplateBase`]), whose members call
[`CArrayBlock`]'s, compile and run, and an explicit instantiation of one assembles with the 41
block functions it calls as its only externals `#!case TestCPP65GeneratorArrayTemplate`.

### Member classes

<!-- tests TempMemberClassOfTemplate TempMemberClassDefinedOutside TempMemberClassMembersOutside
TempMemberClassThroughInstance InstanceMemberClassCall
TempMemberClassSpecialised TempMemberClassSpecialisedNested TempMemberClassSpecialisedTwiceRefused
TempMemberClassSpecialisedAfterUseRefused TempMemberClassSpecialisedNotDeclaredRefused
TempMemberClassSpecialisedNoTemplateRefused -->

A class template's member class is a class of each instance's own, which uses the instance's
arguments: `Outer<char>::Inner` and `Outer<Big>::Inner` are two classes of two sizes, a member
class may derive from `T`, and classes nested in it are the instance's too
([temp.mem.class] p1, `#!case TempMemberClassOfTemplate`).  It may be declared in the class and
defined outside, with the template's parameters, named as the definition likes
(`template<class T> struct Outer<T>::Inner { ... };`); so may its member functions
(`template<class T> int Outer<T>::Node::Sum()`), member classes of it, and a member class
template (`template<class T> template<class U> struct Outer<T>::Pair { ... };`)
`#!case TempMemberClassDefinedOutside` `#!case TempMemberClassMembersOutside`.

A member class named through an instance, `Outer<char>::Node`, is that instance's: its static
functions, static constants, enumerators, typedefs and the addresses of its functions are the
instance's `#!case TempMemberClassThroughInstance` `#!case InstanceMemberClassCall`.

One instance's member class may be an explicit specialisation ([temp.expl.spec] p1):
`template<> struct A<int>::X { ... };` is what `A<int>`'s own functions, and a class derived from
it, mean by `X`, and its members are defined outside it with no `template<>`,
`int A<int>::X::H() { ... }` `#!case TempMemberClassSpecialised`.  A class in a member class is
specialised the same way, and the instance may be named through a typedef
`#!case TempMemberClassSpecialisedNested`.  The parser gives it a symbol that no lookup in the
class template finds, and the instance is given it ([`CCPPClasses::Specialise`],
[`CCPPClass::FindSpecialised`]).  Refused are one specialised already
`#!case TempMemberClassSpecialisedTwiceRefused`, one after a use that made the instance's class
([temp.expl.spec] p6, `#!case TempMemberClassSpecialisedAfterUseRefused`), one the class template
doesn't declare `#!case TempMemberClassSpecialisedNotDeclaredRefused`, and one of a class that is no
instance `#!case TempMemberClassSpecialisedNoTemplateRefused`.

## Member templates

<!-- tests TempMemberTemplates TempMemberTemplateVirtualRefused TempMemberTemplateDoesNotOverride
TempMemberTemplateDefinedLater MemberFunctionTemplate MemberClassTemplate
MemberClassTemplateTwoOuters TestCPP65GeneratorMemberTemplates TestCPP65IRMemberTemplateDefinedLater
TemplateConversionOperator TempLocalClassMemberTemplateRefused
TempMemberTemplateOverloadsOutside TempMemberTemplateThroughTypedef TempMemberTemplateMembersOutside
TempMemberTemplateMembersOutsideNested TempMemberTemplateDefinedAfterUse
TempMemberTemplatePartialSpecialisation TempMemberClassTemplateSpecialised
TempMemberTemplateOfInstance TempMemberTemplateFunctionOfInstance
TempSpecialisedClassTemplatesOutside TempHeadOfInstancesTemplateMemberRefused
TempMemberTemplatesToldApartByParameters TempMemberTemplatesToldApartByReturn -->

A class or a class template may declare templates as members: member function templates, member
class templates and static data member templates ([temp.mem] p1).  A member function template is
called with its arguments deduced or given, `s.twice(2)`, `s.twice<long>(1)`
`#!case MemberFunctionTemplate`; it may be static, called as `CValue::Max(5, 2)`, and a derived
class's object calls it `#!case TestCPP65GeneratorMemberTemplates`.

A member template defined outside its class has the class's parameter list first, then its own:
`template<class T> template<class U> int A<T>::G(U) { ... }` `#!case TempMemberTemplates`.  It may
be called before it is defined, in its class's other functions and after the class, with the
default arguments its declaration gives, which may name its template parameter
`#!case TempMemberTemplateDefinedLater` `#!case TestCPP65IRMemberTemplateDefinedLater`.  Each
overload takes the definition whose parameters are written the same, each template parameter
named by its place, whatever the two call them `#!case TempMemberTemplateOverloadsOutside`
([`CCPPInstantiator::FindOutsideMemberTemplate`]).  Overloads with the same parameters are told
apart by their own template parameters, `template<int N> int F();` and `template<class U> int F();`
`#!case TempMemberTemplatesToldApartByParameters`, or by the type they return, as with `enable_if`
([temp.over.link] p5, p6, `#!case TempMemberTemplatesToldApartByReturn`).  The class may be named through a typedef,
`template<class U> int Y::G(U u)` `#!case TempMemberTemplateThroughTypedef`.

A member class template of a class template has each instance's arguments as well as its own:
`P<char>::Q<long>` and `P<long>::Q<long>` are two classes `#!case MemberClassTemplate`
`#!case MemberClassTemplateTwoOuters`.  Its own members are defined outside with the parameters of
each template they are in, `template<class T> template<class U> int A<T>::P<U>::F() { ... }`:
constructors, operators, static members, a nested class's members and member templates
`#!case TempMemberTemplateMembersOutside`; and so are those of a template in a member template, of
one in a member class, of one in a partial specialisation, and of one in a class that is no template
`#!case TempMemberTemplateMembersOutsideNested` ([`CCPPInstantiator::NamesTemplateOf`]).  A member
class template that is only declared in its class may be defined after the class and pointers to its
instances are used `#!case TempMemberTemplateDefinedAfterUse`.

A member class template is partially specialised in its class, where the pattern may name the
class's parameters too, or outside it, `template<class T> template<class U> struct A<T>::P<U*>`
([temp.class.spec] p5, `#!case TempMemberTemplatePartialSpecialisation`).

One instance may have its own of a member template ([temp.expl.spec] p16).  For one argument it is
an explicit specialisation, `template<> template<> struct A<int>::P<char> { ... };`
`#!case TempMemberClassTemplateSpecialised`.  It may stay a template,
`template<> template<class U> struct A<int>::P { ... };`, whose members are then defined with the
same `template<> template<class U>`.  The class template's partial specialisations aren't its
([temp.class.spec.mfunc] p2), but it may have some of its own
`#!case TempMemberTemplateOfInstance`.  Member function templates and static data member templates
are specialised the same way, `template<> template<class U> int A<int>::F(U u) { ... }`
`#!case TempMemberTemplateFunctionOfInstance`.  A member of `A<int>::P<U>` is refused where `P` has
no specialisation for `A<int>` `#!case TempHeadOfInstancesTemplateMemberRefused`.  clang 18 lets
`A<int>`'s own `P` use the class template's partial specialisations, and g++ 13 gives a static data
member template of one instance the class template's value (tried).

A member template of an explicit specialisation, `template<> struct A<int> { ... };`, is defined
outside it with its own parameters alone, `template<class U> int A<int>::F(U u) { ... }`, and so are
its members `#!case TempSpecialisedClassTemplatesOutside`.

A member function template isn't virtual: one declared `virtual` is refused ([temp.mem] p3,
`#!case TempMemberTemplateVirtualRefused`).  Its instance never overrides a base's virtual
function, though it has the same name and parameters: `b.F(1)` through a `B&` calls `B::F`
([temp.mem] p4, `#!case TempMemberTemplateDoesNotOverride`).  A local class has no member
templates: one declared in it is refused ([temp.mem] p2,
`#!case TempLocalClassMemberTemplateRefused`).

A conversion function may be a template, `template<class U> operator U() const`; the type
converted to is its argument, deduced as in
[Conversion function templates](#conversion-function-templates) ([temp.mem] p5, p6)
`#!case TempMemberTemplates` `#!case TemplateConversionOperator`.

### Constructor templates

<!-- tests TempConstructorTemplate TempConstructorTemplateCopies TempConstructorTemplateCopiesForms
TempConstructorTemplateNoAggregateRefused ConstructorTemplate -->

A constructor may be a template, its arguments always deduced: `template<class T> S(T t)`
constructs from `3L`, and converts implicitly (`S t = 'a';`, an argument `Take(5)`, `new S(9)`)
`#!case ConstructorTemplate` `#!case TempConstructorTemplate`.  One defined outside its class is
`template<class T, class U> P::P(T t, U u) : ... { }`.  A class that declares a constructor
template has a user-declared constructor: it isn't an aggregate and has no default constructor
unless it declares one ([dcl.init.aggr] p1, [class.ctor] p4,
`#!case TempConstructorTemplateNoAggregateRefused`).

A constructor template's instance is never a copy or move constructor ([class.copy] p2, p3).  The
class still gets the copy constructor the compiler writes, and `template<class T> S(T)` never
copies an `S`, as its instance `S(S)` would be refused ([class.copy] p6).

A constructor template's instance still competes with the copy constructor in overload resolution
([over.match.best] p1).  With `template<class T> S(T&& t)` (`#!case TempConstructorTemplateCopies`):

- copying an `S` that isn't `const` takes the template's `S(S&)`, a better match than
  `S(const S&)`;
- copying a `const` one, or one that is going (`S(S())`, `static_cast<S&&>(a)`), takes the copy or
  move constructor, which on a tie is chosen over the template's instance.

The same choice is made wherever an object is copied: an argument passed by value, a returned
object, `new`, braces.  A member or a base of an object whose copy constructor the compiler writes
is copied from a `const` object, so never by the template `#!case TempConstructorTemplateCopiesForms`.

## Variadic templates

<!-- tests TempPackBases TempVariadicClassPackThenOwn TempVariadicClassPackTooFewRefused
TempPackInFunctionType
TempVariadicSizeofAndExpansions TempVariadicLockstep TempVariadicLengthMismatchRefused
TempVariadicUnexpandedRefused TempVariadicNestedSamePack TempVariadicNestedInParameters
TempVariadicNestedAfterElement PackSizeof PackExpandedExpression PackInInitialiser PackBases
PackTemplateArguments PackNonType PackMembers VariadicCall VariadicRecursion VariadicClass
TempPackSpecialisation TempPackForwarded
TestCPP65GeneratorVariadicTemplates TestCppParserSizeofPack -->

A template parameter pack takes any number of arguments, none included: types
(`class... T`), values (`int... N`) or templates ([temp.variadic] p1).  A function parameter
whose type names a pack is a function parameter pack, `A... a`, which takes any number of the
call's arguments ([temp.variadic] p2) `#!case TestCPP65GeneratorVariadicTemplates`.
`sizeof...(T)` and `sizeof...(a)` are the number of elements, a constant
([expr.sizeof] p5, `#!case PackSizeof`, `#!case TestCppParserSizeofPack`).

A pack is used by expanding it: a pattern followed by `...` becomes a list of the pattern, once
for each element, with the element in place of the pack ([temp.variadic] p4, p7).  These
expansions are taken:

| Where | Example | Case |
|---|---|---|
| A call's arguments | `g(a...)`, `g((a + 1)...)`, `g(twice(a)...)` | `#!case VariadicCall` `#!case PackExpandedExpression` |
| A braced list | `int v[] = { a... };`, `{ (s += a, 0)... }` | `#!case PackInInitialiser` |
| A template's arguments | `List<T*...>`, `List<int, T...>`, `Sum<T...>` | `#!case PackTemplateArguments` `#!case PackNonType` |
| A class's bases | `struct D : T... { }`, `Wrap<T>...`, `Leaf<I, T>...` | `#!case PackBases` `#!case TempPackBases` |
| A constructor's initialisers | `D() : T()... { }`, `Base<N>()...` | `#!case PackBases` `#!case TempVariadicLockstep` |
| A function's parameters | `Pair<Count<Ts...>, Ts>... p` | `#!case TempVariadicNestedInParameters` |
| A function type's parameters | `int (*g)(P...)`, `R (T::*m)(P...)` | `#!case TempPackInFunctionType` |
| A lambda's captures | `[t...] { return Sum(t...); }` | `#!case TempVariadicLockstep` |

An empty pack expands to nothing: `Count()` and `Sum()` take no arguments
`#!case TempVariadicSizeofAndExpansions`.  Recursion over a pack, a function that takes its first
element and calls itself with the rest, ends at a function that takes none
`#!case VariadicRecursion`; a class template's partial specialisation for `<H, T...>` and an
explicit one for `<>` do the same for classes, deriving from or naming the instance for the rest
`#!case VariadicClass` `#!case PackMembers` `#!case PackNonType`.  A partial specialisation may be of a
pack's pattern, `X<T*...>` or `X<Box<T>...>`, and is used when every argument is of the pattern
`#!case TempPackSpecialisation`.  A pack of forwarding references passes on each argument as it is, a
string literal and a function too `#!case TempPackForwarded`.

Packs named in one pattern are expanded together, element by element, and have the same length:
`Sum((int)sizeof(T) * I...)` pairs each type with its value ([temp.variadic] p6,
`#!case TempVariadicLockstep`); packs of two lengths are refused
`#!case TempVariadicLengthMismatchRefused`.  A pack is named only in an expansion: `sizeof(T)`
with `T` a pack is refused ([temp.variadic] p6, `#!case TempVariadicUnexpandedRefused`).  A pattern
may hold an expansion of the same pack: in `Pair<Count<Ts...>, Ts>...` the inner `Ts...` is
expanded whole in each element of the outer expansion, before or after the element
`#!case TempVariadicNestedSamePack` `#!case TempVariadicNestedAfterElement`.

A member template's parameters may be its class's pack, already known, followed by a pack of its
own, deduced from the arguments left: `Pair<int, char>::Mix(1, 'a', 2.0, 3L, 4)` gives `B` three
types `#!case TempVariadicClassPackThenOwn`.  The class's pack then takes exactly as many
arguments as it has elements, and a call with fewer is refused
`#!case TempVariadicClassPackTooFewRefused`.

## Friends

<!-- tests TempFriends TempFriendSpecialisationOnlyRefused TemplateFriend
TempFriendSpecialisationCalled TempFriendSpecialisationAndFunction
TempFriendSpecialisationNoMatchRefused TempFriendSpecialisationReturnRefused
TempFriendSpecialisationDefinedRefused TempFriendSpecialisationDefaultRefused
TempFriendSpecialisationInlineRefused TempFriendDependentArguments TempFriendDependentMembers
TempFriendDependentPlaces TempFriendDependentProtected TempFriendDependentOtherRefused
TempFriendDependentObjectRefused TempFriendDependentPointerRefused -->

A class or class template may make friends of a function template, a class template, one
specialisation of a function template, or a function ([temp.friend] p1)
`#!case TempFriends`.  `template<class U> friend int Peek(const A<U>&);` makes every
specialisation of `Peek` a friend of every `A`, and `template<class U> friend struct Reader;`
every `Reader` `#!case TemplateFriend`.  `friend int Only<int>(int);` makes only that
specialisation a friend: `Only<char>` reading the class's private member is refused
`#!case TempFriendSpecialisationOnlyRefused`.

In a class template the arguments may be its own parameters: with `friend int F<T>(T);`, `F<int>` is
`B<int>`'s friend and no other instance's.

- They are worked out for the instance whose member is named, `friend int G<U, T>(U, T);` and
  `friend int H<N + 1>();` as well (`#!case TempFriendDependentArguments`).
- The friend may name any kind of member (`#!case TempFriendDependentMembers`), and a protected one
  through a class derived from the instance (`#!case TempFriendDependentProtected`).
- It may be a namespace's template or a class's, an explicit specialisation, or a partial
  specialisation's friend (`#!case TempFriendDependentPlaces`).
- `F<int>` naming a member of `B<char>` is refused, by a qualified name
  (`#!case TempFriendDependentOtherRefused`) or through an object
  (`#!case TempFriendDependentObjectRefused`), and `friend int F<T*>(T*);` makes no friend of `F<T>`
  (`#!case TempFriendDependentPointerRefused`).

A friend named with template arguments declares no function of its own
([`CCPPInstantiator::CheckFriendSpecialisation`]).  It is the template's instance or its explicit
specialisation, so `h(7)` finds the template as if there were no friend
`#!case TempFriendSpecialisationCalled`, and `friend int h(int);` beside it is another function, which
a call takes first `#!case TempFriendSpecialisationAndFunction`.  Refused are:

- one of no template declared before it, by its parameters
  `#!case TempFriendSpecialisationNoMatchRefused` or by what it returns
  `#!case TempFriendSpecialisationReturnRefused`;
- one defined in the class `#!case TempFriendSpecialisationDefinedRefused`;
- one declared `inline` `#!case TempFriendSpecialisationInlineRefused` or given a default argument
  `#!case TempFriendSpecialisationDefaultRefused` ([temp.expl.spec] p20).

A friend function defined in a class template is defined once for each instance of the class,
when it is used ([temp.friend] p4): `Get(A<char>(2))` calls the one `A<char>` defines
`#!case TempFriends`.  It is found only by argument dependent lookup
([Friends declared in class templates](#friends-declared-in-class-templates)).

### Friend templates defined in the class

<!-- tests TempFriendDefined* -->

A friend function template may be defined in its class, `template<class T> friend int F(const C& c, T t)
{ return c.v + t; }`.  It is a template of the class's namespace whose definition sees the class's
members, and a call finds it through the class of an argument, or of one that class is a base of or
is nested in the class `#!case TempFriendDefined`.  An operator's is found by its operands
`#!case TempFriendDefinedOperator`.  In a class template each instance has its own, which sees the
instance's arguments `#!case TempFriendDefinedInstance` ([`CCPPInstantiator::FriendTemplate`]).

When the namespace declares the template as well, before the class or after it, that is the same
template: it is then found as any other, may be called with its arguments written and specialised,
and has an address `#!case TempFriendDefinedDeclared`.  Until then a call with no argument of the
class doesn't find it `#!case TempFriendDefinedNotFoundRefused` ([namespace.memdef] p3), and neither
does `F<int>(c, 3)`, where `<` is an operator, as no template of the name has been found
`#!case TempFriendDefinedExplicitRefused` ([temp.arg.explicit] p8; C++20 takes it).

It is defined once ([basic.def.odr] p1), so refused are a definition in the namespace too
`#!case TempFriendDefinedAgainRefused` `#!case TempFriendDefinedOperatorAgainRefused`, one in another
class `#!case TempFriendDefinedByClassesRefused`, and one that two instances of a class template
define alike, `template<class T> friend int F(T)` in a `C<U>`
`#!case TempFriendDefinedByInstancesRefused`.

### Which template a friend is

<!-- tests TempFriendTemplateOverloads TempFriendTemplateOverloadRefused
TempFriendTemplateOtherTypeRefused TempFriendTemplateOtherParameterRefused
TempFriendTemplateNotFunctionRefused TempFriendFunctionNotTemplateRefused
TempFriendQualifiedInstance TempFriendInstanceDeduced TempFriendInstanceDeducedOtherRefused
TempFriendLessSpecialisedRefused TempFriendMemberInstanceRefused TempFriendClassTemplateMembers
TempFriendClassTemplateMemberOverloadRefused TempFriendClassTemplateMemberOtherRefused
TempFriendOfEachInstance TempFriendOfOtherInstanceRefused TempFriendTemplatePrivateTypes
TempFriendTemplatePrivateResult TempFriendTemplatePrivateOverload TempFriendTemplateNamespaces
TempFriendTemplateNamespaceRefused TempFriendInstanceNamespaceRefused -->

A friend names one template or one instance, as a friend function names one overload
([Member Access Control](access.md#which-function-a-friend-is)).

A friend template, `template<class T> friend int F(const C&, T);`, is the template with the same
template parameters and the same type, whatever its parameters are called ([temp.over.link] p5,
`#!case TempFriendTemplateOverloads`).  These aren't it:

- a template of the name with another parameter `#!case TempFriendTemplateOverloadRefused`;
- `F(T, int)` where the friend is `F(T, T)`, though `F<int>` has the same type from both
  `#!case TempFriendTemplateOtherTypeRefused`;
- one whose template parameter is a type where the friend's is a value
  `#!case TempFriendTemplateOtherParameterRefused`;
- a function that isn't a template `#!case TempFriendTemplateNotFunctionRefused`;
- another namespace's template `#!case TempFriendTemplateNamespaceRefused`: the friend is of its
  class's namespace, or of the one its name is qualified by `#!case TempFriendTemplateNamespaces`,
  as one instance is `#!case TempFriendInstanceNamespaceRefused`.

The friend template's own declaration may name a private type of its argument, as a parameter's type
`#!case TempFriendTemplatePrivateTypes` or what it returns `#!case TempFriendTemplatePrivateResult`.
An overload's can't, so a call doesn't choose it `#!case TempFriendTemplatePrivateOverload`.

Without `template` before it, a friend's name says which it is ([temp.friend] p1):

- With arguments, `friend int F<int>(const C&);`, it is an instance.  The arguments it doesn't give
  are deduced from its type ([temp.deduct.decl] p1), and of several templates that have an instance
  of that type it is the most specialised one's `#!case TempFriendInstanceDeduced`.  Another
  argument's instance isn't the friend `#!case TempFriendInstanceDeducedOtherRefused`, a member
  template's among them `#!case TempFriendMemberInstanceRefused`, nor is a less specialised
  template's `#!case TempFriendLessSpecialisedRefused`.
- With a qualified name and no arguments, `friend int N::Peek(const C&, char);`, it is the function
  of that type that `N` has or, where there is none, the instance of its template that has the type
  `#!case TempFriendQualifiedInstance`.
- With a name alone it is a function, and no template's instance
  `#!case TempFriendFunctionNotTemplateRefused`.

A class template's member may be made a friend for every instance of the class,
`template<class T> friend int B<T>::Get(const C&, T);`, or for one, `friend int
D<int>::Get(const C&);` ([temp.friend] p5, `#!case TempFriendClassTemplateMembers`).  Another
overload of the member isn't the friend `#!case TempFriendClassTemplateMemberOverloadRefused`, nor
is the same member of another instance, where one is named
`#!case TempFriendClassTemplateMemberOtherRefused`.

In a class template, the friend's parameters are those of the class's instance: with
`friend int Peek(const B<T>&);`, `Peek(const B<int>&)` is `B<int>`'s friend
`#!case TempFriendOfEachInstance` and may not read a `B<char>`
`#!case TempFriendOfOtherInstanceRefused`.

## Partial specialisations

<!-- tests TempPartialSpecialisationDependentTypeRefused
TempPartialSpecialisationSameAsPrimaryRefused TempPartialSpecialisationDefaultRefused
TempPartialSpecialisationOfPack -->

A partial specialisation gives a class template (or a variable template) another definition for
the arguments that match a pattern: `template<class T> struct A<T*> { ... };`
([temp.class.spec] p1).  Its parameters are the ones the pattern uses; they are deduced from the
arguments of each instance that uses it.  It is declared after its primary template, at namespace
scope or as a member of a class template defined outside its class ([temp.class.spec] p5).

These partial specialisations are refused ([temp.class.spec] p8): one whose non-type argument's
parameter has a type that depends on the specialisation's parameters,
`template<class T> struct C<T, 1>` of `template<class T, T V> struct C`
`#!case TempPartialSpecialisationDependentTypeRefused`; one whose arguments are the primary
template's own, `A<T, U>` `#!case TempPartialSpecialisationSameAsPrimaryRefused`; and one whose
parameters have defaults `#!case TempPartialSpecialisationDefaultRefused`.  A non-type argument
written as an expression of its parameters, `A<I + 5, I * 2>`, is accepted though C++14 refuses it,
and is never chosen ([Where the compiler differs](#where-the-compiler-differs)).

A primary template whose parameter is a pack has the pack's expansion as its own arguments, so a
specialisation that names its parameters in order is not the primary's own list: `C<T>` and
`C<T, U>` of `template<class... T> struct C` specialise it, as `Sum<N>` does
`template<int... N> struct Sum` `#!case TempPartialSpecialisationOfPack`.

### Matching

<!-- tests TempPartialSpecialisations TemplatePointerSpecialisation ConstSpecialisation
RvalueSpecialisations ArraySpecialisation TempSpecialisationFunctionTypes
TempSpecialisationNonDeduced TempSpecialisationQualifierFails TempPartialSpecialisationCv
TempPartialPointerQualifiers
TestCPPSpecialisationMatch TestCPP65GeneratorSpecialisation
TempSpecialisationOfAnyTemplatesInstance TempSpecialisationForTemplateArgument
TempSpecialisationOfSpecialisedInstance -->

When an instance of a class template is needed, its arguments are matched against each partial
specialisation: one matches when its parameters can be deduced from the arguments, so that the
pattern with them is the arguments ([temp.class.spec.match] p1, p2).  An explicit
specialisation for exactly the arguments is used before any partial one; else the most
specialised of the partial ones that match ([Ordering](#ordering)); else the primary template
`#!case TestCPPSpecialisationMatch` `#!case TempPartialSpecialisations`.

The patterns are matched as types are in deduction ([Deduction from a
type](#deduction-from-a-type)):

| Pattern | Matches | Case |
|---|---|---|
| `T*`, `T&`, `T&&` | a pointer, an lvalue reference, an rvalue reference | `#!case TemplatePointerSpecialisation` `#!case RvalueSpecialisations` |
| `T[N]`, `T[]` | an array of a bound (`N` deduced), one of no bound | `#!case ArraySpecialisation` |
| `const T`, `volatile T`, `const volatile T` | a type with at least those qualifiers, `T` the rest | `#!case ConstSpecialisation` `#!case TempPartialSpecialisationCv` |
| `T* const`, `T* volatile` | a pointer itself `const` or `volatile` | `#!case TempPartialPointerQualifiers` |
| `T, T` | two arguments the same type | `#!case TempPartialSpecialisations` |
| `R(A...)`, `R(A..., ...)`, `R (*)(A...)` | function types and pointers, variadic or not | `#!case TempSpecialisationFunctionTypes` |
| `M C::*`, `R (C::*)(A...)`, `... const` | pointers to members, to member functions, to `const` ones | `#!case TempSpecialisationFunctionTypes` |
| `Box<T>`, `SBox<T>` | an instance of a class template | `#!case TestCPP65GeneratorSpecialisation` |
| `I, 0` | a value | `#!case TempPartialSpecialisations` |

A pattern that is an instance of a template template parameter, `S<C<A...>>` or `S<C<A>>`, matches an
instance of any class template that the parameter can stand for: `C` is the template and `A` its
arguments, those that come from defaults included `#!case TempSpecialisationOfAnyTemplatesInstance`.
The arguments are the ones the instance was named with, even when the instance is itself made from a
specialisation `#!case TempSpecialisationOfSpecialisedInstance`.  A template given as an argument is
matched too, `S<C, T*>` or `S<W, T>` for the one template `W`
`#!case TempSpecialisationForTemplateArgument`.

`const T` matches only a `const` type: `const int*` is a pointer that isn't itself `const`, so
matches `T*` and not `const T`, and `int* const` matches `T* const` and not `T*`
`#!case TempPartialPointerQualifiers` `#!case TempPartialSpecialisationCv`.

A part of a pattern that can't be deduced from, `typename Identity<T>::Type*` or
`Void<typename T::Type>`, takes the type the deduced parameters give it, and the specialisation
matches only if that is the argument; if it gives no type, as `T::Type` of a `T` without one, the
specialisation doesn't match, and isn't an error ([temp.class.spec.match] p2, [temp.deduct] p8,
`#!case TempSpecialisationNonDeduced`).  This is the `void_t` and `enable_if` idiom.  So it is where
the type that can't be made is an argument of what qualifies the name,
`typename V<typename T::type>::type`, though `V` never uses it
`#!case TempSpecialisationQualifierFails`.

A partial specialisation may use the class template it specialises, and an explicit
specialisation end a recursion (`SAlign<T*>::Base` uses `SAlign<T>`; `SFactorial<0>`)
`#!case TestCPP65GeneratorSpecialisation`.

### Ordering

<!-- tests TempPartialSpecialisationAmbiguousRefused TempPartialOrderingPackLast
TempSpecialisationOfAnyTemplateOrder -->

Of the partial specialisations that match, the one more specialised than every other is used
([temp.class.spec.match] p1).  One is at least as specialised as another when the other's pattern
can be deduced from its own; it is more specialised when the reverse fails ([temp.class.order]
p1).  So `A<T*, T*>` is more specialised than `A<T*, U>`, `const T*` than `T*`, and
`const volatile T` than `const T` `#!case TempPartialSpecialisations`
`#!case TempPartialSpecialisationCv`.

A pattern that ends in a pack is less specialised than one that matches the same arguments without
it: `N<true, T>` is chosen before `N<true, T, Args...>` ([temp.deduct.type] p9,
`#!case TempPartialOrderingPackLast`).  `S<W<T>>`, for one template, is more specialised than
`S<C<T>>`, for any `#!case TempSpecialisationOfAnyTemplateOrder`.

When two match and neither is more specialised, the program is refused: `A<int, int>` with
`A<T, T>` and `A<T, int>`, "More than one specialisation of the template matches, and none is more
specialised" `#!case TempPartialSpecialisationAmbiguousRefused`.

### Members of partial specialisations

<!-- tests TempPartialSpecialisationMembers TempPartialSpecialisationNoPrimaryMemberRefused
TempSpecialisationOfAnyTemplateDefinedOutside TempSpecialisationOfPackMemberDefinedOutside
TempSpecialisationStaticDefinedOutside TempSpecialisationMemberClassFunctionDefinedOutside
TempSpecialisationMembersOfPackDefinedOutside TempSpecialisationMemberOtherParameterNames
TempSpecialisationMemberType TempSpecialisationMemberTypeInTemplate
TempSpecialisationMemberTypeMissingRefused TempSpecialisationMemberTypedefMissingRefused
TempSpecialisationMemberEnumMissingRefused TempExplicitSpecialisationLacksMemberClassRefused
TempExplicitSpecialisationLacksMemberTypedefRefused TempSpecialisationTypeForValue
TempSpecialisationValueForType TempSpecialisationMemberScope
TempSpecialisationTypeOtherInstanceRefused TempSpecialisationTypeAsValueRefused
TempPartialSpecialisationTypeForValue TempSpecialisationTypenameOfValueRefused
TempSpecialisationNestedClassDefinedOutside TempSpecialisationNestedClassFirstNeeded
TempSpecialisationNestedClassNotDefinedRefused TempSpecialisationMemberOther*
TempSpecialisationMemberPrivate* -->

A partial specialisation is a class template of its own: its members are the ones it declares,
none of the primary template's, and one defined outside it has its parameter list,
`template<class T> int A<T*>::G() { ... }` ([temp.class.spec.mfunc] p1,
`#!case TempPartialSpecialisationMembers`).  Calling a primary template's member on an instance
that uses the specialisation is refused `#!case TempPartialSpecialisationNoPrimaryMemberRefused`.

So a member's name means what the specialisation declares, whatever the primary template has of the
name: a value where that has a function, a function or a member template where it has a value, an
enumerator, or an array of another size, called, read or its address taken
`#!case TempSpecialisationMemberOtherKind`.  Its access is the specialisation's too: with
`template<class T> class B { static const int k = 1; };` and a `B<T*>` whose `k` is public,
`B<int*>::k` is taken `#!case TempSpecialisationMemberOtherAccess`, and the other way round refused
`#!case TempSpecialisationMemberPrivateRefused`, in a template that names `B<T>::k` too
`#!case TempSpecialisationMemberPrivateInTemplateRefused`.

A member type that only a specialisation declares is a type where it is named through an
instance, with no `typename`: with `template<class T> struct A { };` and
`template<class T> struct A<T*> { struct In { }; };`, `A<char*>::In i;`, `sizeof(A<char*>::In)`
and `A<char*>::In()` are taken, and so are a typedef and an enumeration, an explicit
specialisation's, and the name through a typedef of the instance
(`#!case TempSpecialisationMemberType`); in a template too, where the instance doesn't depend on
a parameter (`#!case TempSpecialisationMemberTypeInTemplate`).  The parser can't tell which
specialisation the arguments choose, as it doesn't work out their types, so a name the class
template doesn't declare is a type if any of its specialisations declares a type of that name
([`CCPPParser::SpecialisationType`]), and where the type is used the instance is asked for its
member of the name ([`CCPPNames::CheckSpecialisationMember`]).  An instance without one is
refused: the class template's own instance named for the partial specialisation's class, typedef
or enumeration (`#!case TempSpecialisationMemberTypeMissingRefused`,
`#!case TempSpecialisationMemberTypedefMissingRefused`,
`#!case TempSpecialisationMemberEnumMissingRefused`), and an explicit specialisation named for a
member type of the class template that it doesn't declare ([temp.expl.spec] p4,
`#!case TempExplicitSpecialisationLacksMemberClassRefused`,
`#!case TempExplicitSpecialisationLacksMemberTypedefRefused`).

A specialisation may declare as a type what the class template declares as a value, or the other
way round ([temp.expl.spec] p4).  `B<long>::X`, written as the explicit specialisation
`template<> struct B<long>` is, is that specialisation's `X`, a type or a value as it declares it
(`#!case TempSpecialisationTypeForValue`, `#!case TempSpecialisationValueForType`,
`#!case TempSpecialisationTypeAsValueRefused`), and a member of it defined outside it finds its
names, not the class template's `#!case TempSpecialisationMemberScope`
([`CCPPParser::SpecialisationMember`], [`CCPPParser::QualifyingScope`]).  Of an instance written
any other way, a partial specialisation's or through a typedef, the parser can't tell which is
meant: the name is the class template's value but where only a type can be, before a declarator's
name, `C<int*>::X c;`, or after `typename` or `new` `#!case TempPartialSpecialisationTypeForValue`.
An instance whose member is no type is then refused
(`#!case TempSpecialisationTypeOtherInstanceRefused`,
`#!case TempSpecialisationTypenameOfValueRefused`).

An explicit specialisation's nested classes are its own as well, whatever its template's of the
name are ([temp.expl.spec] p5).  They and their members may be defined outside it,
`struct B<long>::Y { ... };` and `int B<long>::X::G() { ... }`, and a member function defined there
may take one `#!case TempSpecialisationNestedClassDefinedOutside`, though nothing has used
`B<long>` before `#!case TempSpecialisationNestedClassFirstNeeded`
([`CCPPNames::ExplicitSpecialisationClass`]).  One that isn't defined isn't its template's
`#!case TempSpecialisationNestedClassNotDefinedRefused`.

A member defined outside belongs to the primary template when the class's arguments are the
declaration's parameters in order and the primary has as many, a pack where they have one; else to the
partial specialisation written the same way.  So with `template<class... A> struct Args`,
`template<class T, class... R> int Args<T, R...>::F() { ... }` is the member of the specialisation for
`T, R...` `#!case TempSpecialisationOfPackMemberDefinedOutside`, and `S<C<A...>>::F` that of the one for
any template's instance `#!case TempSpecialisationOfAnyTemplateDefinedOutside`.  The two are
compared with each one's template parameters named by their places
([`CCPPInstantiator::NameParametersByPlace`]), so `template<class U> int A<U*>::F() { ... }` is a
member of `template<class T> struct A<T*>` `#!case TempSpecialisationMemberOtherParameterNames`.

A static data member is matched the same way: `template<class T> const int A<T*>::n = 1;` defines
the `n` of each instance made from the specialisation, whether the primary template has an `n` or
not `#!case TempSpecialisationStaticDefinedOutside`.  So is a member function of a
specialisation's member class, `template<class T> int A<T*>::In::G() { ... }`
`#!case TempSpecialisationMemberClassFunctionDefinedOutside`, and both with a pack in the
specialisation `#!case TempSpecialisationMembersOfPackDefinedOutside`.  The parser looks members
up in the primary template only, so [`CCPPInstantiator::OutsideMemberNameOwner`] gives what
follows a specialisation in such a name the specialisation's own symbols.

## Function templates

<!-- tests TempFunctionRedefinitionRefused TempFunctionReturnTypeInSignature TemplateDeclaredOnly
TempFunctionTemplateRedeclaredTypeNamedTwoWays TempFunctionTemplatesOfOtherClassesOverload
TempFunctionTemplatesToldApartByConst TempMemberFunctionsToldApartByConst
TempFunctionTemplateRedeclaredParameterForms -->

A function template defines a function for each list of arguments ([temp.fct] p1).  It may be
declared and defined later, and called where only its declaration is seen
([Point of instantiation](#point-of-instantiation)).  A call where nothing is evaluated, in
`sizeof`, `decltype` or `noexcept`, needs only the declaration, and a template that is never
defined is called that way `#!case TemplateDeclaredOnly`.

Function templates overload one another and functions that aren't templates ([temp.fct] p2).
Two declarations are of one template when their names, parameter lists and function types,
return type included, are equivalent: the names of the parameters don't matter
([temp.over.link] p3, p6).  So `template<class T> int F(T)` and `template<class U> int F(U)` both
defined are one template defined twice, refused `#!case TempFunctionRedefinitionRefused`.  A
return type is part of a function template's signature: `template<class T> int F(T)` and
`template<class T> long F(T)` are two templates, a call to which is ambiguous, but whose
instances are told apart by the type they are converted to, `int (*p)(int) = F;`
([temp.over.link] p2, [defns.signature.templ], `#!case TempFunctionReturnTypeInSignature`).

The compiler compares parameters' types as written, not their meaning: two templates whose
non-type parameters differ in type, `template<int (*F)(int)>` and `template<long (*F)(long)>`, are
refused as one template defined twice ([Where the compiler differs](#where-the-compiler-differs)).
What is written is first made one spelling ([`CCPPSymbolKey::AppendParameter`]): a type's name is
its qualified name however it is reached, a class-key before it is left out
([`CCPPSymbolKey::QualifiedTypeToken`]), and `const` is put after what it qualifies.  Each template
argument and each function's parameter list in it is a type of its own
([`CCPPSymbolKey::GetTypeParts`]), so that `F(P<const T>&)` and `F(const P<T>&)`,
`F(void (*)(const T&))` and `F(void (*)(T&))`, or `F(int (M::*)() const)` and `F(int (M::*)())` are two
templates `#!case TempFunctionTemplatesToldApartByConst`, or two members of a class template
`#!case TempMemberFunctionsToldApartByConst`.  The parameter's own `const` is left out, an array or a
function is the pointer it is taken as, and `(void)` is `()` ([dcl.fct] p4, p5)
`#!case TempFunctionTemplateRedeclaredParameterForms`.  So a
template declared with `struct E*` and defined with `E*`, with `N::R*` and, after `using N::R;`,
`R*`, or with `const struct N::R&` and `N::R const&`, is one template, a class template's member
function and member template defined outside it too
(`#!case TempFunctionTemplateRedeclaredTypeNamedTwoWays`); and two templates whose parameters are
classes of one name in two namespaces stay two
(`#!case TempFunctionTemplatesOfOtherClassesOverload`).

### Partial ordering

<!-- tests TempFunctionPartialOrdering TempFunctionPartialOrderingVariadic
TempFunctionOrderingAmbiguousRefused PartialOrdering TestCPP65GeneratorTemplateOverloads
TempFunctionPartialOrderingTemplateTemplate TempOrderConstructors TempOrderConversions
TempOrderOperators TempOrderOperatorAmbiguousRefused TempOrderConstructorAmbiguousRefused
TempOrderValueAndReference TempPackOrdering -->

When two function templates' instances fit a call equally well, the more specialised template is
chosen ([temp.func.order] p2, [over.match.best] p1).  A template is at least as specialised as
another when the other's parameters can be deduced from its own, each of its own parameters made a
unique type ([temp.func.order] p3, p4, [temp.deduct.partial] p2).  So these are more specialised
`#!case TempFunctionPartialOrdering` `#!case PartialOrdering`:

- `T*` than `T`;
- `const T*` than `T*`;
- `const T&` than `T&`, for a `const` argument;
- `(T, T)` than `(T, U)`;
- `C<A>*`, with `C` a template template parameter, than `T*`, and `W<T>*` than `C<A>*`
  `#!case TempFunctionPartialOrderingTemplateTemplate`.

A template without a pack is more specialised than one with: `K(1)` calls
`template<class T> int K(T)`, and `K(1, 2)` and `K()` call the variadic `K`
([temp.deduct.partial] p8, p11, `#!case TempFunctionPartialOrderingVariadic`).  Of two with packs, the
one whose pattern the other's takes is, `A*...` than `A...`, and one with a parameter before the pack
than one that is only a pack, `(T, A...)` than `(A...)` `#!case TempPackOrdering`.  Member function
templates whose parameters are pointers to member functions of different shapes, `void (M::*)()`,
`bool (M::*)()` and `void (M::*)(A*)`, are told apart as their arguments are deduced
`#!case TestCPP65GeneratorTemplateOverloads`.

When neither is more specialised the call is ambiguous and refused: `F(1, 1)` with `F(T, int)`
and `F(int, T)` `#!case TempFunctionOrderingAmbiguousRefused`.

Templates that no written call names are chosen in the same way ([`CCPPOverloads::BestTemplate`]):

- a constructor's: of `A(T)` and `A(T*)` a pointer takes the second, and of `A(U)` and
  `A(const A<U>&)` an object of another instance does `#!case TempOrderConstructors`;
- a conversion function's, by the types they convert to ([temp.deduct.partial] p3): of `operator T`
  and `operator T*`, the second gives a pointer `#!case TempOrderConversions`;
- an operator's, a member or not: of `operator*(T, S)` and `operator*(T*, S)` a pointer takes the
  second `#!case TempOrderOperators`.

The one chosen is then a candidate beside the functions that aren't templates, which are preferred
only where they take the operands as well.  Two templates that take them as well, neither more
specialised, are ambiguous (`#!case TempOrderOperatorAmbiguousRefused`,
`#!case TempOrderConstructorAmbiguousRefused`).

An object is taken as well by a parameter that is a value as by one that is a `const` reference
([Overloading](overloading.md#ranking-within-a-rank)), so of `f(U)` and `f(const W<U>&)` a `W<int>`
calls the second `#!case TempOrderValueAndReference`.

## Alias templates

<!-- tests TempAliasMemberOfInstance AliasTemplate TempAliasTemplates TempAliasSelfReferenceRefused TempDeduceThroughAlias
TempAliasNonDeduced TempAliasNonDeducedChosen TempAliasSubstitutionFailure -->

An alias declaration after `template<...>` declares an alias template, a name for a family of
types ([temp.alias] p1): `template<class T> using B = Box<T>;`, `using Ptr = T*;`,
`template<class T, int N> using Arr = T[N];` `#!case AliasTemplate`.  An alias template's name
with arguments is the type it names with the arguments put in ([temp.alias] p2): `B<int>` is
`Box<int>`, and an alias with a pack, `Tp<char>` of `Tup<T..., int>`, is `Tup<char, int>`
`#!case TempAliasTemplates`.  It may be declared in a class.  A function template's parameter
written through an alias is deduced as the type it names: `Read(Ptr<T> p)` from a `long*` gives
`T` as `long`, `Get(A<T>& a)` from a `V<int>`, and `Other(Second<int, U>* p)`, with an alias that
drops its first parameter, from a `V<char>*` `#!case TempDeduceThroughAlias`.  An alias of a type
that can't be deduced from, `using V = typename T::type;`, leaves `T` to be written or deduced
elsewhere: `f<B>(7)` calls `f(V<T> v)` `#!case TempAliasNonDeduced`, and rather than an `f(...)`
`#!case TempAliasNonDeducedChosen`.  A `T` with no `type` is a substitution failure
`#!case TempAliasSubstitutionFailure` ([SFINAE](#sfinae)).

A class template's member alias template
sees the arguments of the instance it is named through: with `template<class U> using R = T;` in
`A<T>`, `A<char>::R<int>` is `char` `#!case TempAliasMemberOfInstance`.

The type an alias template names doesn't name the alias template itself: `using A = S<A<T>>` is
refused ([temp.alias] p3, `#!case TempAliasSelfReferenceRefused`).

## Variable templates

<!-- tests VariableTemplate TempVariablePartialSpecialisation TempVariableTemplateStaticMember
TempMemberVariableTemplateOfClassTemplate TempMemberVariableTemplatePartialOutside
TempMemberVariableTemplatePartialInClassRefused TempVariableTemplateExtern
TempVariableTemplateExternTwiceRefused TempVariableTemplateSpecialisedOutside
TempVariableTemplateSpecialisedOutsideTwiceRefused -->

A variable declared after `template<...>` is a variable template, a variable for each list of
arguments ([temp] p1): `template<class T> constexpr T pi = T(3);`.  Each instance is a variable of
its own, which may be changed if it isn't `const`; an explicit specialisation,
`template<> constexpr int size<char> = 9;`, gives one instance another initialiser
`#!case VariableTemplate`.  A variable template is partially specialised as a class template is,
`template<class T> int gKind<T*> = 2;`, `template<class T, int N> int gKind<T[N]> = N;`
([temp.class.spec], `#!case TempVariablePartialSpecialisation`).

A variable template may be declared `extern`, `template<class T> extern T v;`, and used before it is
defined `#!case TempVariableTemplateExtern` ([`CCPPInstantiator::DefineVariableTemplate`]).  g++ 13
leaves such an instance undefined at the link; clang 18 defines it.  Two definitions after the
declaration are refused `#!case TempVariableTemplateExternTwiceRefused`, as clang refuses them.

One in a namespace may be specialised outside it by its qualified name,
`template<> int N::v<char> = 3;` and `template<class T> int N::v<T*> = 5;`
`#!case TempVariableTemplateSpecialisedOutside`, each once
`#!case TempVariableTemplateSpecialisedOutsideTwiceRefused`.

A variable template in a class is a static data member template ([temp] p1,
[temp.static] p1): `template<class T> static const int size = sizeof(T);`.  It may be defined
outside the class, `template<class T> T S::value = T(7);`, and partially specialised outside it,
`template<class T> int S::kind<T*> = 2;` `#!case TempVariableTemplateStaticMember`.

One of a class template is each instance's own, and sees the instance's arguments.  It is named in
the class, through an instance, an object, a pointer and a derived class.  It is defined outside with
both parameter lists, `template<class C> template<class T> T W<C>::value = ...;`
`#!case TempMemberVariableTemplateOfClassTemplate`.  It may be partially specialised outside the
class, naming the class's parameters its own way `#!case TempMemberVariableTemplatePartialOutside`.
A partial specialisation of it in the class is refused, as g++ refuses it
`#!case TempMemberVariableTemplatePartialInClassRefused`.

A variable template's instance, and a class template's static data member, may be explicitly
instantiated ([Explicit instantiation](#explicit-instantiation)).

## Name resolution

A name in a template is dependent when what it means depends on the template's parameters: a
type made from them, an expression whose type or value depends on them, a call one of whose
arguments does ([temp.dep] p1).  A name that isn't dependent is looked up, and bound, where the
template is defined; a dependent one is looked up again where the template is instantiated
([temp.res] p10, [temp.dep.res] p1).

### typename

<!-- tests TempResTypename TempResTypenameRequiredRefused DependentTypename
TempTypenameConstructsObject -->

A qualified name whose qualifier depends on a parameter isn't taken as a type unless `typename`
is written before it: `T::I x = 1;` is refused, as `T::I` is taken as a value
([temp.res] p2, p3, `#!case TempResTypenameRequiredRefused`), and `typename T::I` is a type
`#!case TempResTypename` `#!case DependentTypename`.  `typename` isn't needed where only a type can
be: a base, a constructor's initialiser of a base ([temp.res] p5), nor for a member of the current
instantiation, `A::Type` in `A`'s own members ([temp.dep.type] p1).  It may be written outside a
template too, `typename S::I i = 8;` `#!case TempResTypename`.

In an expression `typename T::X` begins an object of the type: `typename T::X()`,
`typename T::X(a)` and `typename T::X{a}`, the parentheses being the object's initialiser and
never a function's declarator ([expr.type.conv] p1, `#!case TempTypenameConstructsObject`).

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
parameters end with its declaration ([basic.scope.temp] p1), so they mean nothing in a member
defined outside it: with `template<class X> struct S`, an `X` in `template<class T> int S<T>::F()`
is refused as not declared (`#!case TempLocalClassParameterNameOutsideRefused`), and so is an
enclosing class template's name for its parameter in a member of its member class
(`#!case TempLocalEnclosingParameterNameOutsideRefused`).  A member of a partial specialisation
may then name a parameter as the primary template names another: with `template<class T> struct S`
and `template<template<class...> class T, class... A> struct S<T<A...>>`, `T<A...>` in the
specialisation's member defined outside it is an instance of the template template parameter
(`#!case TempLocalOutsideMemberOwnParameters`).  [`CCPPScope::Find`] searches the class and the
classes it is in ([`CCPPScope::FindInClasses`]), then the definition's template parameters, then
the namespaces the class is in `#!case TestCppParserOutsideMemberTemplateParameters`.

### Dependent bases

<!-- tests TempResDependentBase TempResDependentBaseNotFoundRefused -->

A base that depends on a template parameter isn't looked in by an unqualified name, in the
template's definition or its instances ([temp.dep] p3).  A base's member is named through
`this->v` or qualified, `B<T>::w`; `v` alone finds what is outside the class where the template
is defined, a global `v`, not the base's `#!case TempResDependentBase`, and when there is nothing
outside it is refused `#!case TempResDependentBaseNotFoundRefused`.  A using-declaration,
`using B<T>::v;`, brings the base's member into the class, and then `v` names it.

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
are defined, a class derived from it, a local class and a lambda `#!case TempInstanceBaseTypedef`;
for a member enumeration and its enumerators `#!case TempInstanceBaseEnum`, a nested class and a
member template of any kind `#!case TempInstanceBaseClass`, and a static member or constant
`#!case TempInstanceBaseStatic`.  The class may itself be a template or a specialisation of one, if
the base is the same for all its arguments `#!case TempInstanceBaseInTemplate`; and the base may be
an instance's nested class `#!case TempInstanceBaseMemberClass` or an instance of a partial
specialisation, whose member of the name it then is `#!case TempInstanceBasePartial`.  A name that
two different instances give is ambiguous ([class.member.lookup] p6), though the template declares
it once `#!case TempInstanceBasesAmbiguousRefused`.

The parser finds the template's member; the instance is the one among the bases of the classes the
name is written in, outwards ([`CCPPNames::BaseInstance`], [`CCPPNames::SurroundingClass`]), whose
bindings the member is then worked out with.

The name may be one that only a specialisation declares, explicit `#!case TempInstanceBaseExplicit`
or partial `#!case TempInstanceBasePartialMembers`:

```cpp
template<class T> struct A { typedef T X; };
template<class T> struct A<T*> { typedef T Y; };
struct E : A<char*> { Y y; };
```

The base's member hides what is declared outside the class.  Where the specialisation the base is of
has no such member, the name is what is declared outside, though another specialisation has one
`#!case TempInstanceBaseSpecialisedHides`, and is refused if nothing is
`#!case TempInstanceBaseNoSuchMemberRefused`.  One that another base has too is ambiguous
`#!case TempInstanceBaseSpecialisedAmbiguousRefused`.  A base that depends on a parameter isn't
looked in ([temp.dep] p3); an instance of the class that has it is
`#!case TempInstanceBaseDependentSpecialised`.  A nested class's members, wherever they are defined,
look in the bases of the class around it, and a base may be a specialisation's nested class or an
instance of its member template `#!case TempInstanceBaseNested`.

A base written as an explicit specialisation is, `A<long>`, has its members for the parser
([`CCPPParser::NamedMembers`]).  Which specialisation any other arguments choose isn't known until
the instance is made, so the parser takes such a name for what a specialisation declares, or what it
finds outside the class, and keeps it ([`CCPPParser::BaseMember`]); it is bound before the
declaration it is in is worked on ([`CCPPNames::BindBaseMembers`]).  A header's declaration with such
a name is parsed in each unit, not read as it was parsed before.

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
finds where the template is defined, and those argument dependent lookup finds both there and
where it is instantiated ([temp.dep.candidate] p1): `G(t)` with `t` an `N::X` calls an `N::G`
declared after the template `#!case TempResNonDependentBoundAtDefinition`, and `g(t)` with `t` an
`S` calls a global `g(S)` declared after `#!case TemplateLateLookup`.  An `int` argument has no
associated namespace, so a `G(int)` declared after the template isn't found and the call is
refused `#!case TempResDependentOrdinaryLookupRefused`.  With one declared before it, a class
template's functions call that one for an `int` `#!case LookupLaterClassTemplate`.  An operator is
found in the same way: one declared later in the operand's namespace is
`#!case LookupLaterInstanceArguments`, and one declared later elsewhere isn't
`#!case LookupLaterInstanceOtherNamespace`.

A template may be refused though it is never instantiated, if no argument could make it valid; a
dependent error is one only in an instance that is made ([temp.res] p8).  The compiler refuses an
undeclared name that isn't dependent, `Undeclared()` in a template never used
`#!case TempResNonDependentErrorRefused`.  It takes a member that a dependent object doesn't have,
`t.Missing()`, until an instance using it is made `#!case TempResDependentErrorNotInstantiated`.

It checks names only.  A template never instantiated whose body has an error of type that no
argument could mend is accepted, on purpose: `int* p = 1;`, or a call with too few arguments to a
function that isn't dependent.  [temp.res] p8 requires no diagnostic for these, and the template's
body is checked when an instance is made.  g++ refuses the call with too few arguments and takes
`int* p = 1;`.

### Friends declared in class templates

<!-- tests TempFriendInjectedNotFoundRefused -->

A friend function declared or defined in a class template isn't found by ordinary lookup outside
the class; argument dependent lookup with an instance of the class as an argument finds it
([temp.inject] p2).  `F()` of `friend int F()` defined in `A<T>`, called with no arguments, is
refused `#!case TempFriendInjectedNotFoundRefused`; `Get(A<char>(2))` finds the friend
`Get(const A&)` `#!case TempFriends`.

### Point of instantiation

<!-- tests TempFunctionTemplateDefinedLater TestCPPTemplatesInstanceSeesEndOfUnit
TempFunctionTemplateDeclaredAfterDefinition -->

An instance of a function template may be used where only the template's declaration is seen.  It
is then made from the definition that follows ([temp.point] p1, p8): `Early()` calls `Twice(2)`,
`Add(5)` and an operator template, all declared before it and defined after, with the default
arguments their declarations give `#!case TempFunctionTemplateDefinedLater`
`#!case TempMemberTemplateDefinedLater`.  When the template is defined,
[`CCPPInstantiator::DefineFunctionTemplate`] queues each instance that was called before.

A function template declared again after its definition is the same template, and its definition
keeps the default arguments the first declaration gave ([temp.over.link] p4, [dcl.fct.default] p4)
`#!case TempFunctionTemplateDeclaredAfterDefinition`.  They still count as the declaration's when
the unit is generated a second time ([Building a program](../inside.md#building-a-program)).

The compiler makes each function template's instances at the end of the unit, with every
declaration of the unit seen: [`CCPPUnit::GenerateQueued`] generates the queued functions after
the unit's declarations.  So a dependent call's argument dependent lookup sees the functions
declared before the end of the unit, also those after the call, which [temp.point] p8 allows.
`Value(t)` in `Get<N::X>`, used by `Early()`, calls an `N::Value` declared after `Early()`
`#!case TestCPPTemplatesInstanceSeesEndOfUnit`.  C++14 makes such a program ill-formed, with no
diagnostic required, as the point of instantiation just after `Early()` would find no `Value`;
g++ also finds it.

## Implicit instantiation

<!-- tests TempInstMembersOnDemand TempInstMemberUsedRefused TempInstCompleteRequiredRefused
TempInstUncalledMemberNotChecked TempInstCalledOnlyFromUncalledMember
TempInstUnevaluatedCallNotInstantiated TempInstCalledInstanceChecked TempRecursiveSpecialisation
TempInstStaticInClass* TempInstStaticConstexprFloat* TempInstStaticOutside*
TempInstVariableTemplateUsedRefused TempStaticArrayBound TempStaticArrayBoundKnown
TempStaticArrayBoundSpecialised TempStaticArrayBoundLater TempStaticArrayBoundUndefinedRefused
TempStaticArrayBoundElementRefused -->

A class template's instance is made when it must be complete, as when an object or a member of it
is used.  A pointer to it needs only the name, and doesn't make it ([temp.inst] p1): `Bad<int>* p`
is taken where `Bad<int>` would be refused, and `Bad<int> b;` is refused
`#!case TempInstMembersOnDemand` `#!case TempInstCompleteRequiredRefused`.

Making the class declares its members, but defines none of its member functions, static data
members' initialisers or default arguments: each is made when it is used ([temp.inst] p1-p3, p11).
So an error in a member function nothing calls, in a static member's initialiser nothing reads, or
in a default argument no call uses is no error `#!case TempInstMembersOnDemand`
`#!case TempInstUncalledMemberNotChecked`.  An error in a function that is called is one
`#!case TempInstMemberUsedRefused`.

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
  `#!case TempInstStaticOutsideUsedRefused`, one nothing declares, used in a member function that is
  called `#!case TempInstStaticOutsideNotDependentRefused`, a value of another type
  `#!case TempInstStaticOutsideTypeRefused`, or a class with no default constructor
  `#!case TempInstStaticOutsideConstructorRefused`.  Another member's definition that is made uses
  what it names `#!case TempInstStaticOutsideThroughAnotherRefused`.
- Not used, it isn't made: named only in `sizeof` or in a member function nothing calls
  `#!case TempInstStaticOutsideUnusedValid`.
- A nested class's member is made the same way `#!case TempInstStaticOutsideNested`, and so is a
  variable template's instance `#!case TempInstVariableTemplateUsedRefused`.

A static member that is an array may be declared without its bound, `static const T a[];`, which its
definition gives, `template<class T> const T X<T>::a[] = { 1, 2 };` ([dcl.array] p3)
`#!case TempStaticArrayBound`:

- The member may be used before the definition is seen `#!case TempStaticArrayBoundLater`, but its type
  is incomplete until then, so `sizeof(X<int>::a)` is refused
  `#!case TempStaticArrayBoundUndefinedRefused`.
- After it the bound is known: to `sizeof`, a range `for` and a parameter `const T (&)[N]`
  `#!case TempStaticArrayBoundKnown` ([`CCPPInstantiator::CompleteStaticArray`]).
- An explicit specialisation gives its own `#!case TempStaticArrayBoundSpecialised`.
- What is wrong in the definition is an error as any other's
  `#!case TempStaticArrayBoundElementRefused`.

A function template's instance is made when a call that is evaluated needs its definition
([temp.inst] p3).  One called only from a member function that isn't made isn't made either
`#!case TempInstCalledOnlyFromUncalledMember`, and a call in `sizeof` makes nothing
`#!case TempInstUnevaluatedCallNotInstantiated`; instances called from a used member function and
from `main` are made and checked `#!case TempInstCalledInstanceChecked`.  An instance may make
others, as `Fact<N>` uses `Fact<N - 1>`, ended by an explicit specialisation `Fact<0>`
`#!case TempRecursiveSpecialisation`.  A virtual member function of an instance whose objects are
made is made with the class's vtable.

### Types each instance owns

<!-- tests TempMemberEnumEachInstance TempMemberEnumThroughInstance TempMemberEnumMemberClass
TempMemberEnumOverloads TempMemberEnumOtherInstanceOverload TempMemberEnumOtherInstanceRefused
TempMemberEnumInFunctions TempMemberEnumDecltype TempMemberEnumTemplateArgument
TempLocalEnumEachInstance TempLocalEnumTemplateArgument TempLocalClassEachInstance
TempLocalClassMemberFunctions TempLocalClassNestedTypes TempLocalClassTemplateArgument
TempLocalClassReturned TempLocalClassOtherInstanceRefused -->

A member enumeration of a class template, and one of its member classes, is a type of each
instance's own, with the underlying type the instance's arguments give it: `enum class E : T` is
1 byte in `S<char>` and `sizeof(long)` in `S<long>` ([temp.inst] p1, [dcl.enum] p5)
`#!case TempMemberEnumEachInstance` `#!case TempMemberEnumMemberClass`.  It and its enumerators are
named through the instance, `S<long>::E::A`, `S<char>::B`, without any other part of the instance
being made `#!case TempMemberEnumThroughInstance`, and through `decltype` of an object of it
`#!case TempMemberEnumDecltype`.  Its values may depend on the arguments, and the instance's
static functions return it `#!case TempMemberEnumInFunctions`.

Two instances' member enumerations are two types: functions taking each overload one another
`#!case TempMemberEnumOverloads`; one taking `S<char>::K` isn't called with an `S<long>::K`, which
goes to a template instead `#!case TempMemberEnumOtherInstanceOverload`; converting one to the
other is refused `#!case TempMemberEnumOtherInstanceRefused`; and each is a template argument of
its own, with an instance of its own `#!case TempMemberEnumTemplateArgument`.

A class or enumeration local to a function template, or to a class template's member function,
is likewise each instance's own ([class.local] p1): `struct L { T t; }` is 1 byte in `Size<char>`
`#!case TempLocalClassEachInstance` `#!case TempLocalEnumEachInstance`.  So:

- Its member functions, static, virtual or naming `T`, are the instance's, and use the instance's
  static locals `#!case TempLocalClassMemberFunctions`.
- Classes and enumerations nested in it are the instance's `#!case TempLocalClassNestedTypes`.
- Two instances' local types are two template arguments `#!case TempLocalClassTemplateArgument`
  `#!case TempLocalEnumTemplateArgument`.
- A function template declared `auto` returns its instance's own local class
  ([dcl.spec.auto] p2, `#!case TempLocalClassReturned`).
- Initialising one instance's local class from another's is refused
  `#!case TempLocalClassOtherInstanceRefused`.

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
- a class template's member function, `template int B<int>::K();` `#!case TempExplicitInstantiation`;
- a member template's, `template int A::f<int>(int);` or `template int A::f(char);`
  `#!case TempExplicitInstantiationMembers`;
- a variable template's, `template int gtValue<int>;`;
- a class template's static data member, `template int S<int>::siValue;`
  `#!case TempExplicitInstantiationVariables`.

A variable's explicit instantiation defines it in the unit whether it is used or not, in a COMDAT
section as an implicit instance is.  Its type is the one the declaration gives ([temp.explicit] p3):
`template long gtValue<int>;` is refused, which g++ takes
`#!case TestCPPTemplatesExplicitVariableTypeRefused`.  An explicit instantiation of a static data
member the class template doesn't have is refused too
`#!case TempExplicitInstantiationStaticNotMemberRefused`.

A member template's class may be a class template's instance, `template int S<char>::f<short>(short);`
`#!case TempExplicitInstantiationMembersInstance`, a class in a namespace or in another class
`#!case TempExplicitInstantiationMembersNested`, and the template may be private
`#!case TempExplicitInstantiationMembersPrivate`.  It may be defined outside its class
`#!case TempExplicitInstantiationMembersOutside`, and be a constructor's, an operator function's or a
conversion function's `#!case TempExplicitInstantiationMembersSpecial`.  Of two that have an
instance of the type the more specialised is taken
`#!case TempExplicitInstantiationMembersOverloads`.  A static data member template's instance is
made in the same way as a variable template's `#!case TempExplicitInstantiationMembersVariable`.

The declaration's type must be the instance's.  So these are refused: a name the class has no
template of `#!case TempExplicitInstantiationMembersNoneRefused`, other parameters
`#!case TempExplicitInstantiationMembersTypeRefused`, another result
`#!case TempExplicitInstantiationMembersResultRefused`, no `const` where the template has it
`#!case TempExplicitInstantiationMembersConstRefused`, and a member function that is no template's
`#!case TempExplicitInstantiationMembersPlainRefused`.

A class's explicit instantiation makes every member that is defined, called or not
([temp.explicit] p8).  So an error in a member nothing calls is then an error
`#!case TempExplicitInstantiationAllMembersRefused`, and every function of the instance is written
in the unit's assembly `#!case TestCPP65GeneratorExternTemplates`.

A specialisation is explicitly instantiated once: two of `H<int>` in a unit are refused
([temp.spec] p5, `#!case TempExplicitInstantiationTwiceRefused`), and so are two of a variable's
`#!case TempExplicitInstantiationVariableTwiceRefused` and a member template's
`#!case TempExplicitInstantiationMembersTwiceRefused`.  An explicit instantiation of an instance
already made, or of an explicit specialisation declared before it, is taken ([temp.explicit] p5).
The template must be defined: an explicit instantiation of a class template that is only declared
is refused ([temp.explicit] p4, `#!case TempExplicitInstantiationUndefinedRefused`).

`extern template` declares an explicit instantiation without making it: another unit's explicit
instantiation makes the instance's functions, and this unit calls them
([temp.explicit] p2, p10).  The unit then writes none of the instance's functions but those that
are `inline`, `constexpr` or defined in the class.  A vtable that an extern class's constructor
writes names its virtual functions, which are the other unit's.  An explicit instantiation after
the `extern template` in the same unit makes them after all ([temp.explicit] p11)
`#!case ExternTemplate` `#!case TestCPP65GeneratorExternTemplates`.

With `extern template struct SBox<int>;` and `extern template int Twice<int>(int);`, a unit that
uses them leaves `_SBox__T_i__Get`, `_SBox__T_i__Kind` and `_Twice__T_i__Fi` to be found when it is
linked.  It writes `Thrice<int>` (inline) and `Square<int>` (constexpr) itself.

A unit that declares an `extern template`, linked with no unit that makes the instance, fails to
link: the instance's functions are missing, `_SBox__T_i__Get` and `_Twice__T_i__Fi` on both
processors ([temp.explicit] p11 requires no diagnostic,
`#!case TestCPPTemplatesExternTemplateUnlinked`).

An `extern template` of a variable is taken, but a unit that uses the variable still defines it.
It defines it in a COMDAT section, which the link makes one with the explicit instantiation's
`#!case TempExplicitInstantiationVariables`.

The functions of an explicitly instantiated class are written in the order they are defined, as
a class's that isn't a template are, also when one was called before its definition was seen
`#!case TestCPP65GeneratorExternTemplates`.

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

`template<>` followed by a declaration gives one instance a definition of its own
([temp.expl.spec] p1): of a class template, `template<> struct A<int> { ... };`; of a function
template, its arguments given or deduced, `template<> int H<char>(char)`, `template<> int H(long)`;
of a class template's member function, `template<> int B<int>::K()`; of a member template of an
instance, `template<> template<> int B<int>::M<char>(char)`; of a static data member,
`template<> int S<int>::k = 5;`; and of a variable template ([temp.expl.spec] p13-p15)
`#!case TempExplicitSpecialisations` `#!case FunctionSpecialisation` `#!case MemberSpecialisation`
`#!case TempStaticMemberExplicitSpecialisation`.  Other instances keep the template's definition.

An explicit specialisation of a class template is a class of its own: it has only the members it
declares, and a primary template's member called on it is refused ([temp.expl.spec] p5,
`#!case TempExplicitSpecialisationNoPrimaryMemberRefused`).  Its typedefs and enumerators are its
own, also when named through a typedef of the instance, `C::e` with `typedef A<0> C;`
`#!case TestCPP65IRSpecialisationMembers`.

An explicit specialisation isn't written among a class's members ([temp.expl.spec] p2): one there is
refused ([`CCPPParser::CheckSpecialisesInNamespace`]), of a class template
`#!case TempSpecialisedInClassClassRefused`, a function template
`#!case TempSpecialisedInClassFunctionRefused` `#!case TempSpecialisedInClassDeclaredRefused` and a
variable template `#!case TempSpecialisedInClassVariableRefused`, in a class template that nothing
uses `#!case TempSpecialisedInClassTemplateRefused` and of a friend
`#!case TempSpecialisedInClassFriendRefused`.  Later standards take it.  An explicit instantiation
there is refused as well ([temp.explicit] p3, `#!case TempInstantiatedInClassRefused`).  A member
template's is written after the class `#!case TempSpecialisedOutsideClass`, and a partial
specialisation may be in it `#!case TempPartialSpecialisedInClass`.

An explicit specialisation is declared in a namespace that encloses the template: in the
template's own namespace `#!case TemplateSpecialisedInNamespace`, and not in another
`#!case TempExplicitSpecialisationOtherNamespaceRefused` ([temp.expl.spec] p2).  It is declared
before any use that would make the instance from the template: one after a call that used the
template's instance is refused ([temp.expl.spec] p6,
`#!case TempExplicitSpecialisationAfterUseRefused`).  An explicit specialisation of a function
template, or of a class template's member function, has no default arguments
([temp.expl.spec] p19, `#!case TempExplicitSpecialisationDefaultArgumentRefused`,
`#!case TempMemberSpecialisationDefaultArgumentRefused`).  A call to one takes the default
arguments of its template ([temp.expl.spec] p21, `#!case TempSpecialisesDefaultArguments`).

Where function templates are overloaded, an explicit specialisation is of the one that has an
instance of its type, with the arguments written and those deduced from its parameters
([temp.deduct.decl] p1, [`CCPPOverloads::DeclaredTemplate`]).  Where several have one, it is of the
most specialised: with `f(T)` and `f(T*)`, `template<> int f(char*)` is of `f(T*)` and
`template<> int f<char*>(char*)` of `f(T)` `#!case TempSpecialisesMostSpecialised`.  With `f(T&)`
and `f(const T&)`, `const` tells which `#!case TempSpecialisesConstReference`.  An argument may be
deduced from the type returned alone, `template<> int g()` of `template<class T> T g()`, and a
conversion function's from the type it converts to `#!case TempSpecialisesByReturn`.  The template
may be in a namespace `#!case TempSpecialisesInNamespace`, an operator
`#!case TempSpecialisesOperator`, or a member of a class or of an instance, a constructor among them
`#!case TempSpecialisesMember`.  An explicit instantiation finds its template in the same way.

A specialisation that is of none is refused, "The explicit specialisation is of no function template
declared before it" ([temp.deduct.decl] p2): with other parameters
`#!case TempSpecialisesNoneRefused`, returning another type `#!case TempSpecialisesNoneReturnRefused`,
not what its written arguments make it `#!case TempSpecialisesNoneArgumentsRefused`, or a member
`#!case TempSpecialisesNoMemberRefused`.

A declaration outside a class begins with one `template<...>` for each part of its name that has
template arguments, outermost first, and with its own if it is a template ([temp.expl.spec] p5,
p16, [temp.mem] p1): the parameters where the part names them, and `template<>` where it is an
instance.  None is written for an explicit specialisation, or for what it is a member of
`#!case TempHeadsOfSpecialisedClassMembers`.  These are refused ([`CCPPTemplateHeads::Check`]):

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

A function's explicit specialisation may be declared first and defined later, `template<> int f(int);`
([temp.expl.spec] p6, `#!case TempSpecialisationDeclared`).  A call after the declaration calls the
specialisation, never the template's instance:

- The function may be a template's, its arguments written `#!case TempSpecialisationDeclaredWritten`
  or deduced among overloads `#!case TempSpecialisationDeclaredOverloads`, an operator's
  `#!case TempSpecialisationDeclaredOperator` or a namespace's
  `#!case TempSpecialisationDeclaredNamespace`.
- It may be a class template's member function `#!case TempSpecialisationDeclaredMember`, a
  constructor, a destructor or a static one `#!case TempSpecialisationDeclaredSpecial`, or a member
  template's, of a class `#!case TempSpecialisationDeclaredMemberTemplate` or of an instance
  `#!case TempSpecialisationDeclaredInstanceTemplate`.
- It may be declared more than once, and before the template is defined
  `#!case TempSpecialisationDeclaredTwice`; be `inline` `#!case TempSpecialisationDeclaredAddress` or
  `constexpr` `#!case TempSpecialisationDeclaredConstexpr`; and take the template's default arguments
  `#!case TempSpecialisationDeclaredDefault`.
- One that nothing calls need not be defined `#!case TempSpecialisationDeclaredUnused`.
- A class template's static member is declared so without an initialiser,
  `template<> int H<long>::s;`, and defined with one, `= 5;` `#!case TempSpecialisationDeclaredStatic`
  ([temp.expl.spec] p13).  One nothing names need not be defined
  `#!case TempSpecialisationDeclaredStaticUnused`, and two definitions are refused
  `#!case TempSpecialisationDeclaredStaticTwiceRefused`.

The declaration is refused as a definition is: after a use that made the template's instance
`#!case TempSpecialisationDeclaredAfterUseRefused`, or of no template
`#!case TempSpecialisationDeclaredNoneRefused`.  Two definitions are refused
`#!case TempSpecialisationDeclaredTwiceDefinedRefused`.

So a header may declare a specialisation that one source file defines.  A unit that only declares it
calls it by its label and writes nothing.  The unit that defines it writes it whether anything there
calls it or not, unless it is `inline` or `constexpr` ([`CCPPInstantiator::DefineDeclaredSpecialisation`]).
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
([basic.def.odr] p1, [temp.expl.spec] p5).  A second definition is refused: "The class is defined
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

A declaration before the definition, another overload, and a specialisation for other arguments
are no second definition: `B<const T>` isn't `B<volatile T>`, and `B<const T*>` isn't
`B<T* const>` `#!case TempDefinedOnce`.  Which it is, `CCPPTemplateDefinitions` finds by a key it
writes for each definition: the name, a function's parameters and a member template's own
`template<...>` and the type it returns, with each template parameter named by its place.

g++ 13 takes a second definition of one instance's member function template and uses the last;
clang 18 refuses it, as the compiler does.

## Function template specialisations

A function template's instance is named by the template's name with its arguments given, deduced
from a call or from the type it is converted to, or taken from the parameters' defaults; every
parameter must end up with an argument ([temp.fct.spec] p1, [temp.deduct] p1).

### Explicit arguments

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
- It is named so in an explicit specialisation (`#!case TempNamesOperatorSpecialisation`), of an inline
  namespace's from outside it too (`#!case TempNamesOperatorInlineNamespace`), an explicit
  instantiation (`#!case TempNamesOperatorInstantiation`) and a friend, `friend int
  operator+<>(V<int>, int);` among them (`#!case TempNamesOperatorFriend`).
- One of an operator that is no template is refused (`#!case TempNamesOperatorNoTemplateRefused`), and
  so is a friend whose type no instance for the arguments has
  (`#!case TempNamesOperatorFriendRefused`).

### Deduction from a call

<!-- tests TempDeductionFromCall TempDeductionFromCallArrayReference TempDeductionConflictRefused
TempDeductionBracedListRefused TempDeductionInitializerList TestCPP65IRConstDeduction TestCPPDeduction ArrayBoundDeduced
TempDeductionConflictPointerAndInteger TempDeductionConflictPointerAndIntegerRefused
TempDeductionReferenceToPointer TempDeductionReferenceToPointerChosen
TempDeductionReferenceToPointerRefused TempDeductionOverloadSet TempDeductionOverloadSetStatic
TempDeductionOverloadSetRefused TempPackPattern* TempPackNotLastRefused TempPackOneOfListRefused -->

Each function parameter whose type names a template parameter is compared with its argument's
type, and the template parameters deduced so that the two are the same ([temp.deduct.call] p1,
p4) `#!case TestCPPDeduction`.  Before the comparison ([temp.deduct.call] p2, p3):

- when the parameter isn't a reference, an array argument is its first element's pointer, a
  function its pointer, and the argument's top-level `const` and `volatile` are dropped:
  `Val(T)` from an `int[2]` gives `int*`, `Fn(T)` from a function `int (*)(int)`, `NoConst(T)`
  from a `const int` gives `int` `#!case TempDeductionFromCall`;
- a parameter's own top-level qualifiers are ignored, and a reference parameter is compared as
  the type it refers to, so `const` stays on the argument: `Ref(T&)` from a `const int` gives
  `const int`, `ByConstReference(const T&)` gives `int` `#!case TestCPP65IRConstDeduction`; an
  array stays an array, `Ref(T&)` from an `int[3]` giving `int[3]` and `ConstRef(const T&)` from a
  `const int[2]` `int[2]`, so `Swap(T&, T&)` and `Swap(T (&)[N], T (&)[N])` both take two arrays,
  and the second, more specialised, is called, as `ByValue(T (&)[N])` is before `ByValue(T)`
  `#!case TempDeductionFromCallArrayReference`;
- so a reference to a pointer, `T*&`, `T* const&` or `T*&&`, takes `T` from what the argument
  points to: `Swap(T*&, T*&)` from two `int*` gives `int` `#!case TempDeductionReferenceToPointer`.
  `T*&` is more specialised than `T&` and is called for a pointer
  `#!case TempDeductionReferenceToPointerChosen`; an array has no pointer to take it from
  `#!case TempDeductionReferenceToPointerRefused`;
- a forwarding reference, `T&&` with `T` the function template's own parameter, from an lvalue
  makes `T` an lvalue reference ([Forwarding references](#forwarding-references)).

The argument's type may differ from the parameter's after deduction in three ways only
([temp.deduct.call] p4): the parameter may add `const` or `volatile` to what a pointer or
reference refers to, `ByConstPointer(const T*)` from a `const int*` giving `int`; a qualification
conversion; or the argument may be of a class derived from the parameter's class template
instance, `Base(B<T>&)` from a `D : B<long>` giving `long` `#!case TempDeductionFromCall`
`#!case TestCPPDeduction`.  An array bound is deduced through a reference to an array,
`len(T (&)[N])` with `N` an `unsigned long` `#!case ArrayBoundDeduced`.

A parameter deduced from two arguments takes one type from both: `F(T, T)` called with an `int`
and a `long` deduces nothing and is refused ([temp.deduct.type] p2,
`#!case TempDeductionConflictRefused`).  `g(T* p, T t)` with an `int**` and `0` deduces `T` as
`int*` and as `int`, which is no deduction: the template isn't a candidate, `g(...)` is called
`#!case TempDeductionConflictPointerAndInteger`, and with no other candidate the call is refused
`#!case TempDeductionConflictPointerAndIntegerRefused`.

A braced list deduces nothing for a parameter `T`, and the call is refused
`#!case TempDeductionBracedListRefused`; for a parameter `std::initializer_list<T>` it deduces
`T` from its elements, which are all of one type ([temp.deduct.call] p1,
`#!case TempDeductionInitializerList`).  An argument with nothing to deduce in its parameter is
converted to it as any function's is.

An overloaded function's name, `f`, `&f` or `&Class::f`, is the one overload its parameter can be
deduced from ([temp.deduct.call] p6): `F(bool (M::*)())` from `&B::T` takes `T()` and not
`T(unsigned)` `#!case TempDeductionOverloadSet`, or a static member function, for a
parameter that is a pointer to a function `#!case TempDeductionOverloadSetStatic`.  With two such
overloads nothing is deduced, and `F(R (*)(A))` from a `g(int)` and a `g(char*)` is refused
`#!case TempDeductionOverloadSetRefused`.  [`CCPPDeduction::OverloadFor`] tries each overload.

A function parameter pack that is the last parameter takes the arguments left, and its pattern is
compared with each ([temp.deduct.call] p1, [`CCPPDeduction::DeducePack`]).  The pattern may be any
that a single parameter's type may be: `A*...` called with an `int*` and a `const char*` makes `A`
`int` and `const char`, and `A**`, `const Box<A>&`, `A (&)[3]`, `R (*)(int)` and `A X::*` are the
same `#!case TempPackPatternDeduced`.  It may deduce several packs together, one of values among
them, `Pair<A, B>...` and `T (&...)[N]`; and `Tuple<H, T...>` or `Tuple<T*...>` takes an instance's
list `#!case TempPackPatternSeveral`.  Arguments written for the pack are its first elements, and the
rest are deduced ([temp.arg.explicit] p9, `#!case TempPackPatternExplicit`).  Refused are:

- an argument that isn't of the pattern, `F(&i, 3)` `#!case TempPackPatternMismatchRefused`, or whose
  `const` the pattern doesn't take `#!case TempPackPatternConstRefused`;
- a parameter beside the pack that two arguments make different, the `T` of `T A::*...`
  `#!case TempPackPatternConflictRefused`, and a pack deduced from two places that aren't the same
  `#!case TempPackPatternTwiceRefused`;
- an argument for a pack that isn't the last parameter, which isn't deduced
  `#!case TempPackNotLastRefused`;
- a list of two for `Tuple<T>` `#!case TempPackOneOfListRefused`.

### Forwarding references

<!-- tests ForwardingDeduction ForwardingCopies PerfectForwarding ForwardingPack
TestCPP65ForwardingReferences -->

A parameter `T&&`, with `T` the function template's parameter and no `const`, is a forwarding
reference: from an lvalue of type `A`, `T` is `A&`, so the parameter is `A&` by reference
collapsing; from an rvalue, `T` is `A` and the parameter `A&&` ([temp.deduct.call] p3,
`#!case ForwardingDeduction`).  So `T x = t;` in it copies an rvalue argument and binds a
reference to an lvalue one `#!case ForwardingCopies`.  `Forward<T>(t)`, a cast to `T&&`, passes the
argument on as it was given, an lvalue, a `const` lvalue or an rvalue each reaching its own
overload `#!case PerfectForwarding`, and a pack of them, `P(Forward<A>(a)...)`, passes each
argument on as its own `#!case ForwardingPack`.

`#!case TestCPP65ForwardingReferences` passes every kind of argument through `Args&&... args`, as
a class's `Init` called by a function template would be, and checks each gives what C++ gives:
lvalues and `const` lvalues, literals, results of calls, enumerators, string literals (taking
the `const char*` overload), arrays and functions (decaying where the final parameter is a
pointer), objects by value, by reference and by `const` reference, temporaries (destroyed at the
end of the full-expression), empty packs, two layers of forwarding, member templates, and
reference collapsing.  A function that isn't a template still refuses an rvalue for a reference
that isn't `const`, and an array for a reference to a pointer.

### Deduction from a type

<!-- tests TempDeductionFromTypes TempFunctionReferenceDeduced TempDeduceTemplateTemplate
TempPackInFunctionTypeConflictRefused TempPackInFunctionTypesConflictRefused
TempDeductionNonDeducedContext
TempDeductionNonDeducedRefused TempDeductionTemplateArgumentForm
TempDeductionTemplateArgumentFormRefused TempDeductionPartialSpecialisationInstance
TempDeductionPartialSpecialisationInstanceRefused TempDeductionPointerForms -->

A parameter's type is taken apart along the argument's: `T` may be deduced from inside a pointer,
reference, array, function type, pointer to member or template instance ([temp.deduct.type] p8)
`#!case TempDeductionFromTypes`:

| Parameter | Argument | Deduced |
|---|---|---|
| `const char (&)[N]` | `"abc"` | `N` is 4 |
| `R (*)(A)`, `R (&)(A)` | `long Fn(char)` | `R` is `long`, `A` is `char` |
| `const Arr<T, N>&` | `Arr<int, 3>` | `T` is `int`, `N` is 3 |
| `M C::*` | `&S::m` | `C` is `S`, `M` is `int` |
| `T (&)[N]` | `double[2][3]` | `T` is `double[3]`, `N` is 2 |
| `C<T>&`, `template<class> class C` | `V<int>` | `C` is `V`, `T` is `int` |
| `C* p, int (C::*f)()` | `&s, &S::M` | `C` is `S` |

A template template parameter is deduced from an instance: `Get(C<T>& c)` from a `V<int>` gives
`C` as `V`, and `Rebind` returns `C<T*>` `#!case TempDeduceTemplateTemplate`.  A non-type
parameter deduced from an instance, `Count(A<N>& a)`, takes the instance's value
`#!case TestCPPDeduction`.  A reference to a function takes the function or what a pointer to one
points to, and `T&` of a function makes `T` the function's type
`#!case TempFunctionReferenceDeduced`.  A pack in a function type, `R (*)(P...)`, takes the rest
of the function's parameters; if it is deduced twice, `C(R (*r)(P...), P... p)`, the two must be the
same types (`#!case TempPackInFunctionTypeConflictRefused`,
`#!case TempPackInFunctionTypesConflictRefused`).

The forms may be combined ([`CCPPDeduction::PatternArgument`]): a reference to such a pointer,
`R (*&)(int)` or `T S::*&`, one that is `const`, `R (*const&)(int)`, and in a class template's member
template the class's own parameter, `R (*)(X)`.  `R (*)(void)` is `R (*)()`, in a specialisation's
arguments too `#!case TempDeductionPointerForms`.

An argument's template arguments are compared with the parameter's form: `A<T*>` from an
`A<int*>` gives `T` as `int`, and from an `A<int>` deduces nothing, refused when there is no other
candidate ([temp.deduct.type] p9, `#!case TempDeductionTemplateArgumentForm`,
`#!case TempDeductionTemplateArgumentFormRefused`).  An instance of a partial specialisation is
the class template's instance for its arguments: `S<int*>` deduces `S<T>`'s `T` as `int*` and
`S<T*>`'s as `int`, and of two templates taking `S<T>*` and `S<T*>*` the second is more
specialised `#!case TempDeductionPartialSpecialisationInstance`; a second parameter `T` then must
agree, and a literal `1` doesn't `#!case TempDeductionPartialSpecialisationInstanceRefused`.

A template parameter that appears only in a qualifier, `typename Id<T>::Type`, isn't deduced
there: a non-deduced context ([temp.deduct.type] p4, p5).  It is deduced from another parameter,
`F(T a, typename Id<T>::Type b)`, or given, `G<int>(2.5)`, and the argument is then converted to
the type `#!case TempDeductionNonDeducedContext`; with neither the call is refused
`#!case TempDeductionNonDeducedRefused`.  The expression in a `decltype` and a non-type
argument that is an expression of a parameter are non-deduced too.

### Conversion function templates

<!-- tests TempConversionFunctionTemplateDeduction -->

A conversion function template's argument is deduced from the type converted to
([temp.deduct.conv] p1): `char c = s;` calls `operator char`, `long l = s;` `operator long`,
`double d = s;` `operator double` `#!case TempConversionFunctionTemplateDeduction`.  A member
function that isn't a template, and takes the argument as it is, is chosen before a member
template; the template's instance is used for an argument the function doesn't take, as
`s * &i` with `operator*(int)` and `template<class T> operator*(T*)`
`#!case TestCPP65GeneratorDependentMembers`.

### SFINAE

<!-- tests TempSfinae TempSfinaeBodyErrorRefused Sfinae SfinaeMemberDetection SfinaeDefaultArgument
TempSfinaeDefaultedParameter -->

Once the arguments are deduced, they are put into the function's type and the template's
parameters' defaults.  If that gives a type or expression that would be an error, deduction fails
and the template is no candidate for the call; that is no error ([temp.deduct] p8)
`#!case TempSfinae`.  These failures are soft, each passing the template over:

| Where | Example | Case |
|---|---|---|
| A parameter's type | `F(typename T::Type)` for a `T` with no `Type` | `#!case TempSfinae` |
| The type of a parameter left to its default argument | `F(T t, typename T::X* = 0)`, `F(T t, decltype(t.m)* = 0)` | `#!case TempSfinaeDefaultedParameter` |
| The return type | `typename EnableIf<sizeof(T) == 1, int>::Type G(T)` | `#!case Sfinae` |
| A trailing return type | `auto H(T t) -> decltype(t.m, 8)` | `#!case TempSfinae` |
| A default template argument | `class = typename EnableIf<(sizeof(T) > 1)>::Type` | `#!case SfinaeDefaultArgument` |
| An explicit argument's type | `test<T>(0)` with `int U::*` for a `U` that is no class | `#!case SfinaeMemberDetection` |
| A partial specialisation's pattern | `HasType<T, Void<typename T::Type>>` | `#!case TempSpecialisationNonDeduced` |

An error in the function's body is no substitution failure: it is found when the instance is
made, after the template was chosen, and is an error `#!case TempSfinaeBodyErrorRefused`.

The compiler tries the template's type with its diagnostics held back, and any error in that
trial is a soft failure: also one that C++14 makes a hard error, outside the immediate context of
the substitution, such as a `static_assert` failing in a class template instance the return type
names ([Where the compiler differs](#where-the-compiler-differs)).  One error C++14 makes soft is
hard: an array bound that is zero or negative in a parameter's type is refused.

#### Access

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
`template<class T> int f(typename T::P* p)` over `#!case TempAccessParameter`.  It may be named
anywhere in the declaration:

- In a parameter: a type, an enum `#!case TempAccessEnum`, a class template
  `#!case TempAccessClassTemplate`, a static member in `sizeof` `#!case TempAccessSizeof`, or a
  constant in an array's bound or a template's argument `#!case TempAccessArrayBound`; of one of two
  overloads `#!case TempAccessOverloads`, or of a constructor `#!case TempAccessConstructorTemplate`.
- In what the function returns or in a template parameter's default
  `#!case TempAccessDefaultArgument` `#!case TempAccessDefaultConstant`.
- In `decltype`: a member function called `#!case TempAccessDecltypeCall`, a static member
  `#!case TempAccessDecltypeStatic`, a default constructor `#!case TempAccessConstructor` or a copy
  constructor `#!case TempAccessCopyConstructor`.
- In an alias template the declaration names `#!case TempAccessAlias`, and in a partial
  specialisation's pattern `#!case TempAccessPartialSpecialisation`.

So a trait can ask whether a class has a public `type` `#!case TempAccessDetection`, and each call
with the same arguments gets the same answer `#!case TempAccessRepeated`.  A type is as private as
the base it comes from `#!case TempAccessPrivateBase` or the `using` declaration that brings it
`#!case TempAccessUsingDeclaration`.  An object of a private type may still be passed, and its
public members used `#!case TempAccessUnnamedType`.

What names the member is the template, not the function that calls it
`#!case TempAccessCaller` `#!case TempAccessCallerDefault`.  A template that is a friend may name it
`#!case TempAccessFriendTemplate` `#!case TempAccessFriendReturn`, and so may a member template of
the class `#!case TempAccessMemberTemplate`, one of a derived class for a protected member
`#!case TempAccessProtected`, and an instance of a friend class template
`#!case TempAccessFriendInstance`.

With no other function to call, the call is refused `#!case TempAccessNoOtherRefused`
`#!case TempAccessReturnRefused`, as are the address of the instance
`#!case TempAccessAddressRefused` and its explicit instantiation
`#!case TempAccessInstantiationRefused`.  Outside a declaration the arguments are being put into, a
private member is an error: in a class template's instance `#!case TempAccessInstanceMemberRefused`
`#!case TempAccessInstanceConstantRefused`, or in a function's body
`#!case TempAccessDecltypeMemberRefused`.

`decltype(T::m)` names a member that isn't static with no object, as it isn't evaluated
([expr.prim.general] p13, `#!case TempDecltypeMember`), and a `T` with no `m` is a substitution
failure `#!case TempDecltypeMemberMissing`.

### Overload resolution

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
`f(const void* p, T n)` with an `int` `#!case TemplateOrFunction`.  How conversions are ranked is
on [Overloading](overloading.md).

## Limits

<!-- tests TestCPPOptionsInstantiationDepth -->

The depth to which instances may make others is left to the implementation ([temp.inst] p17), as
is what an instantiation that never ends does.  The compiler allows 1024: an instance needed by
code that isn't a template's is 1 deep, and one needed by an instance's definition or body one
deeper than it.  A member function of a class template's instance, and a class inside one, is as
deep as the instance.  The compile option [`CCPPCompileOptions::muiInstantiationDepth`] sets
another limit.  Past it the instance isn't made, and the error names the instances that needed it,
the nearest eight and the first:

```text
Template instances need one another more than 10 deep (the instantiation depth option): an
instance of D, needed by D<9>, needed by D<8>, ..., needed by D<0>
```

So an instantiation that never ends stops: a class template deriving from its next instance,
`template<int N> struct D : D<N + 1> { };`, a function template calling its next instance,
`F<N + 1>()`, and a member function calling its next instance's
(`#!case TestCPPOptionsInstantiationDepth`).  Recursion that ends is limited by time and memory as
well: 500 levels of a function or a base take a fraction of a second.

A recursion through a class's constant member, `enum { V = 1 + D<N - 1>::V };` or
`static const int V = ...`, is slow: its time and memory grow about fourfold to fivefold for each
level.  Eight levels take about 6 seconds and 600 MB, nine about 30 seconds and 2.8 GB; five, as
`#!case TempRecursiveSpecialisation` has, take 0.2 seconds (compiled for both processors and
checked, TestCppCompiler65Lib Release x64, 2026-12-22).

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [temp.inst] p17 | The limit on the depth of recursive instantiation; an infinite recursion is undefined | 1024, or what the compile option sets; past it an error naming the chain ([Limits](#limits)) |
| [temp.res] p8 | A template no argument could make valid, never instantiated: no diagnostic required | Refused for an undeclared name that isn't dependent; other such errors are accepted ([Two-phase lookup](#two-phase-lookup)) |
| [temp.point] p8 | Which of a function template instance's points of instantiation is used: the end of the unit is one | The end of the unit ([Point of instantiation](#point-of-instantiation)) |
| [temp.explicit] p11 | An entity explicitly instantiated in one unit and only declared `extern template` in another, with no definition anywhere: no diagnostic required | The link fails, the instance's functions missing |
| [temp.spec] p5 | An explicit instantiation definition given twice in a program: no diagnostic required | Refused in one unit; across units the copies are shared, as an implicit instance's are ([Assembly Output](output.md#what-units-share)) |
| [temp.expl.spec] p6 | A use before an explicit specialisation is declared: no diagnostic required | Refused when the use made the instance; [Explicit specialisation](#explicit-specialisation) |

## Where the compiler differs

The compiler accepts these, which C++14 refuses:

- Two template parameters of one name, `template<class T, class T>` ([temp.local] p6).
- A partial specialisation whose non-type argument is an expression of its parameters,
  `template<int I> struct A<I + 5, I * 2>` ([temp.class.spec] p8): it is never chosen.
- A `static_assert` or other error in a class template instance named by a function template's
  type: it takes the template out of the call as a substitution failure ([temp.deduct] p8 makes
  only the immediate context's errors soft).

It refuses these, which C++14 takes:

- Two function templates whose non-type parameters differ only in type,
  `template<int (*F)(int)> int Call()` and `template<long (*F)(long)> int Call()`: "The function
  template is defined twice" ([temp.over.link] p6).
- A zero or negative array bound in a function template's parameter type, which C++14 makes a
  substitution failure ([SFINAE](#sfinae)).
- A partial specialisation of a member variable template in its class, as g++ refuses it
  ([Variable templates](#variable-templates)).
- A member type of a partial specialisation whose name the class template declares as a value,
  named without `typename` where a value could be: with
  `template<class T> struct C { static const int X = 1; };` and
  `template<class T> struct C<T*> { struct X { int v; }; };`, `C<int*>::X * p;` and
  `sizeof(C<int*>::X)` ([temp.class.spec.mfunc] p1; tried).  `typename C<int*>::X * p;` is taken.

## Not supported

- `export` templates, removed from C++ in C++11.
- Two definitions of an instance's member template's explicit specialisation aren't known to be one
  if only one writes its arguments: `template<> template<> int A<int>::F(char)` and
  `template<> template<> int A<int>::F<char>(char)`.  The first is used.
- A name alone that is a type or a template of the partial specialisation a base is of, where
  a variable, function or enumerator outside the class has the name: with `int Y;`, `Y y;` in
  `struct D : A<char*>`.  The parser reads the name as a value.  Write `A<char*>::Y`.
