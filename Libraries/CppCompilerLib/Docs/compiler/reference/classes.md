# Classes

Clause 9 of C++14, classes, as the compiler takes them: how a class is defined and named; its
members; member functions and `this`; static members; unions; bit-fields; nested and local classes;
and the kinds of class the language names (trivial, standard layout).  Each rule is said in the
page's own words with its N4140 section, and beside it the cases that show it.  A class's bases,
access, and special members (constructors, destructors, copying) are on
[Derived Classes](derived.md), [Member Access Control](access.md) and [Special Member
Functions](special.md).

The rules here are the same on both processors; every case on this page returns the same value on
the W65C816 and the 65C64.  Where the bytes of a class go, its members, bit-fields, unions and
empty classes, differs between them and is on [Data Layout](data.md); a class's vtable and type
info are on [Objects at Run Time](objects.md), and the labels of its members on
[Names](names.md#members).

What C++14 leaves to the implementation in this clause, and the compiler's answers, are gathered
at the end in [Left to the implementation](#left-to-the-implementation), and where the compiler
differs from C++14 in [Where the compiler differs](#where-the-compiler-differs).

## Class definitions

<!-- tests TestCppParserClassAlignas ClassEmptyClassSize -->

A class is a type, defined by a class specifier: `class`, `struct` or `union`, attributes, its name,
then its bases and its members in braces ([class] p1).  `struct` and `class` differ only in the
access their members and bases have when none is written ([Member Access Control](access.md)).  An
`alignas` and attributes go between the key and the name: `struct alignas(8) S`,
`struct alignas(S) [[deprecated]] T` and the declaration `class alignas(4) U;` are taken
(`#!case TestCppParserClassAlignas`); what `alignas` does to the layout is on
[Data Layout](data.md#alignas).

A class's name is declared as soon as it is seen, so its members may name it, and the class is
defined at its closing brace ([class] p2).  Each class definition is a new type: two classes with
the same members are different types, two functions taking them are overloads, and one can't be
assigned to the other ([class.name] p1).  A class is defined once in a unit; a second definition
is refused ([Basic Concepts](basic.md#one-definition-rule)), and `struct S;` before or after
the definition only declares it again.

A class's name hides a variable or function of the same name in an enclosing scope; declared in the
same scope as a variable, function or enumerator of its name, the class is then named only as
`struct S` ([class.name] p2): `struct stat s; stat(&s);` declares `s` of the class `stat` and passes
its address to the function `stat`.  `struct S;` in a block declares a new class there, hiding an
outer `S`.  How `struct S` finds a name is on [Basic Concepts](basic.md#elaborated-type-specifiers).

A class written as `struct A::S { ... }` defines a class declared before in `A`, and C++14 asks
for the definition to be in a namespace enclosing `A` ([class] p11).  The compiler doesn't check
where it is: `namespace B { struct A::S { int v; }; }` is taken.  A typedef's name can't be the name
in a class head ([class.name] p5); the compiler takes `typedef S T; struct T { int w; };` without
a word and drops the definition, `T` still naming `S`.

An object of a class has a size above zero, so that two objects have different addresses ([class]
p4, `#!case ClassEmptyClassSize`): an empty class, one with no data members, vtable pointer or
virtual bases and only empty bases, is 1 byte
([Data Layout](data.md#empty-classes-and-empty-bases)).

## final

<!-- tests ClassFinalAllowed ClassFinalBaseRefused ClassFinalBaseUnusedRefused
ClassFinalTemplateBaseRefused DerivedLocalFinalBaseRefused ClassFinalNotVirtualRefused -->

A class declared `final` after its name can't be a base class ([class] p3).  Deriving from one is
refused, whether or not anything uses the derived class (`#!case ClassFinalBaseRefused`,
`#!case ClassFinalBaseUnusedRefused`), and so is deriving from an instance of a class template
declared `final` (`#!case ClassFinalTemplateBaseRefused`) or, in a function, from a local class
declared `final` (`#!case DerivedLocalFinalBaseRefused`).  A class declared `final` may itself
derive from another (`#!case ClassFinalAllowed`).  `final` after the name is always taken as this
specifier when a `:` or `{` follows, so `struct A final { };` defines `A`, and
`struct B final : C { };` in a class defines a nested class rather than a bit-field named `final`.

On a member function, `final` and `override` are allowed only on a virtual function, each at most
once ([class.mem] p8): `int h() final;` of a function that isn't virtual is refused
(`#!case ClassFinalNotVirtualRefused`).  What `final` and `override` mean for overriding is on
[Derived Classes](derived.md).

## Trivial and standard layout classes

<!-- tests ClassTriviallyCopyable ClassStandardLayoutFirstMember ClassUnionCommonInitialSequence -->

C++14 names some kinds of class by what they have ([class] p6 to p10):

| Kind | A class that |
|---|---|
| Trivially copyable | Has no copy or move constructor, copy or move assignment, or destructor that the program wrote: each is the compiler's, and the compiler's does only what copying or destroying the bytes would. |
| Trivial | Is trivially copyable, and has a default constructor that is the compiler's and does nothing. |
| Standard layout | Has no virtual functions or virtual bases, no reference members, the same access for all its non-static data members, members and bases that are standard layout, its non-static data members in only one class of its hierarchy, and no base of the type of its first member. |
| POD | Is trivial and standard layout, and so are its members. |

None of these has a vtable.  The type traits `__is_trivially_copyable`, `__is_trivial`,
`__is_standard_layout` and `__is_pod` answer them ([Extensions](extensions.md#type-traits)).

An object of a trivially copyable class may be copied as its bytes: copying `sizeof(T)` bytes
from one into another gives the second the first's value ([basic.types] p3,
`#!case ClassTriviallyCopyable`).

A standard layout object with data members is at its first member's address, and one without is
at its first base's ([class.mem] p19): `*reinterpret_cast<int*>(&s)` reads `s`'s first `int`, and a
class derived from a standard layout class, adding no members, is at the address of its base's
first member (`#!case ClassStandardLayoutFirstMember`).  So no padding comes before the first
member.

Two standard layout structs are layout compatible when they have as many non-static data members as
each other and, in order, those are of layout compatible types ([class.mem] p16), and two unions
when their members are, in any order (p17).  The leading members of two structs that pair up so are
their *common initial sequence*; bit-fields pair up only with bit-fields of the same width.

When a standard layout union holds one of several standard layout structs, the common initial
sequence of any of them may be read ([class.mem] p18): a union of `struct A { int tag; int x; }`
and `struct B { int tag; char c; }` written through `a.tag` reads the same through `b.tag`
(`#!case ClassUnionCommonInitialSequence`).  The compiler places each member after the one before
it, at its type's member alignment ([Data Layout](data.md#class-layout)), so any two such structs
agree there, unless a `#pragma pack` or an `alignas` on a member differs between them.

## Members

<!-- tests ClassMemberDeclaredTwiceRefused ClassMemberFunctionDeclaredTwiceRefused
ClassFieldHidesClass ClassFieldNamedAs* ClassTypedefNamedAs* ClassFunctionNamedAsTypedefRefused
ClassMemberNamedAsClassRefused ClassMemberRulesKept ClassMemberAddressOrder
TestCPP65GeneratorClasses TestCPPMemberOrderAcrossAccess -->

A class's members are what its braces declare: data members, member functions, nested types
(classes, enumerations and typedefs), and the enumerators of an unscoped enumeration defined in
it.  Data members and member functions are static or not ([class.mem] p1).  No member can be added
to a class after its closing brace.  A member declaration declares at least one member (`int;` is
refused), except a `friend`, an unnamed bit-field, a `using` declaration of a base's member, or a
lone `;`.

A member is declared once in its class: a second `int a;` is refused
(`#!case ClassMemberDeclaredTwiceRefused`), and so is a second declaration of a member function
with the same parameters (`#!case ClassMemberFunctionDeclaredTwiceRefused`).  A nested class may be
declared in the class and defined later.  Member functions of one name with different parameters
or qualifiers are overloads ([Overloading](overloading.md)).

A typedef's name is no other member's in the class, before it or after it, in a class template too
([`CCPPParser::CheckRedeclaration`]): `typedef int type; int type;` is refused
(`#!case ClassFieldNamedAsTypedefRefused`, `#!case ClassTypedefNamedAsFieldRefused`,
`#!case ClassFieldNamedAsTypedefTemplateRefused`), and so is `void type();`
(`#!case ClassFunctionNamedAsTypedefRefused`).  A name that the class's `using` declaration names is
the class's own in this ([namespace.udecl] p10, `#!case ClassTypedefNamedAsUsingRefused`,
`#!case ClassFieldNamedAsUsingTypeRefused`, `#!case ClassFieldNamedAsUsingFieldRefused`).  A nested class
or enumeration is hidden by a member of its name, and is still named with its key, `struct C::stat`; a
base's type is hidden as any member of a base is (`#!case ClassFieldHidesClass`).

A member can't be declared `extern` or `register` ([class.mem] p5); the compiler takes both, the
member being an ordinary data member.  `mutable` is on [Declarations](declarations.md).

No static data member, member function, nested type, enumerator of an unscoped member enumeration,
or member of an anonymous union of a class `T` may be named `T`, and neither may a non-static
data member when `T` has a constructor the program declares ([class.mem] p14, p15).  A member
function named `T` is a constructor, so `int S();` is refused as a constructor with a return
type.  Of the rest, the compiler refuses only a static data member: `static int S;` in `S`
(`#!case ClassMemberNamedAsClassRefused`).  It takes `typedef int S;`, `enum { S };` and
`union { int S; };` in `S`, and `int S;` in an `S` with a constructor.

`#!case ClassMemberRulesKept` gathers what these rules leave allowed: `const` and `&`/`&&`
overloads of one name, a `static const int` and a `static constexpr double` given their values in
the class, a static member function, a member function defined outside, an anonymous union, a
union with a member function, and a local class with one.

Non-static data members of one access are at increasing addresses in an object, in the order they
are declared ([class.mem] p13, `#!case ClassMemberAddressOrder`).  C++14 leaves the order of members
of different access open; the compiler places every member in the order it is declared, whatever its
access, and pads between them as [Data Layout](data.md#class-layout) says: `char` members declared
`public`, `private`, `public` and `protected` are at offsets 0 to 3 on both processors
(`#!case TestCPPMemberOrderAcrossAccess`).

`#!case TestCPP65GeneratorClasses` runs classes on the 65C64 as a program uses them: objects
passed and returned by value, a class whose members have copy constructors, a class template with
operators, member functions called through `.` and `->`, constructors and destructors, polymorphic
classes with several bases (their vtables are on [Objects at Run Time](objects.md#vtables)), a
member of an unnamed struct type, and an unnamed union in a class template, which is a different
class in each instance.

### Default member initialisers

<!-- tests ClassDefaultMemberInitialisers ClassDefaultInitialiserCheckedRefused
ClassDefaultInitialiserNotUsedByConstructorRefused ClassDefaultInitialiserNarrowingRefused
ClassDefaultInitialiserExplicitRefused ClassDefaultInitialiserPrivateRefused
ClassDefaultInitialiserNestedRefused ClassDefaultInitialiserUnionRefused
ClassDefaultInitialiserLocalClassRefused ClassDefaultInitialiserLocalUsesAutomaticRefused
ClassDefaultInitialiserInstanceRefused ClassDefaultInitialiserInstanceConstructorRefused
ClassDefaultInitialisersTaken ClassDefaultInitialiserStaticFunctionAddress
ClassDefaultInitialiserNamesLaterMembers ClassDefaultInitialiserLaterMemberHides
ClassDefaultInitialiserLaterType ClassDefaultInitialiserLaterMembersLocalAndTemplate
ClassStaticInitialiserLaterMemberRefused ClassDefaultInitialiserNeverDeclaredTypeRefused -->

A non-static data member may have an initialiser in its class, after `=` or in braces: a *default
member initialiser* ([class.mem] p4).  A constructor that doesn't initialise the member in its
member initialisers initialises it from this; one that does ignores it ([class.base.init] p9).  An
initialiser may use the members declared before it, as they are initialised first:
`int a = 1; int b = a + 1;` gives `b` 2, and 11 when a constructor gives `a` 10
(`#!case ClassDefaultMemberInitialisers`).  The class is complete in an initialiser, so `sizeof` of
it is taken, and `this` is the object being made ([Expressions](expressions.md#this)).

A class with default member initialisers is still an aggregate in C++14: `S s = { 2 };` gives the
first member 2 and the rest their initialisers.  The order of initialisation, and what a
constructor does with these, is on [Special Member Functions](special.md).

A default member initialiser is checked once, where its class is defined, as the initialiser of an
object of the member's type written in the class ([`CCPPCheck::CheckDefaultInitialisers`]), by a
build and by the IDE's check alike.  What is wrong with it is an error whether or not anything uses
it: with no object of the class made (`#!case ClassDefaultInitialiserCheckedRefused`), and with the
class's only constructor naming the member
(`#!case ClassDefaultInitialiserNotUsedByConstructorRefused`).

It is held to its form's rules:

- Braces don't narrow (`#!case ClassDefaultInitialiserNarrowingRefused`).
- `= value` uses no explicit constructor (`#!case ClassDefaultInitialiserExplicitRefused`).
- It names a base's private member no more than a member function could
  (`#!case ClassDefaultInitialiserPrivateRefused`).
- A local class's can't use an automatic variable of its function
  (`#!case ClassDefaultInitialiserLocalUsesAutomaticRefused`).

A nested class's (`#!case ClassDefaultInitialiserNestedRefused`), a union's
(`#!case ClassDefaultInitialiserUnionRefused`) and a local class's
(`#!case ClassDefaultInitialiserLocalClassRefused`) are checked the same.

A default member initialiser of a class template's instance is made only where a constructor uses it
([temp.inst] p1): the default constructor the compiler writes
(`#!case ClassDefaultInitialiserInstanceRefused`) or a written one that doesn't name the member
(`#!case ClassDefaultInitialiserInstanceConstructorRefused`).  In an instance that is never made, or
whose constructors all name the member, what is wrong with it for those arguments is no error.  The
IDE's check finds the errors with [`CCPPCheck::CheckConstructorInitialisers`]; a build finds them as
it writes the constructor.

Inside a default member initialiser the class in scope is the member's own class, wherever the
object is made ([`CCPPClosures::MemberClass`]).  It calls the class's private member functions and
ones declared after it, and names a base's protected members and `this`.  An aggregate filled in
another class's member function still calls its own class's functions.
`#!case ClassDefaultInitialisersTaken` has these, with lists, references, class members, strings, a
lambda and a pointer to member.  A static member function's name there is its address,
`int (*f)() = F;` (`#!case ClassDefaultInitialiserStaticFunctionAddress`).

It finds the members the class declares after it ([class.mem] p2, [basic.scope.class] p1).  In
`int a = k; static const int k = 6;`, `a` is 6.  An enumerator, a type, a function and a nested
class are found the same (`#!case ClassDefaultInitialiserNamesLaterMembers`), in a class template
and a local class too (`#!case ClassDefaultInitialiserLaterMembersLocalAndTemplate`), rather than a
namespace's name that they hide (`#!case ClassDefaultInitialiserLaterMemberHides`).

The parser reads the initialiser again when the class is complete, as it does a member function's
default argument ([`CCPPParser::ParseDeferredBodies`]).  One that can't be read before a name is
known to be a type, `int b = (I)4; typedef int I;`, is passed over
([`CCPPParser::SkipMemberInitializer`]) and first read then
(`#!case ClassDefaultInitialiserLaterType`); a type the class never declares is an error there
(`#!case ClassDefaultInitialiserNeverDeclaredTypeRefused`).

A static data member's initialiser in the class isn't one of these, and finds only what is declared
before it (`#!case ClassStaticInitialiserLaterMemberRefused`).

## Complete and incomplete classes

<!-- tests ClassCompleteInMemberBodies TestCppParserClasses ClassMemberOfOwnTypeRefused
ClassMemberIncompleteRefused ClassMemberTypeSizeof* ClassIncomplete* ClassCompleteInBodies ClassCompleteInNestedBody
ClassCompleteInNoexcept* -->

A class is complete after its closing brace.  Inside its braces it is incomplete, but complete in
its member functions' bodies, their default arguments and exception specifications, and its default
member initialisers, nested classes' included ([class.mem] p2).  So a member function's body may
take `sizeof` of its class, which counts the members declared after the function
(`#!case ClassCompleteInMemberBodies`), and a body or a constructor's member initialiser may use
members declared after it (`#!case TestCppParserClasses`).

- Every one of those places may use the class complete (`#!case ClassCompleteInBodies`,
  `#!case ClassCompleteInNoexceptKinds`), a nested class's function's body among them
  (`#!case ClassCompleteInNestedBody`).
- An exception specification may, `noexcept(sizeof(S) == 4)` (`#!case ClassCompleteInNoexcept`), a
  class template's (`#!case ClassCompleteInNoexceptTemplate`) and a constructor's
  (`#!case ClassCompleteInNoexceptConstructor`).

A `noexcept(e)` is worked out when the class is complete, or when it is first asked for
([`CCPPExceptions::WaitingExceptions`]).  One that isn't a constant is refused then
(`#!case ClassIncompleteNoexceptNotConstantRefused`), and so is one that makes an override allow
more than what it overrides (`#!case ClassIncompleteNoexceptOverrideRefused`).

Anywhere else in its braces, `sizeof`, `alignof` and the type traits that need a complete class are
refused of it ([`CCPPClasses::IsDefinedAround`]):

| Where | Case |
|---|---|
| Its `static_assert`: `sizeof`, `alignof`, a trait | `#!case ClassIncompleteInStaticAssertRefused`, `#!case ClassIncompleteInAlignofRefused`, `#!case ClassIncompleteInTraitRefused` |
| An enumerator's value | `#!case ClassIncompleteInEnumeratorRefused` |
| A static member's initialiser | `#!case ClassIncompleteInStaticMemberRefused` |
| An array member's bound, `char a[sizeof(S)];` | `#!case ClassIncompleteInBoundRefused` |
| A bit-field's width | `#!case ClassIncompleteInBitFieldRefused` |
| A nested class's `static_assert` | `#!case ClassIncompleteInNestedRefused` |
| A class template's `static_assert`, when an instance is made | `#!case ClassIncompleteInTemplateRefused` |

A pointer to the class and the size of a member declared before may be used there
(`#!case ClassIncompleteUses`).  A `constexpr` member function can't be called there, as its body
isn't read until the class is complete ([Constant Expressions](constants.md#calls)).

A non-static data member is of a complete type ([class.mem] p9): a class can't hold a member of
itself (`#!case ClassMemberOfOwnTypeRefused`) or of a class only declared
(`#!case ClassMemberIncompleteRefused`).  A pointer or reference to either is a member like any
other, and a static data member, a member function's parameter or result may be of an incomplete
class (`struct T; struct S { T* p; static T t; T F(T); };` is taken).  A member's type that is wrong
is an error once, wherever the class is first laid out, in an operand that isn't evaluated too: an
array's bound (`#!case ClassMemberTypeSizeofBoundRefused`), a type that isn't declared
(`#!case ClassMemberTypeSizeofUndeclaredRefused`) and one that isn't complete
(`#!case ClassMemberTypeSizeofIncompleteRefused`).  What may be done with an incomplete class
elsewhere is on [Basic Concepts](basic.md#incomplete-types).

## Member functions

<!-- tests ClassMemberFunctionDefinedOutside ClassMemberFunctionDefinedTwiceRefused
ClassMemberFunctionUndeclaredRefused TestCppParserOutOfLineMembers
TestCPP65GeneratorLateMemberDefinitions ClassMemberFunctionInlineEitherDeclaration
ClassMemberFunctionStaticLocalShared ClassMemberFunctionOtherParametersRefused
ClassMemberFunctionConstLeftOutRefused ClassConversionUndeclaredRefused
ClassConstructorUndeclaredRefused ClassImplicitDestructorDefinedRefused
ClassTemplateMemberFunctionUnmatchedRefused ClassSpecialisationMemberFunctionUnmatchedRefused
ClassMemberFunctionWrittenOtherwise ClassTemplateMemberFunctionWrittenOtherwise
ClassFieldAsFunctionRefused ClassMemberFunctionAsVariableRefused
ClassTemplateMemberFunctionAsVariableRefused -->

A function declared in a class without `friend` is a member function, static or not
([class.mfct] p1).  It may be defined in the class, which makes it inline, or declared there and
defined outside ([class.mfct] p2).

One defined outside is named with its class, `S::F` ([class.mfct] p5).  After that name the
class's members are in scope: its parameters' types and its body name the class's typedefs and
static members without `S::`, as `S::I S::F(I x)` returning `x + k` does
(`#!case ClassMemberFunctionDefinedOutside`; the lookup is on
[Basic Concepts](basic.md#class-scope)).

A class in a namespace, or a class template, has its members defined outside with the whole
qualified name, conversion functions and operators too: `void geran::CFood<M>::DoStuff(void)` and
`geran::CFood<M>::operator float* ()` (`#!case TestCppParserOutOfLineMembers`).

A member function defined outside is inline if either declaration says `inline` ([class.mfct] p3,
`#!case ClassMemberFunctionInlineEitherDeclaration`).
A non-inline member function is defined at most once in a program ([class.mfct] p4): a second
definition in the unit is refused, also when the first was in the class
(`#!case ClassMemberFunctionDefinedTwiceRefused`); two units defining it fail to link ([Basic
Concepts](basic.md#across-units)).  A `static` local in a member function is one object, whichever
object the function is called on ([class.mfct] p6, `#!case ClassMemberFunctionStaticLocalShared`).

A member function defined outside its class must have been declared in it ([class.mfct] p2,
[class.mem] p1).  A definition whose name the class doesn't have is refused
(`#!case ClassMemberFunctionUndeclaredRefused`), and so is one that matches none of the class's
declarations of the name ([`CCPPFunctionDeclarer::CheckDefinesDeclared`]):

| Refused | Case |
| --- | --- |
| Other parameters: `int S::F(char*)` for `int F(int);` | `#!case ClassMemberFunctionOtherParametersRefused` |
| `const` left out: `int S::F()` for `int F() const;` | `#!case ClassMemberFunctionConstLeftOutRefused` |
| A conversion to another type | `#!case ClassConversionUndeclaredRefused` |
| A constructor or destructor only the compiler declares | `#!case ClassConstructorUndeclaredRefused`, `#!case ClassImplicitDestructorDefinedRefused` |
| An explicit specialisation's that only its class template declares | `#!case ClassSpecialisationMemberFunctionUnmatchedRefused` |
| A function of a field's name: `int X::k();` for `int k;` | `#!case ClassFieldAsFunctionRefused` |
| A variable of a member function's name: `int X::f = 3;` for `static int f();` | `#!case ClassMemberFunctionAsVariableRefused`, `#!case ClassTemplateMemberFunctionAsVariableRefused` |

The two are matched by their types, however each is written: `int F(int*, const I)` is defined by
`int S::F(int a[4], int b)` where `I` is `int` (`#!case ClassMemberFunctionWrittenOtherwise`), and a
class template's by its parameters' other names
(`#!case ClassTemplateMemberFunctionWrittenOtherwise`).  A class template's definitions are matched
as each instance is made, when their types are known
(`#!case ClassTemplateMemberFunctionUnmatchedRefused`), so in a template that has no instance one
that matches nothing is taken, which C++14 refuses.  The compiler also takes a member function
template's definition that matches none of the class's, `template<class T> int S::F(T*)` for
`template<class T> int F(T);`.

The compiler also takes what C++14 refuses in two more places: a member function declared again
outside its class after its definition (`int S::F();`), and a member function defined in a
namespace that doesn't enclose its class (`namespace N { int S::F() { ... } }` for a global `S`).

A class template's member functions may be defined outside it after an instance of it has been
used: `SLate<int>`'s `Get`, defined after a function calls it, is the instance's, and an explicit
instantiation after the definitions generates them
(`#!case TestCPP65GeneratorLateMemberDefinitions`; templates are on [Templates](templates.md)).

### Non-static member functions and this

<!-- tests ClassThis ClassConstMemberFunctions ClassNonConstOnConstRefused
ClassConstFunctionChangesMemberRefused PrimThisVolatileObjectRefused ClassRefQualifiers
RefQualifiedMembers -->

A non-static member function is called on an object of its class or of a class derived from it,
with `.` or `->`, or by its name alone in another member function of the class, where it is called
on `*this` ([class.mfct.non-static] p1, p3).  A non-static member named alone in a member function
is `this->m` likewise.  In its body `this` is a pointer to the object it was called on
([class.this] p1): `Self()` returning `this` gives `&s`, and `this->v` and `v` are the same member
(`#!case ClassThis`).  What `this` is as an expression is on [Expressions](expressions.md#this), and
where a call keeps it on [Calling Conventions](calling.md#this).

A non-static member function may be declared `const`, `volatile` or both ([class.mfct.non-static]
p4).  The qualifiers are part of its type and of `this`'s: in a member function of `S` declared
`const`, `this` is a `const S*` (`#!case ClassConstMemberFunctions`), so it can't change the
object's members (`#!case ClassConstFunctionChangesMemberRefused`), other than `mutable` ones, nor
give `this` to an `S*`.  In a `volatile` one, the members are reached as `volatile`
([class.this] p2).

A member function can be called on an object only if the function is qualified at least as the
object is ([class.this] p3): a member function that isn't `const` can't be called on a `const`
object (`#!case ClassNonConstOnConstRefused`), nor one that isn't `volatile` on a `volatile`
object (`#!case PrimThisVolatileObjectRefused`).  `const` and plain overloads of one name are told
apart by the object: `c.Get()` on a `const S` calls `Get() const`, `s.Get()` the other, and a
`volatile S` calls its `volatile` function (`#!case ClassConstMemberFunctions`).  A
`const volatile` function takes a `const volatile` object.

C++14 refuses a constructor or destructor declared `const` or `volatile` ([class.this] p4); the
compiler takes `S() const { }`, and the constructor runs as any other.

A non-static member function may have a ref-qualifier, `&` or `&&` ([class.mfct.non-static] p5):
`&` is called on an lvalue and `&&` on an rvalue, so `s.Which()` calls the `&` one and
`Make().Which()` the `&&` one, and `const &` is taken by a `const` object
(`#!case ClassRefQualifiers`, `#!case RefQualifiedMembers`).  How the call is chosen, and the rule
that all overloads of one name have a ref-qualifier if one does, are on
[Overloading](overloading.md).

## Static members

<!-- tests ClassStaticThroughObjectEvaluated ClassStaticDefinitionFindsBase -->

A member declared `static` is the class's, not each object's ([class.static] p1).  It is named
`S::s`, or through an object, `o.s` or `p->s`, in which case the object's expression is still worked
out: `G().R()`, for a static `R`, calls `G` ([class.static] p2,
`#!case ClassStaticThroughObjectEvaluated`).  In the class's own member functions, and in a derived
class's, it is named alone, as if `S::` were written ([class.static] p3): `int Y::i = g();` in
`struct Y : X` calls the static `X::g`, not a global `g` (`#!case ClassStaticDefinitionFindsBase`).

### Static member functions

<!-- tests ClassStaticMemberFunction ClassStaticFunctionUsesMemberRefused
ClassStaticFunctionConstRefused -->

A static member function has no `this` ([class.static.mfct] p2).  It is called as `S::Get()` or
`s.Get()`, and its address is an ordinary pointer to a function, `int (*)(int)` for
`&S::Twice` (`#!case ClassStaticMemberFunction`).  It can't name a non-static member without an
object (`#!case ClassStaticFunctionUsesMemberRefused`), and can't be `const`, `volatile`, `&` or
`&&`, having no object for them to qualify (`#!case ClassStaticFunctionConstRefused`).  A static
and a non-static member function of the same name and parameters can't both be declared
([over.load] p2): `static int F(); int F();` is refused as `F` declared twice.

C++14 refuses a static member function declared `virtual` ([class.static.mfct] p2); the compiler
takes `static virtual int F();`.

### Static data members

<!-- tests ClassStaticDataMember StaticMembers StaticMemberDefinedOutside ClassStaticMemberOfOwnType
StaticMemberAddress TestCPPStaticMemberNotDefined ClassStaticConstantThroughObject
ClassStaticConstantThroughThis ClassStaticConstantThroughCall ClassStaticConstantAddressThroughObject
ClassStaticConstantThroughObjectForms ClassStaticConstantThroughDerived
ClassStaticConstantDefinedOutside ClassStaticConstantTypes ClassStaticConstantFloat
ClassStaticConstantEnum ClassStaticConstantObject ClassStaticConstantArrow
ClassStaticConstantDependent ClassStaticConstantMemberOfMember ClassStaticConstantVolatileObject
ClassStaticVariableThroughCall ClassStaticConstantAssignedRefused ClassStaticPointerConstant
ClassStaticPointerConstantInstance ClassStaticNullptrConstant ClassStaticFunctionPointerConstant
ClassStaticMemberFunctionPointerConstant ClassStaticPointerConstantOfMember
ClassStaticPointerConstantInConstant ClassStaticPointerConstantInMember
ClassStaticPointerConstantAddress ClassStaticArrayBound ClassStaticArrayBoundUndefinedRefused
ClassStaticArrayBoundFieldRefused ClassStaticMemberAsFunctionRefused
ClassStaticMemberFunctionTypeRefused ClassTemplateStaticMemberAsFunctionRefused
ClassMembersOtherKindInSpecialisation ClassStaticFunctionPointersDefined -->

A static data member is one object, not part of any object of its class ([class.static.data] p1):
`a.n = 5` is seen as `b.n` and `S::n`, and `sizeof(S)` doesn't count it
(`#!case ClassStaticDataMember`, `#!case StaticMembers`).

Its declaration in the class isn't a definition, and may be of an incomplete type, its own class's
included: `static S zero;` in `S` (`#!case ClassStaticMemberOfOwnType`), or an array whose bound its
definition gives, `static const int a[];` (`#!case ClassStaticArrayBound`), which `sizeof` can't be
applied to until then (`#!case ClassStaticArrayBoundUndefinedRefused`).  A non-static data member
can't be an array without a bound (`#!case ClassStaticArrayBoundFieldRefused`).  It is defined at
namespace scope, in a namespace enclosing the class, named with its class: `int S::n = 1;`, or
`int N::S::s = 5;` for a class in a namespace (`#!case StaticMemberDefinedOutside`).  Its
initialiser there is in the class's scope ([class.static.data] p2), and a definition without an
initialiser is zero, as a global is.

It can't be declared again there as a function ([`CCPPParser::CheckQualifiedKind`]): `int X::k();`
of a `static int k;` is refused (`#!case ClassStaticMemberAsFunctionRefused`), written with a
typedef of a function's type too (`#!case ClassStaticMemberFunctionTypeRefused`), and in a class
template with no instance made (`#!case ClassTemplateStaticMemberAsFunctionRefused`).  A static
member that points or refers to a function is a variable all the same
(`#!case ClassStaticFunctionPointersDefined`), and a specialisation's member may be of the other
kind from the template's (`#!case ClassMembersOtherKindInSpecialisation`).

It is initialised and destroyed as a global is ([class.static.data] p6, [Start-up and
Exit](startup.md#initialising-globals)), and its label is the class's name and its own
([Names](names.md#members)).

A static data member is defined once in the program, if it is odr-used ([class.static.data] p4): one
that is used and never defined compiles and fails at link, its label missing, as any variable does
([Basic Concepts](basic.md#across-units), `#!case TestCPPStaticMemberNotDefined`), unless it is
`constexpr` ([Initialised in the class](#initialised-in-the-class)).  Each has one
address, a class template's instance's too: `&ic<int, 5>::value` compared with itself is equal, and
references and pointers to `constexpr`, `const` and plain static members of classes and class
templates read and change the one object (`#!case StaticMemberAddress`).

A `static constexpr` member that is a pointer is read as its value too, needing no definition
([`CCPP65IRFrontEnd::PointerConstant`]), so `static constexpr const char* s = "ab";` may be read and
subscripted (`#!case ClassStaticPointerConstant`):

- It may point to a function (`#!case ClassStaticFunctionPointerConstant`) or into a static member
  that is defined (`#!case ClassStaticPointerConstantOfMember`), be a pointer to a member function
  (`#!case ClassStaticMemberFunctionPointerConstant`) or a `std::nullptr_t`
  (`#!case ClassStaticNullptrConstant`), and be a class template's
  (`#!case ClassStaticPointerConstantInstance`).
- It is read so by its class's name, in a member function or a lambda
  (`#!case ClassStaticPointerConstantInMember`), and in a constant expression
  (`#!case ClassStaticPointerConstantInConstant`).
- Its address, or a reference to it, is its data's (`#!case ClassStaticPointerConstantAddress`).

A static member that is a constant is one through an object too
([`CCPP65IRFrontEnd::MemberConstant`]): `a.k` is its value, so `k` needs no definition for it
([basic.def.odr] p3), and it may be an array's size (`#!case ClassStaticConstantThroughObject`), a
`case` label or a template argument (`#!case ClassStaticConstantThroughObjectForms`).

- The object only says which class is meant.  It may be a member of another object
  (`#!case ClassStaticConstantMemberOfMember`), `volatile`
  (`#!case ClassStaticConstantVolatileObject`), of a derived class
  (`#!case ClassStaticConstantThroughDerived`), of a template parameter's type
  (`#!case ClassStaticConstantDependent`), `this` (`#!case ClassStaticConstantThroughThis`), or what
  `operator->` gives (`#!case ClassStaticConstantArrow`).
- An object that does something is still worked out: `Next().k` calls `Next`
  (`#!case ClassStaticConstantThroughCall`), as it does for a member that is no constant
  (`#!case ClassStaticVariableThroughCall`).
- The member may have any integer type (`#!case ClassStaticConstantTypes`), an enumeration's
  (`#!case ClassStaticConstantEnum`), a floating point one (`#!case ClassStaticConstantFloat`), or
  be an object or an array (`#!case ClassStaticConstantObject`), and may get its value from its
  definition outside the class (`#!case ClassStaticConstantDefinedOutside`).
- `&a.k` and a reference to `a.k` are of the member, which is then defined
  (`#!case ClassStaticConstantAddressThroughObject`), and `a.k = 4` is refused
  (`#!case ClassStaticConstantAssignedRefused`).

A class without a name, and a class inside one, can't have static data members
([class.static.data] p4); the compiler takes `struct { static int n; } g;`.  A local class can't
have them either ([Local classes](#local-classes)).

### Initialised in the class

<!-- tests ClassStaticInClassConstantForms ClassStaticInClassNotDeclaredRefused
ClassStaticInClassLaterMemberRefused ClassStaticInClassInitialiserRefused ClassStaticConstexprFloat
DclConstexprStaticMemberInitialisedInClass TestCPP65GeneratorStaticConstMembers
TestCPP816StaticConstMembers ClassStaticInClassCallNotConstexprRefused ClassStaticInClassConstexprCall
ClassStaticConstexprFloatCallNotConstexprRefused ClassStaticConstexprFloatUnusedNotConstantRefused
ClassStaticConstexprUndefined* ClassStaticConstexprDefinedToo ClassStaticConstexprUnused*
ClassStaticConstexprPointerToMember ClassStaticConstexprReference -->

A static data member that is a `const` integer or enumeration may be given its value in the class,
after `=` or in braces, and the value is a constant expression; a `constexpr` static data member,
of any literal type, must be given its value there ([class.static.data] p3).  Any other static data
member given a value in the class is refused, `static int n = 1;` and
`static const float f = 1.5f;` among them (`#!case ClassStaticInClassInitialiserRefused`), and
so is a `constexpr` one without a value.

The member is then a constant wherever its value is used: an array's bound, a template argument,
a `case` label, a `static` local's initialiser, a condition.  It may be named by its class, by a
template parameter that stands for its class (`SIZE::Max`), and alone in its class, where it may
depend on the template's arguments.  Each instance of a class template has its own
(`#!case TestCPP65GeneratorStaticConstMembers`; `#!case TestCPP816StaticConstMembers` runs it and
two other programs on the W65C816).

The initialiser may name enumerators and static members declared before it in the class, in
braces too (`#!case ClassStaticInClassConstantForms`).  It may not name a member declared after
it (`#!case ClassStaticInClassLaterMemberRefused`), and a name declared nowhere is refused even
though the member is never used (`#!case ClassStaticInClassNotDeclaredRefused`).

A `constexpr` member of a floating type is a constant as well (`#!case ClassStaticConstexprFloat`).

The initialiser must be a constant expression ([expr.const] p2): one that calls a `constexpr`
function is (`#!case ClassStaticInClassConstexprCall`), and one that calls a function that isn't is
refused, for a `const` integer member (`#!case ClassStaticInClassCallNotConstexprRefused`) and a
`constexpr` floating one (`#!case ClassStaticConstexprFloatCallNotConstexprRefused`), the floating
one though it is never used (`#!case ClassStaticConstexprFloatUnusedNotConstantRefused`).  A
`constexpr` object (`#!case ClassStaticConstexprUnusedObjectRefused`), array
(`#!case ClassStaticConstexprUnusedArrayRefused`) or pointer
(`#!case ClassStaticConstexprUnusedPointerRefused`) that isn't one is refused though nothing uses it
([`CCPPCheck::CheckStaticMembers`]), and those that are constants are taken
(`#!case ClassStaticConstexprUnused`), one that points to another member
(`#!case ClassStaticConstexprPointerToMember`) and a reference
(`#!case ClassStaticConstexprReference`) among them.  In a class template the initialiser is checked
where an instance's member is used
([Implicit instantiation](templates-instantiation.md#implicit-instantiation)).

A member given its value in the class still needs a definition at namespace scope if it is odr-used,
and that definition has no initialiser ([class.static.data] p3): binding `S::d` to a `const double&`
wants `constexpr double S::d;` (`#!case ClassStaticConstexprFloat`).  Without it the link fails on
the missing label of a `const` member (`#!case TestCPPStaticMemberNotDefined`), but not of a
`constexpr` one: its declaration in the class is then its definition, as in C++17
([`CCPPGlobals::DefineConstexprMembers`]).  Its data is COMDAT, so the units that use it, and one
that defines it as well, share one (`#!case ClassStaticConstexprDefinedToo`).  C++14 wants a
definition for some of the uses, `A::k[i]`, and only says of a missing one that no diagnostic is
required ([basic.def.odr] p4).  It wants none to read an object's member
(`#!case ClassStaticConstexprUndefinedMember`), a member's member
(`#!case ClassStaticConstexprUndefinedMemberOfMember`), a class template's
(`#!case ClassStaticConstexprUndefinedTemplate`), a `double` or a string
(`#!case ClassStaticConstexprUndefinedKinds`), or to call a `constexpr` member function in a
constant (`#!case ClassStaticConstexprUndefinedCall`); g++ takes an array's element by a constant
index (`#!case ClassStaticConstexprUndefinedElement`) and one through another member that points to
it (`#!case ClassStaticConstexprUndefinedPointer`).  A `const` member may instead be declared in the
class and given its value in its definition (`#!case DclConstexprStaticMemberInitialisedInClass`);
it is then a constant after that definition.

C++14 refuses two things here that the compiler takes: a definition that repeats an initialiser
(`const int S::k = 4;` for `static const int k = 3;`, where the compiler keeps 3), and a
`volatile const` integer member given its value in the class, which C++14 allows only to one
that isn't `volatile`.

## Unions

<!-- tests ClassUnion ClassUnionMemberFunctions ClassUnionBaseRefused ClassUnionAsBaseRefused
ClassUnionVirtualRefused ClassUnionReferenceMemberRefused ClassUnionStaticMembers -->

A union is a class whose non-static data members share one place: at most one of them holds a
value at a time, the one last written, and the union is big enough for its largest ([class.union]
p1, `#!case ClassUnion`).  Every member is at the union's address; the sizes and alignments are
on [Data Layout](data.md#unions).  Reading a member other than the one last written is undefined
in C++14, but for the common initial sequence of standard layout structs
([above](#trivial-and-standard-layout-classes)); the compiler reads the bytes there, as written
by the other member.

A union may have member functions, constructors and a destructor
(`#!case ClassUnionMemberFunctions`), and static data members, which aren't in its objects
(`#!case ClassUnionStaticMembers`), but ([class.union] p2):

- no virtual function (`#!case ClassUnionVirtualRefused`);
- no base class, and it is no base class (`#!case ClassUnionBaseRefused`,
  `#!case ClassUnionAsBaseRefused`);
- no reference member (`#!case ClassUnionReferenceMemberRefused`).

A union without a constructor of its own is initialised from braces by its first member
([Declarators](declarators.md)).

### Members with constructors

<!-- tests ClassUnionClassMember UnionWithConstructor ClassUnionClassMemberDeletedRefused
ClassUnionSwitchMember -->

A union's member may be of a class with constructors, a destructor or copy operations of its own.
The union then doesn't make or destroy that member itself: the union's special member function of
the same kind must be the program's, or it is deleted ([class.union] p2).  A union's constructor
makes the member it names in its member initialisers, `U() : m(3) { }`, and its destructor
destroys it if it calls `m.~M()` (`#!case ClassUnionClassMember`, `#!case UnionWithConstructor`).
A union with such a member and no constructor of its own has its default constructor deleted, so
making one is refused ([class.ctor] p4, `#!case ClassUnionClassMemberDeletedRefused`).

The compiler follows this only for the default constructor: a member's copy constructor or
destructor doesn't delete the union's, as [class.copy] p11 and [class.dtor] p5 ask.  So it takes
both of these, which C++14 refuses:

- Copying a union whose members have copy constructors, and which has none of its own, runs every
  such member's copy constructor in turn, each over the same place, whichever member holds the
  value: with members `int i`, `M m` and `N n`, the copy is `n` copied from what `m`'s copy
  constructor left.
- A union whose member has a destructor, and which has none of its own, is destroyed doing
  nothing.

To change which member holds the value, the program destroys the one and makes the other in its
place with placement `new` ([class.union] p4, `#!case ClassUnionSwitchMember`):

<!-- cpp
#include <new>
-->

```cpp
struct SUnionM { int v; SUnionM(int x) : v(x) { } ~SUnionM() { } };
struct SUnionN { int w; SUnionN() : w(9) { } };
union UMOrN { SUnionM m; SUnionN n; UMOrN() : m(3) { } ~UMOrN() { } };

int Switch(UMOrN& u)
{
	u.m.~SUnionM();
	new (&u.n) SUnionN;
	return u.n.w;
}
```

### Anonymous unions

<!-- tests ClassAnonymousUnion AnonymousUnion ClassAnonymousUnionNotStaticRefused
ClassAnonymousUnionFunctionRefused ClassAnonymousUnionMemberWithConstructor
ClassAnonymousUnionPrivateRefused ClassAnonymousUnionStaticRefused
ClassAnonymousUnionNestedTypeRefused TestCPPAnonymousStruct
TestCPPAnonymousUnionUnnamedNamespace -->

`union { ... };`, with no name and no object declared, is an *anonymous union*: an unnamed object
whose members are named as if declared in the scope around it, sharing one place ([class.union]
p5).  It may be in a block, a class or a namespace (`#!case ClassAnonymousUnion`).  A class's
members `long i` and `char c[4]` in one are read as `s.i` and `s.c`, and on both processors
`c[0]` holds `i`'s lowest byte (`#!case AnonymousUnion`).

An anonymous union has only public non-static data members ([class.union] p5, p6).  Each of these
in one is refused:

- a member function (`#!case ClassAnonymousUnionFunctionRefused`);
- a nested type (`#!case ClassAnonymousUnionNestedTypeRefused`);
- a `private` or `protected` member (`#!case ClassAnonymousUnionPrivateRefused`);
- a static data member (`#!case ClassAnonymousUnionStaticRefused`).

A union that declares an object, `union { int aa; } obj;`, isn't anonymous, and `aa` alone is
refused.

In a named namespace or the global one an anonymous union is declared `static` ([class.union]
p6): without it it is refused (`#!case ClassAnonymousUnionNotStaticRefused`).  Directly in an
unnamed namespace it needn't be, as C++14 has it, though g++ refuses it there; in a named
namespace inside an unnamed one it must be (`#!case TestCPPAnonymousUnionUnnamedNamespace`).  In
a block it may be `static` or not; in a class it is a member and has no storage class.

C++14 asks for an anonymous union's members to have names that nothing else in the scope has
([class.union] p5).  The compiler doesn't check it: `struct T { int x; union { int x; }; };` is
taken.

A union, or a class with an anonymous union as a member, is *union-like*.  Its *variant members* are
a union's own non-static data members, and the members of an anonymous union in it ([class.union]
p8).

A variant member may have a default member initialiser, which the class's constructor uses:
`union { int a = 4; int b; };` in a class makes `a` 4.  C++14 lets at most one variant member of
a union have one.  The compiler takes two, and the constructor writes both, so the one written
last holds.

A variant member of a class with a constructor is made only if the class's constructor names it;
a constructor that names another member leaves it unmade
(`#!case ClassAnonymousUnionMemberWithConstructor`: `S() : tag(0) { i = 3; }` doesn't make the
member `m` of class `M`).

C++14 deletes the default constructor of a union-like class with a variant member whose default
constructor isn't trivial ([class.ctor] p4).  The compiler gives a class with such a member in
an anonymous union a default constructor that makes no variant member.  A union with such a
member and no constructor of its own has its default constructor deleted, as C++14 has it
([Members with constructors](#members-with-constructors)).

The compiler also takes an anonymous struct, `struct { int y; };` in a class, whose members are the
class's, as g++ and the Microsoft compiler do ([Supported C++](../language.md#what-is-supported),
`#!case TestCPPAnonymousStruct`).  C++14 refuses it: a member declaration declares a member
([class.mem] p1).

## Bit-fields

<!-- tests ClassBitFieldUnnamedType ClassBitFieldNoType* ClassBitFields BitFields ClassBitFieldBoolAndEnum ClassBitFieldAddressRefused
ClassBitFieldReferenceRefused ClassBitFieldConstReference ClassBitFieldStaticRefused
ClassBitFieldNegativeRefused ClassBitFieldZeroNamedRefused -->

A member declared `type name : width;` is a bit-field: it holds a value in `width` bits
([class.bit] p1).  The width is an integer constant expression of 0 or more: a negative one is
refused (`#!case ClassBitFieldNegativeRefused`), and so is one that isn't a constant.  A bit-field
is of an integer type, `bool` or an enumeration, not a floating type, and isn't static
([class.bit] p3, `#!case ClassBitFieldStaticRefused`).
A width past the type's bits is allowed, the rest being padding ([Data
Layout](data.md#bit-fields), `#!case TestCPPExtensionsCSources`); in a C source it is refused.

A bit-field keeps its value to its width: an unsigned one stores its value modulo 2 to the width,
so `a = 9` in a 3 bit field reads 1, and 15 in 4 bits incremented reads 0 (`#!case ClassBitFields`,
`#!case BitFields`).  A signed one stores the low bits, its top bit the sign: 4 in an `int b : 3`
reads -4.  A `bool` bit-field holds `true` and `false` at any width, and an enumeration's holds
every value of the enumeration when it is wide enough for them ([class.bit] p4,
`#!case ClassBitFieldBoolAndEnum`).  When a bit-field's value is used, it promotes to `int` if
`int` holds every value of its width ([Standard Conversions](conversions.md#integral-promotions)).

A bit-field without a name takes its bits and is no member: it can't be initialised or named
([class.bit] p2).  It has a type all the same, `typename T::type : 3;` in a class template
(`#!case ClassBitFieldUnnamedType`): one whose name is no type is refused
(`#!case ClassBitFieldNoTypeRefused`, `#!case ClassBitFieldNoTypeDependentRefused`).  One of width 0
ends the allocation unit, so the next bit-field starts a new one;
only a bit-field without a name may have width 0 (`#!case ClassBitFieldZeroNamedRefused`).  How
the bits are placed in a class, and in which unit, is left to the implementation ([class.bit] p1):
the compiler places them as MSVC does, on [Data Layout](data.md#bit-fields).

A bit-field has no address ([class.bit] p3): `&s.b` is refused
(`#!case ClassBitFieldAddressRefused`), and so is binding an `int&` to it
(`#!case ClassBitFieldReferenceRefused`).  A `const int&` bound to it is bound to a temporary
holding its value, which keeps that value when the bit-field changes
(`#!case ClassBitFieldConstReference`).  `sizeof` of a bit-field is refused ([expr.sizeof] p1).

The compiler differs from C++14 here:

- It takes a pointer to member of a bit-field, `int S::* p = &S::b;`, and reading through it reads
  the bit-field; C++14 refuses it, `&` not being applied to a bit-field.
- It takes a default member initialiser on a bit-field, `int a : 3 = 1;`, which is C++20.
- It refuses an unnamed bit-field after another in one declaration, `unsigned a : 4, : 4, b : 4;`,
  which C++14 takes.  Each unnamed bit-field in a declaration of its own is taken.

## Nested classes

<!-- tests ClassNestedClass ClassNestedCallsEnclosingStatic ClassNestedCallsEnclosingMemberRefused
ClassNestedPrivateAccess ClassNestedNoOuterThisRefused ClassNestedDeeperNoOuterThisRefused
ClassNestedMembersChecked ClassNestedUndeclaredDefinedOutsideRefused
ClassNestedDefinedAgainOutsideRefused ClassNestedDefinedTwiceOutsideRefused
ClassTemplateNestedUndeclaredRefused ClassTemplateNestedDefinedTwiceRefused
ClassPartialSpecialisationNestedUndeclaredRefused ClassSpecialisationNestedDefinedTwiceRefused
ClassNestedDefinedOutsideTemplates -->

A class declared in another is a nested class: its name belongs to the enclosing class, and its
own scope is inside the enclosing class's ([class.nest] p1).  So its members name the enclosing
class's types, enumerators and static members without qualification: a nested class's default
member initialiser `Int v = k;`, and a function `Sum()` returning `k + Get()`, use the enclosing
class's typedef, static constant and static member function (`#!case ClassNestedClass`,
`#!case ClassNestedCallsEnclosingStatic`), a class nested two deep too
(`#!case ClassNestedMembersChecked`).  A nested class is a member of the enclosing class, so it
may use the enclosing class's private members ([Member Access Control](access.md),
`#!case ClassNestedPrivateAccess`).

A nested class's member functions have no object of the enclosing class: a `this` of their own
class only.  A non-static member of the enclosing class named alone in one is refused, a data
member (`#!case ClassNestedNoOuterThisRefused`), a member function
(`#!case ClassNestedCallsEnclosingMemberRefused`), and one two classes out, though nothing uses the
function (`#!case ClassNestedDeeperNoOuterThisRefused`).  Through an object of the enclosing
class, `p->x`, it may be used.

C++14 lets such a member be named where it isn't worked out: `sizeof(x)` in the nested class's
function is the size of the enclosing class's member `x` ([class.nest] p1,
[expr.prim.general] p13).  The compiler refuses it there as a member used without an object,
though it takes `sizeof(S::m)` in a function that isn't a member
([Expressions](expressions.md#members-named-without-an-object)).

A nested class may be declared in its class and defined later, in the class or at namespace scope
after it, `struct Outer::In { ... };` (`#!case ClassNestedClass`), and its member functions and
static data members may be defined at namespace scope: `int E::In::x = 4;`
([class.nest] p2, p3).  How a nested class's labels are made is on
[Names](names.md#nested-and-local-classes).

A definition outside is of a class its class declares, and is the only one
([`CCPPParser::CheckNestedDefinition`]): one of a name the class doesn't declare is refused
(`#!case ClassNestedUndeclaredDefinedOutsideRefused`), and so is one of a class defined already, in
its class or outside it (`#!case ClassNestedDefinedAgainOutsideRefused`,
`#!case ClassNestedDefinedTwiceOutsideRefused`).  It is the same for a class template's nested
classes (`#!case ClassTemplateNestedUndeclaredRefused`,
`#!case ClassTemplateNestedDefinedTwiceRefused`) and a specialisation's, which are its own and not
its class template's (`#!case ClassPartialSpecialisationNestedUndeclaredRefused`,
`#!case ClassSpecialisationNestedDefinedTwiceRefused`): with `template<class T> struct A<T*>
{ struct X; };`, `template<class U> struct A<U*>::X { ... };` defines the specialisation's `X`
(`#!case ClassNestedDefinedOutsideTemplates`, [`CCPPParser::WrittenSpecialisationScope`]).

## Local classes

<!-- tests LocalClass ClassLocalSameNames ClassLocalMemberTemplateRefused
ClassLocalMemberDefinedOutsideRefused ClassLocalStaticMemberRefused ClassLocalTemplateArgument
ClassLocalUncalledMemberCheckedRefused ClassLocalUncalledMemberUndeclaredRefused
ClassLocalUncalledInUncalledFunctionRefused ClassLocalUncalledMembersTaken
ClassLocalOfInstanceUncalledRefused ClassLocalOfInstanceMemberUncalledRefused
ClassLocalOfInstanceLocalClassRefused ClassLocalOfInstanceUncalledTaken
DclStaticAssertLocalClass* ClassLocalMemberCaptures ClassLocalMemberCaptureOuterRefused -->

A class defined in a function is a local class: its name is known in its block only, and its
member functions are defined in it (`#!case LocalClass`).  It sees what the function sees, its
types, static locals and constants, but may not odr-use an automatic variable of the function
([class.local] p1): a member function reading one is refused, and one reading a constant's value
or a static local is taken (`#!case BasicOdrLocalClassUsesAutomaticRefused`,
`#!case BasicOdrConstantNotOdrUsed`, on [Basic Concepts](basic.md#one-definition-rule)).

Its member functions' parameters and variables are their own: a lambda in one captures them, by copy
or by reference, in a constructor's list, in a class nested deeper and in a template
(`#!case ClassLocalMemberCaptures`), and not a variable of the function around the class
(`#!case ClassLocalMemberCaptureOuterRefused`).

A local class is laid out where it is defined, whether or not the block goes on to use it, and its
member functions that nothing calls are checked as any function's are
([`CCPPCheck::CheckLocalClass`], [`CCPPCheck::CheckUncalledFunctions`]).  These are refused though
no `L` is ever made:

- `struct L { int V() { return n; } };` in a function with a parameter `n`
  (`#!case ClassLocalUncalledMemberCheckedRefused`);
- a name that isn't declared, in a class nested in a local class's member function too
  (`#!case ClassLocalUncalledMemberUndeclaredRefused`);
- the same in a function nothing calls (`#!case ClassLocalUncalledInUncalledFunctionRefused`).

A local class nothing uses whose member functions are right is compiled
(`#!case ClassLocalUncalledMembersTaken`).

A local class of a function template's instance is made with the instance, all its member functions
with it, so those that nothing calls are checked too, with the instance's arguments
([temp.inst] p1, [`CCPPCheck::IsLocalOfInstance`]): with `T v;`, `int W() { return v.nope; }` is
refused where `T` is an `int` (`#!case ClassLocalOfInstanceUncalledRefused`), and so is one in a
member function of a class template's instance
(`#!case ClassLocalOfInstanceMemberUncalledRefused`) or in a local class's own member function
(`#!case ClassLocalOfInstanceLocalClassRefused`).  An instance that isn't made, or is only named in
an operand that isn't evaluated, has none to check
(`#!case ClassLocalOfInstanceUncalledTaken`).

A local class's `static_assert` is checked where the class is defined, used or not: a false one is
refused (`#!case DclStaticAssertLocalClassRefused`), in a class nested in it
(`#!case DclStaticAssertLocalClassNestedRefused`), a lambda
(`#!case DclStaticAssertLocalClassLambdaRefused`) and a function template's instance
(`#!case DclStaticAssertLocalClassTemplateRefused`), and so is one with `sizeof` of the class
itself, which isn't complete there (`#!case DclStaticAssertLocalClassSizeofRefused`).  One that is
true is taken (`#!case DclStaticAssertLocalClass`), about the class's own enumerator
(`#!case DclStaticAssertLocalClassEnumerator`), an instance's argument
(`#!case DclStaticAssertLocalClassTemplate`), or in a member function's body
(`#!case DclStaticAssertLocalClassBody`).

Local classes of one name in two functions, or in two blocks of one function, are different
classes, each with its own member functions, static member functions and vtable
(`#!case ClassLocalSameNames`); their labels are told apart on
[Names](names.md#nested-and-local-classes).  A local class may be a template argument: a function
template called with an object of one is an instance for that class, and so is a class template
named with one ([temp.arg.type] p2, `#!case ClassLocalTemplateArgument`).

A local class's rules ([class.local] p2, p4, [temp.mem] p2):

- Its member functions are defined in the class: one declared there and defined after it in the
  function is refused (`#!case ClassLocalMemberDefinedOutsideRefused`).
- It has no static data members (`#!case ClassLocalStaticMemberRefused`).  Static member
  functions it may have.
- It has no member templates (`#!case ClassLocalMemberTemplateRefused`).

A class nested in a local class is a local class as well ([class.local] p3).  C++14 lets it be
declared in the local class and defined after it in the same block, `struct L::In { ... };`; the
compiler refuses an object of it as of a class not defined.  Defined in the local class it works.

## Nested type names

<!-- tests ClassNestedTypeNames ClassNestedTypeUnqualifiedRefused -->

A type declared in a class, a typedef, an enumeration or a class, is named alone in its class and
with its class outside it ([class.nested.type] p1): `S::I` and `S::A` in `main`, `A` in a member
function (`#!case ClassNestedTypeNames`).  `I` alone outside the class is refused
(`#!case ClassNestedTypeUnqualifiedRefused`).

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [class.mem] p13 | The order of non-static data members of different access, and the padding between members | The order they are declared, whatever their access; padding as [Data Layout](data.md#class-layout) says |
| [class.bit] p1 | How bit-fields are allocated in a class, and their alignment | As MSVC does ([Data Layout](data.md#bit-fields)) |
| [class.mfct] p4 | A non-inline member function defined twice in a program (no diagnostic required) | Refused in one unit; across units the link fails ([Basic Concepts](basic.md#across-units)) |
| [class.static.data] p3, p4 | A static data member odr-used and not defined (no diagnostic required) | The link fails on its missing label |

## Where the compiler differs

The compiler differs from C++14 in this clause in these places, each said in its section:

- It accepts what C++14 refuses:
  - a class defined in a namespace that doesn't enclose its declaration, and a typedef's name as a
    class's name ([class definitions](#class-definitions));
  - `extern` and `register` members, and members other than static data members named as their
    class ([members](#members));
  - a definition of a member function template, or of a member of a class template that has no
    instance, that matches none of the class's declarations, a member function declared again
    outside its class, and one defined in a namespace that doesn't enclose its class ([member
    functions](#member-functions));
  - a `const` or `volatile` constructor ([non-static member functions and
    this](#non-static-member-functions-and-this));
  - a `static virtual` member function ([static member functions](#static-member-functions)), and
    a static data member of a class without a name ([static data members](#static-data-members));
  - an initialiser repeated in a static data member's definition, and a `volatile const` member
    given its value in the class ([initialised in the class](#initialised-in-the-class));
  - copying or destroying a union whose member's copy constructor or destructor isn't trivial
    (copying runs every member's copy constructor over the one place), default making a class
    whose anonymous union has a member with a default constructor of its own, two variant
    members with default member initialisers, and an anonymous union member named as another
    member of its class ([unions](#unions));
  - an anonymous struct in a class ([anonymous unions](#anonymous-unions));
  - a pointer to member of a bit-field, and a bit-field's default member initialiser
    ([bit-fields](#bit-fields)).
- It refuses what C++14 takes:
  - an unnamed bit-field after another in one declaration ([bit-fields](#bit-fields));
  - `sizeof` of an enclosing class's member in a nested class's member function
    ([nested classes](#nested-classes));
  - a nested class of a local class defined after it in the block ([local classes](#local-classes)).
