# Data Layout

How the compiler lays data out in memory on each processor: the bytes of each fundamental type;
pointers and pointers to members; enumerations; and the places of bases, vtable pointers, fields
and bit-fields in a class.  The layout is what a program sees through `sizeof`, `alignof`,
[`offsetof`] and a `char*` over an object, and what assembly or another compiler must agree with
to share an object with code this compiler built.  [Supported C++](../language.md)
has a short summary; this page is the whole account.

The two processors differ in three things: `int` is 16 bits on the W65C816 and 32 on the 65C64;
the W65C816 aligns nothing past a byte unless `alignas` asks (a class's members still go at even
offsets); and the 65C64 aligns members as MSVC does on a 32 bit PC.  Everything else is the same
on both.  No compile option changes a layout ([Compile Options](options.md)).

N4140 leaves most of this to the implementation: the sizes and alignments of the types
([basic.fundamental] p2, [basic.align] p1), the signedness of `char` ([basic.fundamental] p1), the
underlying type of an enumeration ([dcl.enum] p7), padding in a class ([class.mem] p13), and the
allocation of bit-fields ([class.bit] p1).  The answers are below.

## Byte order

<!-- tests TestCPPDataByteOrder -->

Both processors are little endian: a value of more than one byte has its least significant byte
at the lowest address.  A 64 bit value, a `long long` or a `double`, is two 32 bit words, the low
word first, so its eight bytes are in the order a PC has them: `1.0` is `00 00 00 00 00 00 F0 3F`
(`#!case TestCPPDataByteOrder`).  A program can read an object's
bytes through an `unsigned char*`, and an object's representation is its `sizeof` bytes
([basic.types] p4, `#!case BasicObjectRepresentation`).

## Fundamental types

<!-- tests TestCPP65TypeQuestions -->

| Type | W65C816 | 65C64 | Range |
|---|---|---|---|
| `bool` | 1 | 1 | `false` and `true`, held as 0 and 1 |
| `char` | 1 | 1 | -128 to 127: signed |
| `signed char` | 1 | 1 | -128 to 127 |
| `unsigned char` | 1 | 1 | 0 to 255 |
| `short` | 2 | 2 | -32768 to 32767 |
| `unsigned short` | 2 | 2 | 0 to 65535 |
| `int` | **2** | 4 | -32768 to 32767 on the W65C816, -2<sup>31</sup> to 2<sup>31</sup>-1 on the 65C64 |
| `unsigned int` | **2** | 4 | 0 to 65535 on the W65C816, 0 to 2<sup>32</sup>-1 on the 65C64 |
| `long` | 4 | 4 | -2<sup>31</sup> to 2<sup>31</sup>-1 |
| `unsigned long` | 4 | 4 | 0 to 2<sup>32</sup>-1 |
| `long long` | 8 | 8 | -2<sup>63</sup> to 2<sup>63</sup>-1 |
| `unsigned long long` | 8 | 8 | 0 to 2<sup>64</sup>-1 |
| `wchar_t`, `char16_t` | 2 | 2 | 0 to 65535: unsigned |
| `char32_t` | 4 | 4 | 0 to 2<sup>32</sup>-1: unsigned |
| `float` | 4 | 4 | IEEE 754 single precision |
| `double`, `long double` | 8 | 8 | IEEE 754 double precision |

The sizes are in bytes, and a byte is 8 bits.  Where each type is aligned is under
[Alignment](#alignment).

### Integers

Signed integers are two's complement, and every type uses all its bits: there are no padding bits
and no bit pattern that isn't a value.  A signed type and its unsigned type are the same size, and
the unsigned one's arithmetic is modulo 2<sup>n</sup> for its n bits
(`#!case BasicFundamentalTypes`).  `int` is the W65C816's 16 bit word and the 65C64's 32 bit one;
`long` is 32 bits on both, and `long long` 64 (`#!case IntegerTypes`,
`#!case LongLongArithmetic`).  Each is a type of its own however wide: `short` and `int` on the
W65C816, `int` and `long` on the 65C64 (see [Basic Concepts](basic.md)).

[`size_t`] is `unsigned int`, so 16 bits on the W65C816, and [`ptrdiff_t`] is pointer wide:
`long` on the W65C816, `int` on the 65C64 (`#!case SizeTypes`).

### Characters

`char` is signed, as MSVC has it: `(char)200` is -56.  It is still a type of its own, apart from
`signed char` and `unsigned char` (`#!case DistinctChars`).  `wchar_t` and `char16_t` are 16 bits
and unsigned, as `wchar_t` is on Windows, and `char32_t` 32 bits and unsigned; the three are
distinct types (`#!case DistinctWideChars`).  How their literals are encoded is on
[Lexical Conventions](lexical.md).

### bool

<!-- tests TestCPPDataBoolBytes -->

A `bool` is a byte that holds 0 for `false` and 1 for `true`; a conversion to `bool` writes one of
the two, whatever the value converted: `0x100`, whose low byte is 0, is 1
(`#!case TestCPPDataBoolBytes`).  A `bool` bit-field is one bit ([Bit-fields](#bit-fields)).

### Floating point

<!-- tests TestCPP65GeneratorFloat TestCPPDataNaNBits -->

Neither processor has floating point instructions: `float` and `double` are worked out by
Libc65's soft float routines ([Libc65](../libc65.md#floating-point)).  What they hold is IEEE 754's
formats, bit for bit as a PC holds them:

| Type | Bits | Sign | Exponent | Fraction |
|---|---|---|---|---|
| `float` | 32 | bit 31 | bits 23 to 30, biased by 127 | bits 0 to 22 |
| `double`, `long double` | 64 | bit 63 | bits 52 to 62, biased by 1023 | bits 0 to 51 |

Subnormals, both zeros, both infinities and NaNs are held.  `1.0f` is `0x3F800000`, stored as the
bytes `00 00 80 3F`; `1.0` is `0x3FF0000000000000`.  A NaN that an operation makes (`0.0f / 0.0f`)
is `0xFFC00000` for a `float`, the one SSE makes, and so is the constant `0.0f / 0.0f` folded
(`#!case TestCPPDataNaNBits`).  Converting each integer type to `float` and
`double` and back, and each operator on a set of values, gives the bits a PC gives
(`#!case TestCPP65GeneratorFloat`); constants are folded to the same bits.

`long double` is a `double`, 8 bytes, but a type of its own for overloading and templates.  A
build can refuse floating point altogether ([Compile Options](options.md#no-floating-point)).

## Pointers and references

<!-- tests TestCPPDataNullPointerBits -->

A pointer is 4 bytes on both processors, a pointer to a function too.  On the W65C816 it holds a 24
bit address, the bank in its third byte and a zero fourth byte; on the 65C64 it is a 32 bit address.
The null pointer is all zero bits, whatever the type pointed to, so memory that is zeroed holds null
pointers (`#!case TestCPPDataNullPointerBits`).  A pointer to a `const` or `volatile` type is a
pointer's size, and `void*` holds any object pointer and gives it back
(`#!case BasicCompoundTypes`).

A reference that a class holds, or that is passed, is the address of what it refers to, a
pointer's 4 bytes.  `sizeof` of a reference type is the size of the type referred to.

## Pointers to members

<!-- tests TestCPPDataMemberPointerBits -->

A pointer to a data member is 4 bytes: the member's offset in its class, plus 1.  The null one is 0,
which is no member's offset plus 1, not even the first member's, and zeroed memory holds null ones
(`#!case MemberPointerNull`).  Converting it to a pointer to a member of a derived class adds where
the base is in that class.

| `struct S { char c; long l; }; struct T { long t; }; struct U : T, S { };` | W65C816 | 65C64 |
|---|---|---|
| `&S::l` | 3 | 5 |
| `&S::l` as a `long U::*` | 7 | 9 |

A pointer to a member function is 8 bytes, two words:

- Bytes 0 to 3 are the function's address.  For a virtual function they are the address of a
  small routine that calls the function through the object's vtable, so the call reaches the
  object's own override.
- Bytes 4 to 7 are what the object's address is moved by to make the function's `this`: 0, unless
  the pointer was converted to a pointer to a member of a class that has the function's class as
  a base somewhere other than at its start.

The null pointer to a member function is 8 zero bytes.  In the example above, `&S::f` for a member
function `f` of `S` has 0 in its second word, and converted to an `int (U::*)()` it has 4, where `S`
is in `U`, on both processors (`#!case TestCPPDataMemberPointerBits`).  How such a pointer is called
is on the [Objects at Run Time](objects.md) page.

## std::nullptr_t

`std::nullptr_t`, the type of `nullptr`, is 4 bytes, a pointer's size, and its value is 4 zero
bytes.  It is a type of its own, and converts to any pointer or pointer to a member, null
(`#!case NullPointerType`, `#!case StaticCastNullPointer`).

## Enumerations

<!-- tests TestCPPDataEnumSizes -->

An enumeration with no fixed underlying type takes the first of `int`, `unsigned int`, `long`,
`unsigned long`, `long long` and `unsigned long long` that holds all its enumerators' values
([dcl.enum] p7).  Since `int` is 16 bits on the W65C816, an enum's size there depends on its values
sooner than on the 65C64 (`#!case TestCPPDataEnumSizes`):

| Enumerators | W65C816 | 65C64 |
|---|---|---|
| `A0` | `int`, 2 bytes | `int`, 4 bytes |
| `B0 = 0xFFFF` | `unsigned int`, 2 | `int`, 4 |
| `C0 = -1, C1 = 0x8000` | `long`, 4 | `int`, 4 |
| `D0 = 0x10000` | `long`, 4 | `int`, 4 |
| `E0 = 0xFFFFFFFF` | `unsigned long`, 4 | `unsigned int`, 4 |
| `F0 = -1, F1 = 0x80000000` | `long long`, 8 | `long long`, 8 |

A scoped enumeration (`enum class`) with no fixed type is an `int`.  An enumeration with a fixed
type (`enum E : char`) is that type, whatever the processor (`#!case EnumUnderlyingKinds`,
`#!case DclEnumUnderlyingType`).  An enum is laid out, aligned and passed as its underlying type.

## Alignment

<!-- tests TestCPP816Alignment TestCPP65GeneratorLayouts -->

Each type has two alignments: what an object of it is placed at (what `alignof` says), and what a
member of it is placed at in a class.  On the 65C64 the second is MSVC's, so that a class has the
layout a 32 bit Windows build gives it (BaseLib reads and writes classes as raw bytes).  On the
W65C816 nothing needs more than a byte: its data bus is 8 bits wide, and a 16 bit value costs the
same at an odd address as at an even one.

| Type | `alignof`, W65C816 | `alignof`, 65C64 | As a member, W65C816 | As a member, 65C64 |
|---|---|---|---|---|
| 1 byte types (`char`, `bool`, ...) | 1 | 1 | 1 | 1 |
| 2 byte types (`short`, `wchar_t`, `int` on the W65C816) | 1 | 2 | 2 | 2 |
| 4 byte types (`long`, `float`, `int` on the 65C64) | 1 | 4 | 2 | 4 |
| `long long`, `double`, `long double` | 1 | **4** | 2 | **8** |
| Pointers, references, pointers to members, `std::nullptr_t` | 1 | 4 | 2 | 4 |
| An enumeration | as its underlying type | | | |
| An array | as its element | | | |
| A class | 1 | its member alignment, 4 at most | its member alignment | its member alignment |

A class's member alignment is the strictest of its bases', its vtable pointer's and its members'.

### Objects

<!-- tests TestCPPDataGlobalPlaces -->

`alignof` gives what an object is placed at (`#!case BasicAlignment`).  On the W65C816 it is 1 for
every type, classes too; on the 65C64 it is at most 4.  An object can be promised no more than
that, because that is what the places in a frame are multiples of: 4 bytes on the 65C64, any byte
on the W65C816, where a frame is wherever the stack was.  So on the 65C64 `alignof(double)` and
`alignof(long long)` are 4, and so is `alignof` of a class that holds one, though in a class the
member is at a multiple of 8.  `alignas` asks for more and gets it, on either processor
([alignas](#alignas)).

| `struct D { char c; double d; };` | W65C816 | 65C64 |
|---|---|---|
| `sizeof(D)` | 10 | 16 |
| `offsetof(D, d)` | 2 | 8 |
| `alignof(D)`, `alignof(double)` | 1, 1 | 4, 4 |

Locals are placed in their function's frame at their type's alignment, at any depth of call
(`#!case BasicAlignmentLocals`).  Globals and statics are placed one after another in the order a
unit declares them: on the W65C816 with nothing between them, on the 65C64 at a multiple of 4 for 4
bytes or more and for any class, and of 2 for 2 bytes.  So `char ga; long gb; char gc;` puts `gb` 1
byte after `ga` on the W65C816 and 4 bytes after it on the 65C64 (`#!case TestCPPDataGlobalPlaces`).
`operator new` and [`malloc`] give memory aligned to 8 bytes on both, and
`__STDCPP_DEFAULT_NEW_ALIGNMENT__` is `8U` (`#!case BasicAllocationAligned`).

### Members

A member is placed at the next multiple of its member alignment after what comes before it, and a
class's size is a multiple of its member alignment, so that an array's elements are each aligned
as the first is.  On the 65C64 that is MSVC's rule: each scalar member at a multiple of its size,
a pointer at 4.  On the W65C816 it is as if every class were under `#pragma pack(2)`: a member of
2 bytes or more, or a member class that holds one, goes at an even offset, a 1 byte one anywhere,
and a class with an even member is a whole number of 2 bytes.  The byte of padding after a `char`
lets the pair be written as one 16 bit value.

| | W65C816 | 65C64 |
|---|---|---|
| `struct A { char c; long l; };` | 6, `l` at 2 | 8, `l` at 4 |
| `struct C { char a; short b; char c; };` | 6, `b` at 2 | 6, `b` at 2 |
| `struct B { char c; };` | 1 | 1 |
| `struct D { char c; double d; char e; long long l; };` | 20, `d` at 2, `l` at 12 | 32, `d` at 8, `l` at 24 |
| `struct G { char c; A a; char d; A b[2]; };` | 22, `a` at 2, `b` at 10 | 32, `a` at 4, `b` at 16 |

So a class's size and its members' offsets are not the same on the two processors, or the same on
the W65C816 as on a PC.  Bytes shared with a program built by another compiler (a file's header,
a device's registers, a structure the emulator reads) should be made of members that need no
padding anywhere: 4 byte members at multiples of 4 and 2 byte ones at multiples of 2.

### alignas

`alignas(n)` on a class, on a member, or on a variable (global, static or local) places it at a
multiple of `n`, past any limit: `alignof` of the class says `n`, and a class with a member or a
base so aligned is aligned as strictly.  A class's size is a multiple of its alignment, so
`struct alignas(8) A8 { char c; };` is 8 bytes and `struct H { char c; A8 a; };` 16, with `a` at 8,
on both processors (`#!case BasicAlignasObjects`).  `alignas(T)` is `alignas(alignof(T))`, so
`alignas(long)` asks for 1 on the W65C816.  `alignas(0)` asks for nothing.  An alignment that
isn't a power of two is refused (`#!case BasicAlignmentNotPowerOfTwoRefused`).

An `alignas` weaker than the alignment the declaration would have without it
(`struct alignas(1) S { long l; };`) is accepted and changes nothing, which C++14 refuses
([dcl.align] p5).

### #pragma pack

<!-- tests TestCPPClassLayoutPackAndAlignas TestCPPDataPragmaPackStack -->

`#pragma pack(n)` limits the member alignment of the classes defined after it to `n`:
`pack(n)` sets it, `pack()` removes the limit, `pack(push, n)` and `pack(push)` keep the one in
force on a stack first, and `pack(pop)` takes it back (`#!case TestCPPDataPragmaPackStack`).  A
member is aligned to the least of its
member alignment, the pack and, on the W65C816, 2.  So `pack` only ever lowers an alignment:
`pack(1)` packs to a byte on both processors, while `pack(4)` and `pack(8)` change nothing on the
W65C816.  The vtable pointer is a member for this.  [Extensions](extensions.md) has the pragma
itself.

| | W65C816 | 65C64 |
|---|---|---|
| `pack(1)`: `struct { char c; long l; double d; }` | 13, `l` at 1, `d` at 5 | 13, `l` at 1, `d` at 5 |
| `pack(2)`: `struct { char c; long l; char e; }` | 8, `l` at 2 | 8, `l` at 2 |
| `pack(4)`: `struct P4 { char c; double d; }` | 10, `alignof` 1 | 12, `alignof` 4 |
| `pack(8)`: `struct { char c; long l; }` | 6 | 8 |

What `alignas` asks is kept whatever the pack, as MSVC keeps it: of a member, of the class, and
of a member's, an array element's or a base's class.  Under `pack(1)`, a class `alignas(16)` as a
member, as an array's elements or as a base is still at a multiple of 16, and the class holding it
is aligned to 16.

## Class layout

<!-- tests TestCPPClassLayoutFields TestCPPClassLayoutBasesAndVtables -->

A class is laid out in this order ([`CCPPClassLayout`]):

1. Its non-virtual bases, in the order they are written, each at the next multiple of its member
   alignment.  A base takes only its own part: a class used as a base leaves its virtual bases to
   the complete object.
2. Its vtable pointer, if it has one of its own ([Vtable pointer](#vtable-pointer)), 4 bytes
   at the next multiple of 4 (2 on the W65C816).
3. Its non-static data members, in the order they are declared, whatever their access, each at the
   next multiple of its member alignment.  Bit-fields share units ([Bit-fields](#bit-fields)).
4. Padding to a multiple of the class's member alignment, which is the strictest of what was placed
   and of the class's `alignas`.
5. Its virtual bases, each once, and padding again ([Virtual bases](#virtual-bases)).

Static members, member functions, types and enumerators take no space.  A class with nothing in
it is 1 byte.  A standard layout class's first member is at its start, so a pointer to the object
is a pointer to that member (`#!case ClassStandardLayoutFirstMember`).

| | W65C816 | 65C64 |
|---|---|---|
| `struct Base { long l; char c; };` | 6 | 8 |
| `struct Derived : Base { char d; };` | 8, `d` at 6 | 12, `d` at 8 |
| `struct V { virtual int F(); char c; };` | 6, vtable pointer at 0, `c` at 4 | 8, `c` at 4 |
| `struct W : V { long l; };` | 10, `l` at 6 | 12, `l` at 8 |

A build can write every class's layout to a file ([Seeing a layout](#seeing-a-layout)).

### Vtable pointer

A class with virtual functions or virtual bases has a vtable pointer, 4 bytes like any pointer.  It
shares its first base's, at that base's place in it, when that base is written first, isn't virtual
and has one: the class's vtable then begins as the base's, and its own virtual functions are added
on the end.  Otherwise the class has a pointer of its own, after its bases and before its fields,
when it has virtual bases, or a virtual function that no base has.  A polymorphic base after the
first keeps its own pointer, which points at a secondary vtable of the class.  A class that only
inherits such a base's functions, as `D` below, has that base's pointer alone.  What a vtable holds
is on the [Objects at Run Time](objects.md) page.

| | W65C816 | 65C64 |
|---|---|---|
| `struct P { virtual void f(); char p; };` | 6, pointer at 0 | 8, pointer at 0 |
| `struct M : P, Q { char m; };` | 14: `Q` at 6, `m` at 12 | 20: `Q` at 8, `m` at 16 |
| `struct N : A { virtual void h(); char n; };` | 8: pointer at 2, `n` at 6 | 12: pointer at 4, `n` at 8 |
| `struct D : A, P { char d; };` | 10: `P` at 2, `d` at 8 | 16: `P` at 4, `d` at 12 |

`A` holds a `char`, and `Q` is as `P`.  Only the first base written can share its pointer: in
`struct Y : E, P { virtual int g(); };`, with `E` empty, `Y` has a pointer of its own after `P`'s.

The 65C64 places members as MSVC does ([Alignment](#alignment)), but these three shapes are laid
out by the rule above, on purpose, and not as MSVC lays them out:

- `N`, whose only base has no vtable pointer, has its own pointer after the base; MSVC puts it at
  0 and the base after it.
- `D`, whose first base has no pointer and whose second has, keeps its bases in the order written,
  `A` at 0; MSVC puts `P` first, so that `D` shares its pointer.
- `Y`, whose empty first base can't share a pointer, has a second pointer of its own; MSVC shares
  `P`'s.

A class that must have MSVC's layout, to be shared with a program MSVC built, should have its
polymorphic base first, or no polymorphic base at all.

### Empty classes and empty bases

A class is empty when it has no non-static data members, not even a bit-field of width 0, no vtable
pointer and no virtual bases, and its bases are all empty.  An empty class is 1 byte with an
alignment of 1, so that two objects of it have different addresses (`#!case ClassEmptyClassSize`).
As a member it takes its byte: `struct H { E e; char c; };` is 2 bytes.

An empty base takes no space: it is at offset 0 of the class, and what follows it starts there.
`struct D1 : E { char c; };` is 1 byte with `c` at 0, and a class whose bases are all empty and
which has nothing else is 1 byte.  Every empty base is at offset 0, so two empty subobjects of the
same type can share an address: in `struct J : E { E e; char c; };` the member `e` is at 0, where
the base is, and in `struct G : E, F { };` with `F` derived from `E`, both `E`s are at 0.  C++14
gives two objects of the same type different addresses ([intro.object] p6), which these break.

## Bit-fields

<!-- tests TestCPPClassLayoutBitFields TestCPP816BitFields TestCPPDataBitFieldUnits
TestCPPDataBitFieldSigns -->

Bit-fields are laid out as MSVC lays them out:

- A bit-field is in a unit the size of its type: a byte for `char` and `bool`, 2 bytes for `short`
  (and `int` on the W65C816), 4 for `long` (and `int` on the 65C64), 8 for `long long`.  The unit
  is placed as a member of that type would be, at its member alignment, and counts towards the
  class's alignment.
- The first bit-field takes the unit's lowest bits, and each one after it the bits above, while its
  type is the same size as the unit's and its bits fit.  Signed and unsigned types of one size
  share a unit: `unsigned a : 3; int b : 4;` are bits 0 to 2 and 3 to 6.
- A new unit starts, at the next place after what has been placed, for a bit-field whose type is
  another size or whose bits don't fit in what is left.  A bit-field never straddles two units.
- A member that isn't a bit-field ends the unit, and so does a bit-field of width 0, which must
  have no name.  A width 0 bit-field takes no space and doesn't align what follows; one before any
  other bit-field does nothing.
- An unnamed bit-field of a width above 0 takes its bits, as padding
  (`#!case TestCPPDataBitFieldUnits`).

| | W65C816 | 65C64 |
|---|---|---|
| `struct M { unsigned a : 12; unsigned b : 12; };` | 4: `b` in a second unit, at 2 | 4: `b` at bit 12 |
| `struct BF { char c; long x : 3; long y : 5; char d; };` | 8: the unit at 2, `d` at 6 | 12: the unit at 4, `d` at 8 |
| `struct BS { char c; short x : 3; char d; };` | 6 | 6 |
| `struct W { char a; int b : 3; };` | 4 | 8 |
| `struct L { long long x : 40; char c; };` | 10 | 16 |
| `struct Q { char a : 3; short b : 3; };` | 4: `b` in a 2 byte unit at 2 | 4 |

A bit-field holds its value in two's complement or unsigned binary, its lowest bit at the bit it is
placed at: for `struct T { unsigned char x : 4; unsigned char y : 4; };` with `x` 5 and `y` 12 the
byte is `0xC5`.  A plain `short`, `int`, `long` or `long long` bit-field is signed, as its type is,
and a plain `char` one is too, as `char` is ([basic.fundamental] p1).  Reading a signed one extends
its top bit, so an `int c : 4` holding 9 reads -7 (`#!case TestCPPDataBitFieldSigns`).  A `bool`
bit-field holds 0 or 1.  An enumeration's bit-field has its underlying type, but one of an
enumeration with no fixed type and no negative enumerator is unsigned, so that a bit-field wide
enough for its values holds them ([class.bit] p4, `#!case ClassBitFieldBoolAndEnum`).

Writing a bit-field keeps the other bits of its unit, and an assignment's value is what the
bit-field keeps: after `x = (s.b = 33)` with `b` 5 bits wide, `x` is 1 (`#!case ClassBitFields`).
A bit-field has no address and a non-`const` reference can't bind to one; a `const` reference
binds to a copy ([Classes](classes.md)).

A bit-field wider than its type (`unsigned a : 40;` of a 32 bit `unsigned`, or `unsigned a : 31;`
on the W65C816, whose `unsigned` is 16 bits) holds its type's bits, and the bits past them are
padding ([class.bit] p1, `#!case TestCPPExtensionsCSources`, `#!case Diff02WideBitField`).  MSVC
refuses one, so where it goes is this compiler's own rule: it takes as many whole units of its type
as its width needs, at the type's member alignment, its value in the first, and what follows starts
after the last.  So
`struct A { short a : 20; short b; };` is 6 bytes, `b` at 4, as g++ has it, but
`struct D { unsigned short a : 17; unsigned short b : 3; };` is 6 where g++ packs `b` into the
padding and makes it 4, and `struct C { short a : 40; };` is 6 where g++ aligns it to 4 and makes it
8.  C refuses one (C11 6.7.2.1 p4): in a C source it is an error.

## Unions

<!-- tests TestCPPClassLayoutUnion -->

Every member of a union is at offset 0, and every bit-field of a union at bit 0 of offset 0.  A
union's member alignment is its strictest member's, and its size is its largest member's rounded
up to a multiple of that (`#!case ClassUnion`).

| | W65C816 | 65C64 |
|---|---|---|
| `union U { char c; long l; short s[3]; };` | 6, `alignof` 1 | 8, `alignof` 4 |
| `union V { char c; double d; };` | 8, `alignof` 1 | 8, `alignof` 4 |
| `union { unsigned char a : 3; unsigned short b : 9; };` | 2 | 2 |

## Virtual bases

<!-- tests TestCPP65GeneratorVirtualBaseLayouts TestCPPClassBasePaths
TestCPPDataVirtualBaseOffsets -->

A virtual base is placed as the Itanium C++ ABI places one; on the 65C64 the sizes and offsets are
those of g++ for a 32 bit PC.  It is after the class's own part (its non-virtual bases, its vtable
pointer and its fields, padded), where the complete object puts it.  It is there once, however many
times it is a base (`#!case DerivedVirtualBaseShared`).  The virtual bases are in the order of a
walk of the bases as written, depth first and left to right, each one's own virtual bases before it.
An empty virtual base takes no space and is at offset 0.

A class with a virtual base has a vtable pointer, though it has no virtual functions.  Its vtable
holds the distance from the object to each of its virtual bases, in the words before the vtable's
header: a program finds a virtual base through it, since where the base is depends on the complete
object's class (`#!case TestCPPDataVirtualBaseOffsets`).  [Objects at Run Time](objects.md) has the
vtable's words.

A non-virtual base reached by two paths is two subobjects, each at its own place; one reached
through a virtual base is in that base.  With `struct A { int a; virtual int f(); };`, `B` and `C`
each `: virtual A` with an `int` of their own, and `struct D : B, C { int d; };`:

| | W65C816 | 65C64 |
|---|---|---|
| `sizeof(A)`, `sizeof(B)`, `sizeof(D)` | 6, 12, 20 | 8, 16, 28 |
| `B` in `D`, and its pointer | 0 | 0 |
| `C` in `D`, and its pointer | 6 | 8 |
| `d` | 12 | 16 |
| `A` in `D` | 14 | 20 |
| `struct P : virtual A2 { int b; }` (`A2` has an `int`): size, `b`, `A2` | 8, 4, 6 | 12, 4, 8 |

A virtual base that holds nothing but its vtable pointer isn't made the class's primary base, as
Itanium makes it: it doesn't share the class's pointer, and is placed by the rule above like any
other.  With `struct A { virtual int f(); };` and `struct B : virtual A { int b; };`, `B` is 12
bytes on the 65C64 with `A` at 8, where g++ makes it 8
(`#!case TestCPP65GeneratorVirtualBaseLayouts`).  This is the compiler's rule, and it differs from
g++'s on purpose.

## Arrays

<!-- tests TestCPP65IRConstClassSize DclMemberArrayZeroBoundRefused
ClassMemberFlexibleArrayRefused -->

An array of n elements is n times its element's size, with nothing between the elements or after the
last, and is aligned as its element: `alignof(S[5])` is `alignof(S)`.  Since a class's size is a
multiple of its member alignment, each element is aligned as the first.  An array has a bound above
zero: `char d[0]` and a class's last member `char d[]` are refused, as C++14 refuses them
(`#!case DclMemberArrayZeroBoundRefused`, `#!case ClassMemberFlexibleArrayRefused`).  A `const`
class type written before its class is defined takes the class's size once the class is defined, so
an array of it is laid out by that size.

| | W65C816 | 65C64 |
|---|---|---|
| `struct A { char c; long l; }; A ga[4];`: `&ga[3] - &ga[0]` in bytes | 18 | 24 |
| `short b[2][3]` | 12 | 12 |

## Seeing a layout

<!-- tests TestCPP65GeneratorLayoutsFile -->

A build given a layouts file (`hcp65build -layouts`, see
[Building Programs](../building.md#class-layouts)) writes a line for each class its units lay
out, sorted, each once, so that two builds' files can be compared: the class's name, where it is
defined, its size, its member alignment, the most `alignas` asks of it, then where each base, the
vtable pointer and each field is, a bit-field with its first bit after a dot.  For

```cpp
struct SPair { char c; long l; };
class CBase { public: virtual int Get(void) { return mi; } short mi; };
class CDerived : public CBase { public: SPair msPair; unsigned mb1 : 3; unsigned mb2 : 5; };
struct alignas(8) SAligned { char c; };
```

the W65C816's file has

```text
CBase First.cpp(2) size 6 align 2 alignas 0 vptr@0 mi@4
CDerived First.cpp(3) size 14 align 2 alignas 0 base CBase@0 vptr@0 msPair@6 mb1@12.0 mb2@12.3
SAligned First.cpp(4) size 8 align 8 alignas 8 c@0
SPair First.cpp(1) size 6 align 2 alignas 0 c@0 l@2
```

and the 65C64's

```text
CBase First.cpp(2) size 8 align 4 alignas 0 vptr@0 mi@4
CDerived First.cpp(3) size 20 align 4 alignas 0 base CBase@0 vptr@0 msPair@8 mb1@16.0 mb2@16.3
SAligned First.cpp(4) size 8 align 8 alignas 8 c@0
SPair First.cpp(1) size 8 align 4 alignas 0 c@0 l@4
```
