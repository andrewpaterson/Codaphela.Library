# Member Access Control

C++14's clause 11: who may name a class's members (`public`, `protected` and `private`); what a
class's bases give it of their members; friends; the extra rule for `protected` members; access to
virtual functions, to a name reached by several paths and to nested classes' members; and where
access is checked.  Each rule is given in this page's own words with its N4140
section; then what N4140 leaves to the implementation, where the compiler differs from C++14, and
what it doesn't support.

What a base class is, and how a member's name is looked up through bases, is on
[Derived Classes](derived.md); `friend` as a specifier on [Declarations](declarations.md#friend),
and a `using` declaration in a class, which can change a member's access, on
[Declarations](declarations.md#in-a-class).  Constructors, destructors and copying, which are
checked as any member function is, are on [Special Member Functions](special.md).

Access changes no value and no layout: every case on this page returns the same value on both
processors, and a program refused is refused on both.  The compiler lays members out in the order
they are declared, whatever their access ([Classes](classes.md)).  The checks are made by
[`CCPPAccess`]; an error says `The member is private`, `The member is protected`, `The member is in
a base class that can't be reached from here` or `The base class is private or protected: it can't
be reached from here` (the words are examples, not promised).

## public, protected and private

<!-- tests AccessDefaults AccessPrivateMemberRefused AccessPrivateFunctionRefused
AccessPrivateTypeRefused AccessPrivateStaticRefused AccessOtherObjectOfClass AccessStaticAndNested
PrivateMember PrivateFunction PrivateStatic PrivateNestedType ProtectedMember
AccessPrivateEnumeratorRefused AccessPrivateOperatorRefused AccessPrivateInSizeofRefused
AccessPrivateInDecltypeRefused AccessLocalClassAndLambda -->

Each member of a class has one of three accesses ([class.access] p1):

| Access | Its name may be used |
|---|---|
| `private` | In the class's own members and its friends |
| `protected` | As `private`, and in members and friends of classes derived from it ([below](#protected-members)) |
| `public` | Anywhere |

A member of a class declared with `class` is private unless an access specifier says otherwise; one
of a class declared with `struct` or `union` is public ([class.access] p3,
`#!case AccessDefaults`).

The rule is the same for every kind of member.  Outside the class, these are refused:

| Member | Case |
|---|---|
| A private field | `#!case AccessPrivateMemberRefused`, `#!case PrivateMember` |
| A private member function | `#!case AccessPrivateFunctionRefused`, `#!case PrivateFunction` |
| A private static member | `#!case AccessPrivateStaticRefused`, `#!case PrivateStatic` |
| A private type | `#!case AccessPrivateTypeRefused`, `#!case PrivateNestedType` |
| A private enumerator | `#!case AccessPrivateEnumeratorRefused` |
| A private operator function, or a private constructor | `#!case AccessPrivateOperatorRefused` |
| A protected field, but in the classes derived from its class | `#!case ProtectedMember` |

The rule holds where the expression isn't evaluated too: `sizeof(p->v)` and `decltype(X().v)` of a
private `v` are refused ([class.access] p4, `#!case AccessPrivateInSizeofRefused`
`#!case AccessPrivateInDecltypeRefused`).

Access belongs to the class, not to an object: a member function reaches the private members of any
object of its class, `o.v` of another `C` as well as its own `v`
(`#!case AccessOtherObjectOfClass`).  A class's members use its private static members and private
nested types freely (`#!case AccessStaticAndNested`).  What the class may name, its members may name
too: a member function's body, a class nested in the class, a class local to a member function, and
a lambda in one all reach what the class reaches ([class.access] p2,
`#!case AccessLocalClassAndLambda`).

A class template's instances are one class for access here: `Box<int>` names `Box<char>`'s private
members, which C++14 refuses.

### Access specifiers

<!-- tests AccessSpecifiersRepeated AccessDefaulted* -->

`public:`, `protected:` and `private:` among a class's members give the access of the members
after them, up to the next specifier or the end of the class ([class.access.spec] p1).  A class may
have any number of them, in any order, one access written more than once
([class.access.spec] p2, `#!case AccessSpecifiersRepeated`).  A friend declaration means the same
in any part ([class.friend] p9).

A member declared again in its class must have the access it was first declared with
([class.access.spec] p4).  The compiler doesn't check this: `struct S { class A; private: class A
{ }; };` is accepted, `A` keeping the public access of its first declaration.

A copy or move, an assignment or a constructor, that is declared `= default` has the access it is
declared with ([class.access] p4), though the compiler writes it ([`CCPPBinder::ReachesCopier`]).  With
`private: X& operator=(const X&) = default;`, `a = b` is taken in `X`'s members and friends, as
`&X::operator=` is (`#!case AccessDefaultedAssignment`), and refused elsewhere
(`#!case AccessDefaultedAssignmentRefused` `#!case AccessDefaultedAssignmentAddressRefused`); a copy
constructor's likewise (`#!case AccessDefaultedCopyRefused`).  A class with a member it may not assign so
has its own assignment deleted ([class.copy] p23, `#!case AccessDefaultedAssignmentPartRefused`).  A
protected one assigns a derived class's own part, `P::operator=(p)`, and not another object of the
base ([Protected members](#protected-members),
`#!case AccessDefaultedAssignmentOtherObjectRefused`).

### Names, not entities

<!-- tests AccessPublicTypedefOfPrivate AccessPrivateTemplateArgumentRefused
AccessPrivateConstructorRefused PrivateConstructor AccessPrivateConstructorFactory
AccessPrivateDestructorRefused AccessOverloadChosen AccessOverloadChosenPrivateRefused
AccessPrivateCopyConstructorRefused AccessNewPrivateDestructor
AccessDeletePrivateDestructorRefused AccAddressesTaken AccAddressOfPrivateStaticRefused
AccAddressOfPrivateFunctionRefused AccAddressInConstructorListRefused
AccAddressOfPrivateOverloadRefused AccAddressOfProtectedThroughBaseRefused
OverFunctionReferenceArgumentPrivateRefused AccessMemberPointerPrivateRefused
AccPrivateConversionFunctionRefused AccPrivateConversionFunctionConditionRefused -->

Access is checked on names, wherever a name is used, in an expression or in a declaration
([class.access] p4).  A public `typedef` of a private type is named outside the class, and the type
used through it, though the type's own name is refused (`#!case AccessPublicTypedefOfPrivate`).  A
private type written as a template's argument, `W<C::P>`, is refused as any other use of its name
(`#!case AccessPrivateTemplateArgumentRefused`).

What a name means is settled first, then its access: an inaccessible member is still found by lookup
and still takes part in overload resolution, and the program is refused if what is chosen may not be
named ([class.access] p5).  For an overloaded name only the function chosen is checked
([class.access] p4): with a public `F(int)` and a private `F(long)`, `c.F(1)` is taken
(`#!case AccessOverloadChosen`) and `c.F(1L)` refused (`#!case AccessOverloadChosenPrivateRefused`).
A private overloaded operator is refused where it is chosen for `c + 1`
(`#!case AccessPrivateOperatorRefused`).

The functions a declaration or expression calls without naming them are checked as named
([class.access] p6).  These are refused:

- a private constructor where an object is made outside the class
  (`#!case AccessPrivateConstructorRefused`, `#!case PrivateConstructor`);
- a private copy constructor where an object is copied
  (`#!case AccessPrivateCopyConstructorRefused`), one declared `= default` by a `return` too
  (`#!case AccessDefaultedCopyReturnedRefused`, `#!case AccessDefaultedCopyReturnedProtectedRefused`),
  of a local as well, though the copy may be left out (`#!case AccessDefaultedCopyReturnedLocalRefused`),
  which a private move constructor refuses first (`#!case AccessDefaultedMoveReturnedRefused`); a member
  function may (`#!case AccessDefaultedCopyReturned`);
- a private destructor where a variable must be destroyed ([class.dtor] p11,
  `#!case AccessPrivateDestructorRefused`), or where `delete` destroys one
  (`#!case AccessDeletePrivateDestructorRefused`).

`new` of a class with a private destructor is taken, as `new` of one object doesn't destroy it
(`#!case AccessNewPrivateDestructor`).  In the class's own members the private constructor may be
used, as a static function that makes the objects does (`#!case AccessPrivateConstructorFactory`).

Taking a member function's address names it.  `&C::F` of a private `F` is refused outside the class,
`F` static (`#!case AccAddressOfPrivateStaticRefused`) or not
(`#!case AccAddressOfPrivateFunctionRefused`, `#!case AccessMemberPointerPrivateRefused`), and in
another class's constructor's member initialisers (`#!case AccAddressInConstructorListRefused`).
The overload that the target's type chooses is the one that is checked, for a pointer
(`#!case AccAddressOfPrivateOverloadRefused`) and for a parameter
(`#!case OverFunctionReferenceArgumentPrivateRefused`).  A derived class forms a pointer to a
protected member function through itself, `&D::Q`, and `&B::Q` is refused
(`#!case AccAddressOfProtectedThroughBaseRefused`).  Members, friends, a public overload and a
`using` that makes a protected member public are taken (`#!case AccAddressesTaken`).

A private conversion function is refused where a conversion calls it, `int i = c;`
(`#!case AccPrivateConversionFunctionRefused`) and `if (c)`
(`#!case AccPrivateConversionFunctionConditionRefused`), as `c.operator int()` is.

## Base classes

<!-- tests AccessPublicBase AccessProtectedBaseRefused AccessPrivateBaseRefused
AccessPrivateBaseInside AccessStructBasePublic AccessClassBasePrivateRefused
AccessPrivateBaseFromGrandchildRefused PrivateBaseMember PrivateFromDerived
AccessPrivateBaseMembersRefused AccessPrivateBaseStaticRefused AccessPrivateBaseTypeRefused
AccessPrivateBaseEnumeratorRefused AccessBaseMembersByDerivedName
AccessProtectedThroughDerivedByFriend -->

A base is written `public`, `protected` or `private`, and its members are members of the derived
class with no more access than the base gives ([class.access.base] p1):

| Base | Its public members in the derived class | Its protected members |
|---|---|---|
| `public` | public (`#!case AccessPublicBase`) | protected (`#!case AccessPublicBase`) |
| `protected` | protected (`#!case AccessProtectedBaseRefused`) | protected |
| `private` | private (`#!case AccessPrivateBaseRefused`) | private |

A base's private members stay private to the base: the derived class's own members can't name them
(`#!case PrivateFromDerived`), unless the base makes the derived class a friend.

A base with no access written is public in a class declared `struct` and private in one declared
`class` ([class.access.base] p2): `struct D : B` lets `d.v` be named outside
(`#!case AccessStructBasePublic`), and `class D : B` refuses it
(`#!case AccessClassBasePrivateRefused`, `#!case PrivateBaseMember`).  The default goes by how the
derived class is declared, not the base.

A private base's members are the derived class's private members, so its members and friends use
them as they use their own (`#!case AccessPrivateBaseInside`); a class derived from that one again
can't, as they are private in its base (`#!case AccessPrivateBaseFromGrandchildRefused`).  A
protected base's members are protected in the derived class, and so are named in a class derived
from it.

A member is named as a member of a class, the naming class: the class it is looked up in, which is
the class of the object for `o.m` and `p->m`, the class written before `::` for `C::m`, or the class
of `this` for a name alone ([class.access.base] p5).  The member may be named if one of these holds:

- As a member of the naming class it is public.
- It is private there, and the use is in a member or friend of that class.
- It is protected there, and the use is in a member or friend of that class or of a class derived
  from it.
- The naming class has a base that is accessible there, in which the member may be named.

The compiler checks every member this way, through every base ([`CCPPAccess::IsAccessible`]).  For a
type, a static data member or an enumerator named `D::T`, the naming class is the one before `::`
([`CCPPBinder::NamingClass`]): with `class D : private B`, `D::s` of `B`'s public static member is
refused outside `D` (`#!case AccessPrivateBaseStaticRefused`), and so are `D::T` of its type
(`#!case AccessPrivateBaseTypeRefused`) and `D::K` of its enumerator
(`#!case AccessPrivateBaseEnumeratorRefused`, `#!case AccessPrivateBaseMembersRefused`,
[class.access.base] p3).  `D`'s members and friends name them so, a public base's are named so
anywhere, and `B::s` names the member as `B`'s (`#!case AccessBaseMembersByDerivedName`).  A friend
of a class reaches what the class has from a protected base two levels up, through an object and by
the class's name (`#!case AccessProtectedThroughDerivedByFriend`).  A name alone, `s` in a class
derived from `D`, is still checked as a member of the class that declares it, so it is taken where
C++14 refuses it.

### Converting to a base

<!-- tests AccessProtectedBaseFriendOfDerived AccessProtectedBaseFriendOfUnrelatedRefused
AccessInaccessibleBaseConversionRefused AccessBaseConversionInside
AccessPrivateBaseReferenceRefused AccessPrivateBaseStaticCastRefused
AccessPrivateBaseMemberPointerRefused AccessCastNotationInaccessibleBase
AccessDynamicCastPrivateBaseNull PrivateBaseHandlerSkipped -->

A base is accessible where an invented public member of it could be named as a member of the
derived class ([class.access.base] p4):

- a public base everywhere;
- a private or protected base in the derived class's members and friends;
- a protected base also in the members and friends of classes derived from it, a friend of a class
  derived further too (`#!case AccessProtectedBaseFriendOfDerived`), and not in a friend of a class
  that isn't derived from it (`#!case AccessProtectedBaseFriendOfUnrelatedRefused`);
- a base of an accessible base where it is accessible in turn.

A pointer or reference to a class converts to one to a base only where the base is accessible
([class.access.base] p5, [conv.ptr] p3).  Outside a class with a private base, `B* p = &d;` is
refused (`#!case AccessInaccessibleBaseConversionRefused`); inside it, `return this;` as a `B*` is
taken (`#!case AccessBaseConversionInside`).  These are refused outside it in the same way:

- a reference (`#!case AccessPrivateBaseReferenceRefused`);
- `static_cast` (`#!case AccessPrivateBaseStaticCastRefused`);
- a pointer to a member of the base converted to one of the derived class ([conv.mem] p2,
  `#!case AccessPrivateBaseMemberPointerRefused`).

A conversion to a protected base is refused outside the classes derived from the class.

N4140's example of a base reached through a friend's base is taken:
`class S : private B { friend class N; }; class N : private S`, where `N`'s member converts `this`
to a `B*`.

The cast notation converts to an inaccessible base all the same ([expr.cast] p4): `(::B*)this` in a
class derived from `D : private B` is taken, as is `(B*)&d` outside
(`#!case AccessCastNotationInaccessibleBase`).  Elsewhere an inaccessible base is treated as no
base: an exception of the derived class isn't caught by a handler of a private base ([except.handle]
p3, `#!case PrivateBaseHandlerSkipped`), and `dynamic_cast` from a private base to the derived class
gives a null pointer ([expr.dynamic.cast] p8, `#!case AccessDynamicCastPrivateBaseNull`).

### A base's own name

<!-- tests AccessInjectedNameThroughPrivateBaseRefused AccessGlobalNameOfPrivateBase -->

A class's name is a member of the class, its injected-class-name, so in a class derived from it the
name found first is the member, with the member's access ([class.access.spec] p5).  With
`class B : private A` and `class C : public B`, `A` written alone in `C` is the private member of
`B`, and `A* p;` is refused (`#!case AccessInjectedNameThroughPrivateBaseRefused`).  `::A` names the
class by its namespace's name, which is public (`#!case AccessGlobalNameOfPrivateBase`).

### Access declarations

C++98's access declaration, `B::v;` among the members to give a base's member the access of the
part it is written in, isn't C++14; the compiler refuses it ("This type is not supported by the
compiler yet").  A
`using` declaration does the same: `using B::v;` in the public part of `class D : private B` makes
`v` public in `D`, and one of a protected member makes it public too.  It may name only what is
accessible where it is written, so not a base's private member ([namespace.udecl] p17, p18;
[Declarations](declarations.md#in-a-class)).

## Friends

<!-- tests AccessFriendFunction AccessFriendDefinedInClassNotFoundRefused AccessFriendClass
AccessFriendNotTransitiveRefused AccessFriendNotInheritedRefused AccessFriendMemberFunction
AccessFriendTemplates Friend AccessAllowed AccessFriendOneInstance
AccessFriendOtherInstanceRefused -->

A class's friends are the functions and classes its friend declarations name; they may use its
private and protected members' names as its members do, without becoming members ([class.friend]
p1): a function declared `friend int Peek(const C&)` reads `c.v` (`#!case AccessFriendFunction`,
`#!case Friend`).  The three accesses and both kinds of friend show together in one case: `A`'s
private `a` read by its own member, its protected `b` by a member of a class derived from it, and
both by a friend function and a friend class's member (`#!case AccessAllowed`).

A friend class's members, its member declarations and its bases, and the classes nested in it, may
name the class's private and protected members ([class.friend] p2, `#!case AccessFriendClass`).
`friend class F;` and `friend struct G;` are written with a key, and declare the class if it isn't
declared yet; `friend C;` names a class already declared ([class.friend] p3).  C++14 doesn't let a
class be defined in a friend declaration ([class.friend] p2); the compiler takes
`friend class B { };`.

A member function of another class may be a friend, named with its class,
`friend int M::Get(const C&);` ([class.friend] p5, `#!case AccessFriendMemberFunction`).  So may a
function template, every instance of it a friend, and a class template, every instance of it a
friend ([temp.friend] p1, `#!case AccessFriendTemplates`); a friend naming one instance,
`friend int Only<int>(int);`, makes that instance a friend (`#!case AccessFriendOneInstance`) and
not `Only<char>` (`#!case AccessFriendOtherInstanceRefused`).

C++14 refuses a storage class in a friend declaration, `friend static int f();` ([class.friend] p8),
and a friend function in a local class that no declaration in the function comes before
([class.friend] p11).  The compiler takes both.

Friendship isn't passed on ([class.friend] p10): a friend of a friend is no friend
(`#!case AccessFriendNotTransitiveRefused`), and a class derived from a friend is none
(`#!case AccessFriendNotInheritedRefused`).  A friend of a class derived from `B` has that class's
rights to `B`'s protected members ([protected members](#protected-members)).

### Friends defined in the class

<!-- tests AccessFriendBodyInClassScope AccessFriendsDefinedInClassTemplate DeclFriend*
FriendDefined* -->

A friend function may be defined in its friend declaration.  C++14 asks that the class isn't local
and that the function's name isn't qualified ([class.friend] p6); the compiler also takes one with a
qualified name, `friend int M::Get() { ... }`, and one in a local class.  It is a function of the
class's namespace, not a member, and is `inline` ([class.friend] p7).  Its body is in the class's
scope, so it names the class's types and static members without `C::` ([class.friend] p7,
`#!case AccessFriendBodyInClassScope`).

A function first declared in a friend declaration isn't found by ordinary lookup, only by
argument-dependent lookup through the class ([namespace.memdef] p3, [basic.lookup.argdep] p4):
`Twice(c)` with a `C` argument finds the friend defined in `C` (`#!case AccessFriendFunction`), and
`Get()` with no argument of the class is refused
(`#!case AccessFriendDefinedInClassNotFoundRefused`).  The class may be the argument's own, its
base, the one it is nested in, or that of what it points to or is an instance for, and so in the
class itself ([basic.lookup.argdep] p2, `#!case DeclFriendFound`).  No other call finds the friend
([`CCPPOverloads::TakesFunction`]), whatever objects of the class there are
(`#!case DeclFriendNotFoundRefused`), nor one in the class with no argument of it
(`#!case DeclFriendInClassRefused`), nor an operator (`#!case DeclFriendOperatorNotFoundRefused`),
and its name is no function's address (`#!case DeclFriendAddressRefused`).  A declaration of it in
the namespace makes it found as any function after that (`#!case DeclFriendDeclaredAfter`), and not
before (`#!case DeclFriendDefinedAfterCallRefused`).  Friends defined in a class template,
`friend int G(const R& r)` and `friend bool operator==`, are found the same way for each instance
(`#!case AccessFriendsDefinedInClassTemplate`).

A friend is defined once, as any function ([basic.def.odr] p1): one that two classes define
(`#!case FriendDefinedInTwoClassesRefused`), or a class and the namespace before it
(`#!case FriendDefinedAgainInClassRefused`), or an instance of a class template and the namespace
(`#!case FriendDefinedByInstanceAgainRefused`), is refused.  Each class may define one of its own
parameters, and each namespace one of the name (`#!case FriendDefinedInClassesOfTheirOwn`).

### Which function a friend is

<!-- tests AccessFriendByNameOnlyRefused AccessFriendOverloads AccessFriendMemberOverloads
AccessFriendNamespaceFunctionRefused AccessFriendOfNamespaceOnlyRefused
AccessFriendPointerToConstRefused AccessFriendOperatorOtherRefused
AccessFriendMemberOfOtherClassRefused AccessFriendMemberOfNestedClassRefused
AccessFriendMemberNotFunctionRefused AccessFriendFunctionNotMemberRefused
AccessFriendMemberOverloadRefused AccessFriendMemberConstRefused
AccessFriendMemberRefQualifierRefused AccessFriendConstructorOverloadRefused
AccessFriendConversionOtherRefused AccessFriendNamesPrivateTypes
AccessFriendTypeInOverloadRefused AccessFriendTypeInOverloadBodyRefused
AccessFriendTypeInMemberOverloadRefused AccessFriendLocalClass
AccessFriendLocalClassOfOverloadRefused AccessFriendConstructsRefused
AccessFriendDestroysRefused AccessFriendProtectedOverloadRefused
AccessFriendQualifiedUndeclaredRefused AccessFriendQualifiedOtherTypeRefused -->

A friend declaration names one function, not every overload of its name ([class.friend] p1): with
`friend int Peek(const C&);`, `Peek(const C&, int)` may not read `C`'s private members
(`#!case AccessFriendByNameOnlyRefused`).  Each overload that is to be a friend is declared one
(`#!case AccessFriendOverloads`).  [`CCPPFriends`] compares the two declarations:

- The parameters' types are compared as [dcl.fct] p5 has them, so `const C` is `C`, `int[3]` is
  `int*` and a `typedef` is its type (`#!case AccessFriendOverloads`); but `C*` isn't `const C*`
  (`#!case AccessFriendPointerToConstRefused`), and `operator==(const C&, const C&)` isn't
  `operator==(const C&, int)` (`#!case AccessFriendOperatorOtherRefused`).
- The namespace is the class's (`#!case AccessFriendNamespaceFunctionRefused`), or the one the
  friend's name is qualified by (`#!case AccessFriendOfNamespaceOnlyRefused`).
- A member function is known by its class as well ([class.friend] p5):
  `friend int M::Get(const C&);` makes no friend of `O::Get`
  (`#!case AccessFriendMemberOfOtherClassRefused`), of `M::In::Get`
  (`#!case AccessFriendMemberOfNestedClassRefused`) or of a function `Get`
  (`#!case AccessFriendMemberNotFunctionRefused`), nor does a friend function make one of a member
  of its name (`#!case AccessFriendFunctionNotMemberRefused`).
- A member function's overloads are told apart by their parameters
  (`#!case AccessFriendMemberOverloadRefused`), by `const` (`#!case AccessFriendMemberConstRefused`)
  and by `&` and `&&` (`#!case AccessFriendMemberRefQualifierRefused`); its constructors by their
  parameters (`#!case AccessFriendConstructorOverloadRefused`), and its conversions by their types
  (`#!case AccessFriendConversionOtherRefused`).  Each may be made a friend
  (`#!case AccessFriendMemberOverloads`).

An overload that isn't the friend is refused the class's private constructors
(`#!case AccessFriendConstructsRefused`) and destructor (`#!case AccessFriendDestroysRefused`) as
well, and a base's protected members through the class
(`#!case AccessFriendProtectedOverloadRefused`).

A friend's own declaration may name the class's private types, `A::I h(A::I p)` for
`friend I h(I);`, where it is declared again and where it is defined
(`#!case AccessFriendNamesPrivateTypes`).  An overload's may not
(`#!case AccessFriendTypeInOverloadRefused`), a member function's among them
(`#!case AccessFriendTypeInMemberOverloadRefused`), nor may its body
(`#!case AccessFriendTypeInOverloadBodyRefused`).

A class defined in a friend function has the function's access ([class.local] p1), and so have a
class nested in that one and a lambda (`#!case AccessFriendLocalClass`).  A class in an overload
that isn't the friend has none (`#!case AccessFriendLocalClassOfOverloadRefused`).

A friend whose name is qualified by a namespace declares no function: it names one declared before
it ([dcl.meaning] p1).  `friend int ::Nope(const C&);` is refused where there is no `Nope`
(`#!case AccessFriendQualifiedUndeclaredRefused`), and `friend int N::Peek(const C&, int);` where
`N` has a `Peek` of another type only (`#!case AccessFriendQualifiedOtherTypeRefused`).

Which template, and which instance of one, a friend names is on
[Templates](templates.md#which-template-a-friend-is).

### Which class a friend is

<!-- tests AccessFriendTypes AccessFriendNameNotDeclaredRefused AccessFriendNameOfVariableRefused
AccessFriendNameDependentRefused -->

A friend class is known by the class its name means.  `friend C;` and `friend class C;` work;
`friend Ct;` with `Ct` a `typedef` of a class, and `friend T;` in a class template, are taken but
make no friend, so their uses are refused.  C++14 makes the class a friend in both ([class.friend]
p3).  A class template's instances are one class here ([above](#public-protected-and-private)), so
`friend struct Box<int>;` makes every `Box` a friend.

What a friend without a class's key names must be a type, `friend int;` too, which makes none
(`#!case AccessFriendTypes`).  `friend X;` is refused where there is no `X`
(`#!case AccessFriendNameNotDeclaredRefused`) or it is a variable
(`#!case AccessFriendNameOfVariableRefused`).  In a class template, `friend T::X;` is refused, as it
needs `typename` or `struct` ([temp.res] p3, `#!case AccessFriendNameDependentRefused`).

## Protected members

<!-- tests AccessProtectedThroughDerived AccessProtectedRulesKept AccessProtectedQualifiedAndFriend
AccessProtectedThroughBaseRefused AccessProtectedThroughSiblingRefused AccessProtectedMemberPointer
AccessProtectedMemberPointerBaseRefused AccessProtectedExampleKept
AccessProtectedNamedByFriendOfDerived AccessProtectedFriendThroughBaseRefused
AccessProtectedFriendThroughSiblingRefused AccessProtectedFriendOfFurtherDerivedThroughMiddleRefused
AccessProtectedExampleMemberPointer MemberPointerOfBaseField
AccessProtectedFunctionThroughBaseRefused AccessProtectedOperatorThroughBaseRefused
AccessProtectedAssignmentThroughBaseRefused AccessProtectedRangeThroughBaseRefused
AccessProtectedConversionThroughBaseRefused AccessPrivateConversionReturnedRefused
AccessProtectedThroughOwnObject AccessProtectedOperatorByUsing -->

A class derived from `B` may name `B`'s protected members, but a non-static field or member function
only through an object of its own class or one derived from it ([class.protected] p1).  The use is
in a member or friend of some class `D` derived from `B`; then:

- An access through an object, `o.v`, `p->v`, or `v` alone through `this`, must be on an object of
  `D` or a class derived from `D`: `o.v` with `o` a `D&` is taken
  (`#!case AccessProtectedThroughDerived`), and so with `o` an `E&`, `E` derived from `D`
  (`#!case AccessProtectedRulesKept`).  With `o` a `B&` it is refused
  (`#!case AccessProtectedThroughBaseRefused`), as is one of a sibling `D1`, also derived from `B`
  (`#!case AccessProtectedThroughSiblingRefused`): the object may be another class's.  A qualified
  name, `B::F()` or `p->B::v`, counts the object, not the qualifier: through `this` or a `D*` it is
  taken (`#!case AccessProtectedQualifiedAndFriend`).
- A function a use calls without naming it is asked in the same way, on the object it is called on.
  Through a `B&` in a member of `D` each is refused: `b.G()`
  (`#!case AccessProtectedFunctionThroughBaseRefused`), `b + 1`
  (`#!case AccessProtectedOperatorThroughBaseRefused`), `b = c`
  (`#!case AccessProtectedAssignmentThroughBaseRefused`), `for (int i : b)`
  (`#!case AccessProtectedRangeThroughBaseRefused`) and `return b;` by a conversion function
  (`#!case AccessProtectedConversionThroughBaseRefused`); a private conversion function a `return`
  uses is refused too (`#!case AccessPrivateConversionReturnedRefused`).  Through a `D&` they are
  taken (`#!case AccessProtectedThroughOwnObject`).  `using B::operator[];` gives an operator the
  access it is written with (`#!case AccessProtectedOperatorByUsing`).
- A pointer to member must be formed with `D` or a class derived from it before `::`: `&D::v` is
  taken (`#!case AccessProtectedMemberPointer`), and `&B::v` refused
  (`#!case AccessProtectedMemberPointerBaseRefused`).

N4140's own example shows both: in `D2`'s member `i = 3`, `B::i = 4`, `j = 5` and `B::j = 6`, and in
its friend `p2->i` and `p2->B::i`, are taken (`#!case AccessProtectedExampleKept`); the example's
lines through a `B*` or a `D1*` are refused as above.

The extra check is only for non-static fields and member functions.  A protected static member, type
or enumerator is named as any protected member, `B::s` in a member of `D`
(`#!case AccessProtectedThroughDerived`), also through an object of a sibling.  A protected
constructor is called by `D`'s constructor to make its base (`#!case AccessProtectedRulesKept`).

A friend of `D` has `D`'s rights: `p->v` with `p` a `D*` is taken
(`#!case AccessProtectedQualifiedAndFriend`), and through a `B*`
(`#!case AccessProtectedFriendThroughBaseRefused`) or a sibling's pointer
(`#!case AccessProtectedFriendThroughSiblingRefused`) refused; a friend of `E`, derived from `D`,
reaches the field through an `E` and not through a `D`
(`#!case AccessProtectedFriendOfFurtherDerivedThroughMiddleRefused`).  The friend names `B`'s
protected static members, member functions, types and enumerators as `D::s` and as `B::s`
(`#!case AccessProtectedNamedByFriendOfDerived`): [`CCPPAccess::IsInDerivedFrom`] asks each class
derived from `B` whether the use is in a member or a friend of it.  A `using` declaration in `D`
naming the protected member gives it `D`'s access for that part, so `using B::Get;` in a `struct`
makes `d.Get()` callable anywhere (`#!case AccessProtectedRulesKept`).

```cpp
struct Shape
{
protected:
	int miSides = 0;
	static int msiMade;
};
int Shape::msiMade = 0;

struct Square : Shape
{
	int Sides(Square& o) { return o.miSides; }	// through its own class
	int Made() { return Shape::msiMade; }		// a static member
	int Square::* Pointer() { return &Square::miSides; }
};
```

`&D::v` of a field that a base `B` declares is a pointer to a member of `B`, an `int B::*`,
whichever class names it ([expr.unary.op] p3, [`CCPPClass::FindFieldOwner`]): it is `B`'s through a
second base, an anonymous union and a virtual base, and converts to an `int D::*`
(`#!case MemberPointerOfBaseField`).  So N4140's `int B::* p = &D2::i;` is taken, with the rest of
what its `D2` and `D2`'s friend may write (`#!case AccessProtectedExampleMemberPointer`).

### Protected constructors and destructors

<!-- tests AccessProtectedConstructor* AccessProtectedDestructor* -->

A protected constructor or destructor of `B` is for the `B` part of a `D`, not for a `B` of its own:
the object it is used on must be a `D`, as with any member function ([class.protected] p1).
`D`'s constructors make the base with it, whether a member initialiser names the base or nothing
does, and `D`'s destructor destroys it (`#!case AccessProtectedConstructorBase`).

In a member of `D` these are refused, as the object is a `B`:

- a variable, `B b;` (`#!case AccessProtectedConstructorObjectRefused`), from a list in braces too
  (`#!case AccessProtectedConstructorListRefused`), and `new B`
  (`#!case AccessProtectedConstructorNewRefused`);
- a temporary, though it only initialises the base, `D() : B(B(1))`
  (`#!case AccessProtectedConstructorTemporaryRefused`);
- a copy, `B b(*this);` (`#!case AccessProtectedConstructorCopyRefused`), by a copy constructor
  declared `= default` too (`#!case AccessProtectedConstructorDefaultedCopyRefused`);
- a member of type `B` (`#!case AccessProtectedConstructorMemberRefused`), which deletes the default
  constructor the compiler would write (`#!case AccessProtectedConstructorImplicitMemberRefused`,
  [`CCPPBinder::MakesPart`]);
- `delete p` (`#!case AccessProtectedDestructorDeleteRefused`) and `p->~B()`
  (`#!case AccessProtectedDestructorCallRefused`) with `p` a `B*`.

A friend of `D` has the same rule (`#!case AccessProtectedConstructorFriendRefused`), and so has a
template's instance (`#!case AccessProtectedConstructorInstanceRefused`).
[`CCPPAccess::IsThroughDerived`] says whether the object is one the use may reach.

## Virtual functions

<!-- tests AccessVirtualByStaticType AccessPrivateOverriderRefused -->

A virtual function's access is that of the function the call names, in the class of the object
expression as written, not that of the override called ([class.access.virt] p1, p2).  With a public
`B::F` and `D`'s override private, `p->F()` through a `B*` to a `D` is taken and calls `D::F`
(`#!case AccessVirtualByStaticType`); `d.F()` on the `D` names `D::F`, and is refused
(`#!case AccessPrivateOverriderRefused`).  Access doesn't affect which function overrides
([Derived Classes](derived.md#overriding)).

## Several paths

<!-- tests AccessMostAccessiblePath -->

A name reached through more than one path of bases has the access of the path that gives the most
([class.paths] p1).  With `V` a virtual base of `A` publicly and of `B` privately, and `C` derived
from both, `c.v` outside `C` is taken through `A` (`#!case AccessMostAccessiblePath`); `V::f()` in a
member of such a `C` is taken too.  Where every path is private, `c.v` is refused.  A pointer to `C`
converts to a `V*` along the public path.

## Nested classes

<!-- tests AccessEnclosingToNestedPrivateRefused AccessPrivateNestedClassRefused -->

A nested class is a member of the class it is in, with that class's access as any member has
([class.access.nest] p1): its members name the enclosing class's private members and types: in a
class nested in `E`, `p->x` of an `E*` and the type `E::B`, both private in `E`
([Classes](classes.md)).  The enclosing class has no such right over the nested class: its member
reading a private `v` of a nested class's object is refused
(`#!case AccessEnclosingToNestedPrivateRefused`).  A nested class declared in the private part is a
private member, whose name is refused outside ([class.access] p4,
`#!case AccessPrivateNestedClassRefused`).

## Where access is checked

<!-- tests AccessPrivateStaticDefinition AccessStaticMember* AccessDefaultArgument AccessDefaultTemplateArgumentRefused
AccessTemplateCheckedWhenInstantiated AccessTemplateInstanceRefused
AccessPrivateTypeInMemberDefinitions AccessPrivateTypeDeclaratorForms
AccessPrivateTypeClassTemplateMembers AccessPrivateTypeFriendClassMembers
AccessProtectedTypeInDerivedMember AccessPrivateTypeNestedDefinedOutside
AccessPrivateTypeOtherMemberRefused AccessPrivateTypeSecondDeclaratorRefused
AccessPrivateTypeBlockDeclarationRefused -->

A member defined outside its class is checked as if written in it ([class.access] p6): a static
member's initialiser, `int C::s = Seed();` with `Seed` private, is taken
(`#!case AccessPrivateStaticDefinition`), as is a member function's body.  So is what makes and
destroys the member, which nothing written there names: `X X::s;` is made by a private constructor of
`X` (`#!case AccessStaticMemberPrivateConstructor`), and `X Y::s;` in a class that is no friend of `X` is
refused (`#!case AccessStaticMemberOfOtherClassRefused`).  [`CCPPAccess::PlaceOf`] puts such a use at
the variable being defined.  A base's protected constructor makes no object of the base there
(`#!case AccessStaticMemberProtectedBaseObjectRefused`).

The whole of its declaration is checked so, what comes before its name too.  With `I` a private
type of `A`, each of these is taken:

- the return type of `A::I A::f()`, a parameter of `int A::g(I p)`, the type of `A::I A::x = 2;`,
  and both types of a friend, `A::I h(A::I p)` (`#!case AccessPrivateTypeInMemberDefinitions`);
- a constructor's parameter, a trailing return type, an array's bound, and a member of a class that
  a `typedef` names (`#!case AccessPrivateTypeDeclaratorForms`);
- the same in the members of a class template (`#!case AccessPrivateTypeClassTemplateMembers`), and
  of a class that is a friend of `A` (`#!case AccessPrivateTypeFriendClassMembers`);
- a base's protected type, in a member of the derived class
  (`#!case AccessProtectedTypeInDerivedMember`);
- `I` in a class nested in `A` and defined outside it, `class A::B { ... };`, and in that class's
  members (`#!case AccessPrivateTypeNestedDefinedOutside`).

What is declared decides it ([`CCPPAccess::IsInMemberOf`]), so `int B::f(A::I p)` is refused
(`#!case AccessPrivateTypeOtherMemberRefused`).  A type before several declarators must be one that
each may name: `A::I A::x = 2, y = 3;` is refused for `y`
(`#!case AccessPrivateTypeSecondDeclaratorRefused`).  A friend declared again in another function's
body, `int h(A::I);`, is refused, as it is that function that names the type
(`#!case AccessPrivateTypeBlockDeclarationRefused`).

A default argument is checked where it is written, not where a call uses it ([class.access] p8): a
public `F(int x = Def())` with `Def` private is called outside the class
(`#!case AccessDefaultArgument`).  A default template argument is checked where it is written too
([class.access] p9): N4140's `D<C<B> >` whose default argument names a protected `typedef` is
refused (`#!case AccessDefaultTemplateArgumentRefused`).

In a function template's declaration, or a partial specialisation's pattern, a private member named
through a template parameter is no error: the template can't take the arguments, and another
function may be called ([Template Argument Deduction](templates-deduction.md#access)).  Otherwise a
template is checked when an instance is made: a private member named through a template parameter is
refused only in the instance that names it (`#!case AccessTemplateInstanceRefused`), and `Read(p)`
of a class whose `v` is public is taken beside it (`#!case AccessTemplateCheckedWhenInstantiated`);
nothing is checked in a template that no instance is made of.  A member function template of the
class, a member function of a class template, and a default argument of one, are checked as the
class's members.

The compiler departs from these in the base list, which is checked less than C++14 asks: a class may
derive from another's private or protected nested class, `struct D : A::B`, without being its friend
or derived from `A`.

A default argument of a function that isn't a member, naming a private member, is refused only when
a call uses it; C++14 refuses the declaration.  A private member named in a constant that is worked
out while the program is compiled is taken, where `return X::a;` is refused.  The constant may be an
array's size `int v[X::a];`, a `static_assert` or a template's argument `W<X::a>`, though the IDE's
checker refuses the template argument.  It is so in a class template's instance too, but not for a
static constant's own initialiser, `static const int v = T::k;`.

## Left to the implementation

N4140 leaves nothing in clause 11 to the implementation: every rule broken must be diagnosed.
Where the compiler gives no diagnostic, it is listed below.  The order in which members of different
access are laid out is left open by [class.mem] p13, and given on [Classes](classes.md).

## Where the compiler differs

The compiler accepts these, which C++14 refuses:

- A class template's instances are one class for access: `Box<int>` names `Box<char>`'s private
  members, and a friend `Box<int>` makes every instance a friend.
- A type, static data member or enumerator that a class has from a private or protected base,
  named alone in a class derived from that class ([Base classes](#base-classes)).
- A private or protected nested class as a base of a class with no right to it; a private member
  in a constant worked out at compile time or in a default argument of a function that isn't
  called; and an access specifier changing a member's access when it is declared again
  ([Where access is checked](#where-access-is-checked), [Access specifiers](#access-specifiers)).
- A class defined in a friend declaration, `friend class B { };` ([class.friend] p2); a friend
  function defined with a qualified name, `friend int M::Get() { ... }`, or in a local class
  ([class.friend] p6); a storage class in a friend declaration, `friend static int F(C&);`
  ([class.friend] p8); and a friend function in a local class with no declaration before it
  ([class.friend] p11).

It refuses these, which C++14 takes:

- The uses a friend `typedef` of a class or a friend template parameter would allow
  ([class.friend] p3).
- A static member that is an array of its own class, `class X { static X s[2]; };`
  ([class.static.data] p2; tried), and a `static const X s;` whose definition is `constexpr` (tried).

## Not supported

- C++98's access declarations, `B::v;` in a class, are refused; they aren't C++14 either.  Write
  `using B::v;`.
