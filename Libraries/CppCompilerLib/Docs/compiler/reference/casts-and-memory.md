# Casts, typeid, new and delete

The third part of clause 5 of C++14 as the compiler takes it: `dynamic_cast`, `typeid`,
`static_cast`, `reinterpret_cast`, `const_cast`, the cast notation `(T)x`, and the `new` and
`delete` expressions.  Each rule is said in the page's own words with its N4140 section, and
beside it the cases that show it.  What the compiler builds at run time for these (the type infos
`typeid` reads, the search `dynamic_cast` makes, the count `new[]` keeps) is on
[Objects at Run Time](objects.md); the allocation and deallocation functions themselves, and the
storage they give, are on [Basic Concepts](basic.md#dynamic-allocation-and-deallocation-functions)
and the [Language Support Library](library.md); the functional notation `T(x)` is on
[Expressions](expressions.md).

The two processors differ here only in sizes: `int` is 16 bits on the W65C816 and 32 on the 65C64,
[`size_t`] is 16 bits on the W65C816 and 32 on the 65C64, and a pointer is 4 bytes on both
([Data Layout](data.md#pointers-and-references)).  So a pointer fits an `int` on the 65C64 and not
on the W65C816, and a `new` of an array can ask for less memory on the W65C816.  Each answer that
depends on them gives both.  What C++14 leaves to the implementation is gathered at the end in
[Left to the implementation](#left-to-the-implementation), and where the compiler differs from C++14
in [Where the compiler differs](#where-the-compiler-differs).

## How they are written

<!-- tests TestCppParserCastsAndTypeQueries -->

The named casts are a keyword, a type in angle brackets and one expression in parentheses:
`static_cast<B*>(pa)`, `dynamic_cast<B*>(pa)`, `reinterpret_cast<char*>(l)`, `const_cast<B*>(pb)`
([expr.post] p1).  `typeid` takes a type or an expression in parentheses, and its result's members
are called as any object's: `typeid(*pa).name()`.  The parser reads each of them, and prints them
back as written (`#!case TestCppParserCastsAndTypeQueries`).  `new` and `delete` are unary
expressions ([expr.unary] p1), with `::` in front to use only the global functions.

## dynamic_cast

<!-- tests DynamicCastForms DynamicCastAccessAndAmbiguity DynamicCastAccess DynamicCastPointers
DynamicCastReference DynamicCastNotPolymorphicRefused DynamicCastAwayConstRefused
DynamicCastIncompleteRefused DynamicCastToNonClassRefused DynamicCastUpAmbiguousRefused
DynamicCastVirtualBaseOnlyRefused -->

`dynamic_cast<T>(v)` converts a pointer or a reference to a class into a pointer or reference to
another class of the same object, checking at run time that the object has one.

What it takes:

- `T` is a pointer to a complete class, `void*` (with any `const` and `volatile`), or a reference
  to a complete class ([expr.dynamic.cast] p1, p2).  `dynamic_cast<int*>(&a)` is refused
  (`#!case DynamicCastToNonClassRefused`), and so is a cast to a class only declared
  (`#!case DynamicCastIncompleteRefused`).
- For a pointer `T`, `v` is a pointer to a complete class; for an lvalue reference, an lvalue of
  one; for an rvalue reference, any expression of one ([expr.dynamic.cast] p2).  An operand that
  isn't a pointer, `dynamic_cast<A*>(5)`, is refused.
- It takes no `const` or `volatile` away ([expr.dynamic.cast] p1): a `const A*` cast to a `D*` is
  refused (`#!case DynamicCastAwayConstRefused`), while `dynamic_cast<const C*>(pca)` and
  `dynamic_cast<const void*>(pca)` work.

What it gives:

- A cast to the same class, or to a base of it, is the conversion to that base, done with no look
  at the object ([expr.dynamic.cast] p3, p5).  The base must be in the class once and reached
  through public bases: `dynamic_cast<A*>(&d)` with two `A` in `D` is refused
  (`#!case DynamicCastUpAmbiguousRefused`).  The class needn't be polymorphic for it:
  `dynamic_cast<N*>(&m)` of a plain `struct M : N` works (`#!case DynamicCastForms`).
- Any other cast needs `v`'s class to be polymorphic, a class with a virtual function
  ([expr.dynamic.cast] p6): a cast down from a plain class is refused
  (`#!case DynamicCastNotPolymorphicRefused`), and so is `dynamic_cast<void*>` of one.  A virtual
  base alone doesn't make a class polymorphic (`#!case DynamicCastVirtualBaseOnlyRefused`).
- A null pointer gives the null pointer of `T` ([expr.dynamic.cast] p4).
- `dynamic_cast<void*>(p)` gives the start of the whole object `p` is in ([expr.dynamic.cast] p7):
  through a second base it is the derived object's address, not `p`'s
  (`#!case DynamicCastForms`, `#!case DynamicCastPointers`).
- Otherwise the whole object is searched ([expr.dynamic.cast] p8).  A cast down gives the `T` that
  `v`'s subobject is a public base of, when there is one such `T`; a cast across to a sibling base
  gives the whole object's one public subobject of `T`.  Anything else fails: `T` not in the object,
  reached only through a private base, or for a cast across in it more than once, or `v` itself a
  private base of the whole object.

    `#!case DynamicCastAccessAndAmbiguity` shows these.  A cast across to a private `B` gives null,
    and a cast from that private `B` gives null even to the whole object's class.  A cast across
    from `Left`'s `A` to `Right` works, and so does a cast down from a virtual base, which
    `static_cast` can't make (`#!case DynamicCastAccess` too).
- A failed cast to a pointer gives a null pointer; a failed cast to a reference throws
  [`std::bad_cast`] ([expr.dynamic.cast] p9).  Built without exceptions, a failed reference cast
  stops the program at `R_BadCast` (`#!case BadCast`).  A cast to a reference works as the
  pointer cast of its address would, and a cast to `A&&` gives an xvalue
  (`#!case DynamicCastReference`, `#!case DynamicCastForms`).

How the search is made, and why it works across units, is on
[Objects at Run Time](objects.md#dynamic_cast).  While an object is being made or destroyed, the
cast sees it as the class whose constructor or destructor is running.

## typeid

<!-- tests Typeid TypeidForms TypeidRules TypeidOfOtherTypes NullPointerTypeid
TypeidIncompleteRefused TypeidWithoutHeaderRefused ExprTypeidPolymorphicPrvalueUnevaluated
TypeidVirtualBaseOnly -->

`typeid(type)` and `typeid(expression)` give an lvalue of type `const std::type_info` that
describes a type ([expr.typeid] p1).  The [`std::type_info`] object lasts the whole program: it
is read-only data, never made or destroyed.

- [`std::type_info`] must be declared before `typeid` is used: `typeid` with no `<typeinfo>` is
  refused ([expr.typeid] p6, `#!case TypeidWithoutHeaderRefused`).  Libc65's `<typeinfo>` declares
  it; a program that declares the class [`std::type_info`] itself, as the cases do, works too.
- Of a glvalue of a polymorphic class, `typeid` gives the type of the whole object, read from its
  vtable at run time ([expr.typeid] p2): `typeid(r)` of a `B&` bound to a `D` is `D`, and so is
  `typeid(*pb)` through a second base (`#!case Typeid`, `#!case TypeidForms`).  The expression is
  evaluated: a function returning `P&` is called (`#!case TypeidRules`).
- `typeid(*p)` with `p` a null pointer to a polymorphic class throws [`std::bad_typeid`]
  ([expr.typeid] p2); built without exceptions, it stops the program at `R_BadCast`
  (`#!case BadTypeid`).
- Of any other expression, `typeid` gives the expression's static type, and the expression isn't
  evaluated ([expr.typeid] p3): `typeid(rn)` of an `N&` bound to an `M` is `N` when `N` has no
  virtual function, a virtual base or not (`#!case TypeidVirtualBaseOnly`), a function returning
  `N&` isn't called (`#!case TypeidRules`), and nor is one returning a polymorphic class by value, a
  prvalue (`#!case ExprTypeidPolymorphicPrvalueUnevaluated`).
- Of a type, `typeid` gives that type; a reference type gives the type referred to
  ([expr.typeid] p4), and `const` and `volatile` at the top are dropped ([expr.typeid] p5):
  `typeid(int&)`, `typeid(const int)` and `typeid(int)` are equal, and so are `typeid(crp)` and
  `typeid(Q)` (`#!case TypeidRules`).  A class named so, or as an expression's type, must be
  complete (`#!case TypeidIncompleteRefused`); a pointer to a class only declared needn't be.
- Every type has its own: a `const char*` is not a `char*`, `int[3]` is not `int[4]` or `int*`,
  an enumeration is not its underlying type, `int S::*` is not `const int S::*`, and
  `typeid(nullptr)` is `std::nullptr_t`'s, not `void*`'s (`#!case TypeidOfOtherTypes`,
  `#!case NullPointerTypeid`).  A typedef is the type it names.

`==` and `!=` compare two type infos' addresses, as each type has one in the whole program.  What
`name()` gives, and how `before` orders, is on
[Objects at Run Time](objects.md#type-information).

## static_cast

<!-- tests StaticCastForms StaticCastClasses StaticCastToDerived StaticCastFunctionOverload
StaticCastNullPointer StaticCastNullPointerToNumberRefused StaticCastAwayConstRefused
StaticCastVoidAwayConstRefused StaticCastUnrelatedPointersRefused StaticCastIntToPointerRefused
StaticCastPointerToIntRefused StaticCastUnrelatedClassesRefused StaticCastPrivateBaseRefused
StaticCastFromPrivateBaseRefused StaticCastAmbiguousBaseRefused DerivedVirtualBaseDowncastRefused
ExprStaticCastToIncompleteClassPointerRefused StaticCastNonConstReferenceToValueRefused
StaticCastVoidToObjectPointer StaticCastVoidToFunctionPointerRefused TestCPPEnumOutOfRange
StaticCastValueToReference -->

`static_cast<T>(e)` makes the conversions that could be made without it, and their ways back.  Its
result is an lvalue for an lvalue reference `T`, an xvalue for an rvalue reference to an object,
and a prvalue otherwise ([expr.static.cast] p1).  It never takes `const` or `volatile` away
([expr.static.cast] p1): `static_cast<int*>` of a `const int*` or of a `const void*` is refused
(`#!case StaticCastAwayConstRefused`, `#!case StaticCastVoidAwayConstRefused`).

### Conversions and their ways back

- Whatever `T t(e);` could initialise, `static_cast<T>(e)` makes ([expr.static.cast] p4): `int`
  from `double` (3.9 gives 3), `char` from `int`, a class from an `int` by an `explicit`
  constructor, an `int` and a `bool` by `explicit` conversion functions, `bool` from `0.5`
  (`#!case StaticCastForms`).  The address of an overloaded function is the overload whose type
  `T` is: `static_cast<int (*)(long)>(f)` (`#!case StaticCastFunctionOverload`).
- Anything converts to `void`, its value thrown away; the expression is still evaluated
  ([expr.static.cast] p6).
- A scoped enumeration converts to an integer, and an integer or enumeration to an enumeration
  ([expr.static.cast] p9, p10): `static_cast<C>(200)`, `static_cast<int>(C::B)`,
  `static_cast<E>(C::A)` (`#!case StaticCastForms`).  A value outside the range of the enumeration's
  values is kept if the underlying type holds it, `static_cast<E>(3)` being 3; one that it doesn't
  hold is converted to it, as an integer would be
  ([Left to the implementation](#left-to-the-implementation), `#!case TestCPPEnumOutOfRange`).
- `void*` converts to a pointer to an object type with at least its `const` and `volatile`
  ([expr.static.cast] p13): `static_cast<int*>(v)`, `static_cast<const int*>(cv)`
  (`#!case StaticCastVoidToObjectPointer`).  It doesn't convert to a pointer to a function:
  `static_cast<int (*)()>(v)` is refused (`#!case StaticCastVoidToFunctionPointerRefused`), and
  [reinterpret_cast](#reinterpret_cast) makes one.
- `nullptr` converts to any pointer, pointer to member, `std::nullptr_t` or `bool`
  (`#!case StaticCastNullPointer`); to an integer it doesn't, `static_cast<int>(nullptr)` being
  refused (`#!case StaticCastNullPointerToNumberRefused`).

What no implicit conversion makes, `static_cast` doesn't either: an integer to a pointer, a pointer
to an integer, or a pointer to an unrelated type (`#!case StaticCastIntToPointerRefused`,
`#!case StaticCastPointerToIntRefused`, `#!case StaticCastUnrelatedPointersRefused`,
`#!case StaticCastUnrelatedClassesRefused`).  Those are [reinterpret_cast](#reinterpret_cast)'s.

### Classes

A pointer or reference to a base converts down to a class derived from it ([expr.static.cast] p2,
p11), moved back by the base's offset in the derived class, with no check that the object is one:
`static_cast<D*>(pb)` of `D`'s second base gives `&d`, a null pointer stays null, and a reference
cast gives the derived object (`#!case StaticCastClasses`, `#!case StaticCastToDerived`).  The base
must be in the derived class once, reached through public bases, and not virtual:

- an ambiguous base is refused (`#!case StaticCastAmbiguousBaseRefused`);
- a private base is refused, down and up (`#!case StaticCastPrivateBaseRefused`,
  `#!case StaticCastFromPrivateBaseRefused`);
- a virtual base, which has no fixed place in the class, is refused
  (`#!case DerivedVirtualBaseDowncastRefused`): [dynamic_cast](#dynamic_cast) makes that cast;
- a class only declared has no known bases, so `static_cast<D*>` to one is refused
  (`#!case ExprStaticCastToIncompleteClassPointerRefused`).

A pointer to a member of a derived class converts to one of its base, and back
([expr.static.cast] p12): `static_cast<int D::*>(pmb)`, `static_cast<int (B::*)()>(pfd)`.  An
lvalue of a derived class converts to a base's rvalue reference, and an lvalue of a base to a
derived class's rvalue reference (`static_cast<D&&>(rb)`); a class converts to its base by value,
which copies the base (`#!case StaticCastClasses`).

### References

`static_cast<T&>(x)` and `static_cast<T&&>(x)` of an lvalue of the same type, a base or a derived
class give the object itself (`static_cast<int&>(i) = 7` changes `i`), and decltype says `int&`,
`int&&` and `const int&` (`#!case StaticCastForms`).  A prvalue can't be bound to a reference to a
non-`const` type: `static_cast<int&>(5)` is refused
(`#!case StaticCastNonConstReferenceToValueRefused`).

A cast to a reference of a value of another type is the reference `T t(e);` would be
([expr.static.cast] p4): `static_cast<const int&>(f)` of a `float` 2.5 binds the reference to a
temporary `int` 2, and a class's conversion function gives what it returns.  A reference that isn't
`const` binds to no temporary.  A prvalue of the type referred to itself is bound to a temporary
too: `static_cast<const int&>(5)` and `static_cast<int&&>(6)` refer to temporaries holding 5 and 6,
where the same casts of an lvalue, or of what a function returns by reference, are the object itself
(`#!case StaticCastValueToReference`, [`CCPP65TypeChecker::InitialisesReference`]).  A class's
prvalue is taken as well: `static_cast<const S&>(Make())` and `static_cast<S&&>(Make())` work.

## reinterpret_cast

<!-- tests ReinterpretCastForms ReinterpretCastBytes ReinterpretCastAwayConstRefused
ReinterpretCastPointerToSmallIntegerRefused ReinterpretCastFloatRefused
ReinterpretCastIntToLongRefused ReinterpretCastToNullptrRefused ReinterpretCastClassRefused
ReinterpretCastMemberToObjectPointerRefused ReinterpretCastRvalueToReferenceRefused
ExprReinterpretCastReferenceToBaseKeepsAddress NullPointerCasts TestCPPPointerIntegerMapping -->

`reinterpret_cast<T>(e)` makes a value of one type from the bits of another.  Only these
conversions are made; anything else is refused ([expr.reinterpret.cast] p1):

| From | To | N4140 |
|---|---|---|
| a pointer | an integer at least as big as it (4 bytes) | [expr.reinterpret.cast] p4 |
| `std::nullptr_t` | an integer; it gives 0 | [expr.reinterpret.cast] p4 |
| an integer or enumeration | a pointer | [expr.reinterpret.cast] p5 |
| a pointer to a function | a pointer to another function type | [expr.reinterpret.cast] p6 |
| a pointer to an object | a pointer to another object type | [expr.reinterpret.cast] p7 |
| a pointer to a function | a pointer to an object, and back | [expr.reinterpret.cast] p8 |
| a pointer to a data member | a pointer to another data member; a function member to a function member | [expr.reinterpret.cast] p10 |
| an lvalue or xvalue of `T1` | a reference to `T2` | [expr.reinterpret.cast] p11 |
| an integer, enumeration, pointer or pointer to member | its own type | [expr.reinterpret.cast] p2 |

(`#!case ReinterpretCastForms`, `#!case NullPointerCasts`.)  So these are refused: a pointer to an
integer smaller than it, a `double` to an integer, an `int` to a `long`, an integer to
`std::nullptr_t`, a class to a class, a pointer to a data member to an object pointer, and a
prvalue to a reference (`#!case ReinterpretCastPointerToSmallIntegerRefused`,
`#!case ReinterpretCastFloatRefused`, `#!case ReinterpretCastIntToLongRefused`,
`#!case ReinterpretCastToNullptrRefused`, `#!case ReinterpretCastClassRefused`,
`#!case ReinterpretCastMemberToObjectPointerRefused`,
`#!case ReinterpretCastRvalueToReferenceRefused`).  Like `static_cast` it takes no `const` away
([expr.reinterpret.cast] p2, `#!case ReinterpretCastAwayConstRefused`).

A pointer is 4 bytes on both processors, so `reinterpret_cast<int>(p)` is taken on the 65C64,
whose `int` is 4 bytes, and refused on the W65C816, whose `int` is 2.  `long` and `unsigned long`
hold a pointer on both.  `std::nullptr_t` converts to an integer of any size, `char` too, where
C++14 asks it to be one that a pointer fits ([expr.reinterpret.cast] p4).

Nothing is moved: a pointer cast to another pointer has the same address, and a pointer converted
to a type and back is the pointer it was ([expr.reinterpret.cast] p6, p7, p10), pointers to members
too (`#!case ReinterpretCastForms`).  `reinterpret_cast<B&>(d)` of a class `D` whose second base is
`B` is `d`'s address, not the base's, where `static_cast<B&>(d)` and `(B&)d` give the base
([expr.reinterpret.cast] p11, `#!case ExprReinterpretCastReferenceToBaseKeepsAddress`).  A cast to
a reference is `*reinterpret_cast<T*>(&x)`: `reinterpret_cast<unsigned int&>(i) = 0x4321` writes
`i`.  Reading an object through a pointer to another type reads its bytes in memory, the low byte
first on both processors (`#!case ReinterpretCastBytes`, [Data Layout](data.md#byte-order)).

A pointer to a function converts to a pointer to an object and back, `void*` too, with its address
unchanged: C++14 leaves the conversion to the implementation ([expr.reinterpret.cast] p8), and
this compiler makes it.  A pointer to a function is the address of its entry for stack arguments
([Calling Conventions](calling.md)).

### Pointers and integers

How a pointer and an integer map to each other is the implementation's to say
([expr.reinterpret.cast] p4, p5).  The compiler's mapping is the pointer's 4 bytes as an unsigned
number.  The 65C64 keeps all 32 bits of an address; the W65C816 keeps 24, the bank in bits 16 to 23,
and an integer converted to a pointer has its top byte zeroed:

| Conversion | Gives |
|---|---|
| a pointer to a 4 byte integer | its 4 bytes as they are: on the W65C816 the top byte is zero for a pointer a conversion made, but one whose bytes were written another way (through a union) keeps its top byte |
| a pointer to `long long` or `unsigned long long` | the 4 bytes, zero extended |
| a 4 byte integer to a pointer | its bits, on the W65C816 with the top byte zeroed: `(int*)0x81234567` is `0x234567` |
| a smaller integer to a pointer | extended to 4 bytes as its type is, a signed one with its sign and an unsigned one with zeros, then as a 4 byte one: `int` -1 gives `0xFFFFFFFF` on the 65C64 and `0x00FFFFFF` on the W65C816 |
| a `long long` to a pointer | its low 4 bytes, and on the W65C816 its low 3 |
| a null pointer to an integer | 0 |
| 0 to a pointer | the null pointer |

(`#!case ReinterpretCastForms`, `#!case TestCPPPointerIntegerMapping`.)  So on the W65C816
`(int*)0x80000000` is null ([Relational operators](operators.md#relational-operators)).

## const_cast

<!-- tests ConstCastForms ConstCastChangesTypeRefused ConstCastToValueRefused
ConstCastFunctionPointerRefused ConstCastRvalueToLvalueReferenceRefused ConstCastDerivedRefused
ConstCastRvalueToRvalueReferenceRefused -->

`const_cast<T>(e)` changes only `const` and `volatile`, at any level, and nothing else
([expr.const.cast] p1):

- A pointer to an object becomes a pointer to the same type with other qualifiers, at any depth:
  `const_cast<int*>(cp)`, `const_cast<int**>(cpp)` of a `const int* const*`, `const_cast<int*>(vp)`
  of a `volatile int*` ([expr.const.cast] p3).  A null pointer stays null ([expr.const.cast] p6).
- An lvalue becomes an lvalue reference, `const_cast<int&>(cr)`; an lvalue or xvalue an rvalue
  reference, `const_cast<int&&>(i)`; a class prvalue an rvalue reference
  ([expr.const.cast] p4).  A prvalue of any other type is refused:
  `const_cast<int&>(5)` (`#!case ConstCastRvalueToLvalueReferenceRefused`), and
  `const_cast<int&&>(5)` too (`#!case ConstCastRvalueToRvalueReferenceRefused`).
- A pointer to a data member changes its member's qualifiers: `const_cast<int S::*>(cpm)`
  ([expr.const.cast] p5).
- A value of a type that isn't a pointer, a pointer to member or a reference is refused:
  `const_cast<int>(i)` (`#!case ConstCastToValueRefused`).
- So is a change of type: `const int*` to `long*`, or `const D*` to `B*` of its base
  (`#!case ConstCastChangesTypeRefused`, `#!case ConstCastDerivedRefused`).
- A pointer to a function has no `const` to change, and `const_cast` of one is refused
  (`#!case ConstCastFunctionPointerRefused`).

Writing through the result changes the object (`#!case ConstCastForms`).  Writing an object that
was defined `const` is undefined ([dcl.type.cv] p4); a `const` global may be in data that the
program can't write.

`const_cast<int*>(nullptr)` is taken and gives a null pointer; C++14 refuses it, `std::nullptr_t`
being no pointer type.

## Cast notation

<!-- tests CastNotation CastNotationPrivateBase CastNotationToArrayRefused
CastNotationNoConversionRefused CastNotationClassToIntRefused CastNotationFloatToPointerRefused
CastNotationPointerToFloatRefused CastNotationMemberPointerToPointerRefused
ExprCastToIncompleteClassPointer ExprParenthesisedDecltypeMember -->

`(T)e` is the first of these that it can be read as, even when that one is then refused
([expr.cast] p4): a `const_cast`; a `static_cast`; a `static_cast` then a `const_cast`; a
`reinterpret_cast`; a `reinterpret_cast` then a `const_cast`.  So in `#!case CastNotation`:

- numbers convert as `static_cast` converts them: `(int)3.9` is 3, `(unsigned char)-1` is 255,
  `(E)3`, `(int)C::B`;
- `*(int*)cp = 66` takes `const` away from a `const int*`, and `(int&)ci` from a `const int`;
- `(D*)cb` of a `const B*` goes down to the derived class and takes `const` away, as a
  `static_cast` then a `const_cast`;
- `(unsigned long long)&i` and `((int (*)(int))(void (*)())Function)(1)` are `reinterpret_cast`s;
- `(void)Call()` evaluates the call, `(B)derived` copies a base, and `(long)i`, `(int&)i`,
  `(int&&)i` and `(const int)i` are a `long`, an `int&`, an `int&&` and an `int`.

A cast to a base or from it works even when the base is private: `(B*)&d` and `(D*)pb` of a
private `B` move the pointer as `static_cast` would for a public one ([expr.cast] p4,
`#!case CastNotationPrivateBase`).  The base must still be there once, and not virtual: `(A*)&d`
of a `D` with two `A` and `(B*)pa` of `B`'s virtual base `A` are refused, as `static_cast` refuses
them.  When one class is only declared, the cast is a `reinterpret_cast`, which moves nothing:
`(D*)Get(&b)`, `(D&)b` and `(C*)&b` keep the address ([expr.cast] p5,
`#!case ExprCastToIncompleteClassPointer`).

What none of the casts makes is refused: a cast to an array (`#!case CastNotationToArrayRefused`),
a class from an `int` it has no constructor for (`#!case CastNotationNoConversionRefused`), an
`int` from a class with no conversion function (`#!case CastNotationClassToIntRefused`), a pointer
from a `double` or the other way (`#!case CastNotationFloatToPointerRefused`,
`#!case CastNotationPointerToFloatRefused`), and an object pointer from a pointer to a member
(`#!case CastNotationMemberPointerToPointerRefused`).

The compiler doesn't try each cast as written: it converts any number or pointer to any other.  So
a pointer converts to an integer smaller than it: `(short)p` and `(char)p` give its low bytes, and
`(int)p` does on the W65C816.  C++14 refuses each, a `reinterpret_cast` needing an integer that
holds the pointer ([expr.reinterpret.cast] p4).

`(T&)x` of a value of another type is the `static_cast` where there is one, as C++14 has it
([expr.cast] p4): `(const int&)f` of a `float` 2.5 is a temporary `int` 2.  Only where no
`static_cast` makes it is it a `reinterpret_cast`, reading `x`'s bytes as a `T`: `(float&)u` of an
`unsigned long`.

A type in parentheses followed by an expression is a cast, and a name in parentheses is a value:
`(decltype(d)::Type) +1.9` casts `+1.9` to `int`, while `(decltype(d)::k) + 1`, `(decltype(d)::k)
* x` and `-(decltype(d)::k)` use the member's value, and so does `(decltype(d)::k)` as a subscript
([expr.cast] p2, `#!case ExprParenthesisedDecltypeMember`).

## new

<!-- tests NewInitialisation NewAbstractRefused NewIncompleteRefused NewReferenceRefused
NewVoidRefused NewAutoNoInitialiserRefused NewTooManyInitialisersRefused
NewPrivateConstructorRefused TestCPP65GeneratorNewDelete TestCPPNewOrderAndDelete -->

`new T` makes an object of type `T` in memory that an allocation function gives, and is a pointer
to it ([expr.new] p1).  `T` is a complete object type, not an abstract class: `new A` of a class
with a pure virtual function, `new I` of a class only declared, `new int&` and `new void` are
refused (`#!case NewAbstractRefused`, `#!case NewIncompleteRefused`, `#!case NewReferenceRefused`,
`#!case NewVoidRefused`).  The result is a prvalue of type `T*`: `new const int(5)` is a
`const int*`, `new int*` an `int**` (`#!case NewInitialisation`).

`new auto(x)` makes an object of `x`'s type: `new auto(5L)` is a `long*`, `new auto('c')` a `char*`
([expr.new] p2).  `new auto` with no initialiser is refused
(`#!case NewAutoNoInitialiserRefused`).

### Initialisation

The object is initialised as a declaration would initialise it ([expr.new] p17,
`#!case NewInitialisation`):

| Written | The object |
|---|---|
| `new int` | not initialised: what the memory held |
| `new int()`, `new int{}` | 0 |
| `new int(5)`, `new int{6}` | the value |
| `new P()`, `new P{}` of an aggregate | its members zero |
| `new P{1, 2}` | its members from the list |
| `new C`, `new C()` of a class with a default constructor | the constructor's |
| `new C(1, 2)`, `new C{3, 4}` | the constructor that takes them |
| `new M` of a class with a member initialiser | the member initialisers; the other members not initialised |
| `new M()` of that class | the member initialisers, the rest zero |

A class without constructors of its own is zeroed by `new M()` before its members' constructors run,
however big it is (`#!case TestCPP65GeneratorNewDelete`).

A constructor of its own that leaves a member array of scalars uninitialised zeroes the array all
the same, on purpose: `new` of an object whose constructor doesn't name its 30000 byte array zeroes
30000 bytes each time.  A scalar member left so isn't touched.  C++14 leaves both with indeterminate
values ([dcl.init] p12), so a program sees no difference but the time it takes.

Two values for a scalar, `new int(1, 2)`, are refused
(`#!case NewTooManyInitialisersRefused`); a constructor must be accessible where `new` is: a private
one is refused (`#!case NewPrivateConstructorRefused`).

The allocation function is called first and the initialiser's arguments worked out after it:
`new C(Arg())` calls `operator new` before `Arg`, and `new int(Two())` before `Two`
(`#!case TestCPPNewOrderAndDelete`; C++14 leaves the order open, [expr.new] p18).

### Arrays

<!-- tests NewArrays NewArrayBound NewArrayForms NewParenthesisedArray
NewParenthesisedArrayNoBoundRefused NewCharArrayFromString NewLaterBoundNotConstantRefused
NewNegativeBoundRefused NewFloatBoundRefused TestCPP816NewDelete NewArrayOfArraysMade
NewArrayOfArraysOrder NewArrayOfArraysThreeBounds NewArrayOfTypedefArray
NewArrayOfArraysDefaultArgument NewArrayOfArraysZeroed NewArrayOfArraysClassOperators
NewArrayOfArraysSizedDelete NewArrayOfArraysNone NewArrayOfArraysMembers NewArrayOfArraysTemplate
NewArrayOfArraysAligned NewArrayOfArraysVirtual NewArrayOfArraysNoDefaultRefused
NewArrayPrivateDestructorRefused DeleteArrayOfArraysPrivateDestructorRefused NewNegativeCharCount
NewArrayOfArraysNegativeCount NewArrayOfArraysConstructorThrows -->

`new T[n]` makes an array of `n` elements and is a pointer to its first, a `T*`; `new int[n][3]` is
an `int (*)[3]` ([expr.new] p5, `#!case NewArrays`).  A type in parentheses that is an array, or a
typedef of one, makes the array the same way: `new (int[3])` is an `int*`, `new (int[3][2])` an
`int (*)[2]`, `new A` of `typedef int A[4]` an `int*` (`#!case NewParenthesisedArray`).  An array
of unknown bound, `new (int[])`, is refused (`#!case NewParenthesisedArrayNoBoundRefused`).

C++14 converts the first bound to a [`size_t`] ([expr.new] p6).  The compiler takes an integer, an
unscoped enumeration or a class with one conversion function to one, and converts it to a 4 byte
unsigned integer on both processors, wider than the W65C816's [`size_t`], so that a count too big
for one is caught (below): `new char[uc]`, `new char[l]`, `new char[E3]`, `new char[count]` (a class
with `operator int`), each evaluated once (`#!case NewArrayBound`).  A `double` bound is refused
(`#!case NewFloatBoundRefused`); so is a constant one that is negative
(`#!case NewNegativeBoundRefused`).  The bounds after the first must be constants greater than 0
(`#!case NewLaterBoundNotConstantRefused`).

When the bytes the array needs, with the count in front of it (below), are more than a [`size_t`]
holds, no allocation function is called and nothing is made ([expr.new] p7): the result is a null
pointer, or in a program built with exceptions [`std::bad_array_new_length`] is thrown
(`#!case BadArrayNewLength`).  On the W65C816, whose [`size_t`] is 16 bits, that is any array of
more than 65535 bytes: `new long[16384]` gives null, `new long[16383]` asks for 65532 bytes
(`#!case TestCPP816NewDelete`).  A count of 0 makes an array of no elements, whose pointer isn't
null (`#!case NewArrays`).

A negative count is too many for every array, of elements of one byte
(`#!case NewNegativeCharCount`) and of arrays (`#!case NewArrayOfArraysNegativeCount`) too
([expr.new] p7).  A count wider than 4 bytes is compared before it is converted, so one of
2<sup>32</sup> isn't taken for 0.

The elements are initialised in order, first to last ([expr.new] p17):

- with no initialiser, each is default initialised: a class's default constructor, a scalar not
  initialised (`#!case NewArrays`, `new C[Three()]` making `C` 1, 2 and 3);
- with `()` or `{}`, each is value initialised: `new int[n]()` and `new int[n]{}` are zeros, and
  `new int*[n]()` null pointers;
- with a list, the first elements are initialised from it and the rest value initialised:
  `new int[5]{ 1, 2 }`, `new P[2]{ { 1, 2 }, { 3, 4 } }`, `new int[3]{ 1, 2, 3 }`
  (`#!case NewArrayForms`);
- an array of characters from a string in braces takes its characters and the zero after them, and
  the rest are zero: `new char[4]{ "abc" }`, `new char[6]{ "ab" }`, `new wchar_t[3]{ L"xy" }`
  (`#!case NewCharArrayFromString`).

A list with more values than the array has elements isn't checked: `new int[2]{ 1, 2, 3 }` is
taken, and with a count `n` of 2 worked out at run time the third value is written past the
array.  C++14 refuses the first, its bound being a constant, and has the second throw
[`std::bad_array_new_length`] without allocating ([expr.new] p7).

`new int[3](1, 2, 3)`, a list in parentheses, is refused, as C++14 refuses it.  An array of arrays
with a list, `new int[2][3]{ { 1, 2, 3 }, { 4, 5, 6 } }`, isn't supported: it is refused.

An array has its count stored in front of the elements, 4 bytes on both processors (the elements'
alignment if that is more, [alignment](#alignment)), and the allocation function is asked for that
much more: `new char[10]` asks for 14 ([expr.new] p11).  `delete[]` reads the count, to destroy the
elements and to say how much is given back.  An array placed at an address, `new (address) T[n]`,
has a count only where `T` is a class that has a destructor, or whose `operator delete[]` takes a
size.  Any other takes its elements' bytes only, so it fits a buffer of `n * sizeof(T)`; it must not
be given to `delete[]`, as C++14 has it for memory that no allocation function gave.
[Objects at Run Time](objects.md#new-and-delete) has the layout.

`new T[n][m]` makes each of the `n × m` elements, in order, and `delete[]` of it destroys them the
last first ([expr.new] p17, [expr.delete] p6; `#!case NewArrayOfArraysMade`,
`#!case NewArrayOfArraysOrder`).  It is one array of the innermost elements
([`CCPP65IRFrontEnd::NewArray`]), and the count kept in front is of those:

- The same is so of three bounds (`#!case NewArrayOfArraysThreeBounds`), a typedef of an array
  (`#!case NewArrayOfTypedefArray`), a first bound of 0 (`#!case NewArrayOfArraysNone`), and in a
  template (`#!case NewArrayOfArraysTemplate`).
- The class may have a constructor with default arguments
  (`#!case NewArrayOfArraysDefaultArgument`), virtual functions (`#!case NewArrayOfArraysVirtual`),
  members that are arrays of a class (`#!case NewArrayOfArraysMembers`), or an alignment of 8
  (`#!case NewArrayOfArraysAligned`).
- With `()` a class without a constructor is zeroed (`#!case NewArrayOfArraysZeroed`).
- The class's own `operator new[]` and `operator delete[]` are called
  (`#!case NewArrayOfArraysClassOperators`), a sized one with the bytes asked for
  (`#!case NewArrayOfArraysSizedDelete`).
- When a constructor throws, the elements made are destroyed, the last first, and the memory is
  given back (`#!case NewArrayOfArraysConstructorThrows`).
- A class without a default constructor is refused (`#!case NewArrayOfArraysNoDefaultRefused`), and
  so is one whose destructor is private, by `new T[n]` ([expr.new] p19,
  `#!case NewArrayPrivateDestructorRefused`) and by `delete[]`
  (`#!case DeleteArrayOfArraysPrivateDestructorRefused`).

### Allocation functions

<!-- tests NewSizeIsSizeT NewClassAllocator ClassOperatorNew NewDeletedAllocatorRefused -->

`new` gets its memory by calling an allocation function with the bytes it needs as a [`size_t`]:
`sizeof(T)` for an object, `new S` of a 10 byte `S` asking for 10 (`#!case NewSizeIsSizeT`), and
for an array its elements' bytes and the count's, if it has one ([expr.new] p8, p11).  An object's
`new` calls `operator new`, an array's `operator new[]` ([expr.new] p8):

- If `T` is a class, or an array of one, the function is looked for in the class first, and found
  in its bases too: a class's own `operator new` makes a `C` and a `D` derived from it
  ([expr.new] p9, `#!case NewClassAllocator`, `#!case ClassOperatorNew`).  A class's allocation
  and deallocation functions are `static` whether or not they say so.  A class that has an
  `operator new` but no `operator new[]` has its arrays made by the global `operator new[]`.
- `::new` looks only in the global namespace: `::new C` uses the global `operator new` though `C`
  has its own (`#!case NewClassAllocator`).
- Otherwise the global function is called: the program's own if it defines one, else Libc65's.
- A deleted allocation function is refused (`#!case NewDeletedAllocatorRefused`).

`new` is never left out or merged: each one calls its allocation function, which C++14 lets an
implementation skip ([expr.new] p10).  Libc65's global functions, what they do when memory runs out
and how a program replaces them are on the [Language Support Library](library.md) page.

### Placement

<!-- tests NewPlacementForms PlacementNewArguments NewNoMatchingPlacementRefused -->

`new (args) T` gives the allocation function more arguments after the size, and they choose which
one is called, as the arguments of a call do ([expr.new] p13): `new (at) int(5)` calls
`operator new(size_t, Place)`, `new (3, 'a') long(9)` calls `operator new(size_t, int, char)`, and
`new (at) char[10]` calls `operator new[](size_t, Place)` with 10 (`#!case NewPlacementForms`).
Arguments that no allocation function takes are refused (`#!case NewNoMatchingPlacementRefused`).

`new (p) T`, with `p` a pointer, makes the object at `p`: the library's
`operator new(size_t, void*)` gives its address back ([new.delete.placement] p2).  The compiler
makes it at `p` itself, calls no function, and doesn't need `<new>`: C++14 has a program include
`<new>` for it.  A program's own
`operator new(size_t, void*)` is taken as the library's, as C++14 reserves it, and isn't called;
one with other parameters is (`#!case PlacementNewArguments`).  An object made so is destroyed by
calling its destructor: `p->~P()`, `(*p).~P()`, `p->P::~P()`, or through a base's virtual
destructor (`#!case TestCPP65GeneratorNewDelete`).

When a constructor that `new` called throws, the memory is given back by the deallocation function
that matches the allocation function ([expr.new] p20, p22): `operator delete` for `operator new`,
the class's own for the class's, and for a placement form the `operator delete` whose parameters
after the first are the same, given the same arguments.  `new (p) T` frees nothing.  [Exception
Handling](exceptions.md) has the rest of what a throw from a constructor does.

### When there is no memory

<!-- tests TestCPPNewNullWithoutExceptions -->

An allocation function that has `noexcept` may return a null pointer: then nothing is made, and the
result is null ([expr.new] p15).  `new (std::nothrow) T` calls one, and gives null when there is no
memory.  In a program built with exceptions, an allocation function without `noexcept` says it has
none by throwing, so its result isn't tested; Libc65's `operator new` throws [`std::bad_alloc`].

A program built without exceptions can't throw, so there the result of every allocation function
is tested, but the reserved placement form's, `new (address) T`: null makes nothing, no
constructor runs, and the result is null.  Libc65's `operator new` returns null when it has no
memory, so `new T` and `new T[n]` then give null, as does a program's own allocation function that
returns null (`#!case TestCPPNewNullWithoutExceptions`).  The test costs a compare and a branch
for each `new` of a class or with an initialiser.

### Alignment

<!-- tests NewArrayElementsAligned TestCPPNewAlignment -->

What `new` gives is what the allocation function gives, and Libc65's are aligned to 8
([basic.stc.dynamic.allocation] p2), enough for every type's own alignment on both processors.  A
class can be aligned more strictly with `alignas`, `alignas(16)` say, and `operator new` can't give
that.

C++14 lets an implementation refuse such a `new`, or fail the allocation when the program runs
([basic.align] p9).  The compiler refuses it where it is written, "operator new's memory is aligned
to 8: an object aligned to more is made by a placement new, or by its class's own operator new"
([`CCPP65TypeChecker::NewExpression`]).  It refuses each `new` that takes its memory from the
library's `operator new` or from what the program replaces it with
([`CCPPBinder::IsLibraryAllocation`]):

- `new A`, `new A[n]`, `::new A` and `new (std::nothrow) A`;
- `new` of a class that has such a member or base.

Memory that is the program's own isn't checked (`#!case TestCPPNewAlignment`).  Such an object is
made by `new (address) A` at an address the program aligned, by its class's own `operator new`, or
by a placement `operator new` of the program's.  An object of the class that is a global, a local or
a member of another object is aligned as it says ([alignment](data.md#alignment)).

An array's count is in front of its elements ([arrays](#arrays)), 4 bytes.  For elements aligned to
more than 4 it takes as many bytes as their alignment, the count itself in the last 4, so the
elements start on a multiple of it ([`CCPPBinder::ArrayCountBytes`]): `new S[2]` of an `alignas(8)`
class asks for 8 bytes more than its elements (`#!case NewArrayElementsAligned`).

## delete

<!-- tests DeleteForms DeleteNotPointerRefused DeleteFunctionPointerRefused
DeleteTwoConversionsRefused DeletePrivateDestructorRefused DeleteThroughBase
DeleteThroughSecondaryBase -->

`delete p` destroys the object `p` points to and gives its memory back; `delete[] p` does that for
each element of an array `new[]` made.  The result is `void` ([expr.delete] p1,
`#!case DeleteForms`).

- The operand is a pointer to an object, or an object of a class with one conversion function to
  such a pointer, which is used: `delete h` of a class with `operator int*` (`#!case DeleteForms`).
  An `int`, a pointer to a function, and a class with two conversion functions to pointers are
  refused (`#!case DeleteNotPointerRefused`, `#!case DeleteFunctionPointerRefused`,
  `#!case DeleteTwoConversionsRefused`).  A pointer to `const` is deleted as any other.
- A null pointer does nothing: no destructor and no deallocation function is called
  ([expr.delete] p2, p6, p7; `delete null`, `delete[] null` and `delete (C*)0` in
  `#!case DeleteForms`, `#!case TestCPP65GeneratorNewDelete` and
  `#!case TestCPPNewOrderAndDelete`).
- A class's destructor runs first, and must be accessible: a private one is refused
  ([expr.delete] p12, `#!case DeletePrivateDestructorRefused`).  `delete[]` destroys the elements
  last first, `321` for three elements made 1, 2, 3 ([expr.delete] p6).
- A pointer to a class only declared is refused, `The class has not been defined`.  C++14 takes it,
  and leaves it undefined only when the class turns out to have a destructor or deallocation
  function of its own ([expr.delete] p5).
- `delete` of a `void*` is taken: no destructor runs, and the `operator delete` that takes the
  pointer alone is called (`#!case TestCPPNewOrderAndDelete`).  C++14 refuses it: a `void*` isn't a
  pointer to an object ([expr.delete] p1).  `delete[]` of one is refused, as the array's count can't
  be found from it.

### Deleting through a base

When the class has a virtual destructor, `delete` through a pointer to a base destroys and frees the
whole object ([expr.delete] p3): it calls the object's deleting destructor through the vtable, which
runs the destructors, most derived first, and gives the whole object's address to the most derived
class's deallocation function ([class.dtor] p12).  So `delete b` of a `D` through its second base
`B` gives `d`'s address and `sizeof(D)` to `D`'s own `operator delete`; an `E` derived from `D` is
freed by `E`'s plain one; and a `W` deleted through its virtual base by `W`'s, with `sizeof(W)`
(`#!case DeleteThroughBase`, `#!case DeleteThroughSecondaryBase`).  `::delete` of such an object
finds the whole object from its vtable first and gives it to the global `operator delete`
(`#!case DeleteThroughBase`).

Deleting a class without a virtual destructor through a base is undefined ([expr.delete] p3): the
base's destructor runs and the base's address is freed.  [Objects at Run Time](objects.md#vtables)
has the deleting destructor's place in the vtable.

### Deallocation functions and sizes

<!-- tests SizedDelete DeleteClassSized DeleteClassSizedExact DeleteGlobalSized
DeleteSizedGlobalPolymorphic DeleteArrayClassOwn DeleteArraySizedClass DeleteArraySizedNoDestructor
TestCPPLibrarySizedDeleteUndeclared TestCPPSizedDeleteAlways TestCPPSizedDeleteWhenNewThrows -->

`delete` calls `operator delete`, `delete[]` calls `operator delete[]`.  Which one
([expr.delete] p9, p10):

1. `::delete` and `::delete[]` call a global one.
2. Otherwise, for a class, the class's own, or the nearest base's: the usual one, which takes the
   pointer alone, or if the class declares none, the one that takes the pointer and a [`size_t`]
   ([basic.stc.dynamic.deallocation] p2).  A class with both has the one parameter form called
   (`#!case DeleteClassSized`, `#!case DeleteClassSizedExact`).  A class that declares only the one
   parameter form hides its base's sized one (`Hides` in `#!case DeleteClassSizedExact`).
3. Otherwise the global one that takes the pointer and a [`size_t`], which C++14 declares in every
   file ([basic.stc.dynamic] p2), `<new>` included or not (`#!case SizedDelete`,
   `#!case DeleteGlobalSized`, `#!case TestCPPLibrarySizedDeleteUndeclared`).  Only `delete` of a
   `void*`, whose object's size isn't known, calls the one that takes the pointer alone.

A sized `operator delete` is given the size that was allocated:

| Deleted | Size given |
|---|---|
| an object, by its class's or the global sized function | `sizeof` of its class, the most derived one through a virtual destructor (`#!case DeleteClassSized`) |
| an object with a virtual destructor, by `::delete` | the whole object's, from its type info (`#!case TestCPPSizedDeleteAlways`) |
| an array | the elements' bytes and the count's, what `new[]` asked for (`#!case DeleteArraySizedClass`, `#!case DeleteArraySizedNoDestructor`, `#!case TestCPPSizedDeleteAlways`) |

A class of 16MB or more is the exception to the second row: its type info has no room for its size,
and `::delete` gives 0.

When a constructor throws in a `new`, the memory goes back to the function `delete` would call, with
the same size ([expr.new] p20, `#!case TestCPPSizedDeleteWhenNewThrows`).

A class's own `operator new[]` and `operator delete[]` make and free its
arrays, and are inherited (`T` derived from `S` in `#!case DeleteArraySizedClass`); `::delete[]`
and a class without them use the global ones (`#!case DeleteArrayClassOwn`,
`#!case DeleteArraySizedNoDestructor`).  Libc65's sized `operator delete` calls the unsized one, so
a program that replaces only the unsized one sees sized deletes too
([Replacing them](library.md#replacing-them)).

## Left to the implementation

What C++14 leaves to the implementation in this part of clause 5, and the compiler's answer:

| N4140 | Left open | The compiler |
|---|---|---|
| [expr.typeid] p1 | The class of the object `typeid` refers to | [`std::type_info`] itself |
| [expr.typeid] p1 | Whether [`std::type_info`]'s destructor is called at the end of the program | It isn't: type infos are read-only data |
| [type.info] p9 | `name()`'s string | The type as a program writes it ([Objects at Run Time](objects.md#names)) |
| [expr.static.cast] p10 | The value of an enumeration converted from a value outside its values' range | The value converted to the underlying type: `static_cast<E>(70000)` is 70000 on the 65C64 and 4464 on the W65C816, where `E`'s type is a 16 bit `int` |
| [expr.reinterpret.cast] p4, p5 | The mapping between pointers and integers | The pointer's 4 bytes as an unsigned number ([Pointers and integers](#pointers-and-integers)) |
| [expr.reinterpret.cast] p8 | Whether a pointer to a function converts to a pointer to an object, and back | It does, the address unchanged |
| [expr.cast] p5 | Whether a cast between pointers to classes, one only declared, is a `static_cast` or a `reinterpret_cast` | A `reinterpret_cast`: the address is kept |
| [expr.new] p10 | Whether an allocation is left out | Never |
| [expr.new] p11 | How much more an array asks for | 4 bytes, or the elements' alignment if that is more; nothing for an array placed at an address, unless its class has a destructor or an `operator delete[]` that takes a size |
| [expr.new] p18 | Whether the allocation comes before the initialiser's arguments | It does |
| [expr.delete] p7 | Whether `delete` of a null pointer calls the deallocation function | It doesn't |
| [expr.new] p1, [basic.align] p9 | Whether `new` takes over-aligned types | Not past 8: the `new` is refused ([alignment](#alignment)) |

## Where the compiler differs

The compiler differs from C++14 in this part of the language in these places, each said in its
section:

- It accepts what C++14 refuses: a cast `(short)p` or `(char)p` of a pointer to an integer smaller
  than it, `(int)p` on the W65C816 ([the cast notation](#cast-notation));
  `reinterpret_cast<char>(nullptr)` ([reinterpret_cast](#reinterpret_cast));
  `const_cast<int*>(nullptr)` ([const_cast](#const_cast)); `new (p) T` without `<new>`
  ([placement](#placement)); `delete` of a `void*` ([delete](#delete)); and `new T[n]{...}` with
  more values than `n` elements, which at run time writes past the array ([arrays](#arrays)).
- It refuses what C++14 takes: `delete` of a pointer to a class only declared
  ([delete](#delete)).

## Not supported

- `new` of an array of arrays with a list of initialisers ([arrays](#arrays)).
