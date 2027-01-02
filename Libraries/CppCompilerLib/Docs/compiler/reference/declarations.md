# Declarations

Clause 7 of C++14, declarations, as the compiler takes them: simple declarations and
`static_assert`; the specifiers (storage classes, `inline`, `virtual` and `explicit`, `typedef`,
`friend`, `constexpr`, the cv-qualifiers and the type specifiers, `auto` and `decltype`);
enumerations; namespaces; `using` declarations and directives; the `asm` declaration; linkage
specifications; and attributes.  Each rule is said in the page's own words, with its N4140
section, and beside it the cases that show it.

Most of the clause is the same on both processors.  What differs is the size of the types the
specifiers name, which is on [Data Layout](data.md#fundamental-types), and so the underlying type
an enumeration takes when its values decide it.  What a declarator adds to the specifiers (`*`,
`&`, `[]`, parameters, initialisers) is on [Declarators](declarators.md); what linkage is and what
it does to labels is on [Basic Concepts](basic.md#program-and-linkage) and [Names](names.md).

What C++14 leaves to the implementation in this clause, and the compiler's answers, are gathered
at the end in [Left to the implementation](#left-to-the-implementation), and where the compiler
differs from C++14 in [Where the compiler differs](#where-the-compiler-differs).

## Simple declarations

<!-- tests DclDeclaresNothingRefused DclEmptyDeclaration TestCppParserDeclarations
TestCppParserDeclarationsWithoutDeclarators TestCppParserModernDeclarations -->

A simple declaration is a list of specifiers followed by declarators, each of which declares one
name; the specifiers give the type and the rest that all the names share, and each declarator adds
its own part of the type ([dcl.dcl] p8).  The specifiers may be left without a declarator only when
they declare a class or an enumeration: `struct A;`, `struct B { int b; };`, `enum E { e0 };`,
`enum class F : int;` ([dcl.dcl] p5).  So `int;`, which declares nothing, is refused
(`#!case DclDeclaresNothingRefused`).  An anonymous union, a `friend` declaration of a class, an
explicit instantiation, an attribute alone (`[[deprecated]];`) and an empty declaration are also
declarations without declarators (`#!case TestCppParserDeclarationsWithoutDeclarators`).

A `;` alone at namespace scope is an empty declaration, which does nothing ([dcl.dcl] p7): one after
a function's closing brace is taken (`#!case DclEmptyDeclaration`).

Only a constructor, a destructor and a conversion function are declared without a type specifier
([dcl.dcl] p11): C's implicit `int` is gone, and `static x = 1;` is refused.

The parser takes every form of declaration C++14 has, at namespace scope, in classes and in
blocks: `typedef` and alias declarations, `extern "C"` in a namespace, bit-fields and static
members, enumerations with and without a fixed type, pointers to functions and to members, arrays,
`using` declarations and directives, inline and unnamed namespaces, namespace aliases,
`static_assert`, `alignas` and attributes (`#!case TestCppParserDeclarations`,
`#!case TestCppParserModernDeclarations`).  g++'s `__extension__` before a declaration is ignored
([Extensions](extensions.md#attributes)).

## static_assert

<!-- tests DclStaticAssert DclStaticAssertFalseRefused DclStaticAssertNotConstantRefused
StaticAssertTrue StaticAssertFalse StaticAssertFalseInFunction StaticAssertFalseInClass
ClassStaticConstantUsed* -->

`static_assert(constant, "message");` may be written at namespace scope, in a class and in a block
(`#!case DclStaticAssert`).  Its first operand is a constant expression converted to `bool`; when it
is true the declaration does nothing, and when it is false the program is refused ([dcl.dcl] p6).
So a false one is refused wherever it is (`#!case StaticAssertFalse`,
`#!case StaticAssertFalseInFunction`, `#!case StaticAssertFalseInClass`,
`#!case DclStaticAssertFalseRefused`), and so is one whose operand isn't a constant, such as a
global that isn't `const` (`#!case DclStaticAssertNotConstantRefused`).  Any non-zero value is true:
`static_assert(2, "two");` is taken.

A `static_assert` in a template is checked for each instance, with the instance's arguments, when
the instance is made.  The operand is worked out for the processor the program is built for, so one
may hold on one processor and fail on the other: `static_assert(sizeof(int) == 4, "...")` fails on
the W65C816 only, and `static_assert(sizeof(long) == 4, "long")` holds on both
(`#!case StaticAssertTrue`).

A class's own `static_assert` may name the static constants declared before it ([class.static.data]
p3, [`CCPPBinder::StaticOfWholeClass`]):

- an element of an array (`#!case ClassStaticConstantUsedArray`), of an array of arrays
  (`#!case ClassStaticConstantUsedRows`) or of a string (`#!case ClassStaticConstantUsedString`);
- what a pointer points to (`#!case ClassStaticConstantUsedPointer`);
- an object's member (`#!case ClassStaticConstantUsedObject`) or member function
  (`#!case ClassStaticConstantUsedObjectCall`);
- a constant made of those (`#!case ClassStaticConstantUsedSum`).

They may be named by their class (`#!case ClassStaticConstantUsedQualified`), be a base's
(`#!case ClassStaticConstantUsedBase`), and give a template's argument
(`#!case ClassStaticConstantUsedArgument`).  It is so in a class template
(`#!case ClassStaticConstantUsedTemplate`), a nested class (`#!case ClassStaticConstantUsedNested`)
and a class with a vtable (`#!case ClassStaticConstantUsedVirtual`).  An enumerator's value, an
array's bound (`#!case ClassStaticConstantUsedEnumerator`) and a bit-field's width
(`#!case ClassStaticConstantUsedBitField`) may use them so too.

These are refused:

- a `static_assert` that is false (`#!case ClassStaticConstantUsedArrayFalseRefused`);
- one that names a member declared after it (`#!case ClassStaticConstantUsedLaterRefused`), one that
  isn't static (`#!case ClassStaticConstantUsedNotStaticRefused`) or one that is no constant
  (`#!case ClassStaticConstantUsedNotConstantRefused`).

## Storage class specifiers

<!-- tests DclTwoStorageClassesRefused DclStaticMemberDefinitionRefused DclStaticThenExtern
DclRegisterAllowed DclThreadLocal -->

The storage class specifiers are `register`, `static`, `thread_local`, `extern` and `mutable`.  A
declaration has at most one of them, but `thread_local` may be written with `static` or `extern`
([dcl.stc] p1): `static extern int x;` is refused (`#!case DclTwoStorageClassesRefused`), and so is
`thread_local` with `register` or `mutable`.  The specifier applies to every declarator of the
declaration.  What each kind of storage is, and how long it lasts, is on
[Basic Concepts](basic.md#storage-duration).

### static and extern

`static` may be applied to variables, functions and anonymous unions ([dcl.stc] p5).  On a local
variable it gives the variable static storage: it is made the first time its declaration is passed,
and lives until the program ends ([Objects at Run Time](objects.md#static-local-guards)).  At
namespace scope it gives the name internal linkage.  In a class it declares a static member (see
[Classes](classes.md)), and it isn't written again on the member's definition outside the class:
`static int S::k = 1;` is refused (`#!case DclStaticMemberDefinitionRefused`).

`extern` may be applied to variables and functions, and not to a class's members or to parameters
([dcl.stc] p6).  An `extern` variable without an initialiser is declared and not defined; with one
it is defined ([Basic Concepts](basic.md#declarations-and-definitions)).

Every declaration of one name in one scope must give it the same linkage ([dcl.stc] p7).  A name
declared `static` and then `extern` (or without either, for a function) keeps its internal linkage
(`#!case DclStaticThenExtern`).  The other order, `extern int b;` then `static int b = 2;`, or
`int F();` then `static int F() { ... }`, is accepted, which C++14 refuses: the variable is made
internal, but the function's label is left public ([Basic Concepts](basic.md#linkage-across-units)).

The compiler accepts these too, which C++14 refuses: a `static` function declared in a block
(`int main() { static int F(); ... }`), a `static` parameter, and `extern` on a class's member.

### register

`register` asks that a local variable or a parameter be kept where it is quick to reach ([dcl.stc]
p2, p3).  It is deprecated in C++14, and still allowed (`#!case DclRegisterAllowed`).  The compiler
takes it and does nothing with it: where each local lives is the optimiser's choice, and a
`register` variable's address may be taken.  `register` on a variable at namespace scope is
accepted, which C++14 refuses.

### thread_local

A `thread_local` variable has thread storage: one copy for each thread ([dcl.stc] p4).  It may be a
namespace scope variable, a local or a static data member, and a `thread_local` local is `static`
too, whether `static` is written or not (`#!case DclThreadLocal`): its value is kept from one call
to the next.

For the program's first thread a `thread_local` global is made at start-up with the other
globals, and a `thread_local` local the first time its declaration is passed.  On the W65C816 each
thread the kernal starts has its own copy of every `thread_local` variable: its globals are made as
the thread starts, and a local the first time that thread passes its declaration
([Start-up and Exit](startup.md#each-threads-own)).  The 65C64 runs one thread, so there a
`thread_local` variable is a variable with static storage and one copy
([Basic Concepts](basic.md#static-and-thread)).  A `thread_local` object's destructor is on its
thread's own list: the first thread's runs at exit, before the other objects' are destroyed
([Start-up and Exit](startup.md#order-of-destruction)), and another thread's as that thread
ends.

### mutable

<!-- tests DclMutable DclMutableConstRefused DclMutableStaticRefused MutableMember -->

`mutable` may be applied only to a class's non-static data members that aren't `const` and aren't
references ([dcl.stc] p9).  A `mutable` member may be changed through a `const` object or in a
`const` member function, though the rest of the object can't ([dcl.stc] p10, `#!case DclMutable`,
`#!case MutableMember`).  `mutable const int n` is refused (`#!case DclMutableConstRefused`), and so
is `mutable static int n` (`#!case DclMutableStaticRefused`).  A `mutable` reference member is
accepted, which C++14 refuses.  How a `mutable` member of a `constexpr` object is read is on
[Constant Expressions](constants.md#reading-a-variable).

## Function specifiers

The function specifiers are `inline`, `virtual` and `explicit`, and they are written only on
functions ([dcl.fct.spec] p1).

### inline

<!-- tests DclInlineFunction TestCPP65GeneratorInlineVariable TestCPP816InlineVariable
InlineStringLiteral InstanceStringLiteral ConstexprStringLiteral MemberStringLiteral
TestCPPBasicStringLiteralsAcrossUnits -->

A function declared `inline`, a function defined in its class's definition, and a `constexpr`
function are inline functions ([dcl.fct.spec] p2, p3, [dcl.constexpr] p2).  A function may be
declared first without `inline` and then defined with it (`#!case DclInlineFunction`).  An inline
function may be defined in every unit that uses it, the same in each, and is one function at one
address in the whole program ([dcl.fct.spec] p4): `Twice` and `&Twice` are the same pointer
(`#!case DclInlineFunction`).

Each unit that calls an inline function writes it in a COMDAT section under a public label, and the
linker keeps one copy and drops the rest, so its address is the same from every unit.  Its static
locals are shared in the same way: they are labelled after the function (`_Counter__Fv__S0_s`), not
the unit, so one count goes on across all the units that call it.  A class defined in an inline
function, and a lambda's closure in it, are one type in every unit.  How the sharing is done is on
[Assembly Output](output.md#what-units-share), and the labels on
[Names](names.md#static-locals).

A string literal in an inline function is one object in the program ([dcl.fct.spec] p4), in a
template's instance, a member function defined in its class and a `constexpr` function too:
`inline const char* Name() { return "x"; }` called from two units gives one pointer, though the call
is replaced by the function's body (`#!case TestCPPBasicStringLiteralsAcrossUnits`).  Its label is
made of its bytes, not a number ([Names](names.md#strings-and-constants)), so equal literals of
different inline functions are one object as well.  Within one unit `#!case InlineStringLiteral`,
`#!case InstanceStringLiteral` and `#!case MemberStringLiteral` show the literals of each kind of
function, and `#!case ConstexprStringLiteral` one in a constant's value.

`inline` asks that a call be replaced by the function's body, and C++14 leaves the replacement to
the implementation ([dcl.fct.spec] p2).  The compiler's optimiser decides it by size and by where
the call is, not by the specifier ([Optimiser](../optimiser.md#inlining)); the specifier only
changes how the function is shared.

The compiler accepts these, which C++14 refuses: `inline` on a function declared in a block, and
`inline` written on a function's declaration after its definition.  It also accepts `inline` on a
variable at namespace scope, which is C++17's, and makes it what C++17 does: like an inline
function, each unit that defines it writes it in a COMDAT section under a public label, and the
linker keeps one, so it is one object at one address, and an object's constructor runs once
(`#!case TestCPP65GeneratorInlineVariable`, `#!case TestCPP816InlineVariable`).  A `static inline`
one is the unit's own.  A static data member declared `inline` in its class, C++17's other inline
variable, is refused: C++14 initialises in its class only a `const` integer or enumeration, or a
`constexpr` member.

### virtual and explicit

<!-- tests DclVirtualOutsideClassRefused DclExplicitOutsideClassRefused
DclExplicitNotConstructorRefused -->

`virtual` is written only on a non-static member function's declaration in its class ([dcl.fct.spec]
p5): on a function at namespace scope (`#!case DclVirtualOutsideClassRefused`), or on a member's
definition outside its class, it is refused.  What `virtual` does is on
[Derived Classes](derived.md).

`explicit` is written only on a constructor or a conversion function, in its class's definition
([dcl.fct.spec] p6): on a constructor's definition outside the class
(`#!case DclExplicitOutsideClassRefused`), or on an ordinary member function
(`#!case DclExplicitNotConstructorRefused`), it is refused.  An `explicit` constructor isn't used by
a copy-initialisation (`S Make() { return 1; }` is refused), and an `explicit` conversion function
is used only where the conversion is written or is to `bool` in a condition
([Special Member Functions](special.md), [Overloading](overloading.md)).

## typedef and alias declarations

<!-- tests DclTypedefRedeclared DclTypedefRedeclaredOtherRefused DclTypedefNamesClassOtherRefused
DclTypedefSameClass DclTypedefUnnamedClass DclTypedefFunctionType AliasDeclaration
TypedefInNamespace DclTypedefBound* -->

A declaration with `typedef` declares each of its names as another name for the type its declarator
gives; it makes no new type ([dcl.typedef] p1).  A `typedef` may name any type, a function type
among them: `typedef int F(int);` then `F Twice;` declares a function, which is defined as usual,
and `F*` is a pointer to it (`#!case DclTypedefFunctionType`).  An alias declaration,
`using Int = int;`, is the same as a `typedef` ([dcl.typedef] p2, `#!case AliasDeclaration`), and
may be written in a block or a namespace (`#!case TypedefInNamespace`,
`#!case TestCPP65IRNamespaceQualified`).  Alias templates are on
[Templates](templates.md#alias-templates).

In a scope that isn't a class a `typedef` may be declared again for the type it already names, and
only for that type ([dcl.typedef] p3, p6): `typedef int I;` twice is taken
(`#!case DclTypedefRedeclared`), and `typedef long I;` after it refused
(`#!case DclTypedefRedeclaredOtherRefused`).  A `typedef` with a class's name in the class's scope
must name that class: `typedef struct S S;` is taken (`#!case DclTypedefSameClass`), and
`typedef int S;` after `struct S` refused (`#!case DclTypedefNamesClassOtherRefused`).

An unnamed class or enumeration declared in a `typedef` takes the typedef's name for linkage
([dcl.typedef] p9): `typedef struct { int a; int b; } Pair;` can be returned, copied and passed as
`Pair` (`#!case DclTypedefUnnamedClass`), and is labelled by that name
([Basic Concepts](basic.md#program-and-linkage)).

The bounds of the arrays a typedef names are worked out where the typedef is declared, though
nothing uses it ([dcl.array] p1, [`CCPPUnit::CheckDeclaredTypes`]).  So these are refused:

- `typedef char C[-1];` at namespace scope (`#!case DclTypedefBoundRefused`), in a class
  (`#!case DclTypedefBoundMemberRefused`) and in a function (`#!case DclTypedefBoundLocalRefused`);
- an alias of the same in each place (`#!case DclTypedefBoundAliasRefused`,
  `#!case DclTypedefBoundMemberAliasRefused`, `#!case DclTypedefBoundLocalAliasRefused`);
- a pointer to such an array (`#!case DclTypedefBoundPointerRefused`);
- a bound that isn't a constant (`#!case DclTypedefBoundNotConstantRefused`), and `sizeof` of the
  class the typedef is in (`#!case DclTypedefBoundOwnSizeRefused`).

A template's are worked out for each instance (`#!case DclTypedefBoundTemplate`,
`#!case DclTypedefBoundLocalTemplate`).  A typedef may name an array of unknown bound or of a class
not yet defined (`#!case DclTypedefBoundKinds`), the class it is in among them
(`#!case DclTypedefBoundOwnClass`), and a pointer or a reference to an array
(`#!case DclTypedefBoundPointerAndReference`).

The compiler accepts these, which C++14 refuses ([dcl.typedef] p1, p4, p7, p8, [dcl.dcl] p5):
`typedef` with a storage class (`typedef static int I;`) or on a parameter; a class declared with
the name of a `typedef` of another type in the same scope (`typedef int I; struct I { };`);
`typedef A A;` in a class where `A` is a class; a typedef's name after `struct`
(`typedef struct S T; struct T* p;`); and `typedef struct { int a; };`, which names nothing.

## friend

<!-- tests DclFriendOutsideClassRefused -->

`friend` is written only in a class, where it names a function or a class that may use the class's
private and protected members ([dcl.friend] p1): `friend int F();` at namespace scope is refused
(`#!case DclFriendOutsideClassRefused`).  A class may make friends of functions, of classes
(`friend class D;`) and, in a template, of a template parameter (`friend T;`)
(`#!case TestCppParserModernDeclarations`, `#!case TestCppParserDeclarationsWithoutDeclarators`).
What a friend may then do is on [Member Access Control](access.md), and which namespace a friend
first declared in a class belongs to is on [Names](names.md#namespaces).

## constexpr

`constexpr` is written on a variable's definition, on a function's or a function template's
declaration, and on a static data member of a literal type ([dcl.constexpr] p1).  This section
gives what such a declaration must be; how a `constexpr` function is run and how a constant is
worked out are on [Constant Expressions](constants.md#constexpr-functions-as-they-are-run).

### constexpr variables

<!-- tests DclConstexprImplies DclConstexprChangeRefused DclConstexprObjectDefaultConstructed
DclConstexprObjectsDefaultConstructedConstants DclConstexprDefaultNotConstexprRefused
DclConstexprGlobalDefaultNotConstexprRefused DclConstexprDefaultUninitialisedRefused
DclConstexprOwnValueRefused DclConstexprStaticLocal DclConstexprStaticLocalAddressRefused
DclConstexprStaticLocalArrayNotConstantRefused DclConstexprStaticLocalDestructorRefused
DclConstexprStaticLocalNotConstantRefused DclConstexprStaticLocalNumbers
DclConstexprStaticLocalObjectNotConstantRefused DclConstexprStaticLocalParameterRefused
DclConstexprStaticLocalTemplateNotConstantRefused -->

A `constexpr` variable is `const`: `constexpr int k = 5;` has the type `const int`
(`#!case DclConstexprImplies`), and assigning to it is refused (`#!case DclConstexprChangeRefused`).
It has a literal type and an initialiser, and every expression in the initialiser, the constructor
called among them, is a constant expression ([dcl.constexpr] p9).  So the variable is a constant
wherever it is seen: an array's bound, a `case`, a template argument.  An initialiser that reads the
variable itself, `constexpr int a = a + 1;`, isn't a constant
(`#!case DclConstexprOwnValueRefused`).

A `static constexpr` local is checked as any other ([`CCPP65TypeChecker::CheckConstexprLocal`]):
objects, arrays, references and pointers (`#!case DclConstexprStaticLocal`) and numbers
`#!case DclConstexprStaticLocalNumbers` are taken, and an initialiser that isn't a constant is
refused, a number's (`#!case DclConstexprStaticLocalNotConstantRefused`), an object's
(`#!case DclConstexprStaticLocalObjectNotConstantRefused`), an array's
(`#!case DclConstexprStaticLocalArrayNotConstantRefused`), a template's instance's
(`#!case DclConstexprStaticLocalTemplateNotConstantRefused`), one made from a parameter
(`#!case DclConstexprStaticLocalParameterRefused`) or the address of a local
(`#!case DclConstexprStaticLocalAddressRefused`).  So is an object of a class that isn't literal
(`#!case DclConstexprStaticLocalDestructorRefused`).

A `constexpr` object of a class may be written without an initialiser when the class's default
constructor is `constexpr` and gives every member a value: `constexpr P p;` is made by `P()`
(`#!case DclConstexprObjectDefaultConstructed`), and such objects and arrays of them, global and
local, are constants (`#!case DclConstexprObjectsDefaultConstructedConstants`).  Without an
initialiser the default constructor must be `constexpr`: one that isn't is refused, in a block
(`#!case DclConstexprDefaultNotConstexprRefused`) and at namespace scope, where the class isn't then
a literal type (`#!case DclConstexprGlobalDefaultNotConstexprRefused`).  A class with no constructor
to give its members values needs an initialiser, as any `const` object of it does
(`#!case DclConstexprDefaultUninitialisedRefused`).

A namespace scope `constexpr` variable is put in the program's data with its value, with no code
to make it ([Constant Expressions](constants.md#constant-initialisation)).  Its label is local to
its unit, as C++14 gives it internal linkage ([Basic Concepts](basic.md#linkage-across-units)).

### Static data members

<!-- tests DclConstexprStaticMemberNoInitRefused DclConstexprStaticMemberNeverInitialisedRefused
DclConstexprStaticMemberOfTemplateNeverInitialisedRefused DclConstexprStaticOfInstances -->

A `constexpr` static data member has its initialiser in its class ([dcl.constexpr] p9,
[class.static.data] p3).  One without it is refused at its declaration: with an initialiser on a
definition outside the class (`#!case DclConstexprStaticMemberNoInitRefused`), with none anywhere
(`#!case DclConstexprStaticMemberNeverInitialisedRefused`), and in a class template though no
instance of it is made (`#!case DclConstexprStaticMemberOfTemplateNeverInitialisedRefused`).  An
instance's member may be worked out from another instance's, through a `constexpr` function
(`#!case DclConstexprStaticOfInstances`).

### Functions and constructors

<!-- tests DclConstexprRelaxed DclConstexprStaticLocalRefused DclConstexprUninitialisedRefused
DclConstexprVirtualRefused DclConstexprConstructor -->

<!-- tests DclConstexprUnion* DclConstexprAnonymousUnion* DclConstexprPartsHaveValues
DclConstexprMember*NoValueRefused DclConstexprBaseNoValueRefused DclConstexprInstanceNoValueRefused -->

`constexpr` on a function makes it a `constexpr` function, and on a constructor a `constexpr`
constructor; both are inline ([dcl.constexpr] p2, [above](#inline)).  A call of one with constant
arguments is a constant (`#!case DclConstexprImplies`); with other arguments it is an ordinary call
([dcl.constexpr] p7).

A `constexpr` function's body may have C++14's statements: local variables, loops, `if`,
`switch` and assignments (`#!case DclConstexprRelaxed`).  These are refused ([dcl.constexpr] p3):

- a `static` or `thread_local` variable in its body (`#!case DclConstexprStaticLocalRefused`);
- a variable without an initialiser there (`#!case DclConstexprUninitialisedRefused`);
- a `goto` or a `try` block there;
- `virtual` on the function (`#!case DclConstexprVirtualRefused`);
- a parameter or a result of a type that isn't literal.

A `constexpr` constructor gives every member and base a value, by a `constexpr` constructor where it
is a class, and its body has what a `constexpr` function's may ([dcl.constexpr] p4): one that leaves
a member without a value is refused.  So is one that leaves a part of a member
(`#!case DclConstexprMemberNoValueRefused`, `#!case DclConstexprMemberUnionNoValueRefused`,
`#!case DclConstexprMemberArrayNoValueRefused`) or of a base
(`#!case DclConstexprBaseNoValueRefused`) without one ([`CCPPConstants::NeedsInitialiser`]).  `m()` and
`M()` give every part one, and so do default member initialisers
(`#!case DclConstexprPartsHaveValues`).  A class template's instance may leave one out, but is then no
constant: `constexpr U<int> u;` is refused (p6, `#!case DclConstexprInstanceNoValueRefused`).

A union's gives one of its members a value, in its list or by
the member's own initialiser, and a class's gives one to a member of each of its anonymous unions
([`CCPPConstants::CheckUnionMember`], `#!case DclConstexprUnionConstructor`).  One that gives none
is refused (`#!case DclConstexprUnionNoValueRefused`,
`#!case DclConstexprAnonymousUnionNoValueRefused`), whatever the members' types
(`#!case DclConstexprUnionObjectNoValueRefused`), and a value given in the body comes too late
(`#!case DclConstexprAnonymousUnionAssignedRefused`).  Objects it makes in a constant expression are constants, and
their `constexpr` member functions' results are too (`#!case DclConstexprConstructor`).

These are checked where the function is defined, whether or not it is called for a constant
([Constant Expressions](constants.md#constexpr-functions-as-they-are-run)).  A function that could
never give a constant isn't refused, as C++14 requires no diagnostic ([dcl.constexpr] p5).

The compiler accepts these, which C++14 refuses ([dcl.constexpr] p1, p3, p4): a function declared
`constexpr` and later defined without it; an `asm` statement or a local of a type that isn't
literal in a `constexpr` function; a `constexpr` constructor of a class with a virtual base, or that
makes a member or a base by a constructor that isn't `constexpr` (tried);
`constexpr` on a parameter; and `extern constexpr int m;`, which isn't a definition.

## cv-qualifiers

<!-- tests DclConstNeedsInitialiserRefused DclConstChangeRefused DclConstMemberChangeRefused
DclVolatile ConstAssigned ConstPointerWrite ConstTakenAway ConstObjectChanged
TestCPP65IRConstErrors TestCPP65IRConstMembers TestCPP65IRConstTypes -->

`const` and `volatile` may be written anywhere among the specifiers, alone or together and in either
order, and qualify the type the declaration gives ([dcl.type.cv] p1).  What a qualified type is, and
how qualifiers on arrays behave, is on [Basic Concepts](basic.md#cv-qualifiers).

A `const` object must be initialised, unless it is of a class whose default constructor is written
by the program ([dcl.init] p7): `const int k;` is refused
(`#!case DclConstNeedsInitialiserRefused`).  A `const` object can't be changed, nor can a member of
one that isn't `mutable` ([dcl.type.cv] p4): each of these is refused
(`#!case DclConstChangeRefused`, `#!case DclConstMemberChangeRefused`, `#!case ConstAssigned`,
`#!case ConstPointerWrite`, `#!case ConstObjectChanged`, `#!case TestCPP65IRConstErrors`):

- assigning to a `const` variable, a compound assignment, `++` and `--`;
- writing through a pointer to `const`, or assigning to a `const` pointer itself;
- assigning to an element of a `const` array, or to a `const` parameter;
- assigning to a member through a `const` reference, or in a `const` member function, `this->i`
  too, and assigning a whole `const` object;
- calling a member function that isn't `const` on a `const` object.

`const` is never lost without a cast: taking a `const` object's address as an `int*` or a
`void*`, passing a `const int*` for an `int*`, returning a `const int*` as an `int*`, binding a
`const int` to an `int&`, and making a `const char**` from a `char**` are refused
(`#!case ConstTakenAway`, `#!case TestCPP65IRConstErrors`); the conversions that add `const`
safely, such as `char**` to `const char* const*`, are taken
([Standard Conversions](conversions.md#qualification-conversions)).  A cast may take `const`
away, `(int*)&a` and `const_cast<int*>(&a)`; changing a `const` object through the result is
undefined.

A member named through a `const` object is `const`, but for a `mutable` member, and for what a
reference member or a pointer member refers to, which keeps its own type: overloads on `int&` and
`const int&` choose by these rules (`#!case TestCPP65IRConstMembers`).  A `const` member of an
object that isn't `const` is still `const`.  `const` and `volatile` below a pointer or a reference
are part of a parameter's type, and of the function's label (`_F__FPKc` for `int F(const char*)`,
`_H__FPVi` for `int H(volatile int*)`); a `const` on the parameter itself isn't (`_I__Fi` for
`int I(const int)`) (`#!case TestCPP65IRConstTypes`).

Each read and write of a `volatile` object is made as written (`#!case DclVolatile`).  What an
access is, which C++14 leaves to the implementation ([dcl.type.cv] p6), is on
[Basic Concepts](basic.md#volatile), for each processor.

The same qualifier twice through a `typedef` is ignored (`typedef const int CI; const CI a = 1;`)
([dcl.type.cv] p1).  Written twice in one declaration, `const const int a`, it is accepted too,
which C++14 refuses ([dcl.type] p2); so is a qualifier on a declaration that declares no object,
`const struct S { int a; };`.

## Simple type specifiers

<!-- tests DclSimpleTypeSpecifiers DclUnsignedDoubleRefused DclLongLongLongRefused
DclShortCharRefused DclGlobalQualifiedTypeName -->

The fundamental types are named by keywords, some of which combine; the words may be written in
any order and mixed with the other specifiers (`int long long`, `double long`, `int const`)
([dcl.type.simple] p2, p3, `#!case DclSimpleTypeSpecifiers`):

| Written | Type |
|---|---|
| `char` | `char`, a type apart from both of the next two |
| `signed char` | `signed char` |
| `unsigned char` | `unsigned char` |
| `short`, `short int`, `signed short`, `signed short int` | `short` |
| `unsigned short`, `unsigned short int` | `unsigned short` |
| `int`, `signed`, `signed int` | `int` |
| `unsigned`, `unsigned int` | `unsigned int` |
| `long`, `long int`, `signed long`, `signed long int` | `long` |
| `unsigned long`, `unsigned long int` | `unsigned long` |
| `long long`, `long long int`, `signed long long`, `signed long long int` | `long long` |
| `unsigned long long`, `unsigned long long int` | `unsigned long long` |
| `float`, `double`, `long double` | `float`, `double`, `long double` |
| `bool`, `wchar_t`, `char16_t`, `char32_t`, `void` | each its own type |

Any other mix is refused: `unsigned double` (`#!case DclUnsignedDoubleRefused`), `long long long`
(`#!case DclLongLongLongRefused`), `short char` (`#!case DclShortCharRefused`), and `long short`,
`signed unsigned`, `int char`, `signed bool`, `long float`, `unsigned wchar_t` and `auto int`.  The
size and range of each type on each processor are on [Data Layout](data.md#fundamental-types): `int`
is 16 bits on the W65C816 and 32 on the 65C64, `char` is signed, and `long double` is `double`.

A type may also be named by its class, enumeration or `typedef` name, qualified or not, and with
`::` before it for the global namespace's, in a declaration at namespace scope, in a block and
after `const` ([dcl.type.simple] p1, `#!case DclGlobalQualifiedTypeName`).

## decltype

<!-- tests DclDecltype Decltype DecltypeTypes DclDecltypeOfField DclDecltypeOfLaterFieldRefused
DclDecltypeOfMemberCall DclDecltypeOfMemberCallNoObjectRefused
DclDecltypeOfLaterMemberCallRefused DclDecltypeOfMemberCallDefaultRefused -->

`decltype(e)` is a type worked out from the expression `e`, which isn't evaluated
([dcl.type.simple] p4):

- a name or a member access written without brackets gives the type it was declared with:
  `decltype(i)` is `int` and `decltype(s.m)` is `int` though `s` is `const`;
- any other expression gives its type, with `&&` if it is an xvalue, `&` if it is an lvalue, and
  as it is if it is a prvalue: `decltype((i))` is `int&`, `decltype((s.m))` `const int&`,
  `decltype(g())` `int&` for `int& g()`, `decltype(h())` `int&&` for `int&& h()`, and
  `decltype(i + 1)` and `decltype(f())` `int`.

(`#!case DclDecltype`, `#!case DecltypeTypes`.)  So `decltype((a)) c = a;` makes a reference to `a`,
and assigning to `c` changes `a` (`#!case Decltype`).  `decltype(nullptr)` is `std::nullptr_t` and
`decltype(a + 1L)` is `long` (`#!case DecltypeTypes`).  `decltype` may be written wherever a type
may, a trailing return type among them ([below](#return-types)).

In a class, a member's declaration may ask the type of a data member declared before it, though
there is no object: `int x; decltype(x) u;`, `decltype(S::x)` and `decltype(p.v)`, of the class
itself, a base or a class it is nested in ([expr.prim.general] p13, `#!case DclDecltypeOfField`).  A
member declared later isn't found (`#!case DclDecltypeOfLaterFieldRefused`).

A call of the class's own function is typed there too, by the functions declared so far:
`static char F(int); decltype(F(1)) f;`, and `decltype(p->M(1))` through a pointer to the class
(`#!case DclDecltypeOfMemberCall`).  A function that isn't static needs an object, and only in a
trailing return type is there one (`#!case DclDecltypeOfMemberCallNoObjectRefused`); one declared
later isn't found (`#!case DclDecltypeOfLaterMemberCallRefused`); and a call can't use a default
argument, which is read once the class is complete ([class.mem] p2,
`#!case DclDecltypeOfMemberCallDefaultRefused`).

<!-- tests DclDecltypeOfMemberAddress* DclDecltypeOfLaterMemberAddressRefused
DclDecltypeOfOverloadedMemberAddressRefused -->

The address of a member declared before is of a known type too: `auto F() -> decltype(&k)` and
`decltype(&k) p;` of a static member function (`#!case DclDecltypeOfMemberAddress`), and
`decltype(&S::k)` and `decltype(&S::v)`, pointers to members, of a function that isn't static and of
a data member (`#!case DclDecltypeOfMemberAddressObject`).  A member declared later isn't found
(`#!case DclDecltypeOfLaterMemberAddressRefused`), and an overloaded name doesn't say which function
is meant (`#!case DclDecltypeOfOverloadedMemberAddressRefused`).

## auto

### auto variables

<!-- tests DclAutoDeduction DclAutoArray DclAutoSeveralDeclarators DclAutoDifferentTypesRefused
DclAutoNoInitialiserRefused DclAutoSelfRefused AutoVariables AutoDropsConstAndReference AutoTypes
AutoInFor AutoFunctionPointer AutoNoInitialiser AutoConflicting -->

A variable declared `auto` takes its type from its initialiser ([dcl.spec.auto] p4, p5): in a block,
at namespace scope, `static`, in a `for`'s first part (`#!case AutoInFor`), in a condition, as a
`static constexpr` member, and in `new auto(7)`.  The type is deduced as a template's parameter is
from an argument ([dcl.spec.auto] p7,
[Template Argument Deduction](templates-deduction.md#deduction-from-a-call)):

- `auto` alone drops the initialiser's reference and its top-level `const`: `auto a = c;` of a
  `const int c` is an `int` that may be changed, and `auto b = ri;` of an `int& ri` is a copy
  (`#!case AutoDropsConstAndReference`);
- an array becomes a pointer to its first element, and a function a pointer to it, unless the
  variable is a reference: `auto p = a;` is an `int*`, `auto& q = a;` an `int(&)[3]`
  (`#!case DclAutoArray`, `#!case AutoFunctionPointer`); a string literal gives `const char*`;
- `auto&`, `const auto&`, `auto*` and `const auto*` keep what they write: `const auto* c = &a;` is
  a `const int*` (`#!case DclAutoDeduction`, `#!case AutoVariables`);
- the literal's type is the variable's: `1L` gives `long`, `'c'` `char`, `1.5f` `float`
  (`#!case AutoTypes`).

`auto l = { 1, 2 };` is a `std::initializer_list<int>`, which needs `<initializer_list>` included.
`auto x{3};` is an `int`, on purpose: the compiler takes the rule C++17 has (N3922), as g++ and MSVC
do in their C++14 modes, where C++14's text makes it an `std::initializer_list<int>`
(`#!case DclAutoDeduction`) (the case takes either).

Several variables may be declared by one `auto` declaration when each deduces the same type:
`auto a = 1, *b = &a;` is taken (`#!case DclAutoSeveralDeclarators`), and `auto a = 1, b = 2.0;`
refused ([dcl.spec.auto] p8, `#!case DclAutoDifferentTypesRefused`, `#!case AutoConflicting`).  An
`auto` variable needs an initialiser (`#!case DclAutoNoInitialiserRefused`,
`#!case AutoNoInitialiser`), and the initialiser can't name the variable, whose type isn't known yet
([dcl.spec.auto] p11, `#!case DclAutoSelfRefused`).

`auto` on an ordinary function's parameter is refused, as C++14 allows it only on a generic
lambda's ([Expressions](expressions.md#generic-lambdas)).  `auto` on a class's non-static data
member is accepted and gives the member its initialiser's type, which C++14 refuses
([dcl.spec.auto] p6).

### Return types

<!-- tests DclAutoReturnType DclAutoReturnConflictRefused DclAutoReturnBeforeDeducedRefused
DclAutoReturnVoid DclAutoTrailingReturn TrailingReturn DecltypeTrailing AutoReturn -->

A function declared with `auto` as its return type and no trailing return type takes the type its
`return` statements give ([dcl.spec.auto] p2, p7): `auto Twice(int x) { return x * 2; }` returns
`int` (`#!case DclAutoReturnType`), and `auto g(int)` with `return 1L;` and `return 2L;` returns
`long` (`#!case AutoReturn`).  Each `return` deduces the type alone, and they must agree:
`return 1;` and `return 2.0;` in one function are refused ([dcl.spec.auto] p9,
`#!case DclAutoReturnConflictRefused`).  A function with no `return` returns `void` ([dcl.spec.auto]
p10, `#!case DclAutoReturnVoid`).

Once a `return` has been seen the type is known, so a recursive call after it is taken
(`auto Fact(int n)`); a member function may be `auto`, and so may a function declared before it is
defined (`#!case DclAutoReturnType`).  A call before the definition is refused, as the type
isn't known yet ([dcl.spec.auto] p11, `#!case DclAutoReturnBeforeDeducedRefused`).  A function
template's return type is deduced for each instance when it is made.

With a trailing return type, `auto` only stands in front of it, and the type after `->` is the
return type; it may name the parameters, so `decltype(a + b)` of a template's parameters works out
each instance's (`#!case DclAutoTrailingReturn`, `#!case TrailingReturn`,
`#!case DecltypeTrailing`).

The compiler doesn't support a conversion function with a deduced type, `operator auto()`.  It
accepts these, which C++14 refuses ([dcl.spec.auto] p10, p13, p14): a `virtual` function with a
deduced type; `auto F();` declared again as `int F();`; and `auto* G() { }`, which returns
nothing.

### decltype(auto)

<!-- tests DclDecltypeAuto DecltypeAuto -->

`decltype(auto)` deduces as `decltype` does, from the initialiser or the `return`'s operand
([dcl.spec.auto] p7): a reference stays a reference.  `decltype(auto) Forward() { return Ref(); }`
returns `int&` for `int& Ref()`; `return gi;` returns `int`, and `return (gi);` returns `int&`
(`#!case DclDecltypeAuto`), so assigning to a call of the last changes `gi` (`#!case DecltypeAuto`).
`decltype(auto)` must be the whole type: `decltype(auto)*` is accepted, which C++14 refuses.

## Elaborated type specifiers

<!-- tests DclElaboratedClassStruct DclElaboratedEnumAsClassRefused
DclElaboratedUnionAsStructRefused DclElaboratedEnumNotDeclaredRefused
DclElaboratedEnumNotDeclaredInBlockRefused DclElaboratedEnumNotDeclaredMemberRefused
DclElaboratedEnumNotDeclaredInTemplateRefused DclElaboratedEnumDeclared -->

`class S`, `struct S`, `union U` and `enum E` name a type with the keyword it was declared with
([dcl.type.elab] p3).  `class` and `struct` name the same classes, so a `struct` may be named as
`class S` (`#!case DclElaboratedClassStruct`); an enumeration named with `struct`
(`#!case DclElaboratedEnumAsClassRefused`), and a union with `struct`
(`#!case DclElaboratedUnionAsStructRefused`), are refused.  An elaborated name finds the class
though a variable of the same name hides it: `struct S s;` beside `int S;`
([Basic Concepts](basic.md#elaborated-type-specifiers)).  `enum class E e;`, with the scoped
keyword, is accepted, which C++14's grammar doesn't allow.

`struct E` in a type declares a class where none is declared; `enum Q` declares no enumeration
([basic.lookup.elab] p2), as an enumeration is declared without its enumerators only by
`enum Q : int;` or `enum class Q;` ([dcl.enum] p3).  So `int H(enum Q* q);` before `Q` is defined is
refused (`#!case DclElaboratedEnumNotDeclaredRefused`), and so is `enum Z* p` in a block, as a
member's type and in a function template (`#!case DclElaboratedEnumNotDeclaredInBlockRefused`,
`#!case DclElaboratedEnumNotDeclaredMemberRefused`,
`#!case DclElaboratedEnumNotDeclaredInTemplateRefused`).  After its definition or an opaque
declaration, in a namespace, a class or a block, `enum Q` names it
(`#!case DclElaboratedEnumDeclared`).  [`CCPPParser::ParseEnumSpecifier`] gives the error where the
name is read.

## Enumerations

An enumeration is a type of its own, whose named constants, its enumerators, are listed in its
definition ([dcl.enum] p1).  It is *unscoped*, `enum E { ... }`, or *scoped*,
`enum class E { ... }` or `enum struct E { ... }` ([dcl.enum] p2).

### Underlying type

<!-- tests DclEnumUnderlyingType EnumFixedType EnumClass DclEnumUnsignedLongLong
DclEnumUnsignedLongLongSwitch DclEnumUnsignedLongLongMembers DclEnumUnsignedAfterSigned
DclEnumLongLongBothEnds DclEnumUnsignedLongLongPromotes DclEnumNoTypeHoldsRefused
DclEnumPastLargestRefused -->

Each enumeration has an underlying type, an integer type that holds its values; the enumeration has
its size and alignment and is passed as it is ([dcl.enum] p5, [Data Layout](data.md#enumerations)).
It is *fixed* when it is written, `enum A : unsigned char`, and for every scoped enumeration, whose
type is `int` when none is written (`#!case DclEnumUnderlyingType`, `#!case EnumClass`,
`#!case EnumFixedType`).  The type written must be an integer type, and its `const` or `volatile` is
ignored.  One that isn't, `enum E : float`, is accepted and taken as `int`, which C++14 refuses.

An unscoped enumeration without a fixed type takes the first of `int`, `unsigned int`, `long`,
`unsigned long`, `long long` and `unsigned long long` that holds all its enumerators' values
([dcl.enum] p7 leaves the choice to the implementation, but no larger than `int` where `int` or
`unsigned int` will do).  An empty one is an `int`.  As `int` is 16 bits on the W65C816, the same
enumeration can be smaller there:

| Enumerators | W65C816 | 65C64 |
|---|---|---|
| `A = 0x7FFF` | `int`, 2 bytes | `int`, 4 bytes |
| `A = 0x7FFF, B` | `unsigned int`, 2 | `int`, 4 |
| `C0 = -1, C1 = 0x8000` | `long`, 4 | `int`, 4 |
| `D0 = 0x100000000` | `long long`, 8 | `long long`, 8 |
| `E0 = 0x8000000000000000` | `unsigned long long`, 8 | `unsigned long long`, 8 |

[Data Layout](data.md#enumerations) has the whole table.  An unscoped enumeration's value is
promoted as its underlying type is, and one with a fixed type promotes to the promoted fixed type:
`+a` of `enum A : unsigned char` is an `int` (`#!case DclEnumUnderlyingType`,
[Standard Conversions](conversions.md#integral-promotions)).

An enumerator that only `unsigned long long` holds makes that the enumeration's type:

- `A = 0xFFFFFFFFFFFFFFFF` is 8 bytes and greater than 0 (`#!case DclEnumUnsignedLongLong`).
- An enumerator after the largest `long long` does the same (`#!case DclEnumUnsignedAfterSigned`).
- The enumeration promotes to that type (`#!case DclEnumUnsignedLongLongPromotes`), and its values
  are told apart in a `switch` (`#!case DclEnumUnsignedLongLongSwitch`), in a class or a template
  too (`#!case DclEnumUnsignedLongLongMembers`).

One enumeration may hold the least and the largest `long long` (`#!case DclEnumLongLongBothEnds`).
Values no type holds are refused ([dcl.enum] p5, p7): `A = -1, B = 0xFFFFFFFFFFFFFFFF`
(`#!case DclEnumNoTypeHoldsRefused`), or an enumerator after the largest `unsigned long long`
(`#!case DclEnumPastLargestRefused`).

### Enumerators

<!-- tests DclEnumValuesIncrease DclEnumValueNotFitRefused TestCPP65IREnumeratorChain
DclEnumeratorsInOwnList DclEnumeratorsBeforeOperator -->

An enumerator given a value with `=` has that value, which is a constant expression; the first
enumerator without one is 0, and any other without one is one more than the enumerator before it
([dcl.enum] p2): `enum E { A, B, C = 10, D, F = -3, G };` makes `D` 11 and `G` -2
(`#!case DclEnumValuesIncrease`).  An enumerator's value may name the enumerators before it,
`MIXED_C = MIXED_B + 10`, and an enumeration whose thousand enumerators each add one to the one
before compiles in time proportional to its length.  An enumeration in a class template is each
instance's own: `enum { A = sizeof(T), B = A + 1 }` gives `B` 2 for `char` and 5 for `long`
(`#!case TestCPP65IREnumeratorChain`).

An enumerator of an enumeration with a fixed underlying type must fit that type: `X = 256` in
`enum E : unsigned char` is refused ([dcl.enum] p5, `#!case DclEnumValueNotFitRefused`).  An
enumerator that isn't an integer constant, `A = 1.5`, is refused.  An enumerator given no value
after one at the type's top isn't checked: `enum E : unsigned char { X = 255, Y };` is accepted
with `Y` 0, which C++14 refuses.

An enumerator has the enum's type only after the closing brace ([dcl.enum] p5).  In the enum's own
list it is a number, so `C = A | B` there is the built-in `|`, though an `operator|` of the enum is
declared before it (`#!case DclEnumeratorsInOwnList`) or after it
(`#!case DclEnumeratorsBeforeOperator`).

### Unnamed enumerations

<!-- tests DclEnumUnnamedTypedefOverloads DclEnumUnnamedOperator DclEnumUnnamedVariables
DclEnumUnnamedMembers DclEnumUnnamedLocal DclEnumUnnamedTemplateArguments DclEnumUnnamedIsInteger
DclEnumUnnamedFromIntRefused DclEnumUnnamedAssignIntRefused DclEnumUnnamedOtherRefused
DclEnumUnnamedIncrementRefused DclEnumUnnamedDeducedTwoWaysRefused
TestCPPBasicUnnamedEnumAcrossUnits -->

An enumeration without a name is a type of its own as a named one is ([dcl.enum] p1), different from
`int` and from every other enumeration (`#!case DclEnumUnnamedTemplateArguments`).  So with
`typedef enum { A = 1, B = 2 } T;` a function may be overloaded on `T` and `int`
(`#!case DclEnumUnnamedTypedefOverloads`), and an operator function may take a `T`
(`#!case DclEnumUnnamedOperator`).  The same is so of a variable's enumeration, `enum { A } x;`
(`#!case DclEnumUnnamedVariables`), of a member of a class or a class template
(`#!case DclEnumUnnamedMembers`), and of two in a function's blocks (`#!case DclEnumUnnamedLocal`).

Its enumerators are still numbers where a number is wanted: an array's bound, a template's `int`
argument, arithmetic (`#!case DclEnumUnnamedIsInteger`).  But an integer doesn't convert to it
without a cast, for a typedef's (`#!case DclEnumUnnamedFromIntRefused`) or a variable's
(`#!case DclEnumUnnamedAssignIntRefused`); nor does another enumeration's value
(`#!case DclEnumUnnamedOtherRefused`); it isn't incremented
(`#!case DclEnumUnnamedIncrementRefused`); and `Max(A, 2)` deduces two types for the one parameter
of `template<class T> T Max(T, T)`, so finds no function
(`#!case DclEnumUnnamedDeducedTwoWaysRefused`).

One that a `typedef` names, or that is a class's member, is one type in every unit; any other is
its unit's own ([basic.link] p8, `#!case TestCPPBasicUnnamedEnumAcrossUnits`).  The parser declares
no symbol for it: [`CCPPEnums::UnnamedSymbol`] makes one, so its type is made, found and named as a
named enumeration's is ([Names](names.md#nested-and-local-classes)).

### Scoped and unscoped enumerations

<!-- tests DclEnumScopedConversion DclEnumScopedToIntRefused DclEnumScopedUnqualifiedRefused
DclEnumUnscopedConverts DclEnumFromIntRefused EnumClassToInt EnumClassComparedWithInt
EnumClassArithmetic IntToEnumClass EnumClassCast EnumClassUnscopedName EnumClassInNamespace
TestCPP65GeneratorEnumClass TestCPP816EnumClass -->

An unscoped enumeration's enumerators are declared in the scope around it, and may be named
through the enumeration too: `X` and `E::X` are the same ([dcl.enum] p11,
`#!case DclEnumUnscopedConverts`).  Its values convert to integers by promotion, so they may be
used in arithmetic and compared with numbers ([dcl.enum] p10).

A scoped enumeration's enumerators are in the enumeration's own scope and are named only through
it, `E::Y` ([dcl.enum] p11); `X` alone is refused (`#!case DclEnumScopedUnqualifiedRefused`,
`#!case EnumClassUnscopedName`).  Two scoped enumerations may have enumerators of the same name.
Its values don't convert to anything without a cast ([dcl.enum] p10): each of these is refused
(`#!case DclEnumScopedToIntRefused`, `#!case EnumClassToInt`, `#!case EnumClassComparedWithInt`,
`#!case EnumClassArithmetic`, `#!case TestCPP65GeneratorEnumClass`):

- initialising an `int` from one, or passing one for an `int` parameter;
- comparing one with an integer, or with another scoped enumeration's value;
- arithmetic on one, `e + 1`, and `e++`;
- one as a condition, `if (e)`.

A cast converts either way: `(int)e`, `static_cast<int>(E::X)` and `(E)2`
(`#!case DclEnumScopedConversion`, `#!case EnumClassCast`).  Values of one scoped enumeration may be
compared with each other, `==` and `<`, and used in a `switch` with their enumerators as the
`case`s.  A scoped enumeration may be a member of a class in a namespace, its enumerators named
through all of them (`N::S::EMode::On`), and overloads on `int` and on the enumeration are different
functions (`#!case EnumClassInNamespace`, `#!case TestCPP65GeneratorEnumClass`).  These run the same
on the W65C816 (`#!case TestCPP816EnumClass`).

No integer converts to an enumeration without a cast, scoped or unscoped: `E e = 0;` is refused
(`#!case DclEnumFromIntRefused`, `#!case IntToEnumClass`), unless the build asks for C's
conversions ([Extensions](extensions.md)).  Nor may an unscoped enumeration be incremented.

### Opaque declarations

<!-- tests DclEnumOpaque DclEnumOpaqueNoBaseRefused DclEnumOtherBaseRefused
DclEnumOpaqueOnlyUnderlyingType DclEnumOpaqueCallBeforeDefinition DclEnumOpaqueMember
DclEnumOpaqueScopedToIntRefused DclEnumDefinedOutsideItsScope
DclEnumDefinedOutsideNotGlobalRefused DclEnumDefinedOutsideNamespaceNotGlobalRefused
DclEnumDefinedOutsideTwiceRefused DclEnumDefinedTwiceRefused
DclEnumDefinedOutsideOtherTypeRefused DclEnumDefinedOutsideNotDeclaredRefused
DclEnumDefinedInTheirOwnScopes DclEnumOpaqueQualifiedRefused DclEnumDefinedWithoutBaseRefused
DclEnumDeclaredAgainWithBaseRefused DclEnumScopedBaseIsInt -->

An enumeration may be declared without its enumerators, `enum class E : int;` or `enum F : char;`,
and defined later ([dcl.enum] p3).  Such a declaration fixes the underlying type, so the enumeration
is a complete type from there: its size is known, it may be passed and returned, and a function
using it may be defined before the enumerators are (`#!case DclEnumOpaque`,
`#!case DclEnumOpaqueOnlyUnderlyingType`).  A call made where only the opaque declaration is seen
passes the underlying type, `long` for `enum class G : long`
(`#!case DclEnumOpaqueCallBeforeDefinition`).  A class's member enumeration may be declared in the
class and defined outside it, `enum class C::K : char { A = 1 };`, and one in a namespace likewise
(`#!case DclEnumOpaqueMember`).

An enumeration defined outside the class or namespace that declared it is that scope's member still
([dcl.enum] p4).

- An unscoped one's enumerators are the class's or the namespace's names, `A::e1` and `N::e1`, not
  names of the scope the definition is written in ([`CCPPParser`] declares them in the scope the
  qualified name was found in).  So `e1` alone outside the class is refused
  (`#!case DclEnumDefinedOutsideNotGlobalRefused`,
  `#!case DclEnumDefinedOutsideNamespaceNotGlobalRefused`).
- The values in its list name the class's members without qualifying them, and a member function
  names the enumerators as its own class's (`#!case DclEnumDefinedOutsideItsScope`).
- The definition must name an enumeration that scope declared
  (`#!case DclEnumDefinedOutsideNotDeclaredRefused`), with the underlying type it was declared with
  (`#!case DclEnumDefinedOutsideOtherTypeRefused`).
- An enumeration is defined once, wherever it is defined ([basic.def.odr] p1;
  `#!case DclEnumDefinedOutsideTwiceRefused`, `#!case DclEnumDefinedTwiceRefused`).  Enumerations of
  one name in different scopes are different enumerations, each defined once
  (`#!case DclEnumDefinedInTheirOwnScopes`).

An unscoped enumeration's opaque declaration must give the type: `enum F;` is refused ([dcl.enum]
p2, `#!case DclEnumOpaqueNoBaseRefused`).  Its name isn't qualified: `enum S::E : int;` declares
nothing ([dcl.enum] p1, `#!case DclEnumOpaqueQualifiedRefused`).

Every declaration of an enumeration must be scoped or unscoped as the first was, with the same
underlying type ([dcl.enum] p3, [`CCPPParser::CheckEnumRedeclaration`]), the types compared as they
are written:

- `enum class E : int;` then `enum class E : short { X };` is refused
  (`#!case DclEnumOtherBaseRefused`), and so is `enum E : int { A };` after `enum class E : int;`.
- An unscoped enumeration with no type given is different from one with a type, so neither is
  declared after the other (`#!case DclEnumDefinedWithoutBaseRefused`,
  `#!case DclEnumDeclaredAgainWithBaseRefused`).
- A scoped one with none has `int`, and may be declared again with `: int`
  (`#!case DclEnumScopedBaseIsInt`).

An enumeration declared `enum class E;` is scoped before its definition, so its value doesn't
convert to `int` there either (`#!case DclEnumOpaqueScopedToIntRefused`).

### Values outside the enumerators

<!-- tests TestCPPDclEnumValueOutside -->

An object of an enumeration holds any value of its underlying type.  A cast of an integer to an
enumeration keeps the value when the underlying type holds it, and otherwise converts it to the
underlying type: `static_cast<E>(300)` is 300 for `enum E { A, B }` and 44 for
`enum F : unsigned char`, on both processors.  C++14 makes such a value unspecified when it is
outside the range of the enumeration's values ([dcl.enum] p8, [expr.static.cast] p10); the
compiler's answer is the underlying type's value, in a constant expression too:
`constexpr E e = static_cast<E>(5);` is 5 (`#!case TestCPPDclEnumValueOutside`).

## Namespaces

### Namespace definitions

<!-- tests DclNamespaceReopened NamespaceBasic ExtendNamespace SameNameDifferentNamespaces
OverloadsAcrossReopen NamespaceInBlockScope NestedNamespaceDefinitionCpp17 NamespaceADL
GlobalQualifier GlobalQualifiedNamespace TestCPP65IRNamespaceRuns TestCPP65IRNamespaceQualified
TestCPP65IRNamespaceOverloads TestCPP65IRNamespaceTemplates -->

`namespace N { ... }` declares a namespace, or opens again one declared before ([namespace.def] p2,
p3).  What is declared inside is a member of it ([namespace.memdef] p3).  A namespace opened again
adds to the same namespace: its later members see the earlier ones, and overloads across the
openings are one set (`#!case DclNamespaceReopened`, `#!case ExtendNamespace`,
`#!case OverloadsAcrossReopen`).

A namespace's members are named with `N::`.  They may be variables, functions, classes,
enumerations, `typedef`s and templates.  They are apart from the same names in other namespaces
(`#!case NamespaceBasic`, `#!case SameNameDifferentNamespaces`,
`#!case TestCPP65IRNamespaceQualified`, `#!case TestCPP65IRNamespaceRuns`).  Templates of one name
in two namespaces are two templates, with two sets of instances (`_A__Box__T`, `_B__Box__T`)
(`#!case TestCPP65IRNamespaceTemplates`).

A namespace is defined at namespace scope only, in another namespace or at global scope
([namespace.def] p4): one in a block is refused (`#!case NamespaceInBlockScope`).  C++17's
`namespace A::B { }` is refused (`#!case NestedNamespaceDefinitionCpp17`); write
`namespace A { namespace B { } }`.

`::` before a name looks in the global namespace only: `::v` in `N` is the global `v` though `N::v`
hides it, and `::N::f()` is `N`'s (`#!case GlobalQualifier`, `#!case GlobalQualifiedNamespace`).  A
function in a namespace hides the same name outside it, whatever the arguments: in `N`, `F(300)`
calls `N::F(char)` and not the global `F(int)`, unless it is written `::F(300)`
(`#!case TestCPP65IRNamespaceOverloads`).  A call's arguments bring their classes' namespaces into
the search, so `get(s)` finds `N::get` for an `N::S`, and an operator defined in a class's namespace
is found for it (`#!case NamespaceADL`, `#!case TestCPP65IRNamespaceOverloads`,
[Basic Concepts](basic.md#argument-dependent-lookup)).

A namespace's members are labelled with the namespace's name ([Names](names.md#namespaces)).
The compiler accepts these, which C++14 refuses ([namespace.def] p2, p3, p7): a namespace with
the name of a variable declared before it in the same scope; `inline` on a namespace opened
again whose first definition wasn't `inline`; and a namespace opened again through an alias.

### Members defined outside

<!-- tests DclNamespaceMemberDefinedOutside DclNamespaceDefinitionNotEnclosingRefused
DclNamespaceMemberUndeclaredRefused MemberDefinedOutside NestedMemberDefinedInEnclosing
DefinedInNonEnclosing MemberDefinitionLooksInNamespace MemberDefinitionParameterType
DefaultArgumentInNamespace NamespaceClassOutside DclNamespaceFunctionUnmatchedRefused
DclNamespaceOperatorUndeclaredRefused DclNamespaceOperatorDefinedOutside
DclNamespaceClassUndeclaredRefused DclNamespaceVariableAsFunctionRefused
DclNamespaceFunctionAsVariableRefused DclNamespaceFunctionTemplateAsVariableRefused -->

A member declared in a namespace may be defined outside it, named with its namespace
([namespace.memdef] p2): `int N::F(int x) { ... }`, `int N::v = 5;`, `int N::M::G() { ... }` and a
class's member `int N::S::f() { ... }` (`#!case DclNamespaceMemberDefinedOutside`,
`#!case MemberDefinedOutside`, `#!case NamespaceClassOutside`).  An operator defined outside is its
namespace's, `int N::operator+(S s, int i) { ... }`, found by its operands as the one declared there
(`#!case DclNamespaceOperatorDefinedOutside`).

The definition must be in a namespace that encloses the declaration's: in `A`, `int B::g()` defines
`A::B::g` (`#!case NestedMemberDefinedInEnclosing`), and in `B` (or `C`), `int A::F()` is refused
(`#!case DclNamespaceDefinitionNotEnclosingRefused`, `#!case DefinedInNonEnclosing`).

The member must have been declared in the namespace already.  These are refused:

- `int N::F()` for an `N` without an `F` (`#!case DclNamespaceMemberUndeclaredRefused`), and a class
  it doesn't declare (`#!case DclNamespaceClassUndeclaredRefused`);
- a function whose parameters are none of `N::F`'s (`#!case DclNamespaceFunctionUnmatchedRefused`),
  and an operator `N` doesn't declare for them (`#!case DclNamespaceOperatorUndeclaredRefused`).

It must be declared again as what it is, so `int N::k();` of a variable `k`
(`#!case DclNamespaceVariableAsFunctionRefused`), and `int N::f = 3;` of a function `f`
(`#!case DclNamespaceFunctionAsVariableRefused`) or a function template
(`#!case DclNamespaceFunctionTemplateAsVariableRefused`), are refused.

The names in such a definition, after the qualified name, are looked for in the namespace first: its
body sees `N`'s other members (`#!case MemberDefinitionLooksInNamespace`), its parameters' types may
be `N`'s without `N::` (`#!case MemberDefinitionParameterType`), and `N::G` hides a global `G` there
(`#!case TestCPP65IRNamespaceOverloads`).  A default argument is the namespace's, and names its
members too (`#!case DefaultArgumentInNamespace`).

### Inline namespaces

<!-- tests DclInlineNamespace DclInlineNamespaceSpecialisation NamespaceInline InlineReopened
InlineSpecialisedFromEnclosing InlineADL InlineNested InlineUsingDirective -->

The members of an `inline namespace` are also found in the namespace around it: `L::Get()` finds
`L::V2::Get` beside `L::V1::Get`, which is named in full ([namespace.def] p8,
`#!case DclInlineNamespace`, `#!case NamespaceInline`).  Its members are found so:

- by a name written in the enclosing namespace or qualified with it, and by a qualified name even
  where the enclosing namespace declares the same name itself: `N::F(1000)` chooses between
  `N::F(char)` and the inline `N::V::F(int)` (`#!case TestCPP65IRNamespaceOverloads`);
- through a `using namespace` of the enclosing namespace (`#!case InlineUsingDirective`);
- by a call's arguments, the inline namespace and its enclosing one being searched together
  (`#!case InlineADL`);
- as a template to specialise, in the enclosing namespace
  (`#!case DclInlineNamespaceSpecialisation`, `#!case InlineSpecialisedFromEnclosing`).

An inline namespace in an inline namespace is found from both namespaces around it ([namespace.def]
p9, `#!case InlineNested`), and one opened again with `inline` adds to it (`#!case InlineReopened`).
An inline namespace's name is still part of its members' labels ([Names](names.md#namespaces)).

### Unnamed namespaces

<!-- tests DclUnnamedNamespace NamespaceAnonymous UnnamedInNamed UnnamedAmbiguousWithGlobal
UnnamedReopened UnnamedQualifiedGlobal -->

`namespace { ... }` is a namespace with a name unique to its unit, with a `using namespace` of it
after it ([namespace.unnamed] p1).  So its members are named alone, as if they were the enclosing
namespace's, and with the enclosing namespace's `::` too (`#!case DclUnnamedNamespace`,
`#!case NamespaceAnonymous`, `#!case UnnamedQualifiedGlobal`); one in a named namespace is found
through it, `N::h()` (`#!case UnnamedInNamed`).  Every unnamed namespace in a unit's scope is the
same one, so opening it twice adds to it (`#!case UnnamedReopened`).  A global `x` beside an unnamed
namespace's `x` makes `x` alone ambiguous, which is refused (`#!case UnnamedAmbiguousWithGlobal`).

What an unnamed namespace declares has internal linkage ([basic.link] p4): no other unit can name
it.  The compiler labels its members `__Unnamed0__` and the name
([Names](names.md#unnamed-namespaces)).  The labels are local to the unit's object, and so are those
of its classes' vtables and type information ([Basic Concepts](basic.md#linkage-across-units)).

### Namespace aliases

<!-- tests DclNamespaceAlias NamespaceNestedAlias AliasOfAlias AliasInBlock AliasRedefinedSame
AliasRedefinedDifferent AliasQualifiedTarget -->

`namespace LI = Long::Inner;` makes `LI` another name for the namespace ([namespace.alias] p1, p2).
The namespace may be nested and qualified, with `::` from the global namespace, and may be named by
another alias (`#!case DclNamespaceAlias`, `#!case NamespaceNestedAlias`, `#!case AliasOfAlias`,
`#!case AliasQualifiedTarget`).  An alias may be declared in a block (`#!case AliasInBlock`).  An
alias may be declared again in its scope for the namespace it already names, and only for that one
([namespace.alias] p3, `#!case AliasRedefinedSame`, `#!case AliasRedefinedDifferent`).

## using declarations

A `using` declaration, `using N::F;`, declares a name in its scope that stands for what the name
means where it is declared ([namespace.udecl] p1).

### In a namespace or a block

<!-- tests DclUsingDeclarationOverloads DclUsingDeclarationConflictRefused
DclUsingDeclarationVariableConflictRefused NamespaceUsing UsingDeclarationBlock
UsingDeclarationOnlyEarlierOverloads UsingDeclarationIntoNamespace UsingDeclarationClassType
UsingDeclarationOfNamespace UsingDeclarationConflicts UsingDeclarationEnumerator
UsingDeclarationWithLocalOverload UsingDeclarationTemplate TestCPP65IRUsingOverloads
OverUsingTemplateBesideOwn -->

At namespace scope or in a block a `using` declaration may name a variable, a function and its
overloads, a class, an enumerator or a template (`#!case NamespaceUsing`,
`#!case UsingDeclarationBlock`, `#!case UsingDeclarationIntoNamespace`,
`#!case UsingDeclarationClassType`, `#!case UsingDeclarationEnumerator`,
`#!case UsingDeclarationTemplate`), a member template's beside a function of the class's own
(`#!case OverUsingTemplateBesideOwn`).  It may not name a namespace: `using A::B;` for a namespace
`B` is refused ([namespace.udecl] p6, `#!case UsingDeclarationOfNamespace`).

It brings the overloads declared before it, and not those added to the namespace after it
([namespace.udecl] p11): after `using N::F;` and then `N::F(char)`, `F('c')` calls `N::F(int)`
(`#!case DclUsingDeclarationOverloads`, `#!case UsingDeclarationOnlyEarlierOverloads`).  The
functions it brings are overloaded with the functions of the same name declared in its scope, before
or after it: `F(1)` and `F('c')` choose between `A::f(int)` and a global `f(char)`
(`#!case UsingDeclarationWithLocalOverload`, `#!case TestCPP65IRUsingOverloads`).  In a block it
hides the same name outside the block.  It adds nothing to the namespace it names: after
`using N::F;` at global scope, a call of `F` inside `N` doesn't see the global functions
(`#!case TestCPP65IRUsingOverloads`).

It is a declaration, so it conflicts with what its scope declares already ([namespace.udecl] p13,
p14): a function of the same parameters as one it brings is refused
(`#!case DclUsingDeclarationConflictRefused`), and so is one that names a variable whose name the
scope has already, global (`#!case UsingDeclarationConflicts`) or in a block
(`#!case DclUsingDeclarationVariableConflictRefused`).  The same `using` declaration twice in a
namespace is taken.

The compiler accepts these, which C++14 refuses ([namespace.udecl] p5, p7, p8): a `using`
declaration of a template with its arguments (`using N::Id<int>;`), of a scoped enumeration's
enumerator (`using E::A;`), and of a class's member in a block.

### In a class

<!-- tests DclUsingDeclarationInClass DclUsingDeclarationHidden DclUsingDeclarationNotBaseRefused
UsingDeclarationInClass UsingDeclarationAccess UsingMemberConstBelowNotHidden
UsingMemberConstNotHidden AccessUsingDeclarationOfPrivateRefused DclUsingDeclarationTypes
DclUsingDeclarationClass DclUsingDeclarationStatic DclUsingDeclarationThroughBase
DclUsingDeclarationAnonymousUnion DclUsingDeclarationAssignment DclUsingDeclarationInstance
DclUsingDeclarationUnusedInstance DclUsingDeclarationBothBases DclUsingDeclarationNothingRefused
DclUsingDeclarationNothingInstanceRefused DclUsingDeclarationNothingSpecialisedRefused
DclUsingDeclarationNothingDependentRefused DclUsingDeclarationNothingParameterRefused
DclUsingDeclarationNoConversionRefused DclUsingDeclarationNoOperatorRefused
DclUsingDeclarationDestructorRefused DclUsingDeclarationMemberTwiceRefused
DclUsingDeclarationVariableTwiceRefused DclUsingMember* DeclUsingMemberOf*
DeclUsingTypeOfNoBaseRefused DeclUsingOwnMemberRefused DclUsingTypename* -->

In a class a `using` declaration names a member of a base class ([namespace.udecl] p3): one of a
namespace's members is refused (`#!case DclUsingDeclarationNotBaseRefused`).  It brings the base's
overloads into the class, to be overloaded with the class's own: `d.F(1)` calls `B::F(int)` and
`d.F('c')` `D::F(char)` (`#!case DclUsingDeclarationInClass`, `#!case UsingDeclarationInClass`).

The base must have a member of the name ([`CCPPClasses::HasNamedMember`]): its own or a base's of it
(`#!case DclUsingDeclarationThroughBase`), an enum, an enumerator
(`#!case DclUsingDeclarationTypes`), a class (`#!case DclUsingDeclarationClass`), a static member
(`#!case DclUsingDeclarationStatic`), an anonymous union's member
(`#!case DclUsingDeclarationAnonymousUnion`) or an `operator=` it has implicitly
(`#!case DclUsingDeclarationAssignment`).  A name it hasn't is refused
(`#!case DclUsingDeclarationNothingRefused`), a conversion function
(`#!case DclUsingDeclarationNoConversionRefused`) and an operator
(`#!case DclUsingDeclarationNoOperatorRefused`) among them.

The class named must be a base, of a base too, a virtual one, or what a template's argument or a
typedef names (`#!case DeclUsingMemberOfBaseOfBase`).  Refused are a class that is none
(`#!case DeclUsingMemberOfNoBaseRefused`), for a type as well (`#!case DeclUsingTypeOfNoBaseRefused`),
another instance of the base's template (`#!case DeclUsingMemberOfOtherInstanceRefused`), an instance's
argument that is no base of it (`#!case DeclUsingMemberOfNoBaseInstanceRefused`), and the class itself
(`#!case DeclUsingOwnMemberRefused`).  A class template is asked when it is instantiated.

- A base that is a template's instance is searched as that instance
  (`#!case DclUsingDeclarationNothingInstanceRefused`).  So where the base is an explicit
  specialisation, a name that only the class template has is refused
  (`#!case DclUsingDeclarationNothingSpecialisedRefused`).
- A base that depends on a template parameter is searched when the instance is completed.  One that
  has the name is taken (`#!case DclUsingDeclarationInstance`), and one that hasn't is refused
  (`#!case DclUsingDeclarationNothingDependentRefused`,
  `#!case DclUsingDeclarationNothingParameterRefused`), but not where only a pointer to the instance
  is used (`#!case DclUsingDeclarationUnusedInstance`).

A `using` declaration of a base's member class template makes it the class's too
(`#!case DclUsingMemberTemplate`), and so for an alias template
(`#!case DclUsingMemberAliasTemplate`).  What it means is worked out in the base that declares it
([`CCPPClass::FindMemberSymbol`]):

- It may be named in the class (`#!case DclUsingMemberTemplateInside`), and by a further class whose
  own `using` declaration names it there (`#!case DclUsingMemberTemplateTwice`).
- The base may be a private one (`#!case DclUsingMemberTemplatePrivate`), whose member can't be
  named without the declaration (`#!case DclUsingMemberPrivateTemplateRefused`), or a template's
  instance (`#!case DclUsingMemberTemplateInstance`).

`using typename B<T>::V;` names a type of a base that depends on a template parameter
(`#!case DclUsingMemberTypename`), a member class too (`#!case DclUsingMemberTypenameClass`), and
`D<int>::V` is the type outside the class (`#!case DclUsingMemberTypenameNamed`).  The type is the
class's own, declared where the declaration is written ([`CCPPParser::NamesInstanceType`]):

- It hides another base's type of the name (`#!case DclUsingTypenameHides`), and so do a class and
  an enum (`#!case DclUsingTypenameHidesClass`).
- It is the type in the specialisation the arguments choose
  (`#!case DclUsingTypenameSpecialised`).
- It has the declaration's access (`#!case DclUsingTypenameProtectedRefused`), and a base's private
  type can't be named (`#!case DclUsingTypenamePrivateRefused`).

Where two bases
are the class template's parameters, `using P::f; using Q::f;` brings the functions of each
(`#!case DclUsingMemberParameterBases`), of private bases
(`#!case DclUsingMemberParameterBasesPrivate`), beside the class's own
(`#!case DclUsingMemberParameterBasesOwn`).  Two that take the same parameters can't be told apart
in a call (`#!case DclUsingMemberParameterBasesSameRefused`), and a base without the name is refused
(`#!case DclUsingMemberParameterBasesNothingRefused`).

A destructor can't be named ([namespace.udecl] p4, `#!case DclUsingDeclarationDestructorRefused`).
The same member can't be named twice in a class (p10,
`#!case DclUsingDeclarationMemberTwiceRefused`), nor a variable through two bases that share it
(`#!case DclUsingDeclarationVariableTwiceRefused`); a function of the base and one of the same name
of the base's own base are both brought (`#!case DclUsingDeclarationBothBases`).

A member function of the class hides a base's that the declaration brings when they have the same
name, parameter types, `const` and ref-qualifier ([namespace.udecl] p15): `D::G(int)` hides
`B::G(int)`, which is still called through a `B&` (`#!case DclUsingDeclarationHidden`).  One that
differs in any of them doesn't: `f(const int*)` doesn't hide `f(int*)`
(`#!case UsingMemberConstBelowNotHidden`), and `f(int)` doesn't hide `f(int) const`
(`#!case UsingMemberConstNotHidden`).

The name has the access of the place the declaration is written in the class ([namespace.udecl]
p18): a base's `protected` member named in a `public` part is public
(`#!case DclUsingDeclarationInClass`, `#!case UsingDeclarationAccess`).  The base's member must be
accessible where the declaration is written, so a base's `private` member can't be named
([namespace.udecl] p17, `#!case AccessUsingDeclarationOfPrivateRefused`).  The access rules are
on [Member Access Control](access.md).  A `using` declaration of a base's constructors is on
[Special Member Functions](special.md).

## using directives

<!-- tests DclUsingDirectiveTransitive DclUsingDirectiveAmbiguityOnlyWhenUsed
DclUsingDirectiveAmbiguousRefused DclUsingDirectiveInBlock UsingDirectiveTransitive
UsingDirectiveBlock UsingDirectiveAmbiguityUnused UsingDirectiveAmbiguityUsed
UsingDirectiveNearestEnclosing UsingDirectiveOverloadsMerge UsingDirectiveLaterMembers
UsingDirectiveTemplateExplicitArgs QualifiedThroughDirective QualifiedOwnHidesNominated
QualifiedAmbiguous QualifiedThroughDirectiveNested TestCppParserCyclicUsingDirectives -->

`using namespace A;` lets `A`'s members be named alone after it, in the scope it is written in, at
namespace scope or in a block ([namespace.udir] p1, p2, `#!case UsingDirectiveBlock`).  In a block
it lasts to the block's end, and a local declared after it hides the namespace's member of the same
name (`#!case DclUsingDirectiveInBlock`).  It declares nothing in its scope ([namespace.udir] p3).
In a class it is refused, as C++14 has it, with an error that says it isn't supported.

For a name written alone, `A`'s members are found as if they were declared in the nearest namespace
that encloses both the directive and `A` ([namespace.udir] p2).  So a directive in `B::g()` for a
namespace `A` makes `A::i` as if global, and `B`'s own `i` hides it
(`#!case UsingDirectiveNearestEnclosing`); in the same way `B::F(char)` hides `A::F(int)` for a call
in `B` (`#!case TestCPP65IRNamespaceOverloads`).  Members added to `A` after the directive are found
too ([namespace.udir] p5, `#!case UsingDirectiveLaterMembers`).

A directive is transitive: the directives of the namespace it names count as if written with it
([namespace.udir] p4, `#!case DclUsingDirectiveTransitive`, `#!case UsingDirectiveTransitive`).  A
name qualified with a namespace follows directives as well: `B::a` finds `A::a` through `B`'s
directive, through two of them too, unless `B` declares `a` itself, which then hides it
(`#!case QualifiedThroughDirective`, `#!case QualifiedThroughDirectiveNested`,
`#!case QualifiedOwnHidesNominated`, [Basic Concepts](basic.md#qualified-names)).  Two namespaces
whose directives name each other are searched once each: the search ends, and a name in neither
isn't found (`#!case TestCppParserCyclicUsingDirectives`).

A name found in two namespaces, where it names different variables or types, is ambiguous where it
is used alone, and the use is refused ([namespace.udir] p6,
`#!case DclUsingDirectiveAmbiguousRefused`, `#!case UsingDirectiveAmbiguityUsed`,
`#!case QualifiedAmbiguous`).  The directives alone are no error, and `A::v` is still named
(`#!case DclUsingDirectiveAmbiguityOnlyWhenUsed`, `#!case UsingDirectiveAmbiguityUnused`).
Functions found in two namespaces are overloads of one another, chosen by the arguments
([namespace.udir] p7, `#!case UsingDirectiveOverloadsMerge`); two of the same parameters make the
call ambiguous.  A function template found through a directive may be given its arguments,
`id<int>(6)` (`#!case UsingDirectiveTemplateExplicitArgs`).

## asm declaration

<!-- tests DclAsmDeclaration DclAsmStatements -->

`asm("text");` is assembly; C++14 leaves whether it is taken, and what it means, to the
implementation ([dcl.asm] p1).  The compiler takes it in a function's body, where it is a statement
(`#!case DclAsmDeclaration`), with its adjacent strings joined and with g++'s `volatile` after `asm`
(`#!case DclAsmStatements`).  What becomes of the text, the registers it starts with on each
processor, and what it may change, are on [Extensions](extensions.md#asm).  At namespace scope it is
refused as not supported (`#!case TestCPP65IRNamespaceQualified`).

## Linkage specifications

<!-- tests DclLinkageC DclLinkageNested DclLinkageCOverloadRefused DclLinkageCInNamespaces
ExternCSameFunction TestCPPDclLinkageNotInType -->

`extern "C"` gives the functions and variables it is written on C's language linkage.
`extern "C++"` gives them C++'s, which they have without one ([dcl.link] p1, p2, p3).

It may be written on one declaration, `extern "C" int CAdd(int a, int b) { ... }`.  It may also be
written on a block of declarations in braces, which is no scope:
`extern "C" { int gc = 3; int CGet(); }` declares `::gc` and `::CGet` (`#!case DclLinkageC`).  A
declaration written directly after `extern "C"`, without braces, is a declaration only unless it has
an initialiser or a body ([Basic Concepts](basic.md#declarations-and-definitions)).

Linkage specifications nest, and the innermost decides: in `extern "C" { extern "C++" { ... } }` the
functions are C++'s, so they may be overloaded (`#!case DclLinkageNested`).  A linkage specification
is written at namespace scope only ([dcl.link] p4).  One in a block is refused, with an error that
says the function uses C++ the compiler doesn't support yet.

Only one function of a name may have C linkage, and its declarations in different namespaces are the
one function ([dcl.link] p6): two `extern "C"` functions of one name and different parameters are
refused (`#!case DclLinkageCOverloadRefused`), and `A::CF` and `B::CF`, each declared `extern "C"`,
are the global `CF`, one address (`#!case DclLinkageCInNamespaces`), so two `using namespace`
directives bringing both don't make a call of it ambiguous (`#!case ExternCSameFunction`).  A
variable with C linkage is the same in every namespace too.

C linkage changes a function's or variable's label: it is `_` and the name, without its
namespace or its parameters' types ([Names](names.md#extern-c)), which is how assembly and C
call it.  It doesn't change how the function is called: a C function's arguments and result are
passed as a C++ function's are ([Calling Conventions](calling.md)).  A class's members keep C++
linkage in an `extern "C"` block ([dcl.link] p4), and a `static` function or variable keeps
internal linkage there.  A template may not have C linkage, so one in an `extern "C"` block is
refused ([temp] p4).

C++14 makes language linkage part of a function's type ([dcl.link] p1).  The compiler doesn't, on
purpose, as g++ doesn't: a pointer to an `extern "C"` function and to a C++ one are the same type,
each converts to the other, and `int Call(CF*)` and `int Call(int (*)(int))`, `CF` an `extern "C"`
function type, are one function (`#!case TestCPPDclLinkageNotInType`).  As C linkage doesn't change
how a function is called, nothing goes wrong through such a pointer.

Any string other than `"C++"` gives C linkage: `extern "Pascal"` is taken as `extern "C"`
([`CCPPUnit::IsCLinkage`]).  This is on purpose: C++14 makes other strings conditionally
supported, their meaning the implementation's ([dcl.link] p2), and g++ refuses them; the
compiler gives them C's label and C++'s calls.

A function declared `extern "C"` and then `extern "C++"` with the same parameters is accepted, its
first linkage kept, which C++14 refuses ([dcl.link] p5).

## Attributes

<!-- tests DclAttributeNoreturn DclAttributeDeprecated DclAttributeCarriesDependency
DclAttributeUnknownIgnored AttributesIgnored AttributeOnParameter
TestCppParserAttributedDeclarationStatements TestCppParserAttributedStatements
TestCppParserBaseAndEnumAttributes TestCppParserAttributes DclAttributeNamespaces -->

An attribute, `[[name]]`, `[[name(arguments)]]` or `[[ns::name]]`, says more about the entity or
statement it is written on ([dcl.attr.grammar] p1, p4).  The compiler takes them where C++14 has
them: before a declaration and after its declarator, on a declaration statement and any other
statement, on a parameter, on a base class and on an enumeration, and on an enumerator, which is
C++17's (`#!case TestCppParserAttributedDeclarationStatements`,
`#!case TestCppParserAttributedStatements`, `#!case TestCppParserBaseAndEnumAttributes`,
`#!case AttributeOnParameter`).  A `gnu::` attribute is the attribute without its namespace, and any
other namespace's is ignored (`#!case DclAttributeNamespaces`).  An attribute the compiler doesn't
know is ignored, its arguments too ([dcl.attr.grammar] p5, `#!case DclAttributeUnknownIgnored`).  An
attribute written alone, `[[deprecated]];`, does nothing.

The syntax tree keeps each attribute where it was written: after the key of a class or an
enumeration, after the name of a namespace, an enumerator or a variable, and after a function's
parameters.  Printing the tree writes them back in the same places
(`#!case TestCppParserAttributes`).

C++14's attributes do this:

| Attribute | What the compiler does |
|---|---|
| `[[noreturn]]` | Nothing ([dcl.attr.noreturn]).  The code after a call of the function is kept, and a function that returns though marked returns to its caller, where C++14 makes that undefined (`#!case DclAttributeNoreturn`). |
| `[[carries_dependency]]` | Nothing ([dcl.attr.depend]): Libc65's `<atomic>` makes every memory order sequentially consistent, `memory_order_consume` too, so there is no dependency to carry (`#!case DclAttributeCarriesDependency`). |
| `[[deprecated]]`, `[[deprecated("why")]]` | A warning at each use of what it marks, outside its declaration, with the string ([dcl.attr.deprecated], [Diagnostics](diagnostics.md#deprecated-names)).  The program is still built (`#!case DclAttributeDeprecated`). |

C++17's `[[nodiscard]]`, `[[maybe_unused]]` and `[[fallthrough]]` are taken and do nothing
(`#!case AttributesIgnored`).  g++'s attributes (`[[gnu::name]]`, `__attribute__((name))`) and
MSVC's `__declspec`, and the few that change what the compiler makes (`used`, `noinline`, `weak`),
are on [Extensions](extensions.md#attributes).

The compiler doesn't check where an attribute is written or what arguments it is given, so it
accepts these, which C++14 refuses ([dcl.attr.grammar] p4, p6, [dcl.attr.noreturn] p1):
`[[noreturn]]` on a variable, twice in one list, with an argument, or on a function's later
declaration and not its first; `[[deprecated("a", "b")]]`; and `[[` where no attribute is meant,
`a[[] { return 0; }()]`.

### alignas

<!-- tests Alignment -->

`alignas(n)` is the alignment specifier ([dcl.align]): on a class, a member or a variable it places
it at a multiple of `n` bytes.  `struct alignas(8) S { char c; };` has an alignment of 8 and a size
of 8 on both processors (`#!case Alignment`).  What alignments are taken, and how `alignas` changes
a class's layout, are on [Data Layout](data.md#alignas).

## Left to the implementation

| N4140 | What it leaves | The compiler's answer |
|---|---|---|
| [dcl.dcl] p3 | What an attribute declaration means | Nothing: `[[deprecated]];` is ignored |
| [dcl.stc] p3 | What `register` does | Nothing |
| [dcl.fct.spec] p2 | Whether an inline function's calls are replaced by its body | The optimiser decides, whether or not the function is `inline` |
| [dcl.type.cv] p6 | What an access to a `volatile` object is | [Basic Concepts](basic.md#volatile) |
| [dcl.enum] p7 | An unscoped enumeration's underlying type, when it isn't fixed | The first of `int`, `unsigned int`, `long`, `unsigned long`, `long long` and `unsigned long long` that holds the values ([Data Layout](data.md#enumerations)) |
| [expr.static.cast] p10 | An enumeration's value cast from outside its range | The underlying type's value |
| [dcl.asm] p1 | Whether `asm` is taken, and what it means | In a function's body, [Extensions](extensions.md#asm); refused at namespace scope |
| [dcl.link] p2 | Linkage strings other than `"C"` and `"C++"` | Any string but `"C++"` is C linkage |
| [dcl.link] p9 | Linking to objects of other languages | C linkage names them as C does ([Names](names.md#extern-c)); their layout is C++'s ([Data Layout](data.md)) |
| [dcl.attr.grammar] p3 | What an attribute with a namespace means | A `gnu::` one is the attribute without it; any other namespace's is ignored ([Attributes](#attributes)) |
| [dcl.attr.grammar] p5 | Attributes C++14 doesn't define | Ignored, but for those on [Extensions](extensions.md#attributes) |

## Where the compiler differs

The compiler differs from C++14 in these, each said in its section above:

- `extern int b;` then `static int b = 2;`, and `int F();` then `static int F()`, are accepted;
  the function's label is left public ([static and extern](#static-and-extern)).
- `static_assert`'s error doesn't give its message ([static_assert](#static_assert)).
- `auto x{3};` is an `int`, as C++17 has it ([auto variables](#auto-variables)).
- An enumeration with a fixed type doesn't check an enumerator that runs past the type's top
  ([Enumerators](#enumerators)).
- Language linkage isn't part of a function's type
  ([Linkage specifications](#linkage-specifications)).

It accepts many declarations C++14 refuses, each listed in its section: misplaced storage classes
and `inline`, `typedef`s that clash with classes, `constexpr` functions that break its rules,
redundant qualifiers and specifiers, `auto` where C++14 doesn't allow it, enumerations with a type
that isn't an integer, `using` declarations of what they may not name, linkages that change, and
attributes in the wrong places.  None of these is given a meaning C++14 would give another program.

## Not supported

- An `asm` declaration at namespace scope.
- `operator auto()`.
- C++17's nested namespace definitions and its other declarations, but for `inline` variables at
  namespace scope and C++17's attributes.
