# Derived Classes

C++14's clause 10: base classes; a class with several bases; the same base reached more than once;
virtual bases; how a member's name is looked up in a class with bases; virtual functions and the
overriders they have; and abstract classes.  Each rule is given in this page's own words with its
N4140 section; then what N4140 leaves to the implementation and the compiler's answer; where the
compiler differs from C++14; and what it doesn't support.

How a derived object is laid out, where each base and vtable pointer is, is on
[Data Layout](data.md#class-layout); the vtables, thunks and virtual base offsets that make virtual
calls and virtual bases work are on [Objects at Run Time](objects.md).  Access to a base and its
members (`public`, `protected`, `private` bases) is on [Member Access Control](access.md);
constructors and destructors of bases, and the order they run in, on
[Special Member Functions](special.md); `final` on a class on [Classes](classes.md).

Every case on this page returns the same value on both processors.  Only the offsets of bases and
members differ, as `int` is 2 bytes on the W65C816 and 4 on the 65C64.

## Base classes

<!-- tests DerivedSingle DerivedIndirectBase DerivedBaseIncompleteRefused DerivedBaseNotClassRefused
TempDependentTypedefBaseNotClassRefused DerivedPackExpansionBases TestCPPDerivedBaseAttribute
TempBaseOfItselfRefused -->

A class definition may list its bases after a `:`, separated by commas ([class.derived] p1).
Each base is written as a class's name, perhaps qualified or a template's instance, and may have
`virtual` and an access specifier before it, in either order, and an attribute.  A base followed
by `...` is a pack expansion: `template<class... B> struct D : B... { };` derives from each class
of the pack, and `virtual B...` has each as a virtual base ([class.derived] p4,
`#!case DerivedPackExpansionBases`).  An attribute before a base, `[[maybe_unused]] A`, is taken and
changes nothing ([class.derived] p1, `#!case TestCPPDerivedBaseAttribute`); g++ refuses it.

What a base names is a class that is complete where the base is written ([class.derived] p2): a
class only declared is refused (`#!case DerivedBaseIncompleteRefused`), and so is a typedef of `int`
(`#!case DerivedBaseNotClassRefused`), also when the typedef depends on a template's argument and is
`int` only in the instance (`#!case TempDependentTypedefBaseNotClassRefused`).  A typedef of a class
is a class, and names the base; so does an
[alias template's instance](templates.md#alias-templates).  A class isn't complete where its own
bases are written, so none is its own base, `struct D : X<D> { };` where
`template<class T> struct X : T { };` among them (`#!case TempBaseOfItselfRefused`).

C++14 passes over what isn't a type when it looks up a base's name ([class.derived] p2).  The
compiler doesn't, so `struct B { }; int B = 1; struct D : B { };` is refused.

A class written in the list is a direct base.  A class is a base of another if it is a direct base
of it or a base of one of its direct bases; one that isn't direct is an indirect base
([class.derived] p2).  An object of the derived class holds a subobject of each base
([class.derived] p3).

The members of a base are members of the derived class too, unless the derived class declares the
name again: they are inherited, and are named as the derived class's own are, on an object, a
pointer or `this` (`#!case DerivedSingle`, `#!case DerivedIndirectBase`).  A base's member that the
derived class hides is still named with the base's name, `d.B::v` ([lookup](#member-name-lookup)).

A pointer to a derived class converts to a pointer to any base that is there once and may be
reached, and a derived object binds to a reference to such a base ([conv.ptr] p3, [dcl.init.ref]
p5).  The pointer points to the base's subobject; `static_cast` takes it back to the derived class
([Casts](casts-and-memory.md#static_cast), `#!case DerivedSingle`).  An indirect base's members, and
a pointer to it, are reached the same way (`#!case DerivedIndirectBase`).

The order of the bases in the object is left to the implementation ([class.derived] p5).  The
compiler places the bases that aren't virtual in the order they are written, then the virtual
bases ([Data Layout](data.md#class-layout)): in `struct C : B, A { int c; };`, with an `int` in
each, `A` is at 4 on the 65C64 and at 2 on the W65C816.

## Multiple base classes

<!-- tests DerivedMultipleBases DerivedDirectBaseTwiceRefused DerivedRepeatedBase
DerivedAmbiguousBaseConversionRefused -->

A class may have any number of bases ([class.mi] p1).  Each is its own part of the object, at its
own address: converting a pointer to the class into a pointer to its second base moves it to that
base's part, so the two base pointers differ, `static_cast` back finds the whole object, and a null
pointer stays null (`#!case DerivedMultipleBases`).  The bases' order matters only to the layout and
to the order they are made and destroyed in ([class.mi] p2).

A class may be a direct base only once: `struct D : B, B { };` is refused ([class.mi] p3,
`#!case DerivedDirectBaseTwiceRefused`).  It may be an indirect base more than once, and both a
direct and an indirect base.

Each time a base that isn't virtual is reached, by a different path, the object holds another
subobject of it ([class.mi] p4): with `B` and `C` each derived from `A`, and `D` from `B` and `C`,
a `D` holds two `A`s.  A qualified name says which is meant, `d.B::a` and `d.C::a`, and a
conversion through a class between picks one, `static_cast<B*>(&d)` then to `A*`
(`#!case DerivedRepeatedBase`).

A conversion straight to `A*` is refused, as it doesn't say which ([class.member.lookup] p12,
[conv.ptr] p3, `#!case DerivedAmbiguousBaseConversionRefused`).  So is naming a non-static member
of `A` on a `D` without saying whose ([Member name lookup](#one-class-reached-twice)).

## Virtual base classes

<!-- tests DerivedVirtualBaseShared DerivedVirtualAndNonVirtual VirtualDiamond VirtualBaseMixed
VirtualBaseEmptyAndDeep VirtualBaseCasts VirtualBaseStaticCastRefused VirtualBaseMemberPointers -->

A base written with `virtual` is a virtual base ([class.mi] p4).  However many times a class is a
virtual base in an object's classes, the object holds one subobject of it, which every class that
has it as a virtual base shares: with `B` and `C` each `: virtual A` and `D : B, C`, `d.B::a` and
`d.C::a` are one `int`, and a pointer to `D`, `B` or `C` converted to `A*` is one address
(`#!case DerivedVirtualBaseShared`, `#!case VirtualDiamond`).  A virtual base may itself have
virtual bases, and a class may have one both directly and through another virtual base
(`#!case VirtualBaseEmptyAndDeep`).

A class may have a class as a virtual base and as a base that isn't virtual too ([class.mi] p4, p7):
every virtual occurrence is the one shared subobject, and each other occurrence another of its own.
`struct D : B, C, E` with `B` and `C` `: virtual A` and `E : A` holds two `A`s, `B`'s and `C`'s
shared one and `E`'s (`#!case DerivedVirtualAndNonVirtual`, `#!case VirtualBaseMixed`).

Where a virtual base is in an object depends on the object's whole class, so code with a pointer
to a base finds the virtual base through the vtable: [Data Layout](data.md#virtual-bases) and
[Objects at Run Time](objects.md#virtual-bases) say how.  For a program the difference shows in
three places:

- A pointer or reference to a class converts to its virtual base, wherever that is in the object.
  `dynamic_cast` goes back from a virtual base to the derived class, or across to another base, when
  the base is polymorphic (`#!case VirtualBaseCasts`).
- `static_cast` from a virtual base, or from a base of one, to a class derived from it is
  refused ([expr.static.cast] p11, `#!case VirtualBaseStaticCastRefused`,
  [Casts](casts-and-memory.md#static_cast)).
- A pointer to a member of a virtual base, or of a class with one, finds the member in any object
  (`#!case VirtualBaseMemberPointers`, [Data Layout](data.md#pointers-to-members)).

### Making, copying and destroying virtual bases

<!-- tests VirtualBaseConstructedOnce VirtualBaseDelegating VirtualBaseArraysAndMembers
VirtualBaseDestroyedOnce VirtualBaseDeleteThrough VirtualBaseCopyConstructors
VirtualBaseBaseCopyConstructor VirtualBaseCopyFromSubobject VirtualBaseAssignment
VirtualBaseAssignmentAndCopy ClassVirtualBaseCopyDefaultedOutside
TestCPPDerivedVirtualBaseAssignedOnce -->

These are clause 12's rules ([Special Member Functions](special.md)), as they apply to a virtual
base:

- A virtual base is made once, by the constructor of the complete object's class, before the other
  bases ([class.base.init] p11).  A base class's constructor that names the virtual base in its
  initialisers has that initialiser ignored when it makes a base of another class ([class.base.init]
  p7): with `B() : A(2)`, `C() : A(3)` and `D() : A(7)`, a `D`'s `A` is made once, with 7, and with
  `A`'s default constructor if `D` doesn't name it (`#!case VirtualBaseConstructedOnce`).  So too
  when the complete object's constructor delegates, for each object of an array, and for a member
  (`#!case VirtualBaseDelegating`, `#!case VirtualBaseArraysAndMembers`).
- It is destroyed once, by the complete object's destructor, after the other bases ([class.dtor] p8,
  `#!case VirtualBaseDestroyedOnce`).  `delete` through a pointer to any base with a virtual
  destructor destroys the whole object and frees it from its start
  (`#!case VirtualBaseDeleteThrough`).
- A copy constructor that is made or defaulted copies the virtual base once, for the complete
  object; one a base class writes, that names the virtual base, has that ignored as a base of
  another class (`#!case VirtualBaseCopyConstructors`, `#!case VirtualBaseBaseCopyConstructor`).
  Copying from a reference to a base that is in a larger object finds the virtual base where that
  object has it (`#!case VirtualBaseCopyFromSubobject`).  If a later base's copy throws, the bases
  already copied are destroyed, each base with virtual bases by its base version, given its entries
  in the copied class's VTT ([Objects at Run Time](objects.md#virtual-bases)), also where the
  implicit copy is made outside the class's constructors ([except.ctor] p2; finding 18 of
  [differential testing](../design/differential.md#findings)).
- A copy assignment that is made or defaulted assigns the virtual base: C++14 leaves it open whether
  that is done more than once ([class.copy] p28).  The compiler assigns it once: in
  `struct C : B, A { };`, `B` and `A` each `: virtual V`, `C`'s assignment calls `V`'s `operator=`
  once, where g++ calls it twice (`#!case TestCPPDerivedVirtualBaseAssignedOnce`).  An assignment
  through a reference to a base assigns that base's virtual base where the object has it
  (`#!case VirtualBaseAssignment`, `#!case VirtualBaseAssignmentAndCopy`).
- A copy constructor or assignment defaulted after its class, `A::A(const A&) = default;`, works
  for a complete object and for a base subobject, and leaves a base subobject's virtual bases and
  vtables to the complete object ([dcl.fct.def.default] p5,
  `#!case ClassVirtualBaseCopyDefaultedOutside`).

## Member name lookup

<!-- tests ClassMemberNameThroughBases DerivedLookupHides DerivedOverrideHidesOverloads
DerivedLookupBeforeAccessRefused -->

Looking up a member's name in a class finds the declarations it means; looking up a name in a
class with bases may find one, or find that the name is ambiguous, which is an error
([class.member.lookup] p1).  A name in a member function starts in the class of `this`; a
qualified name, `X::m` or `p->X::m`, in the class `X`.  Lookup is done before access is checked,
so a private member of one base still makes a public one of another ambiguous
([Member Access Control](access.md), `#!case DerivedLookupBeforeAccessRefused`).

The lookup in class `C` goes so ([class.member.lookup] p3 to p7):

1. If `C` declares the name, lookup finds `C`'s declarations of it and goes no further.  Those that
   the use can't take don't count: a base's name, or one before `::`, looks for types only.
2. If not, the name is looked up in each direct base of `C` in turn, and what each finds is merged:
   a base's finding is dropped if every subobject it was found in is a base of a subobject found
   already, and replaces what was found if the other way round.  Otherwise, if the two found
   different declarations, the name is ambiguous; if the same ones, the subobjects are added
   together.
3. The name means the declarations found, or is an error if they are ambiguous.

A using-declaration found counts as the members it names, and a type's declaration as the type.

### Hiding

<!-- tests DerivedStaticHides* DerivedFunctionHides* DerivedTypeHidesFieldRefused DerivedUsingChoosesBase*
DerivedUsingMemberTemplate* -->

A declaration in the derived class hides every declaration of the name in its bases
([class.member.lookup] p4): a field hides the base's field of the name, and a member function the
base's functions of the name whatever their parameters, so `d.F(1)` calls `D::F(char)` though
`B::F(int)` fits better (`#!case DerivedLookupHides`).

What the two are doesn't matter ([`CCPPClass::HidesBases`]).  A static member hides a field of the
name, for `d.k`, `p->k`, `this->k` and `&D::k` (`#!case DerivedStaticHidesField`,
`#!case DerivedStaticHidesFieldAddress`), whatever its type
(`#!case DerivedStaticHidesFieldOfAnotherType`), and in a class template
(`#!case DerivedStaticHidesFieldInTemplate`).  So does a member function, a member function template
or an enumerator (`#!case DerivedFunctionHidesField`).  The field behind a function or a type isn't
found, and `d.k + 1` is refused (`#!case DerivedFunctionHidesFieldRefused`,
`#!case DerivedTypeHidesFieldRefused`); nor is a static member
(`#!case DerivedFunctionHidesStaticRefused`).

A using-declaration declares the name in the class too, and the member is the one of the base it
names ([`CCPPClass::FindUsingBase`]): a second base's, one a nearer base hides, or a virtual base's
(`#!case DerivedUsingChoosesBase`), and in a class template (`#!case DerivedUsingChoosesBaseInTemplate`).
Its functions and member templates are looked for in that base alone ([`CCPPClass::GetNamingBases`]):
with `struct C : A, D { using D::f; };`, `D`'s template `f` is called and not `A`'s function
(`#!case DerivedUsingMemberTemplate`), in a class template too
(`#!case DerivedUsingMemberTemplateInTemplate`), and `&C::f` is its address
(`#!case DerivedUsingMemberTemplateAddress`).

An override hides the base's other overloads
of its name too: through the derived class `d.F('c')` calls the override `F(int)`, through a
reference to the base `B::F(char)` (`#!case DerivedOverrideHidesOverloads`).  A name the derived
class doesn't declare is found in its base (`#!case DerivedLookupHides`), and a type, enumerator or
static member found in one base, or hidden by a class nearer, means that one
(`#!case ClassMemberNameThroughBases`).

### Ambiguity

<!-- tests ClassMemberNameAmbiguousRefused ClassMemberFieldAmbiguousRefused
ClassMemberArrowAmbiguousRefused ClassMemberFunctionAmbiguousRefused
ClassMemberUnqualifiedAmbiguousRefused DerivedLookupAmbiguousTypeRefused
DerivedLookupAmbiguousStaticRefused DerivedLookupAmbiguousEnumeratorRefused
ClassMemberTypeTwoInstancesRefused ClassMemberFieldTwoInstancesRefused
ClassMemberStaticTwoInstancesRefused ClassMemberNameNotAmbiguous DerivedLookupOneMeaning -->

A name that two bases each declare, neither hiding the other, is ambiguous wherever it is used
without saying whose ([class.member.lookup] p6), and the program is refused:

| Used as | Refused |
|---|---|
| A type, `C::T` | `#!case ClassMemberNameAmbiguousRefused` |
| A field, `c.v`, `p->v`, `sizeof(c.v)` | `#!case ClassMemberFieldAmbiguousRefused` `#!case ClassMemberArrowAmbiguousRefused` |
| A name alone in a member function: a field, a function, a static member | `#!case ClassMemberUnqualifiedAmbiguousRefused` |
| A type, a static member or an enumerator alone | `#!case DerivedLookupAmbiguousTypeRefused` `#!case DerivedLookupAmbiguousStaticRefused` `#!case DerivedLookupAmbiguousEnumeratorRefused` |
| Two instances of one template as bases, `X<int>` and `X<char>` | `#!case ClassMemberTypeTwoInstancesRefused` `#!case ClassMemberFieldTwoInstancesRefused` `#!case ClassMemberStaticTwoInstancesRefused` |

Two bases' functions of one name are not overloads of each other: lookup finds the name ambiguous
before overload resolution, so `c.F(1)` is refused though only one of them takes an `int`
([class.member.lookup] p8, `#!case ClassMemberFunctionAmbiguousRefused`).

What two bases share is no ambiguity where the use says which is meant, or the class makes it its
own ([class.member.lookup] p7, p8):

- A qualified name names one base's: `A::f()`, `c.X<int>::v`, `C::X<char>::Type`, `C::A::E`
  (`#!case ClassMemberNameNotAmbiguous`, `#!case DerivedLookupOneMeaning`).
- What the class declares itself hides both bases' (`#!case DerivedLookupOneMeaning`).
- A using-declaration in the class, `using P::m; using Q::M;`, makes the named base's members the
  class's own ([namespace.udecl], `#!case ClassMemberNameNotAmbiguous`).

### One class reached twice

<!-- tests DerivedLookupStaticTwoPaths DerivedLookupNonStaticTwoPathsRefused
DerivedLookupStaticTwoPathsCalled -->

A name found in one class that is a base of the object more than once, by paths that aren't
virtual, is one declaration found in two subobjects.

- A static member, a type or an enumerator means one thing however many subobjects there are, so
  it is no ambiguity ([class.member.lookup] p9, `#!case DerivedLookupStaticTwoPaths`,
  `#!case ClassMemberNameThroughBases`).
- A field or a member function that isn't static is in each subobject, so naming it on the object
  is refused unless a qualified name or a cast picks the subobject (`#!case DerivedRepeatedBase`).
- In an overload set of static and other functions, a call that chooses a static one is taken
  (`#!case DerivedLookupStaticTwoPathsCalled`).  One that chooses a function that isn't static is
  refused, as `this` would have to be converted to a base that is there twice ([class.member.lookup]
  p13, `#!case DerivedLookupNonStaticTwoPathsRefused`).

A virtual base's members are in one subobject, however many paths reach it: a field of a shared
virtual base is named on the object without saying whose (`#!case DerivedLookupOneMeaning`,
`#!case DerivedVirtualBaseShared`).

### Virtual bases and dominance

<!-- tests DerivedLookupDominance -->

With virtual bases a declaration can be reached by a path through the class that hides it, and by
another that doesn't pass that class.  It is still hidden: with `B : virtual A` declaring `F` and
`v` again, and `D : B, C` with `C : virtual A`, `d.F()` and `d.v` are `B`'s, and `d.A::F()` names
`A`'s ([class.member.lookup] p10, `#!case DerivedLookupDominance`).  A class's declaration that
hides one of a virtual base wins too where both are found through other bases
(`#!case ClassMemberNameNotAmbiguous`).  The same names with bases that aren't virtual are
ambiguous, as the other path's `A` is another subobject.

The compiler works this out by class rather than by subobject: it takes the classes that declare
the name nearest on each path, each class once, and drops a class that another of them has as a
virtual base.  More than one class left is an ambiguity; one left, with a field or a member
function that isn't static, must be a base of the object once.  This gives C++14's answer except
in two shapes, where it differs ([below](#where-the-compiler-differs)):

- A name that a class hides from a base of its virtual base, or from bases its virtual base has
  two of, is refused as ambiguous.  N4140's own example, with `C : A, B` (each with an `x`),
  `D : virtual C`, `E : virtual C { char x; }` and `F : D, E`, finds `E::x` for `f.x`; the
  compiler refuses it.
- A class that hides a name of its virtual base hides it also from a subobject of that base that
  isn't the virtual one, which C++14 finds ambiguous.

```{.cpp .no-check}
struct X { int x; };
struct Y : virtual X { int x; };
struct P : X { };
struct D : Y, P { };
int F(D& d) { return d.x; }		// Y::x here; C++14 refuses it, as P's X is another X
```

## Virtual functions

<!-- tests DerivedVirtualFunction DerivedVirtualThroughLevels DerivedNonVirtualNotOverridden
DerivedVirtualTwoBases MultipleInheritanceVirtual VirtualThroughReferenceName -->

A member function declared `virtual` is a virtual function, and a class that declares or inherits
one is polymorphic ([class.virtual] p1).  A call of a virtual function through a pointer or a
reference calls the function the object's own class has for it, its final overrider, not the
function of the pointer's class (the static type) ([class.virtual] p9): `B* p = &d; p->F()` calls
`D::F` (`#!case DerivedVirtualFunction`).  So does a call in a member function of the base, `F()` in
`B::G`, which is `this->F()`.  A call of a function that isn't virtual calls the static type's,
though a derived class declares one like it (`#!case DerivedNonVirtualNotOverridden`).

A call with a qualified name, `p->B::F()` or `A::F()` in an override, calls that class's function
and not the final overrider ([class.virtual] p15, `#!case DerivedVirtualFunction`).

Only what the object is, as made, decides: a reference or a reference member calls the referred
object's final overrider, and so does an operator function that calls a virtual function, while a
parameter or member that is an object of the base, made by copying a derived object, is a base
object and calls the base's (`#!case VirtualThroughReferenceName`).  Through a pointer to any base
of several, each base's virtual functions call the class's overriders
(`#!case MultipleInheritanceVirtual`, `#!case DerivedVirtualTwoBases`).

A virtual function is a non-static member function ([class.virtual] p10), though the compiler takes
`static virtual` all the same ([Classes](classes.md#static-member-functions)).  How the call is
made, through the object's vtable pointer, and the thunks that give an overrider in another
subobject the `this` it expects, are on [Objects at Run Time](objects.md#virtual-calls).

### Overriding

<!-- tests DerivedOverridesHiddenVirtual DerivedOverrideTopLevelConst DerivedPrivateOverrider
DerivedDeleted* DerivedOverridesDeletedRefused DerivedImplicitDestructorOverridesRefused -->

A member function of a derived class with the same name, parameter types, `const` and `volatile`,
and `&` or `&&` as a virtual function of a base overrides it, and is virtual whether or not it says
`virtual` ([class.virtual] p2).  It overrides however far up the base is, and an override is
overridden in turn: through a pointer to `A`, a `C` that declares no `F` calls its base `B`'s, and
an `E` its own (`#!case DerivedVirtualThroughLevels`).  One function may override virtual functions
of two bases at once (`#!case DerivedVirtualTwoBases`).  Top level `const` on a parameter doesn't
count, as it isn't part of the parameter's type: `F(const int a)` overrides `F(int a)`
(`#!case DerivedOverrideTopLevelConst`).  A destructor overrides a virtual destructor of a base
([class.virtual] p6, [Special Member Functions](special.md)).

A function with the same name and other parameters doesn't override, and hides the virtual function
from the derived class's lookup; a class derived from that one may still override the hidden
function ([class.virtual] p3): with `B::F(char)` hiding `A::F(int)`, `D::F(int)` two classes down is
called through an `A*` (`#!case DerivedOverridesHiddenVirtual`).  Access plays no part: a private
function overrides a private virtual one, and is called through the base's public function that
calls it (`#!case DerivedPrivateOverrider`).

A deleted function that overrides one that isn't is refused, and so is the other way round
([class.virtual] p16, [`CCPPClasses::CheckOverrides`], `#!case DerivedDeletedOverridesRefused`,
`#!case DerivedOverridesDeletedRefused`), in a class template's instance too
(`#!case DerivedDeletedOverridesInstanceRefused`).  A destructor is asked as well: over a virtual one,
`~D() = delete;` is refused (`#!case DerivedDeletedDestructorOverridesRefused`), and so is a class whose
own the compiler deletes, as it can't destroy a member
(`#!case DerivedImplicitDestructorOverridesRefused`).  A deleted function may override a deleted one
(`#!case DerivedDeletedOverridesDeleted`).

The compiler differs here: it compares only the name and the parameters, so a function that
differs from the virtual one only in its `const`, `volatile`, `&` or `&&` overrides it
([`CCPPFunction::Overrides`]).  With `virtual int F() const` in the base, the derived class's
`int F()` is called through a pointer to the base, where C++14 calls the base's, and `int F()
override` is taken.

### Final overrider

<!-- tests DerivedFinalOverriderInDiamond DerivedFinalOverriderAmbiguousRefused
VirtualFunctionsThroughVirtualBase DerivedOverriderRulesKept
DerivedUsingVirtualFinalOverrider DerivedUsingVirtualQualified DerivedUsingVirtualInherited
DerivedUsingVirtualOneBase DerivedUsingVirtualOverload DerivedUsingVirtualBaseThis
DerivedUsingVirtualNotOverridden DerivedUsingVirtualTemplate -->

Each virtual function of each base subobject has a final overrider in the complete object: the
override in the class nearest the complete object's class that has one ([class.virtual] p2).  A
virtual function counts as overriding itself.  In a diamond with a virtual base `A`, an override in
`B` is the final overrider of `A::F` for the whole `D`, also through a pointer to `C`, which
declares none (`#!case DerivedFinalOverriderInDiamond`,
`#!case VirtualFunctionsThroughVirtualBase`).  Two subobjects of one base that isn't virtual each
have their own final overriders: `A::f` for `B`'s `A` and `C::f` for `C`'s.

Two overriders of one virtual function, neither overriding the other, as `B::F` and `C::F` of a
virtual base `A`'s `F`, give the virtual base no final overrider, and the class is refused
([class.virtual] p2, `#!case DerivedFinalOverriderAmbiguousRefused`), also when nothing makes an
object of it.  A function of the class that overrides both settles it
(`#!case DerivedOverriderRulesKept`).

A using-declaration that names a base's virtual function doesn't change which function a call runs:
the final overrider, on the object itself as through a pointer or a reference
(`#!case DerivedUsingVirtualFinalOverrider`).  With `B : A` overriding `A::f` and
`C : B { using A::f; }`, `c.f()` calls `B::f` (`#!case DerivedUsingVirtualOneBase`), on the object's
`B` part (`#!case DerivedUsingVirtualBaseThis`), and so does a call in a class derived from `C`
(`#!case DerivedUsingVirtualInherited`) or where `C` is a template's instance
(`#!case DerivedUsingVirtualTemplate`).  An overload the using-declaration brings in that nothing
overrides is called as it is (`#!case DerivedUsingVirtualOverload`,
`#!case DerivedUsingVirtualNotOverridden`), and `c.A::f()` calls `A`'s
(`#!case DerivedUsingVirtualQualified`).  The call reads the function from the object's vtable
([`CCPP65IRFrontEnd::CallsThroughVtable`]).

### Covariant return types

<!-- tests DerivedCovariantReturn DerivedCovariantAdjusted DerivedCovariantAdjustedPaths
DerivedReturnNotCovariantRefused DerivedCovariantUnrelatedRefused
DerivedCovariantReferenceForPointerRefused DerivedCovariantMoreConstRefused
DerivedCovariantIncompleteRefused -->

An override returns the same type as the function it overrides, or a covariant type ([class.virtual]
p7): both pointers to classes, or both lvalue references, or both rvalue references, where the class
the override returns is the class the overridden function returns or is derived from it, with no
more `const` or `volatile`.  `D* Self()` and `D& Ref()` override `B* Self()` and `B& Ref()`, and a
call through the derived class has the derived class's result (`#!case DerivedCovariantReturn`), as
`D* Self() const` overrides `const A* Self() const` (`#!case DerivedOverriderRulesKept`).

Another type is refused:

- `long` for `int` (`#!case DerivedReturnNotCovariantRefused`);
- a pointer to a class not derived from the one the overridden function returns
  (`#!case DerivedCovariantUnrelatedRefused`);
- a reference for a pointer (`#!case DerivedCovariantReferenceForPointerRefused`);
- more `const`, `const B*` for `A*` (`#!case DerivedCovariantMoreConstRefused`).

The class the override returns must be complete where the override is declared, or be the override's
own class ([class.virtual] p8): a pointer to a class only declared is refused
(`#!case DerivedCovariantIncompleteRefused`).  The compiler takes a class defined after the
override, before the end of the unit, though, which C++14 refuses.  It checks the return type when
it lays the overriding class out ([`CCPPClasses::LayoutClass`]), not where the override is declared,
and [`CCPPClasses::IsDerived`] finds the bases of a class that isn't complete yet from its
definition.

Called through the overridden function, the override's result is converted to the overridden's type
([class.virtual] p8): when that base is at an offset in the class the override returns, the pointer
moves to it (`#!case DerivedCovariantAdjusted`).  A null pointer stays null, a reference moves as a
pointer does, a call through the derived class gets the derived pointer unmoved, and an override of
the override in a class derived again converts the same way
(`#!case DerivedCovariantAdjustedPaths`).  The thunks that do it are on
[Objects at Run Time](objects.md#covariant-thunks).

The compiler takes two covariant results C++14 refuses: a class whose base is there twice, or
isn't accessible.  The pointer is converted to the first of the two bases.

### override and final

<!-- tests TestCPPCallsFinalDirect ClassOverrideAndFinal ClassOverrideUnusedRefused ClassOverridesFinalUnusedRefused
ClassOverridesFinalIndirectRefused OverrideFinal DerivedNestedFinalBaseRefused
DerivedNestedOverrideNothingRefused DerivedLocalOverrideNothingRefused
DerivedNestedAndLocalVirtSpecifiers -->

`override` and `final` after a member function's declarator are its virt-specifiers; elsewhere
they are ordinary names.

A function declared `override` must override a virtual function of a base ([class.virtual] p5):
`void g() override` with no `g` in a base is refused (`#!case ClassOverrideUnusedRefused`), as is
`override` on a function whose base's function of the name isn't virtual.

A virtual function declared `final` can't be overridden ([class.virtual] p4).  An override of it
is refused, where it is declared final (`#!case ClassOverridesFinalUnusedRefused`) or by a class
between (`#!case ClassOverridesFinalIndirectRefused`).  A final function is still called through
its base, and an override can be `final` itself, in a class that is `final` too
(`#!case ClassOverrideAndFinal`, `#!case OverrideFinal`).  `final` on a function that isn't
virtual is refused ([Classes](classes.md)).

Where `final` settles which function a virtual call runs, the call doesn't read the vtable
(`#!case TestCPPCallsFinalDirect`):

- A call of a function declared `final` calls it.
- A call through a class declared `final` calls the class's final overrider, as the object can't be
  a base of a bigger one.  The object is moved to the overrider's class, through a second base or a
  virtual one.

Such a call may be inlined as any direct call.  A call through a base that isn't `final` reads the
vtable, and so does one of an overrider with a covariant result, as the vtable's entry moves the
result.

The compiler checks these, and a base declared `final`, where the class is defined, though nothing
uses the class: in a class nested in another (`#!case DerivedNestedOverrideNothingRefused`,
`#!case DerivedNestedFinalBaseRefused`), and in a local class
(`#!case DerivedLocalOverrideNothingRefused`); where they are right, nested and local classes
compile and call as any (`#!case DerivedNestedAndLocalVirtSpecifiers`).  A class in a header is
checked by the first unit that needs it whole
([Diagnostics](diagnostics.md#where-a-program-is-refused)).

A function that overrides and says neither `override` nor `final` is warned of, except a destructor
([Diagnostics](diagnostics.md#missing-override)).  An override that may throw what the overridden
function's exception specification doesn't allow is refused ([except.spec] p5,
[Exception Handling](exceptions.md)).

### Default arguments

A virtual call takes its default arguments from the function the static type declares, not from
the override it calls, and an override doesn't inherit the base's ([dcl.fct.default] p10):
`p->F()` through a `B*` passes `B::F`'s default to `D::F`
(`#!case DerivedDefaultArgumentStaticType`, on [Declarators](declarators.md)).

### Calls while an object is made or destroyed

<!-- tests VirtualBaseInConstructor VirtualBaseNestedConstruction VirtualBaseDestructorCalls -->

In a constructor or destructor, and in what it calls, the object is of the constructor's or
destructor's class: a virtual call, `typeid` and `dynamic_cast` see that class and not the complete
object's ([class.cdtor] p4 to p6,
[Special Member Functions](special.md#construction-and-destruction)).  With virtual bases:

- In `B`'s constructor, making a `D` with `B : virtual A`, `f()` is `B::f`
  (`#!case VirtualBaseInConstructor`).
- Making a `D` derived from `B` derived from `X`, `X`'s constructor calls `X::id` and `B`'s `B::id`
  (`#!case VirtualBaseNestedConstruction`).
- `~C` calls `A::f`, though `D` and `B` override it (`#!case VirtualBaseDestructorCalls`).

## Abstract classes

<!-- tests AbstractObject AbstractObjectInherited AbstractImplemented DerivedAbstractObjectRefused
DerivedAbstractStillRefused DerivedAbstractParameterRefused DerivedAbstractResultRefused
DerivedAbstractArrayRefused DerivedAbstractUntilOverridden DerivedPureOverridesVirtual
DerivedPureWithDefinition DerivedDiamondOverrideNotAbstract TestCPPDerivedPureCallStops -->

A virtual function declared with `= 0` in its class is pure virtual ([class.abstract] p2).  A class
is abstract when a pure virtual function it declares or inherits is the final overrider of some
virtual function of it ([class.abstract] p4).  So an abstract class stays abstract in a derived
class until every pure function has an override that isn't pure:

- `B` that overrides one of `A`'s two pure functions is abstract, and `C` that overrides the
  other is not (`#!case DerivedAbstractUntilOverridden`, `#!case DerivedAbstractStillRefused`,
  `#!case AbstractObjectInherited`).
- An override in one path of a diamond is the final overrider for the whole object, so it makes
  the class no longer abstract: `D : B, C` with `B` overriding the virtual base's pure `F` and `C`
  not is made and called (`#!case DerivedDiamondOverrideNotAbstract`).

A pure function may override one that isn't pure, making an abstract class of a class derived from
one that isn't ([class.abstract] p5, `#!case DerivedPureOverridesVirtual`).

No object of an abstract class is made except as a base of another class's ([class.abstract] p2,
p3).  These are refused:

| Refused | Case |
|---|---|
| A variable of it | `#!case DerivedAbstractObjectRefused` `#!case AbstractObject` |
| An array of it | `#!case DerivedAbstractArrayRefused` |
| A function's parameter of it, in a definition or a call | `#!case DerivedAbstractParameterRefused` |
| A function's result of it, in a definition or a call | `#!case DerivedAbstractResultRefused` |
| `new` of it ([Casts](casts-and-memory.md#new)) | `#!case NewAbstractRefused` |
| A handler or a `throw` of it ([Exception Handling](exceptions.md)) | `#!case CatchAbstractRefused` |

Pointers and references to an abstract class are made and used, and call the final overriders
(`#!case AbstractImplemented`, `#!case DerivedAbstractUntilOverridden`,
`#!case DerivedOverriderRulesKept`).

A pure virtual function may also be defined, outside its class ([class.abstract] p2): a definition
in the class, `virtual int f() = 0 { ... }`, is refused.  The definition is called only by a
qualified name, `A::F()`, as an override calling its base's, or `b.A::F()`
(`#!case DerivedPureWithDefinition`).  Defined or not, the vtable's entry is `R_Pure`
([Objects at Run Time](objects.md#function-entries)).  A virtual call that reaches a pure virtual
function, which can happen only in the abstract class's constructor or destructor, is undefined
([class.abstract] p6); the program stops in `R_Pure`, on both processors
(`#!case TestCPPDerivedPureCallStops`) (in a program built with exceptions it calls
[`std::terminate`] first).

The compiler refuses an abstract parameter or result where a function is defined or called; a
declaration alone, `A Make();` or `int Use(A);` with nothing defining or calling it, is taken,
which C++14 refuses (C++20 allows it).  It takes two more uses that C++14 refuses: a field of an
abstract class's type, `struct H { A a; };`, also when an `H` is made, and an explicit conversion
to the abstract class, `(A)b`.

## Left to the implementation

What C++14 leaves to the implementation in this clause, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [class.derived] p5 | The order of the base subobjects in the object | The bases that aren't virtual in the order written, then the class's vtable pointer and fields, then the virtual bases ([Data Layout](data.md#class-layout)) |
| [class.virtual] p11 | A virtual function neither defined nor pure: no diagnostic required | Compiled; a vtable naming it fails to link, as any function defined nowhere ([Diagnostics](diagnostics.md#functions-defined-nowhere)) |
| [class.abstract] p6 | A virtual call of a pure virtual function while the object is made or destroyed | The program stops in `R_Pure`, after calling [`std::terminate`] when built with exceptions |
| [class.copy] p28 | Whether an assignment made by the compiler assigns a virtual base more than once | Once |

## Where the compiler differs

The compiler accepts these, which C++14 refuses:

- A function that differs from a base's virtual function only in `const`, `volatile`, `&` or `&&`
  overrides it ([Overriding](#overriding)).
- A covariant result whose class has the overridden's class as a base twice, or not accessibly,
  or whose class is defined only after the override is declared
  ([Covariant return types](#covariant-return-types)).
- A `static` member function declared `virtual` ([class.virtual] p10,
  [Virtual functions](#virtual-functions)).
- A name that a class hides from its virtual base, used where the same base is also reached as
  another subobject that isn't virtual ([dominance](#virtual-bases-and-dominance)).
- A field of an abstract class, an explicit conversion to one, and a function declared with an
  abstract parameter or result that nothing defines or calls
  ([Abstract classes](#abstract-classes)).

It refuses these, which C++14 takes:

- A name hidden from a base of a virtual base, or from bases a virtual base has two of, by a class
  that has the virtual base ([dominance](#virtual-bases-and-dominance)).
- A base named where a variable or function of the same name hides the class:
  `struct B { }; int B = 1; struct D : B { };` ([Base classes](#base-classes)).

## Not supported

- A base named by `decltype`, `struct E : decltype(x) { };`, is refused: the parser expects a
  name.
