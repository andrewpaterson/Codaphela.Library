# Templates

C++14's clause 14 is on three pages.  This one has templates and their parameters, the names of
their specialisations and the arguments each kind of parameter takes; when two specialisations are
the same type; class, member, variadic, alias and variable templates; friends; partial
specialisations; and function templates and how they are ordered.  The other two are:

- [Template Instantiation](templates-instantiation.md): how names in a template are looked up,
  implicit and explicit instantiation, and explicit specialisation;
- [Template Argument Deduction](templates-deduction.md): how a function template's arguments are
  given or deduced, and when a failure only takes the template out of the call.

Each rule is given in its page's own words with its N4140 section.  At the end of this page is what
N4140 leaves to the implementation in the whole clause, and the compiler's answer; where the
compiler differs from C++14; and what it doesn't support.

How overload resolution ranks a template's instance against other functions is on
[Overloading](overloading.md); `typedef` and alias declarations on
[Declarations](declarations.md#typedef-and-alias-declarations); local classes on
[Classes](classes.md#local-classes).  The labels a template's instances get are on
[Names](names.md#templates), and how the units of a program share an instance on
[Assembly Output](output.md#what-units-share).

Every case on the three pages returns the same value on both processors.  Where a case measures a
type (`sizeof(long)`, `sizeof(int)`), the type's size is the processor's: `int` is 2 bytes on the
W65C816 and 4 on the 65C64, `long` 4 on both ([Data Layout](data.md)).

## Template declarations

<!-- tests TempDeclarationInBlockRefused TempLinkageCRefused TempNameUniqueRefused
TempDeclaresOneClassRefused TempDeclaresOneSpecialisationRefused TempDeclaresOneMemberRefused
TempDeclaresOneFunctionRefused TempDeclaresOneStaticRefused TempDeclaresOneInstantiationRefused
TempHeadTooManyParametersRefused
TestCppParserTemplates TestCPPTemplatesExportRefused -->

A template declaration is `template<` a list of template parameters `>` followed by a declaration:
of a class, a function, a variable, an alias, or a member of a class template ([temp] p1).  The
declaration declares a class template, a function template, a variable template or an alias
template, or a member of one; its last name is a plain identifier, or for a specialisation a
template's name with arguments.  `template<>` with no parameters starts an explicit specialisation
([Explicit specialisation](templates-instantiation.md#explicit-specialisation)), and `template` with
no list an explicit instantiation
([Explicit instantiation](templates-instantiation.md#explicit-instantiation),
`#!case TestCppParserTemplates`).

What follows `template` declares one thing ([temp] p3).  A class's definition declares no variable
as well, `template<class T> struct A { ... } x;`, whether it is a template's
(`#!case TempDeclaresOneClassRefused`), an explicit specialisation's
(`#!case TempDeclaresOneSpecialisationRefused`) or a member template's
(`#!case TempDeclaresOneMemberRefused`); and a function template
(`#!case TempDeclaresOneFunctionRefused`), an explicit specialisation
(`#!case TempDeclaresOneStaticRefused`) and an explicit instantiation
`#!case TempDeclaresOneInstantiationRefused` have one declarator.  A template has one list of
parameters (`#!case TempHeadTooManyParametersRefused`), with its class template's before it if it is
a member defined outside.

A template is declared at namespace scope or in a class only: one in a block is refused
([temp] p2, `#!case TempDeclarationInBlockRefused`).  A template's name has linkage, and a
template never has C linkage: a template in an `extern "C"` block is refused ([temp] p4,
`#!case TempLinkageCRefused`).  A class template's name is the only thing of its name in its
scope: a variable or another class of the same name beside it is refused ([temp] p5,
`#!case TempNameUniqueRefused`).  Function templates of one name overload one another and
functions that aren't templates ([Function templates](#function-templates)).

`export` before a template is no longer C++ (C++11 removed it); the word is reserved and the
compiler refuses it (`#!case TestCPPTemplatesExportRefused`).  g++ only warns, and ignores it.

## Template parameters

<!-- tests TempNonTypeParameterKinds TempNonTypeFloatRefused TempNonTypeClassRefused
TempNonTypeNotLvalueRefused TempNonTypeAddressRefused -->

A template parameter is one of three kinds ([temp.param] p1): a type parameter (`class T` or
`typename T`), a non-type parameter declared as a variable is (`int N`, `int* P`), or a template
template parameter (`template<class> class TT`).  The first two may be a pack, with `...` before its name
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
(`#!case TempNonTypeNotLvalueRefused`), and so is taking its address
(`#!case TempNonTypeAddressRefused`, [temp.param] p6).  A reference parameter is an lvalue of the
object it is bound to, and assigning through it changes that object
(`#!case PointerTemplateArgument`).

A template parameter's name can't be declared again in its template: a member named as one of the
template's parameters is refused ([temp.local] p6).  Two parameters of one name,
`template<class T, class T>`, are accepted (`#!case BasicTemplateParameterRedeclaredRefused`), which
C++14 refuses.

### Template template parameters

<!-- tests TemplateTemplateParameter TestCppParserTemplateTemplateParameter -->

A template template parameter is a template's own parameter list with `class` and a name after it:
`template<template<class> class C, class T> struct Use { C<T> c; };`.  Within the template the
parameter is a class template, given arguments as one is (`#!case TemplateTemplateParameter`).  Its
own parameters may be named, and it may have a default
(`#!case TestCppParserTemplateTemplateParameter`).  What it takes is under
[Template template arguments](#template-template-arguments).

### Default template arguments

<!-- tests TempDefaultArguments TempDefaultBeforeNonDefaultClassRefused TempDefaultRedefinedRefused
TempDefaultForPackRefused TemplateDefaultArgument FunctionTemplateDefaults DefaultTemplateTemplate
TempDefaultOfDeclaration TempDefaultOfFunctionDeclaration TempDefaultOfMemberTemplate
TempDefaultOfFunctionRedefinedRefused TempDefaultOfMemberClassOutsideRefused
TempDefaultOfMemberTemplateOutsideRefused TempDefaultOfMemberOutsideRefused TempDefaultTemplate* -->

Any kind of parameter but a pack may have a default after `=` ([temp.param] p9): a type, a constant,
or a template for a template template parameter (`#!case TempDefaultArguments`).  A default may name
the parameters before it: `template<class T, class U = T*>` and `template<int I, int J = I + 1>`;
`template<class T, class C = Less<T>>` names a class template's instance
(`#!case DefaultTemplateTemplate`).  A template's default may be one of theirs,
`template<class T, template<class> class X = T::template B>` (`#!case TempDefaultTemplateOfParameter`),
which the argument must have (`#!case TempDefaultTemplateMissingRefused`), and is no value
(`#!case TempDefaultTemplateValueRefused`).  An argument left out takes its parameter's default: `A<char>`
of `template<class T, int N = 4> struct A` is `A<char, 4>` (`#!case TemplateDefaultArgument`), and
`H<>` takes every default.  A function template's defaults are used when the parameter is neither
given nor deduced: `template<class T = int> T f()` is called as `f()`
(`#!case FunctionTemplateDefaults`).

A default may be given by a later declaration than the first, the defaults of every declaration
being merged ([temp.param] p10): `template<class T, int N> struct L;` then
`template<class T, int N = 16> struct L { ... };` (`#!case TempDefaultArguments`).  So is one that
only an earlier declaration gives, or one after the definition, whatever each calls the parameters
(`#!case TempDefaultOfDeclaration`), and a function template's
(`#!case TempDefaultOfFunctionDeclaration`, [`CCPPInstantiator::DeclaredTemplateDefaults`]).  A
default is given once only: giving one in two declarations is refused, even when the two are the
same ([temp.param] p12, `#!case TempDefaultRedefinedRefused`,
`#!case TempDefaultOfFunctionRedefinedRefused`).  A pack has no default ([temp.param] p9,
`#!case TempDefaultForPackRefused`).

In a class template or an alias template, every parameter after one with a default has a default
too, or is a pack ([temp.param] p11, `#!case TempDefaultBeforeNonDefaultClassRefused`).  A function
template's parameter with a default may come before one without, as the later ones are deduced:
`template<class T = int, class U> int G(U)` (`#!case TempDefaultArguments`).

A member template's default may name its class template's parameters,
`template<class U, class V = T>`, and is given in the class: the member's definition outside it has
it too (`#!case TempDefaultOfMemberTemplate`).  A default in the definition outside a class template
is refused ([temp.param] p9): a member class template's
(`#!case TempDefaultOfMemberClassOutsideRefused`), a member function template's
(`#!case TempDefaultOfMemberTemplateOutsideRefused`), and one for the class's own parameters
(`#!case TempDefaultOfMemberOutsideRefused`).

### Parameter packs

<!-- tests TempPackNotLastClassRefused TempParameterAfterPack -->

A class template's or an alias template's parameter pack is its last parameter ([temp.param] p11):
`template<class... T, class U> struct A` is refused (`#!case TempPackNotLastClassRefused`).  A
partial specialisation's parameters aren't held to this:
`template<int... I, class... T> struct Tuple<Index<I...>, T...>` has two packs, each deduced from
its own argument (`#!case TempPackBases`).

A function template's pack may be followed by other parameters only when they can be deduced from
the function's parameters or have defaults ([temp.param] p11).  The pack takes every explicit
argument from its place on, so with `template<class... T, class U> int F(U)` the call
`F<int, char>(1L)` has `int` and `char` for `T` and deduces `U` as `long`; given no explicit
argument, and not deduced, the pack is empty ([temp.arg.explicit] p3).  A parameter after it takes
what was deduced or else its default, and partial ordering compares such a template as any other:
`template<class... T, class U> int K(U*)` is more specialised than `template<class U> int K(U)`
(`#!case TempParameterAfterPack`).  [`CCPPArgumentBinder::BindArguments`] binds them.

## Names of template specialisations

<!-- tests TempNamesClosingAngles TemplateRightAngles TestCppParserNestedTemplateArguments
TempNamesTemplateKeyword TempNamesTemplateKeywordMissingRefused DependentTemplateName
TestCppParserTemplateMemberAccess -->

A template's name followed by `<`, arguments and `>` names a specialisation of it
([temp.names] p1): a class, a function, a variable or, for an alias template, the type it names.
A name is taken as a template's, and the `<` after it as starting arguments, when lookup finds a
template ([temp.names] p3).

The first `>` that isn't nested in parentheses, brackets or another argument list ends the list.
`>>` ends two lists: `A<A<int>>` needs no space (`#!case TemplateRightAngles`), and lists nested ten
deep, `A<A<A<...<int>>>>>>>>>>`, parse without the parser trying many readings
(`#!case TestCppParserNestedTemplateArguments`).  In parentheses `>` and `>>` are the operators:
`B<(4 > 2)>` and `B<(8 >> 1)>` ([temp.names] p3, `#!case TempNamesClosingAngles`).

When the object before `.` or `->`, or the class before `::`, depends on a template's parameters, a
member template's name after it is written after the keyword `template`: `t.template F<1>()`,
`p->template F<2>()`, `T::template In<int>::G()` and `typename C::template In<long>` ([temp.names]
p4, `#!case TempNamesTemplateKeyword`, `#!case DependentTemplateName`,
`#!case TestCppParserTemplateMemberAccess`).  Without it the member's name isn't taken as a
template's, and the `<` after it is less than: `t.F<1>()` in a template whose `t` is of type `T` is
refused (`#!case TempNamesTemplateKeywordMissingRefused`).  Where the object or class doesn't depend
on a parameter, `template` isn't needed, and may still be written ([temp.names] p5).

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

A type parameter takes any type ([temp.arg.type] p1).  A local class, a local enumeration and a type
without a name are arguments as any other type is: `F(l)` with `l` of a class local to `main`, and
`G(A)` with `A` an enumerator of an unnamed enumeration (`#!case TempArgumentLocalAndUnnamedTypes`,
`#!case LocalTypeArgument`).  Two functions' local enumerations of one name are two types, so two
arguments and two instances (`#!case TempArgumentLocalEnumsOfTwoFunctions`).  A type named from the
global namespace, `::B`, is the type `B`, as an argument and elsewhere (`Same< ::B, B>`;
[basic.lookup.qual] p4, `#!case TempArgumentGlobalQualifiedType`).

### Non-type arguments

<!-- tests TempNonTypeArguments TempNonTypeStringLiteralRefused TempNonTypeNoLinkageRefused
TempNonTypeSubobjectRefused TempNonTypeNotConstantRefused TempNonTypeNarrowingRefused
TempPointerParameterTypedef TempValueArgumentExtremes PointerTemplateArgument
TempArgumentDependentType* TempArgumentFunctionOtherTypeRefused TempArgAddress* -->

What a non-type parameter takes depends on its type ([temp.arg.nontype] p1,
`#!case TempNonTypeArguments`, `#!case PointerTemplateArgument`):

| Parameter | Argument |
|---|---|
| An integer or enumeration | A constant expression converted to the parameter's type without narrowing: `A<Two() * 2 - 3>`, `A<E + sizeof(char)>` |
| A pointer to an object | `&g` of an object with linkage, or an array with linkage, its `&` left off (`B<ga>`), or a null pointer (`B<nullptr>`) |
| A pointer to a function | A function with linkage, with or without `&` (`C<F>`, `C<&F>`), or a null pointer |
| A reference | An object or function with linkage (`D<g>`) |
| A pointer to a member | `&S::m` |
| `std::nullptr_t` | `nullptr` |

The parameter's type may be another parameter's, `template<class T, T P>`: the argument is then what
the type given for `T` takes, `&g` for an `int (*)(int)`
(`#!case TempArgumentDependentTypeFunction`), and an object, a reference or a member for a pointer
or a reference to one (`#!case TempArgumentDependentTypeObject`).  A function of another type isn't
converted (`#!case TempArgumentDependentTypeOtherRefused`,
`#!case TempArgumentFunctionOtherTypeRefused`).

These are refused: a string literal ([temp.arg.nontype] p2,
`#!case TempNonTypeStringLiteralRefused`); the address of an object without linkage, a static local
among them (`#!case TempNonTypeNoLinkageRefused`); the address of a subobject, `&ga[1]`
(`#!case TempNonTypeSubobjectRefused`); a variable that isn't a constant for an integer parameter
(`#!case TempNonTypeNotConstantRefused`); and a constant that doesn't fit the parameter's type, 300
for a `char`, as a converted constant expression doesn't narrow ([expr.const] p3,
`#!case TempNonTypeNarrowingRefused`).

A `long long` parameter takes the type's smallest and largest values, and `unsigned long long` its
largest; each value is an instance of its own, with functions of its own
(`#!case TempValueArgumentExtremes`).  A value is written into the instance's label in decimal
([Names](names.md#templates)).

A function given for a pointer parameter is one argument whether it is written `F` or `&F`, so
`K<Fn>` and `K<&Fn>` are one type; functions of one name in two namespaces or a class are different
arguments ([Names](names.md#templates)).  The parameter's type may be written with a typedef of a
pointer or a reference, `template<PF F>` (`#!case TempPointerParameterTypedef`).

An argument that is an address, a reference or a member is what it names, however it is written, and
two are one argument when they name one thing ([temp.type] p1).  So a specialisation for one is the
one used for it, `template<> struct O<&b>`, `O<nullptr>`, `M<&A::n>` and `R<b>`, and a pattern with a
parameter named twice, `T<P, P>`, matches only one argument given twice
(`#!case TempArgAddressSpecialisation`).  A template passes its own on to another, `struct D : C<P>`,
has one for a default, `int (*P)(int) = &g`, and is called with one deduced, `F(C<P>)`
(`#!case TempArgAddressPassedOn`).  A pack may be of them, `int (*... P)(int)`, `int&... R` and
`int A::*... P`, and is expanded, taken apart by a specialisation and deduced
(`#!case TempArgAddressPack`).

It may be a dependent class's static member, `&T::s` and `&W<T>::v`, and an overloaded member
function, whose overload the parameter's type chooses.  A base's member named through a derived class
is the base's, `&D::n` the same argument as `&A::n` (`#!case TempArgAddressOfMember`).  The only
conversions are a function's or an array's to a pointer, a qualification's and a null pointer's
([temp.arg.nontype] p5), so refused are a pointer to a member of another type
(`#!case TempArgAddressOtherMemberRefused`), `&n` of an `int` for a `void*`
(`#!case TempArgAddressOtherObjectRefused`), and a derived class's object for a reference to its base
(`#!case TempArgAddressDerivedObjectRefused`).  [`CCPPTemplateEntities`] keeps what the arguments name,
each thing once.

### Template template arguments

<!-- tests TempTemplateTemplateArguments TempTemplateTemplateDefaultMismatchRefused
TempTemplateParameterStaticMember TempTemplateArgumentValueType*
TempTemplateArgumentDependentValueTypeRefused TempTemplateArgumentPackKindRefused
TempTemplateArgumentAliasValueTypeRefused TempTemplateArgumentPackForPack
TempTemplateArgumentPackChoosesOverload TempTemplateArgumentPackForOneRefused
TempTemplateArgumentPackAfterOneRefused TempTemplateArgumentPackOfAllRefused
TempTemplateArgumentPackDefaultRefused -->

A template template parameter takes the name of a class template or an alias template
([temp.arg.template] p1): `Size<Box>()` and `Size<Ptr>()` with `template<class T> using Ptr = T*`
(`#!case TempTemplateTemplateArguments`).  The argument's parameter list matches the parameter's
exactly, kind for kind, a pack in the parameter matching any number of the argument's
([temp.arg.template] p3): `template<template<class...> class TT>` takes `Pair`, which has two
parameters.  A template with a second parameter that has a default isn't a `template<class> class`:
`Size<Pair>()` is refused (`#!case TempTemplateTemplateDefaultMismatchRefused`).

An argument's own pack is taken only by the parameter's (`#!case TempTemplateArgumentPackForPack`).
So `template<class...> struct P` isn't a `template<class> class`
(`#!case TempTemplateArgumentPackForOneRefused`), and is no default for one
(`#!case TempTemplateArgumentPackDefaultRefused`).  Nor is it a `template<class, class...> class`,
whose first parameter it doesn't have (`#!case TempTemplateArgumentPackOfAllRefused`,
`#!case TempTemplateArgumentPackAfterOneRefused`).  Of two overloads, the one whose parameter has the
pack is called with `P` (`#!case TempTemplateArgumentPackChoosesOverload`).  C++17 relaxes both of
these rules; the compiler keeps C++14's.

A parameter that is a value has the type of the argument's: `template<int*> class T` takes a
`template<int*> struct A` and not a `template<int&> struct B`, so of two overloads each takes its own
(`#!case TempTemplateArgumentValueType`), and with no other the use is refused
(`#!case TempTemplateArgumentValueTypeRefused`).  The types are compared as they are, however they are
written (`#!case TempTemplateArgumentValueTypeSame`): `template<T> class X` after `class T` is asked with
`T`'s argument (`#!case TempTemplateArgumentDependentValueTypeRefused`).  A pack of types takes no value
(`#!case TempTemplateArgumentPackKindRefused`), and an alias template is asked as a class template is
(`#!case TempTemplateArgumentAliasValueTypeRefused`).

An instance of the parameter is a class like any other: `C<A>::V` is its static data member, its
enumerator or its typedef (`#!case TempTemplateParameterStaticMember`).

<!-- tests TempArgMemberTemplate TempArgMemberAliasTemplate TempArgMemberTemplateSame
TempArgMemberTemplateSpecialised TempArgMemberTemplateOfFunction TempArgMemberTemplateAccessRefused
TempArgMemberTemplateMissingRefused TempArgMemberTemplateParametersRefused -->

A member template is an argument too, each instance's its own: `In<O<int>::A>`, in a template
`In<O<T>::template A>`, and `In<A>` in `O` or in a class derived from an instance of it
(`#!case TempArgMemberTemplate`).  A member alias template sees its class's arguments
(`#!case TempArgMemberAliasTemplate`).  `In<O<int>::A>` and `In<O<long>::A>` are two classes
([temp.type] p1, `#!case TempArgMemberTemplateSame`), so a specialisation for `O<int>::A` isn't for
`O<long>::A` (`#!case TempArgMemberTemplateSpecialised`).  A function template is given one, or
deduces it from an object of `O<int>::A<char>` (`#!case TempArgMemberTemplateOfFunction`).

The member must be one that may be named there (`#!case TempArgMemberTemplateAccessRefused`), a
template (`#!case TempArgMemberTemplateMissingRefused`) and one whose parameters match
(`#!case TempArgMemberTemplateParametersRefused`).

## Type equivalence

<!-- tests TempTypeEquivalence -->

Two names of a class template's specialisations are one type when their template is the same and
their arguments are: the same types, and constants of the same value ([temp.type] p1).
`A<int, 1 + 1>` is `A<int, 2>`, `A<Int, 2>` with `Int` a typedef of `int` is too, and so is
`Al<int>` with `template<class T> using Al = A<T, 2>`; `A<int, 3>` isn't
(`#!case TempTypeEquivalence`).  The same holds for functions' and variables' specialisations, which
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
needed ([Implicit instantiation](templates-instantiation.md#implicit-instantiation)).  A class
template may be declared before it is defined; a pointer to an instance of one only declared is
taken, and the instance is completed once the template is defined
(`#!case TemplateDeclaredBeforeDefined`).

A member defined outside the class template is written with the template's parameter list, and the
class named with its parameters as arguments ([temp.mem.func] p1, [temp.static] p1, [temp.mem.class]
p1, [temp.class] p3, `#!case TempClassMembersOutside`):

- a member function, `template<class T> int A<T>::F() { ... }`;
- a static data member, `template<class T> int A<T>::s = 2;`;
- a member class, `template<class T> struct A<T>::In { ... };`.

Each instance has its own static data members: `S<int>::count` and `S<char>::count` are two
variables, each initialised by the template's definition (`#!case TemplateStaticMember`).

### Member enumerations

A member enumeration is defined in the class, `enum E : int { Eight = 8 };`
(`#!case TempClassMembersOutside`), or declared there and defined outside it ([temp.mem.enum] p1):

```cpp
template<class T> struct A { enum E : int; enum class F : char; static const int k = 5; };
template<class U> enum A<U>::E : int { e1 = 3, e2 = A<U>::k + 1, e3 = sizeof(U) };
template<class U> enum class A<U>::F : char { f1 = 4 };
```

Each instance has the enumeration as its own type.  Its enumerators' values are worked out from the
definition with the instance's arguments, bound to the definition's own parameter names (`U` here):
`A<char>::e3` is 1 and `A<char[3]>::e3` is 3 (`#!case TempMemberEnumDefinedOutside`).  It is so
whether the instance's class or its enumeration is named first
(`#!case TempMemberEnumDefinedOutsideClassMadeFirst`).  [`CCPPEnums::EnterOutsideBindings`] renames
the instance's arguments for the definition.

- The underlying type is the one the enumeration was declared with, whatever the definition calls
  the parameters: `enum E : T;` is defined by `template<class U> enum A<U>::E : U`
  (`#!case TempMemberEnumBaseOtherParameterNames`), but not with another of the parameters
  (`#!case TempMemberEnumBaseOtherParameterRefused`).
- A value must be one of the instance's type (`#!case TempMemberEnumBaseTooSmallRefused`).
- The enumerators aren't declared until the definition, so the class's own body can't name them
  (`#!case TempMemberEnumNotDeclaredInClassBodyRefused`).  But `E::x` of a scoped one in a member
  function is looked for in each instance, so its definition may follow the class template's
  (`#!case DclEnumScopedDefinedAfterTemplate`).

Only a class template's member enumeration is defined in a template declaration:
`template<class T> enum E { a };` is refused (`#!case TempEnumTemplateRefused`).  g++ 13 takes the
outside definition, and its `-pedantic` calls it "an enumeration template"; clang 18 refuses an
enumerator that names the class's static member, "it has not yet been instantiated".

One instance's member enumeration may be an explicit specialisation ([temp.expl.spec] p1):

```cpp
template<class T> struct A { enum E : int; };
template<> enum A<int>::E : int { e1 = 7 };
template<class T> enum A<T>::E : int { e1 = 3 };
```

`A<int>::e1` is 7 and `A<char>::e1` is 3 (`#!case TempMemberEnumSpecialised`).  The specialisation's
enumerators are its own: it may have ones the class template's hasn't
(`#!case TempMemberEnumSpecialisedOnly`), and one of the class template's that it hasn't isn't the
instance's (`#!case TempMemberEnumSpecialisedTemplatesEnumeratorRefused`).  It is the type the
instance's members were declared with, whether they or the specialisation are seen first
(`#!case TempMemberEnumSpecialisedOneType`), and a scoped enumeration is specialised the same way
(`#!case TempMemberEnumSpecialisedScoped`).  The parser gives it a symbol that no lookup in the
class template finds, and the instance is given it ([`CCPPEnums::Specialise`],
[`CCPPClass::FindMemberSymbol`]).  Refused are:

| Refused | Case |
| --- | --- |
| An unscoped one after the class template's is defined: naming `A<int>` defined it ([temp.inst] p1) | `#!case TempMemberEnumSpecialisedDefinedRefused` |
| One specialised already | `#!case TempMemberEnumSpecialisedTwiceRefused` |
| Another underlying type than the instance's, or none given | `#!case TempMemberEnumSpecialisedOtherBaseRefused`, `#!case TempMemberEnumSpecialisedNoBaseRefused` |
| A value that isn't one of its type | `#!case TempMemberEnumSpecialisedValueRefused` |
| An enumeration the class template doesn't declare, or a class's that is no template | `#!case TempMemberEnumSpecialisedNotDeclaredRefused`, `#!case TempMemberEnumSpecialisedNoTemplateRefused` |
| No `template<>` | `#!case TempMemberEnumSpecialisedNoHeaderRefused` |
| A variable declared with it | `#!case TempMemberEnumSpecialisedDeclaratorRefused` |

A scoped enumeration specialised after a use of the class template's enumerators for the instance is
a mistake that C++14 lets a compiler leave unsaid ([temp.expl.spec] p6), as this one does.  g++ 13's
`-pedantic` says that ISO C++ doesn't allow such a specialisation, and where the class template's
scoped enumeration is defined first it gives `A<int>::E::e1` the class template's value.

An instance's members are named through it as a class's are, and depend on its arguments:
`ST<3>::Bits` is 3, a typedef `ST<short>::T` is `short`, and both work in casts, declarations, array
bounds and results (`#!case TestCPP65GeneratorDependentMembers`).  A qualified name is walked from
its first part: `W<X>::Type::N`, with `Type` a typedef of `L<T>`, is `L<X>::N`
(`#!case TypedefOfInstanceQualifier`), and `W<C>::Type::F()` calls `C::F`
(`#!case TypedefOfInstanceCall`).  A member template converting between instances of one class
template, through their typedefs, enumerators and static functions, works as in
`#!case TestCPP65GeneratorDependentMembers`.

BaseLib's array templates ([`CArrayTemplate`], [`CArrayTemplateBase`]), whose members call
[`CArrayBlock`]'s, compile and run, and an explicit instantiation of one assembles with the 41 block
functions it calls as its only externals (`#!case TestCPP65GeneratorArrayTemplate`).

### Member classes

<!-- tests TempMemberClassOfTemplate TempMemberClassDefinedOutside TempMemberClassMembersOutside
TempMemberClassThroughInstance InstanceMemberClassCall
TempMemberClassSpecialised TempMemberClassSpecialisedNested TempMemberClassSpecialisedTwiceRefused
TempMemberClassSpecialisedAfterUseRefused TempMemberClassSpecialisedNotDeclaredRefused
TempMemberClassSpecialisedNoTemplateRefused -->

A class template's member class is a class of each instance's own, which uses the instance's
arguments: `Outer<char>::Inner` and `Outer<Big>::Inner` are two classes of two sizes, a member class
may derive from `T`, and classes nested in it are the instance's too ([temp.mem.class] p1,
`#!case TempMemberClassOfTemplate`).  It may be declared in the class and defined outside, with the
template's parameters, named as the definition likes
(`template<class T> struct Outer<T>::Inner { ... };`); so may its member functions
(`template<class T> int Outer<T>::Node::Sum()`), member classes of it, and a member class template
(`template<class T> template<class U> struct Outer<T>::Pair { ... };`)
(`#!case TempMemberClassDefinedOutside`, `#!case TempMemberClassMembersOutside`).

A member class named through an instance, `Outer<char>::Node`, is that instance's: its static
functions, static constants, enumerators, typedefs and the addresses of its functions are the
instance's (`#!case TempMemberClassThroughInstance`, `#!case InstanceMemberClassCall`).

One instance's member class may be an explicit specialisation ([temp.expl.spec] p1):
`template<> struct A<int>::X { ... };` is what `A<int>`'s own functions, and a class derived from
it, mean by `X`, and its members are defined outside it with no `template<>`,
`int A<int>::X::H() { ... }` (`#!case TempMemberClassSpecialised`).  A class in a member class is
specialised the same way, and the instance may be named through a typedef
(`#!case TempMemberClassSpecialisedNested`).  The parser gives it a symbol that no lookup in the
class template finds, and the instance is given it ([`CCPPClasses::Specialise`],
[`CCPPClass::FindSpecialised`]).  Refused are one specialised already
(`#!case TempMemberClassSpecialisedTwiceRefused`), one after a use that made the instance's class
([temp.expl.spec] p6, `#!case TempMemberClassSpecialisedAfterUseRefused`), one the class template
doesn't declare (`#!case TempMemberClassSpecialisedNotDeclaredRefused`), and one of a class that is
no instance (`#!case TempMemberClassSpecialisedNoTemplateRefused`).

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
(`#!case MemberFunctionTemplate`); it may be static, called as `CValue::Max(5, 2)`, and a derived
class's object calls it (`#!case TestCPP65GeneratorMemberTemplates`).

A member template defined outside its class has the class's parameter list first, then its own:
`template<class T> template<class U> int A<T>::G(U) { ... }` (`#!case TempMemberTemplates`).  It may
be called before it is defined, in its class's other functions and after the class, with the default
arguments its declaration gives, which may name its template parameter
(`#!case TempMemberTemplateDefinedLater`, `#!case TestCPP65IRMemberTemplateDefinedLater`).  Each
overload takes the definition whose parameters are written the same, each template parameter named
by its place, whatever the two call them (`#!case TempMemberTemplateOverloadsOutside`,
[`CCPPInstantiator::FindOutsideMemberTemplate`]).  Overloads with the same parameters are told apart
by their own template parameters, `template<int N> int F();` and `template<class U> int F();`
(`#!case TempMemberTemplatesToldApartByParameters`), or by the type they return, as with `enable_if`
([temp.over.link] p5, p6, `#!case TempMemberTemplatesToldApartByReturn`).  The class may be named
through a typedef, `template<class U> int Y::G(U u)` (`#!case TempMemberTemplateThroughTypedef`).

A member class template of a class template has each instance's arguments as well as its own:
`P<char>::Q<long>` and `P<long>::Q<long>` are two classes (`#!case MemberClassTemplate`,
`#!case MemberClassTemplateTwoOuters`).  Its own members are defined outside with the parameters of
each template they are in, `template<class T> template<class U> int A<T>::P<U>::F() { ... }`:
constructors, operators, static members, a nested class's members and member templates
(`#!case TempMemberTemplateMembersOutside`); and so are those of a template in a member template, of
one in a member class, of one in a partial specialisation, and of one in a class that is no template
(`#!case TempMemberTemplateMembersOutsideNested`, [`CCPPInstantiator::NamesTemplateOf`]).  A member
class template that is only declared in its class may be defined after the class and pointers to its
instances are used (`#!case TempMemberTemplateDefinedAfterUse`).

A member class template is partially specialised in its class, where the pattern may name the
class's parameters too, or outside it, `template<class T> template<class U> struct A<T>::P<U*>`
([temp.class.spec] p5, `#!case TempMemberTemplatePartialSpecialisation`).

One instance may have its own definition of a member template ([temp.expl.spec] p16).  For one
argument it is an explicit specialisation, `template<> template<> struct A<int>::P<char> { ... };`
(`#!case TempMemberClassTemplateSpecialised`).  It may stay a template,
`template<> template<class U> struct A<int>::P { ... };`, whose members are then defined with the
same `template<> template<class U>`.  The class template's partial specialisations aren't its
([temp.class.spec.mfunc] p2), but it may have some of its own
(`#!case TempMemberTemplateOfInstance`).  Member function templates and static data member templates
are specialised the same way, `template<> template<class U> int A<int>::F(U u) { ... }`
(`#!case TempMemberTemplateFunctionOfInstance`).  A member of `A<int>::P<U>` is refused where `P`
has no specialisation for `A<int>` (`#!case TempHeadOfInstancesTemplateMemberRefused`).  clang 18
lets `A<int>`'s own `P` use the class template's partial specialisations, and g++ 13 gives a static
data member template of one instance the class template's value.

A member template of an explicit specialisation, `template<> struct A<int> { ... };`, is defined
outside it with its own parameters alone, `template<class U> int A<int>::F(U u) { ... }`, and so are
its members (`#!case TempSpecialisedClassTemplatesOutside`).

A member function template isn't virtual: one declared `virtual` is refused ([temp.mem] p3,
`#!case TempMemberTemplateVirtualRefused`).  Its instance never overrides a base's virtual
function, though it has the same name and parameters: `b.F(1)` through a `B&` calls `B::F`
([temp.mem] p4, `#!case TempMemberTemplateDoesNotOverride`).  A local class has no member
templates: one declared in it is refused ([temp.mem] p2,
`#!case TempLocalClassMemberTemplateRefused`).

A conversion function may be a template, `template<class U> operator U() const`; the type converted
to is its argument, deduced as in
[Conversion function templates](templates-deduction.md#conversion-function-templates) ([temp.mem]
p5, p6, `#!case TempMemberTemplates`, `#!case TemplateConversionOperator`).

### Constructor templates

<!-- tests TempConstructorTemplate TempConstructorTemplateCopies TempConstructorTemplateCopiesForms
TempConstructorTemplateNoAggregateRefused ConstructorTemplate -->

A constructor may be a template, its arguments always deduced: `template<class T> S(T t)` constructs
from `3L`, and converts implicitly (`S t = 'a';`, an argument `Take(5)`, `new S(9)`)
(`#!case ConstructorTemplate`, `#!case TempConstructorTemplate`).  One defined outside its class is
`template<class T, class U> P::P(T t, U u) : ... { }`.  A class that declares a constructor template
has a user-declared constructor: it isn't an aggregate and has no default constructor unless it
declares one ([dcl.init.aggr] p1, [class.ctor] p4,
`#!case TempConstructorTemplateNoAggregateRefused`).

A constructor template's instance is never a copy or move constructor ([class.copy] p2, p3).  The
class still gets the copy constructor the compiler writes, and `template<class T> S(T)` never
copies an `S`, as its instance `S(S)` would be refused ([class.copy] p6).

A constructor template's instance still competes with the copy constructor in overload resolution
([over.match.best] p1).  With `template<class T> S(T&& t)` (`#!case TempConstructorTemplateCopies`):

- copying an `S` that isn't `const` takes the template's `S(S&)`, a better match than
  `S(const S&)`;
- copying a `const` one, or an rvalue (`S(S())`, `static_cast<S&&>(a)`), takes the copy or
  move constructor, which on a tie is chosen over the template's instance.

The same choice is made wherever an object is copied: an argument passed by value, a returned
object, `new`, braces.  A member or a base of an object whose copy constructor the compiler writes
is copied from a `const` object, so never by the template
(`#!case TempConstructorTemplateCopiesForms`).

## Variadic templates

<!-- tests TempTemplatePack* TempPackBases TempVariadicClassPackThenOwn TempVariadicClassPackTooFewRefused
TempPackInFunctionType
TempVariadicSizeofAndExpansions TempVariadicLockstep TempVariadicLengthMismatchRefused
TempVariadicUnexpandedRefused TempVariadicNestedSamePack TempVariadicNestedInParameters
TempVariadicNestedAfterElement PackSizeof PackExpandedExpression PackInInitialiser PackBases
PackTemplateArguments PackNonType PackMembers VariadicCall VariadicRecursion VariadicClass
TempPackSpecialisation TempPackForwarded
TestCPP65GeneratorVariadicTemplates TestCppParserSizeofPack -->

A template parameter pack takes any number of arguments, none included: types (`class... T`), values
(`int... N`) or templates ([temp.variadic] p1).  A function parameter whose type names a pack is a
function parameter pack, `A... a`, which takes any number of the call's arguments ([temp.variadic]
p2, `#!case TestCPP65GeneratorVariadicTemplates`).  `sizeof...(T)` and `sizeof...(a)` are the number
of elements, a constant ([expr.sizeof] p5, `#!case PackSizeof`, `#!case TestCppParserSizeofPack`).

`template<template<class> class... X> struct In` takes templates, `In<A, B>`, whose parameters must be
as `X`'s are (`#!case TempTemplatePack`, `#!case TempTemplatePackParametersRefused`), and nothing else
(`#!case TempTemplatePackTypeRefused`).  `X<int>...` is each one's instance, and `X...` passes them on.  A
function template has one too (`#!case TempTemplatePackOfFunction`).  `In<T::template M...>` gives it a
member template of each `T` (`#!case TempTemplatePackMembers`).  [`CCPPArgumentBinder::BindTemplatePack`]
binds one.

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

<!-- tests TempPackInParentheses* -->

In the parentheses of something that isn't an object, `int t(u...);`, a member's `t(u...)`, a
`static` or `new int(u...)`, the pack gives the one value (`#!case TempPackInParentheses`,
`#!case TempPackInParenthesesConverted`), or what a reference is bound to
(`#!case TempPackInParenthesesReference`).  With no elements they are `()`, which is zero
([dcl.init] p11, `#!case TempPackInParenthesesEmpty`) and which a reference can't have
(`#!case TempPackInParenthesesReferenceEmptyRefused`).  Two values are refused
(`#!case TempPackInParenthesesTwoRefused`, `#!case TempPackInParenthesesStaticTwoRefused`).

An empty pack expands to nothing: `Count()` and `Sum()` take no arguments
(`#!case TempVariadicSizeofAndExpansions`).  Recursion over a pack, a function that takes its first
element and calls itself with the rest, ends at a function that takes none
(`#!case VariadicRecursion`); a class template's partial specialisation for `<H, T...>` and an
explicit one for `<>` do the same for classes, deriving from or naming the instance for the rest
(`#!case VariadicClass`, `#!case PackMembers`, `#!case PackNonType`).  A partial specialisation may
be of a pack's pattern, `X<T*...>` or `X<Box<T>...>`, and is used when every argument is of the
pattern (`#!case TempPackSpecialisation`).  The pattern may be a pack of templates', `X<int>...`, and may
name a type that isn't the pack's (`#!case TempTemplatePackPattern`).  A pack of forwarding references passes on each argument
as it is, a string literal and a function too (`#!case TempPackForwarded`).

Packs named in one pattern are expanded together, element by element, and have the same length:
`Sum((int)sizeof(T) * I...)` pairs each type with its value ([temp.variadic] p6,
`#!case TempVariadicLockstep`); packs of two lengths are refused
(`#!case TempVariadicLengthMismatchRefused`).  A pack is named only in an expansion: `sizeof(T)`
with `T` a pack is refused ([temp.variadic] p6, `#!case TempVariadicUnexpandedRefused`).  A pattern
may hold an expansion of the same pack: in `Pair<Count<Ts...>, Ts>...` the inner `Ts...` is expanded
whole in each element of the outer expansion, before or after the element
(`#!case TempVariadicNestedSamePack`, `#!case TempVariadicNestedAfterElement`).

A member template's parameters may be its class's pack, already known, followed by a pack of its
own, deduced from the arguments left: `Pair<int, char>::Mix(1, 'a', 2.0, 3L, 4)` gives `B` three
types (`#!case TempVariadicClassPackThenOwn`).  The class's pack then takes exactly as many
arguments as it has elements, and a call with fewer is refused
(`#!case TempVariadicClassPackTooFewRefused`).

## Friends

<!-- tests TempFriends TempFriendSpecialisationOnlyRefused TemplateFriend
TempFriendSpecialisationCalled TempFriendSpecialisationAndFunction
TempFriendSpecialisationNoMatchRefused TempFriendSpecialisationReturnRefused
TempFriendSpecialisationDefinedRefused TempFriendSpecialisationDefaultRefused
TempFriendSpecialisationInlineRefused TempFriendDependentArguments TempFriendDependentMembers
TempFriendDependentPlaces TempFriendDependentProtected TempFriendDependentOtherRefused
TempFriendDependentObjectRefused TempFriendDependentPointerRefused -->

A class or class template may make friends of a function template, a class template, one
specialisation of a function template, or a function ([temp.friend] p1, `#!case TempFriends`).
`template<class U> friend int Peek(const A<U>&);` makes every specialisation of `Peek` a friend of
every `A`, and `template<class U> friend struct Reader;` every `Reader` (`#!case TemplateFriend`).
`friend int Only<int>(int);` makes only that specialisation a friend: `Only<char>` reading the
class's private member is refused (`#!case TempFriendSpecialisationOnlyRefused`).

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
(`#!case TempFriendSpecialisationCalled`), and `friend int h(int);` beside it is another function,
which a call takes first (`#!case TempFriendSpecialisationAndFunction`).  Refused are:

- one of no template declared before it, by its parameters
  (`#!case TempFriendSpecialisationNoMatchRefused`) or by what it returns
  (`#!case TempFriendSpecialisationReturnRefused`);
- one defined in the class (`#!case TempFriendSpecialisationDefinedRefused`);
- one declared `inline` (`#!case TempFriendSpecialisationInlineRefused`) or given a default argument
  (`#!case TempFriendSpecialisationDefaultRefused`, [temp.friend] p9).

A friend function defined in a class template is defined once for each instance of the class, when
it is used ([temp.friend] p4): `Get(A<char>(2))` calls the one `A<char>` defines
(`#!case TempFriends`).  It is found only by argument dependent lookup
([Friends declared in class templates](templates-instantiation.md#friends-declared-in-class-templates)).
Its body and its default arguments name the class template's parameters, a pack among them, as a
member function's do, in a local class and a lambda too, and each instance's has static locals of
its own (`#!case TempFriendDefinedNamesParameters`) ([`CCPPFunctionDeclarer::BindFriend`]).  One
whose parameters don't differ from instance to instance, `friend int F(int n) { return n; }`, is
defined again by the second instance made, and refused (`#!case TempFriendDefinedTwiceRefused`).

### Friend templates defined in the class

<!-- tests TempFriendDefined* -->

A friend function template may be defined in its class,
`template<class T> friend int F(const C& c, T t) { return c.v + t; }`.  It is a template of the
class's namespace whose definition sees the class's members, and a call finds it through the class
of an argument, or of one that class is a base of or is nested in the class
(`#!case TempFriendDefined`).  An operator's is found by its operands
(`#!case TempFriendDefinedOperator`).  In a class template each instance has its own, which sees the
instance's arguments (`#!case TempFriendDefinedInstance`, [`CCPPInstantiator::FriendTemplate`]).

When the namespace declares the template as well, before the class or after it, that is the same
template: it is then found as any other, may be called with its arguments written and specialised,
and has an address (`#!case TempFriendDefinedDeclared`).  Until then a call with no argument of the
class doesn't find it (`#!case TempFriendDefinedNotFoundRefused`, [namespace.memdef] p3), and
neither does `F<int>(c, 3)`, where `<` is an operator, as no template of the name has been found
(`#!case TempFriendDefinedExplicitRefused`, [temp.arg.explicit] p8; C++20 takes it).

It is defined once ([basic.def.odr] p1), so refused are a definition in the namespace too
(`#!case TempFriendDefinedAgainRefused`, `#!case TempFriendDefinedOperatorAgainRefused`), one in
another class (`#!case TempFriendDefinedByClassesRefused`), and one that two instances of a class
template define alike, `template<class T> friend int F(T)` in a `C<U>`
(`#!case TempFriendDefinedByInstancesRefused`).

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

- a template of the name with another parameter (`#!case TempFriendTemplateOverloadRefused`);
- `F(T, int)` where the friend is `F(T, T)`, though `F<int>` has the same type from both
  (`#!case TempFriendTemplateOtherTypeRefused`);
- one whose template parameter is a type where the friend's is a value
  (`#!case TempFriendTemplateOtherParameterRefused`);
- a function that isn't a template (`#!case TempFriendTemplateNotFunctionRefused`);
- another namespace's template (`#!case TempFriendTemplateNamespaceRefused`): the friend is of its
  class's namespace, or of the one its name is qualified by (`#!case TempFriendTemplateNamespaces`),
  as one instance is (`#!case TempFriendInstanceNamespaceRefused`).

The friend template's own declaration may name a private type of its argument, as a parameter's type
(`#!case TempFriendTemplatePrivateTypes`) or what it returns
(`#!case TempFriendTemplatePrivateResult`).  An overload's can't, so a call doesn't choose it
(`#!case TempFriendTemplatePrivateOverload`).

Without `template` before it, a friend's name says which it is ([temp.friend] p1):

- With arguments, `friend int F<int>(const C&);`, it is an instance.  The arguments it doesn't give
  are deduced from its type ([temp.deduct.decl] p1), and of several templates that have an instance
  of that type it is the most specialised one's (`#!case TempFriendInstanceDeduced`).  Another
  argument's instance isn't the friend (`#!case TempFriendInstanceDeducedOtherRefused`), a member
  template's among them (`#!case TempFriendMemberInstanceRefused`), nor is a less specialised
  template's (`#!case TempFriendLessSpecialisedRefused`).
- With a qualified name and no arguments, `friend int N::Peek(const C&, char);`, it is the function
  of that type that `N` has or, where there is none, the instance of its template that has the type
  (`#!case TempFriendQualifiedInstance`).
- With a name alone it is a function, and no template's instance
  (`#!case TempFriendFunctionNotTemplateRefused`).

A class template's member may be made a friend for every instance of the class,
`template<class T> friend int B<T>::Get(const C&, T);`, or for one,
`friend int D<int>::Get(const C&);` ([temp.friend] p5, `#!case TempFriendClassTemplateMembers`).
Another overload of the member isn't the friend
(`#!case TempFriendClassTemplateMemberOverloadRefused`), nor is the same member of another instance,
where one is named (`#!case TempFriendClassTemplateMemberOtherRefused`).

In a class template, the friend's parameters are those of the class's instance: with
`friend int Peek(const B<T>&);`, `Peek(const B<int>&)` is `B<int>`'s friend
(`#!case TempFriendOfEachInstance`) and may not read a `B<char>`
(`#!case TempFriendOfOtherInstanceRefused`).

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
(`#!case TempPartialSpecialisationDependentTypeRefused`); one whose arguments are the primary
template's own, `A<T, U>` (`#!case TempPartialSpecialisationSameAsPrimaryRefused`); and one whose
parameters have defaults (`#!case TempPartialSpecialisationDefaultRefused`).  A non-type argument
written as an expression of its parameters, `A<I + 5, I * 2>`, is accepted though C++14 refuses it,
and is never chosen ([Where the compiler differs](#where-the-compiler-differs)).

A primary template whose parameter is a pack has the pack's expansion as its own arguments, so a
specialisation that names its parameters in order is not the primary's own list: `C<T>` and
`C<T, U>` of `template<class... T> struct C` specialise it, as `Sum<N>` does
`template<int... N> struct Sum` (`#!case TempPartialSpecialisationOfPack`).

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
pattern with them is the arguments ([temp.class.spec.match] p1, p2).  An explicit specialisation for
exactly the arguments is used before any partial one; else the most specialised of the partial ones
that match ([Ordering](#ordering)); else the primary template (`#!case TestCPPSpecialisationMatch`,
`#!case TempPartialSpecialisations`).

The patterns are matched as types are in deduction ([Deduction from a
type](templates-deduction.md#deduction-from-a-type)):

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

A pattern that is an instance of a template template parameter, `S<C<A...>>` or `S<C<A>>`, matches
an instance of any class template that the parameter can stand for: `C` is the template and `A` its
arguments, those that come from defaults included
(`#!case TempSpecialisationOfAnyTemplatesInstance`).  The arguments are the ones the instance was
named with, even when the instance is itself made from a specialisation
(`#!case TempSpecialisationOfSpecialisedInstance`).  A template given as an argument is matched too,
`S<C, T*>` or `S<W, T>` for the one template `W` (`#!case TempSpecialisationForTemplateArgument`).

`const T` matches only a `const` type: `const int*` is a pointer that isn't itself `const`, so
matches `T*` and not `const T`, and `int* const` matches `T* const` and not `T*`
(`#!case TempPartialPointerQualifiers`, `#!case TempPartialSpecialisationCv`).

A part of a pattern that can't be deduced from, `typename Identity<T>::Type*` or
`Void<typename T::Type>`, takes the type the deduced parameters give it, and the specialisation
matches only if that is the argument; if it gives no type, as `T::Type` of a `T` without one, the
specialisation doesn't match, and isn't an error ([temp.class.spec.match] p2, [temp.deduct] p8,
`#!case TempSpecialisationNonDeduced`).  This is the `void_t` and `enable_if` idiom.  So it is where
the type that can't be made is an argument of what qualifies the name,
`typename V<typename T::type>::type`, though `V` never uses it
(`#!case TempSpecialisationQualifierFails`).

A partial specialisation may use the class template it specialises, and an explicit specialisation
end a recursion (`SAlign<T*>::Base` uses `SAlign<T>`; `SFactorial<0>`)
(`#!case TestCPP65GeneratorSpecialisation`).

### Ordering

<!-- tests TempPartialSpecialisationAmbiguousRefused TempPartialOrderingPackLast
TempSpecialisationOfAnyTemplateOrder -->

Of the partial specialisations that match, the one more specialised than every other is used
([temp.class.spec.match] p1).  One is at least as specialised as another when the other's pattern
can be deduced from its own; it is more specialised when the reverse fails ([temp.class.order] p1).
So `A<T*, T*>` is more specialised than `A<T*, U>`, `const T*` than `T*`, and `const volatile T`
than `const T` (`#!case TempPartialSpecialisations`, `#!case TempPartialSpecialisationCv`).

A pattern that ends in a pack is less specialised than one that matches the same arguments without
it: `N<true, T>` is chosen before `N<true, T, Args...>` ([temp.deduct.type] p9,
`#!case TempPartialOrderingPackLast`).  `S<W<T>>`, for one template, is more specialised than
`S<C<T>>`, for any (`#!case TempSpecialisationOfAnyTemplateOrder`).

When two match and neither is more specialised, the program is refused: `A<int, int>` with `A<T, T>`
and `A<T, int>`, "More than one specialisation of the template matches, and none is more
specialised" (`#!case TempPartialSpecialisationAmbiguousRefused`).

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
TempSpecialisationMemberPrivate* TempSpecialisationMemberLater TempSpecialisationMemberValueForType
TempSpecialisationMemberTypeLater TempSpecialisationMemberTypeLaterRefused
TempSpecialisationMemberTypesDefinedOutside -->

A partial specialisation is a class template of its own: its members are the ones it declares, none
of the primary template's, and one defined outside it has its parameter list,
`template<class T> int A<T*>::G() { ... }` ([temp.class.spec.mfunc] p1,
`#!case TempPartialSpecialisationMembers`).  Its parameters and what it returns may be types of the
specialisation, `typename A<T*>::In`, though the primary template has a type of the name
(`#!case TempSpecialisationMemberTypesDefinedOutside`,
`#!case TempSpecialisationMemberOtherInstanceTypeRefused`).  Calling a primary template's member on an instance that
uses the specialisation is refused (`#!case TempPartialSpecialisationNoPrimaryMemberRefused`).

So a member's name means what the specialisation declares, whatever the primary template has of the
name: a value where that has a function, a function or a member template where it has a value, an
enumerator, or an array of another size, called, read or its address taken
(`#!case TempSpecialisationMemberOtherKind`).  Its access is the specialisation's too: with
`template<class T> class B { static const int k = 1; };` and a `B<T*>` whose `k` is public,
`B<int*>::k` is taken (`#!case TempSpecialisationMemberOtherAccess`), and the other way round
refused (`#!case TempSpecialisationMemberPrivateRefused`), in a template that names `B<T>::k` too
(`#!case TempSpecialisationMemberPrivateInTemplateRefused`).

The specialisation may be written after the template that names the member, as long as it comes before
the first use that would choose it ([temp.class.spec] p1).  `template<class T> int Get() { return
B<T>::k; }` reads what each instance declares, in its body, a default argument, an array's bound, a
template's argument, an alias or a class nested in the instance
(`#!case TempSpecialisationMemberLater`).  Without `typename`, `B<T>::k` is a value though `B` has a type
of the name: `(B<T>::k) + p`, `B<T>::k * p` and `B<T>::f(4)` are a sum, a product and a call
(`#!case TempSpecialisationMemberValueForType`).  With it, it is a type though `B` has a value
(`#!case TempSpecialisationMemberTypeLater`).  An instance in which it is the other is refused
(`#!case TempSpecialisationMemberTypeLaterRefused`), and so is one whose specialisation, written later,
has it private (`#!case TempSpecialisationMemberPrivateLaterRefused`).  The parser binds such a name to
the class template's member as it reads it, and once the unit is read unbinds those whose class
template has specialisations, for each instance to look up its own
([`CCPPParser::UnbindSpecialisedMembers`]).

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
member type of the class template that it doesn't declare ([temp.expl.spec] p5,
`#!case TempExplicitSpecialisationLacksMemberClassRefused`,
`#!case TempExplicitSpecialisationLacksMemberTypedefRefused`).

A specialisation may declare as a type what the class template declares as a value, or the other way
round ([temp.expl.spec] p5).  `B<long>::X`, written as the explicit specialisation
`template<> struct B<long>` is, is that specialisation's `X`, a type or a value as it declares it
(`#!case TempSpecialisationTypeForValue`, `#!case TempSpecialisationValueForType`,
`#!case TempSpecialisationTypeAsValueRefused`), and a member of it defined outside it finds its
names, not the class template's (`#!case TempSpecialisationMemberScope`,
[`CCPPParser::SpecialisationMember`], [`CCPPParser::QualifyingScope`]).  Of an instance written any
other way, a partial specialisation's or through a typedef, the parser can't tell which is meant.
It takes the name as the class template's value, except where only a type can be: before a
declarator's name, `C<int*>::X c;`, or after `typename` or `new`
(`#!case TempPartialSpecialisationTypeForValue`).  An instance whose member is no type is then
refused (`#!case TempSpecialisationTypeOtherInstanceRefused`,
`#!case TempSpecialisationTypenameOfValueRefused`).

An explicit specialisation's nested classes are its own as well, whatever its template's of the name
are ([temp.expl.spec] p5).  They and their members may be defined outside it,
`struct B<long>::Y { ... };` and `int B<long>::X::G() { ... }`, and a member function defined there
may take one (`#!case TempSpecialisationNestedClassDefinedOutside`), though nothing has used
`B<long>` before (`#!case TempSpecialisationNestedClassFirstNeeded`,
[`CCPPNames::ExplicitSpecialisationClass`]).  One that isn't defined isn't its template's
(`#!case TempSpecialisationNestedClassNotDefinedRefused`).

A member defined outside belongs to the primary template when the class's arguments are the
declaration's parameters in order and the primary has as many, a pack where they have one; else to
the partial specialisation written the same way.  So with `template<class... A> struct Args`,
`template<class T, class... R> int Args<T, R...>::F() { ... }` is the member of the specialisation
for `T, R...` (`#!case TempSpecialisationOfPackMemberDefinedOutside`), and `S<C<A...>>::F` that of
the one for any template's instance (`#!case TempSpecialisationOfAnyTemplateDefinedOutside`).  The
two are compared with each one's template parameters named by their places
([`CCPPInstantiator::NameParametersByPlace`]), so `template<class U> int A<U*>::F() { ... }` is a
member of `template<class T> struct A<T*>` (`#!case TempSpecialisationMemberOtherParameterNames`).

A static data member is matched the same way: `template<class T> const int A<T*>::n = 1;` defines
the `n` of each instance made from the specialisation, whether the primary template has an `n` or
not (`#!case TempSpecialisationStaticDefinedOutside`).  So is a member function of a
specialisation's member class, `template<class T> int A<T*>::In::G() { ... }`
(`#!case TempSpecialisationMemberClassFunctionDefinedOutside`), and both with a pack in the
specialisation (`#!case TempSpecialisationMembersOfPackDefinedOutside`).  The parser looks members
up in the primary template only, so [`CCPPInstantiator::OutsideMemberNameOwner`] gives what follows
a specialisation in such a name the specialisation's own symbols.

## Function templates

<!-- tests TempFunctionRedefinitionRefused TempFunctionReturnTypeInSignature TemplateDeclaredOnly
TempFunctionTemplateRedeclaredTypeNamedTwoWays TempFunctionTemplatesOfOtherClassesOverload
TempFunctionTemplatesToldApartByConst TempMemberFunctionsToldApartByConst
TempFunctionTemplateRedeclaredParameterForms TempFunctionTemplatesToldApartByValueType
TempFunctionTemplateValueTypeTwoWays TempFunctionTemplateValueTypeTwiceRefused
TempFriendTemplateValueType TempFriendTemplateOtherValueTypeRefused -->

A function template defines a function for each list of arguments ([temp.fct] p1).  It may be
declared and defined later, and called where only its declaration is seen
([Point of instantiation](templates-instantiation.md#point-of-instantiation)).  A call where nothing
is evaluated, in `sizeof`, `decltype` or `noexcept`, needs only the declaration, and a template that
is never defined is called that way (`#!case TemplateDeclaredOnly`).

Function templates overload one another and functions that aren't templates ([temp.fct] p2).  Two
declarations are of one template when their names, parameter lists and function types, return type
included, are equivalent: the names of the parameters don't matter ([temp.over.link] p3, p6).  So
`template<class T> int F(T)` and `template<class U> int F(U)` both defined are one template defined
twice, refused (`#!case TempFunctionRedefinitionRefused`).  A return type is part of a function
template's signature: `template<class T> int F(T)` and `template<class T> long F(T)` are two
templates, a call to which is ambiguous, but whose instances are told apart by the type they are
converted to, `int (*p)(int) = F;` ([temp.over.link] p2, [defns.signature.templ],
`#!case TempFunctionReturnTypeInSignature`).

The template's own parameters are part of its signature too: `template<int* P> int F()` and
`template<int& P> int F()` are two templates (`#!case TempFunctionTemplatesToldApartByValueType`),
and a friend declaration names the one with its parameters' types
(`#!case TempFriendTemplateOtherValueTypeRefused`).  The type of one that is a value is compared as
it is written when it names a parameter, and as the type it is when it doesn't, so that
`template<I N>` declares what `template<const int N>` defines
([`CCPPInstantiator::SameTemplateHeads`], `#!case TempFunctionTemplateValueTypeTwoWays`).

The compiler compares the function's parameters' types as written, not their meaning.

What is written is first made one spelling ([`CCPPSymbolKey::AppendParameter`]):

- A type's name is its qualified name however it is reached, and a class-key before it is left out
  ([`CCPPSymbolKey::QualifiedTypeToken`]).
- `const` is put after what it qualifies, and the parameter's own `const` is left out.
- An array or a function is the pointer it is taken as, and `(void)` is `()` ([dcl.fct] p4, p5)
  (`#!case TempFunctionTemplateRedeclaredParameterForms`).

So a template declared with `struct E*` and defined with `E*`, with `N::R*` and, after
`using N::R;`, `R*`, or with `const struct N::R&` and `N::R const&`, is one template.  A class
template's member function and member template defined outside it are matched so too
(`#!case TempFunctionTemplateRedeclaredTypeNamedTwoWays`).  Two templates whose parameters are
classes of one name in two namespaces stay two
(`#!case TempFunctionTemplatesOfOtherClassesOverload`).

Each template argument, and each function's parameter list in it, is a type of its own
([`CCPPSymbolKey::GetTypeParts`]).  So these are two templates each
(`#!case TempFunctionTemplatesToldApartByConst`), or two members of a class template
(`#!case TempMemberFunctionsToldApartByConst`):

- `F(P<const T>&)` and `F(const P<T>&)`;
- `F(void (*)(const T&))` and `F(void (*)(T&))`;
- `F(int (M::*)() const)` and `F(int (M::*)())`.

### Partial ordering

<!-- tests TempFunctionPartialOrdering TempFunctionPartialOrderingVariadic
TempFunctionOrderingAmbiguousRefused PartialOrdering TestCPP65GeneratorTemplateOverloads
TempFunctionPartialOrderingTemplateTemplate TempOrderConstructors TempOrderConversions
TempOrderOperators TempOrderOperatorAmbiguousRefused TempOrderConstructorAmbiguousRefused
TempOrderValueAndReference TempPackOrdering TestCPPTemplatesPackOrderingTaken
TempOrderMemberOwnClass -->

When two function templates' instances fit a call equally well, the more specialised template is
chosen ([temp.func.order] p2, [over.match.best] p1).  A template is at least as specialised as
another when the other's parameters can be deduced from its own, each of its own parameters made a
unique type ([temp.func.order] p3, p4, [temp.deduct.partial] p2).  So these are more specialised
(`#!case TempFunctionPartialOrdering`, `#!case PartialOrdering`):

- `T*` than `T`;
- `const T*` than `T*`;
- `const T&` than `T&`, for a `const` argument;
- `(T, T)` than `(T, U)`;
- `C<A>*`, with `C` a template template parameter, than `T*`, and `W<T>*` than `C<A>*`
  (`#!case TempFunctionPartialOrderingTemplateTemplate`).

A template without a pack is more specialised than one with: `K(1)` calls
`template<class T> int K(T)`, and `K(1, 2)` and `K()` call the variadic `K` ([temp.deduct.partial]
p8, `#!case TempFunctionPartialOrderingVariadic`).  The compiler puts `f(T)` before `f(T, U...)` for
a call with one argument in the same way, where C++14 finds the two ambiguous
(`#!case TestCPPTemplatesPackOrderingTaken`).  Of two with packs, the one whose pattern the other's
takes is, `A*...` than `A...`, and one with a parameter before the pack than one that is only a
pack, `(T, A...)` than `(A...)` (`#!case TempPackOrdering`).  Member function templates whose
parameters are pointers to member functions of different shapes, `void (M::*)()`, `bool (M::*)()`
and `void (M::*)(A*)`, are told apart as their arguments are deduced
(`#!case TestCPP65GeneratorTemplateOverloads`).

<!-- tests TempOrderingBesideTemplate* -->

A template parameter that no parameter's type names, and that the call writes, isn't asked for:
`F<V>(&n)` of `template<template<class> class X, class T> int F(T)` and `F(T*)` calls the second
([temp.deduct.partial] p11, `#!case TempOrderingBesideTemplate`), and two that are otherwise alike are
ambiguous (`#!case TempOrderingBesideTemplateAmbiguousRefused`).

When neither is more specialised the call is ambiguous and refused: `F(1, 1)` with `F(T, int)` and
`F(int, T)` (`#!case TempFunctionOrderingAmbiguousRefused`).  A class's member templates are
ambiguous in the same way ([Overloading](overloading.md#function-templates-among-the-candidates)),
and so are two called with no arguments, `F<int>()` of `template<class T = int> int F()` and
`template<class T = int, class U = int> int F()`.

Templates that no written call names are chosen in the same way ([`CCPPOverloads::BestTemplate`]):

- a constructor's: of `A(T)` and `A(T*)` a pointer takes the second, and of `A(U)` and
  `A(const A<U>&)` an object of another instance does (`#!case TempOrderConstructors`);
- a conversion function's, by the types they convert to ([temp.deduct.partial] p3): of `operator T`
  and `operator T*`, the second gives a pointer (`#!case TempOrderConversions`);
- an operator's, a member or not: of `operator*(T, S)` and `operator*(T*, S)` a pointer takes the
  second (`#!case TempOrderOperators`).

The one chosen is then a candidate beside the functions that aren't templates, which are preferred
only where they take the operands as well.  A member template of a class template is ordered with
its class's parameters as the instance gives them, so one that takes the class itself,
`template<class D = int> W(W&, int)` in `W<int, 2>`, is more specialised than one that takes any
instance, `template<class U, int M> W(W<U, M>&, int)`, and `G(U, T*)` than `G(U, V*)`
(`#!case TempOrderMemberOwnClass`).  Two templates that take them as well, neither more specialised,
are ambiguous (`#!case TempOrderOperatorAmbiguousRefused`,
`#!case TempOrderConstructorAmbiguousRefused`).

An object is taken as well by a parameter that is a value as by one that is a `const` reference
([Overloading](overloading.md#ranking-within-a-rank)), so of `f(U)` and `f(const W<U>&)` a `W<int>`
calls the second (`#!case TempOrderValueAndReference`).

## Alias templates

<!-- tests TempAliasMemberOfInstance AliasTemplate TempAliasTemplates TempAliasSelfReferenceRefused
TempDeduceThroughAlias TempAliasNonDeduced TempAliasNonDeducedChosen TempAliasSubstitutionFailure
TempAliasBase TempAliasBaseDependent TempAliasBaseNoClassRefused TempAliasBaseSelfRefused
TempAliasQualifier TempAliasOfSpecialisation -->

An alias declaration after `template<...>` declares an alias template, a name for a family of types
([temp.alias] p1): `template<class T> using B = Box<T>;`, `using Ptr = T*;`,
`template<class T, int N> using Arr = T[N];` (`#!case AliasTemplate`).  An alias template's name
with arguments is the type it names with the arguments put in ([temp.alias] p2): `B<int>` is
`Box<int>`, and an alias with a pack, `Tp<char>` of `Tup<T..., int>`, is `Tup<char, int>`
(`#!case TempAliasTemplates`).  It may be declared in a class.  A function template's parameter
written through an alias is deduced as the type it names: `Read(Ptr<T> p)` from a `long*` gives `T`
as `long`, `Get(A<T>& a)` from a `V<int>`, and `Other(Second<int, U>* p)`, with an alias that drops
its first parameter, from a `V<char>*` (`#!case TempDeduceThroughAlias`).  An alias of a type that
can't be deduced from, `using V = typename T::type;`, leaves `T` to be written or deduced elsewhere:
`f<B>(7)` calls `f(V<T> v)` (`#!case TempAliasNonDeduced`), and rather than an `f(...)`
(`#!case TempAliasNonDeducedChosen`).  A `T` with no `type` is a substitution failure
(`#!case TempAliasSubstitutionFailure`, [SFINAE](templates-deduction.md#sfinae)).

A class template's member alias template sees the arguments of the instance it is named through:
with `template<class U> using R = T;` in `A<T>`, `A<char>::R<int>` is `char`
(`#!case TempAliasMemberOfInstance`).  Named through a specialisation it is the specialisation's
own, whatever the class template has of the name: with `template<class A, class B> using Apply = A;`
in `Select<V>` and `= B;` in `Select<false>`, `typename Select<V>::template Apply<int, char>` is
`char` where `V` is `false` (`#!case TempAliasOfSpecialisation`).

An alias template's name with arguments is a class wherever a class's name may be, if the type it
names is one ([`CCPPDeclarators::AliasArgumentsType`]).  It names a base,
`struct D : Al<int> { };`, which the constructor's list and a `using` declaration may name by the
alias or by the class template, `Al<int>(5)` or `B<int>(5)` (`#!case TempAliasBase`); in a class
template too, of a constant that depends, as the library's `bool_constant<!T::value>`, of a parameter
itself, of a pack's elements, and as the template a template template parameter is given
(`#!case TempAliasBaseDependent`).  It qualifies the class's members: `Al<int>::s`, `&Al<int>::v`,
`typename Al<T>::I`, `b.Al<int>::v` (`#!case TempAliasQualifier`).  An alias of a pointer is no base
(`#!case TempAliasBaseNoClassRefused`), nor is the class itself, `struct D : Id<D> { };`
(`#!case TempAliasBaseSelfRefused`).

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
(`#!case VariableTemplate`).  A variable template is partially specialised as a class template is,
`template<class T> int gKind<T*> = 2;`, `template<class T, int N> int gKind<T[N]> = N;`
([temp.class.spec], `#!case TempVariablePartialSpecialisation`).

A variable template may be declared `extern`, `template<class T> extern T v;`, and used before it is
defined (`#!case TempVariableTemplateExtern`, [`CCPPInstantiator::DefineVariableTemplate`]).  g++ 13
leaves such an instance undefined at the link; clang 18 defines it.  Two definitions after the
declaration are refused (`#!case TempVariableTemplateExternTwiceRefused`), as clang refuses them.

One in a namespace may be specialised outside it by its qualified name,
`template<> int N::v<char> = 3;` and `template<class T> int N::v<T*> = 5;`
(`#!case TempVariableTemplateSpecialisedOutside`), each once
(`#!case TempVariableTemplateSpecialisedOutsideTwiceRefused`).

A variable template in a class is a static data member template ([temp] p1, [temp.static] p1):
`template<class T> static const int size = sizeof(T);`.  It may be defined outside the class,
`template<class T> T S::value = T(7);`, and partially specialised outside it,
`template<class T> int S::kind<T*> = 2;` (`#!case TempVariableTemplateStaticMember`).

One of a class template is each instance's own, and sees the instance's arguments.  It is named in
the class, through an instance, an object, a pointer and a derived class.  It is defined outside
with both parameter lists, `template<class C> template<class T> T W<C>::value = ...;`
(`#!case TempMemberVariableTemplateOfClassTemplate`).  It may be partially specialised outside the
class, naming the class's parameters its own way
(`#!case TempMemberVariableTemplatePartialOutside`).  A partial specialisation of it in the class is
refused, as g++ refuses it (`#!case TempMemberVariableTemplatePartialInClassRefused`).

A variable template's instance, and a class template's static data member, may be explicitly
instantiated ([Explicit instantiation](templates-instantiation.md#explicit-instantiation)).

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [temp.inst] p17 | The limit on the depth of recursive instantiation; an infinite recursion is undefined | 1024, or what the compile option sets; past it an error naming the chain ([Limits](templates-instantiation.md#limits)) |
| [temp.res] p8 | A template no argument could make valid, never instantiated: no diagnostic required | Refused for an undeclared name that isn't dependent; other such errors are accepted ([Two-phase lookup](templates-instantiation.md#two-phase-lookup)) |
| [temp.inst] p11 | Whether a virtual member function that nothing else needs is instantiated | It is made with the class's vtable, which an object of the class needs ([Implicit instantiation](templates-instantiation.md#implicit-instantiation)) |
| [temp.point] p8 | Which of a function template instance's points of instantiation is used: the end of the unit is one | The end of the unit ([Point of instantiation](templates-instantiation.md#point-of-instantiation)) |
| [temp.explicit] p11 | An entity explicitly instantiated in one unit and only declared `extern template` in another, with no definition anywhere: no diagnostic required | The link fails, the instance's functions missing |
| [temp.spec] p5 | An explicit instantiation definition given twice in a program: no diagnostic required | Refused in one unit; across units the copies are shared, as an implicit instance's are ([Assembly Output](output.md#what-units-share)) |
| [temp.expl.spec] p6 | A use before an explicit specialisation is declared: no diagnostic required | Refused when the use made the instance; [Explicit specialisation](templates-instantiation.md#explicit-specialisation) |

## Where the compiler differs

<!-- tests TestCPPTemplatesPartialMemberType -->

The compiler accepts these, which C++14 refuses:

- Two template parameters of one name, `template<class T, class T>`
  ([Template parameters](#template-parameters)).
- A call that C++14 finds ambiguous between `f(T, U...)` and `f(T)`
  ([Partial ordering](#partial-ordering)).
- A partial specialisation whose non-type argument is an expression of its parameters,
  `template<int I> struct A<I + 5, I * 2>` ([temp.class.spec] p8): it is never chosen.
- A friend that names a type without `typename` or its key, `friend T::X;`, and any other that names
  no type, `friend X;` ([class.friend] p3; tried).
- A named object given for a function template's parameter `B<T>&&` ([dcl.init.ref] p5; tried).
- A `static_assert` or other error in a class template instance named by a function template's
  type: it takes the template out of the call as a substitution failure ([temp.deduct] p8 makes
  only the immediate context's errors soft).

It refuses these, which C++14 takes:

- A partial specialisation for a template template parameter's instance alone, `struct S<X<int> >`
  ([temp.class.spec] p8; tried).
- A parameter in a class's arguments that are in another's, `F(Q<B<T> >)`; and the `T` of
  `F(Q<const T>)` given a `Q<const int>` is `const int` ([temp.deduct.type] p8; tried).
- `using typename B<T>::B;`, which inherits no constructors as `using B<T>::B;` does
  ([class.qual] p2; tried).
- A zero or negative array bound in a function template's parameter type, which C++14 makes a
  substitution failure ([SFINAE](templates-deduction.md#sfinae)).
- A partial specialisation of a member variable template in its class, as g++ refuses it
  ([Variable templates](#variable-templates)).
- A member type of a partial specialisation whose name the class template declares as a value, named
  without `typename` where a value could be: with
  `template<class T> struct C { static const int X = 1; };` and
  `template<class T> struct C<T*> { struct X { int v; }; };`, `C<int*>::X * p;` and
  `sizeof(C<int*>::X)` ([temp.class.spec.mfunc] p1, `#!case TestCPPTemplatesPartialMemberType`).
  `typename C<int*>::X * p;` is taken.

## Not supported

<!-- tests TestCPPTemplatesAlignasPacks -->

- A pack expansion in an `alignas`, which [temp.variadic] p4 allows: `alignas(N...)` of values is
  refused, and so is a class with `alignas(T...)` of types where it is used.  When a class's first
  use is in a `static_assert` the second isn't noticed, and changes nothing
  (`#!case TestCPPTemplatesAlignasPacks`).
- Two definitions of an instance's member template's explicit specialisation aren't known to be one
  if only one writes its arguments: `template<> template<> int A<int>::F(char)` and
  `template<> template<> int A<int>::F<char>(char)`.  The first is used.
- A name alone that is a type or a template of the partial specialisation a base is of, where
  a variable, function or enumerator outside the class has the name: with `int Y;`, `Y y;` in
  `struct D : A<char*>`.  The parser reads the name as a value.  Write `A<char*>::Y`.
