# Objects at Run Time

What the compiler builds for a program at run time beside its own data: vtables, type
information, the search `dynamic_cast` makes, thunks, the guards of static locals, the count
`new[]` keeps, lambdas' closures and `std::initializer_list`.  Each is given word by word, for both
processors, so that assembly can read and make them and a debugger can show them.  Where the class
layout puts a vtable pointer is on [Data Layout](data.md#vtable-pointer); how the functions
named here are called is on [Calling Conventions](calling.md); how each label is made from a C++
name is on [Names](names.md).

Every word of these tables is 4 bytes on both processors, a pointer's size, and every table is
aligned to 4.  Pointers are 4 bytes on the W65C816 too, with a zero fourth byte
([Data Layout](data.md#pointers-and-references)).  The examples' numbers differ between the
processors only because `int` is 2 bytes on the W65C816 and 4 on the 65C64, and the W65C816 places
members at even offsets where the 65C64 places them at multiples of 4.

The tables are read-only data ([`CCPPClassData`] writes them).  Each unit that needs one writes it
in a COMDAT section of its own, named for its label, and the linker keeps one of them: a vtable or a
type info has one address in the whole program, however many units use it.  A class that is the
unit's own has its tables in ordinary sections with labels local to the unit
([Labels and equality across units](#labels-and-equality-across-units)).

## Vtables

<!-- tests TestCPP65IRVtableLayout TestCPP816Classes -->

A class has a vtable when it has virtual functions or virtual bases.  Its label is `_Class__2`
(`_CC__2` for a class `CC`).  A unit writes the vtable when it writes code that stores it in an
object, a constructor or destructor of the class; there is no key function, so every unit that
makes an object of the class writes it, and the linker keeps one.

### A vtable's words

A vtable is made of parts: the class's own, then a secondary part for each polymorphic base
subobject that doesn't share the class's vtable pointer ([Secondary parts](#secondary-parts)).
Each part is:

1. The distances, in bytes, from the part's subobject to each virtual base of the part's class, the
   last virtual base first, so the first virtual base is the word nearest the header.  A class
   without virtual bases has none.
2. The header, two words: the offset to the top, which is the distance from the part's vtable
   pointer to the start of the object the vtable was made for (0 or negative), then the address
   of the class's type info ([Type information](#type-information)).
3. The part's virtual functions, one word each: a function's address, or a thunk's.

The label is at the first part's first function.  A vtable pointer points at its part's first
function, so from a vtable pointer `p`:

| Word | Holds |
|---|---|
| `p - 12 - 4 × i` | from the subobject to the part's class's virtual base i (0 first) |
| `p - 8` | the offset to the top |
| `p - 4` | the type info's address |
| `p + 4 × s` | the function in slot s |

The vtable of `CC` in `#!case TestCPP65IRVtableLayout`, where `CB` is at 8 in a `CC` on the 65C64
and at 6 on the W65C816:

```text
struct CA { int ma; virtual int F(); };
struct CB { int mb; virtual int G(); };
struct CC : CA, CB { int mc; virtual int F(); virtual int G(); };

		.section rodata._CC__2, comdat
		.global _CC__2
		.align 4
		.long 0					; offset to the top
		.long _CC__3			; CC's type info
_CC__2:
		.long _CC__F			; slot 0, CA::F overridden
		.long _CC__G			; slot 1, CC's own entry for G
		.long -8				; CB's part: offset to the top (-6 on the W65C816)
		.long _CC__3
		.long _CC__G__t8		; CB::G overridden, through a thunk (_CC__G__t6)
```

### Function entries

<!-- tests TestCPPObjectsFunctionEntries -->

A class's own part starts as its first base's, when that base isn't virtual and the class shares
its vtable pointer ([Data Layout](data.md#vtable-pointer)): the same slots, in the same order.
A function of the class that overrides one there takes its slot.  The class's other virtual
functions are added after them in the order they are declared, and so is a function that only
overrides a function of a secondary part.  A class that shares no pointer starts with an empty
part.

- A **destructor** declared virtual takes its slot in the order of declaration, and is the
  destructor of the complete object.  The class then has one more virtual function, which no
  program names: its **deleting destructor**, `_Class__opDeleting`, which destroys the object and
  gives its memory to the class's `operator delete`, so that `delete` through a pointer to a base
  frees the right size with the right function.  It goes after the class's other new virtual
  functions, and a derived class's overrides it.
- A **pure virtual** function's entry is `R_Pure`.  It stops the program (`stp`); in a program built
  with exceptions it calls [`std::terminate`] first.  A pure virtual function that has a definition
  still has `R_Pure` in the vtable: the definition is reached only by a qualified call.
- A **deleted** virtual function's entry is the function's label, which nothing defines, so a
  program that links a vtable with such an entry fails to link.  C++14 takes a deleted virtual
  function ([dcl.fct.def.delete]).
- An override whose result is a pointer or reference to a class derived from the overridden
  function's, at a nonzero offset in it, is reached through a covariant thunk in the slot it
  overrides, and has an entry of its own after them for callers that want its own result
  ([Covariant thunks](#covariant-thunks)).

For `struct A { int a; virtual int F(); virtual ~A(); virtual int G() = 0; };` and
`struct B : A { int G() override; virtual int H(); };`, `A`'s vtable is `_A__F`, `_A__1` (the
destructor), `R_Pure`, `_A__opDeleting`, and `B`'s is `_A__F`, `_B__1`, `_B__G`, `_B__opDeleting`,
`_B__H`, on both processors (`#!case TestCPPObjectsFunctionEntries`).

### Secondary parts

A polymorphic base that isn't the first base, or that the class doesn't share a pointer with,
keeps its own vtable pointer in the object, and the class's vtable has a part for it, laid out as
that base's vtable: the base's slots in the base's order.  The class's overrides take their slots,
each through a thunk that moves `this` from the base subobject to the class
([Thunks](#this-adjusting-thunks)).  The base's own secondary parts follow it, with the class's
overrides too.  The parts are in the order the bases are written, depth first; then come the parts
of the virtual bases.

A virtual call through a pointer to `CB` reads the `CB` part as it would read `CB`'s own vtable,
and the thunk in it gives the overrider the `CC` it expects.

### Virtual bases

<!-- tests TestCPPObjectsConstructionVtables -->

A class with virtual bases has a part for each virtual base that is polymorphic, and for each of
that base's secondary parts, each once, where the complete object puts it.  Its slots hold the
final overriders from every path to the base; an overrider in another subobject is reached through
a thunk that moves `this` by the distance between them.  The distances before each part's header
say where the part's class's virtual bases are from that part's subobject, so code holding a
pointer to any subobject finds its virtual bases without knowing the complete class
([Data Layout](data.md#virtual-bases)).

With `struct A { int a; virtual int f(); };`, `struct B : virtual A { int b; int f() override; };`,
`struct C : virtual A { int c; virtual int g(); };` and `struct D : B, C { int d; };`, `D`'s vtable,
in words from its label:

| Word | 65C64 | W65C816 | |
|---|---|---|---|
| -3 | 20 | 14 | from `D` to `A` |
| -2 | 0 | 0 | offset to the top |
| -1 | `_D__3` | `_D__3` | |
| 0 | `_B__f` | `_B__f` | `B`'s and `D`'s slot 0 |
| 1 | 12 | 8 | the `C` part: from `C` to `A` |
| 2 | -8 | -6 | |
| 3 | `_D__3` | `_D__3` | |
| 4 | `_C__g` | `_C__g` | `C`'s vtable pointer points here |
| 5 | -20 | -14 | the `A` part |
| 6 | `_D__3` | `_D__3` | |
| 7 | `_B__f__t20` | `_B__f__t14` | `A`'s vtable pointer points here |

A base being constructed or destroyed must see its own virtual functions and its own type, but find
its virtual bases where the complete object has them.  For each base subobject that has virtual
bases, the complete class has a **construction vtable**, `_Complete__5_offset_Base` (`_D__5_0_B`,
`_D__5_8_C` on the 65C64): the base's vtable, with the base's overriders and type info, its offsets
and headers measured from that subobject in that complete class.  In `_D__5_8_C` the `A` part's
offset to the top is -12 (-8 on the W65C816) and its slot holds `_A__f`, as `C` doesn't override
it (`#!case TestCPPObjectsConstructionVtables`).

The **VTT**, `_Class__4`, lists them: the class's own vtable; then, for each non-virtual base that
has virtual bases, its construction vtable and those of its own non-virtual bases with virtual
bases; then the same for each virtual base that has virtual bases.  `_D__4` is `_D__2`, `_D__5_0_B`,
`_D__5_8_C`.  The constructors and destructors of a class with virtual bases have two versions: the
complete object's, which makes the virtual bases and stores the class's own vtable, and the base
version, which is given a pointer to its entries in the VTT as a hidden argument after `this` and
stores the construction vtable it finds there in each vtable pointer.  Calls and labels are on
[Calling Conventions](calling.md) and [Names](names.md).

### Virtual calls

A virtual call loads the object's vtable pointer from its place in the object, loads the word at
4 × slot from it, and calls that address as a call through a function pointer, with `this` the
object (`#!case TestCPP816Classes`).  The address is the function's plain label, the entry for
callers that pass every argument on the stack ([Calling Conventions](calling.md)).  On the 65C64,
for a call of slot 2 through a pointer at `[1 + V]`:

```text
		cpy B, [[1 + V]]		; the vtable pointer
		cpy X, [8 + B]			; slot 2
		cpy A, X
		cpy X, [1 + V]			; this
		jsr A
```

On the W65C816 the arguments and `this` are pushed, then a return address, and the address loaded
from the vtable, less 1, is pushed for `rtl` to go to.  Where the optimiser can see which vtable an
object has, the call is made directly ([The IR](../design/ir.md)).

## Thunks

<!-- tests TestCPP65IRThunks TestCPP816Thunks -->

A thunk is a few instructions, written before a function, that change what the function is given
and then go to it.  Each is written once in a unit, after the unit's functions,
in a COMDAT section of its own with a global label, so the linker keeps one; one for a function
that only its unit can see (`static`, or in an unnamed namespace) is the unit's own.

### This-adjusting thunks

A secondary part's slot for one of the class's overrides, when the override's subobject isn't at
that part's place, holds a thunk that adds a constant to `this` and jumps to the override.  Its
label is the function's with `__t` and the amount subtracted (`_CC__G__t8`: `this` is moved back 8
bytes), or `__u` and the amount added, when the overrider's subobject is after the part's, as one in
a virtual base can be.  On the 65C64, `this` is in X:

```text
_CC__G__t8:
		add X, -8
		jmp _CC__G
```

On the W65C816 `this` is the last word pair pushed, above the 3 byte return address, and the thunk
adds to it where it is, then jumps on to the function's plain label:

```text
_CC__G__t6:
		.width (A, X), 16
		clc
		lda [S + 4]
		adc 0xfffa
		sta [S + 4]
		lda [S + 6]
		adc 0xffff
		sta [S + 6]
		jml _CC__G
```

The arguments stay where the caller pushed them (`#!case ThunkThrows` and
`#!case VirtualBaseThunkThrows` for thunks in a program built with exceptions).

### Covariant thunks

<!-- tests TestCPPObjectsCovariantThunk -->

An override whose result must be moved to be the overridden function's result, a pointer or
reference to a class whose base is at a nonzero offset in it, gets a thunk with the override's label
and `__CV` and the offset: `_R__Me__CV8` calls `R::Me` and adds 8 to what it returns unless it is
null.  The slot of the overridden function holds that thunk, or a this-adjusting thunk of it
(`_R__Me__CV8__t8`), and the override has a slot of its own that returns its own result
(`#!case DerivedCovariantAdjusted`, `#!case TestCPPObjectsCovariantThunk`).  A base reached through
a virtual base is at no fixed offset, and no thunk is made for it.

### Pointers to virtual member functions

A pointer to a virtual member function holds the address of a thunk that calls the function
through the object's vtable, so the call reaches the object's own override.  It is named for the
place of the vtable pointer in the function's class and the function's slot, `__vcall_p_s`, so
every class and unit shares one for the same pair.  On the 65C64, `__vcall_0_1` is:

```text
__vcall_0_1:
		cpy A, [0 + X]			; the vtable pointer, at 0 in this
		jmp [4 + A]				; slot 1
```

On the W65C816 the thunk saves D, makes room on the stack, reads `this` from where the caller
pushed it, loads the slot's address from the vtable, puts the address less 1 in place of its saved
words, restores D and S, and goes to the function with `rtl`, leaving the stack as the caller made
it.

### Calling a pointer to a member function

<!-- tests TestCPPObjectsNullMemberFunctionPointer -->

A pointer to a member function is two words ([Data Layout](data.md#pointers-to-members)): the
function's address and the amount added to the object's address to make its `this`.
`(object.*p)(arguments)` and `(pointer->*p)(arguments)` work out the object's address, add the
second word to it, and call the first word with that `this`, as a call through a function pointer
is made: every argument on the stack on the W65C816, and on the 65C64 `this` in X.  The object and
the pointer are worked out before the arguments.  A null pointer to a member function isn't
checked: nothing compares it with null before the call, so calling one goes to address 0
(`#!case TestCPPObjectsNullMemberFunctionPointer`).  C++14 leaves such a call undefined
([expr.mptr.oper] p6).

## Type information

<!-- tests TestCPP65GeneratorTypeNames TestCPP816TypeNames -->

Every type that `typeid`, `dynamic_cast`, a `throw` or a handler names, and every class that has a
vtable, has a type info: a table that is the [`std::type_info`] object `typeid` refers to.  The
compiler does [`std::type_info`]'s members itself where they are called, so Libc65's `<typeinfo>`
only declares them.

### A type info's words

<!-- tests TestCPPObjectsTypeInfoWords -->

| Offset | Holds |
|---|---|
| 0 | the address of the type's name, a string ending in a zero byte |
| 4 | the kind word |
| 8 | a class's entries, a pointer's pointee or a pointer to a member's two types |

The kind word's low byte is the kind.  A class's `sizeof` is in its bits 8 to 31, for `::delete`
through a base
([deallocation functions and sizes](casts-and-memory.md#deallocation-functions-and-sizes)); it is 0
for a class of 16MB or more. For a pointer and a pointer to a member, its bit 8 is set if what it
points to is `const`, and bit 9 if it is `volatile`.  After it a pointer's type info has the type
info of the type it points to, without its `const` and `volatile`; a pointer to a member's has the
member's type's type info then the class's; a class's has its entries; any other has nothing more
(`#!case TestCPPObjectsTypeInfoWords`).

| Kind | |
|---|---|
| 1 | a fundamental type |
| 2 | `std::nullptr_t` |
| 3 | a pointer |
| 4 | a pointer to a member |
| 5 | an array |
| 6 | a function |
| 7 | an enumeration |
| 8 | a class |

A class's entries are three words for each of its subobjects, the object itself first, then a zero
word.  Each entry is the subobject's class's type info, its offset in the object, and its flags:

| Bits | Flag |
|---|---|
| 0 | it is reached from the object through public bases only |
| 1 | it is a virtual base |
| 8 to 15 | 1 + the index of the virtual base it is or is in; 0 if none |
| 16 to 31 | in the first entry only, 1 + the class's vtable pointer's place; 0 for none |

A virtual base's index is its place among the class's virtual bases, in the order
[Data Layout](data.md#virtual-bases) lays them out.

The entries are the class, then each non-virtual base in the order written, each followed by its
own non-virtual bases the same way, then each virtual base once with its non-virtual bases.
`D` of the example above has, on the 65C64:

```text
_D__3:
		.long _D__3__Name
		.long 7176				; a class, 8, of 28 bytes: 8 + 28 * 256
		.long _D__3, 0, 65537	; D at 0: public, vtable pointer at 0
		.long _B__3, 0, 1		; B at 0
		.long _C__3, 8, 1		; C at 8 (6 on the W65C816)
		.long _A__3, 20, 259	; A at 20 (14): public, virtual, virtual base 0
		.long 0
```

(The listing writes one word a line.)  Exception handling reads the same entries to match a handler
([Exception Unwinding](unwinding.md)).

### Labels, and equality across units

<!-- tests TestCPPObjectsTypeInfoOrder TestCPPBasicTypeInfoOfUndefinedClass -->

A class's type info is `_Class__3`; any other type's is `_3` and the type's mangled name (`_3i` for
`int`, `_3PKc` for `const char*`).  The name string's label is the type info's with `__Name`.  Each
unit writes the ones it uses, each in its COMDAT section with a global label, and the linker keeps
one of each, so a type's type info has one address in the program.

A unit may name a class it only declares, as `typeid(D*)` does.  The type info it writes for `D` has
the name but neither the size nor the bases, so it is weak, and in no COMDAT section: the program
has the one of the unit that defines `D` if there is one, whichever is linked first
(`#!case TestCPPBasicTypeInfoOfUndefinedClass`).

The comparisons use those addresses (`#!case TestCPPObjectsTypeInfoOrder`):

- `typeid(T) == typeid(U)` compares the two addresses, and `!=` too.
- `before` compares them as unsigned numbers, an order that depends on the link.
- `hash_code` is the address as a [`size_t`], so on the W65C816 its low 16 bits, which two type
  infos 64 KB apart share.  Libc65's `<typeinfo>` doesn't declare `hash_code`, so a program that
  calls it is refused unless it declares [`std::type_info`] itself; C++14 declares it
  ([type.info]).

Some classes are the unit's own: another unit's class of the same name is another type
([basic.link] p4, p8).  [`CCPPClass::IsUnitClass`] says which:

- a class without a name, unless a `typedef` names it in a scope that isn't the unit's own
  ([Names](names.md#nested-and-local-classes));
- a lambda's closure, unless the lambda is in a function that units share;
- a class in an unnamed namespace, or nested in a class that is the unit's own;
- a class local to a function that is the unit's own, a `static` one say;
- a class template's instance with an argument that is the unit's own: a type, a template, or the
  address of a `static` variable or function.

Such a class's vtable, VTT and type info are local to the unit and aren't COMDAT, so the linker
keeps every unit's.  Two units that each have `namespace { struct Hidden; }` both label its tables
`__Unnamed0__Hidden__2` and `__Unnamed0__Hidden__3`, and each unit's objects use their own.  The
type info of any other type made of one, `Hidden*` or `void (*)(Hidden*)`, is local too
([`SCPP65Type::IsUnitType`]).  So `typeid` finds the two units' types different, and
`dynamic_cast` and a handler don't take one for the other
(`#!case TestCPPBasicUnnamedNamespaceAcrossUnits`).

`typeid` of a type or of an expression that isn't a glvalue of a polymorphic class is the type
info of its type, without a reference and without `const` or `volatile` at the top:
`typeid(int) == typeid(const int)`.  `typeid` of a glvalue of a polymorphic class reads its
object's: it loads the vtable pointer at the class's place and the type info word before the
part's functions (`p - 4`).  While an object is being constructed or destroyed its vtable pointers
hold its constructing class's vtable or construction vtable, so `typeid` gives that class
(`#!case VirtualBaseTypeidInConstruction`).  A null pointer's object (`typeid(*p)` of a null `p`)
throws [`std::bad_typeid`] in a program built with exceptions, through `___ThrowBadTypeid`, and
without them stops the program at `R_BadCast` (`#!case BadTypeid`).

### Names

<!-- tests TestCPPObjectsTypeInfoNames -->

`typeid(...).name()` is the type written as a program would write it: `int`, `unsigned char`,
`N::A`, `N::Box<double>`, `const char*`, `char* const*`, `int (*)[3]`, `void (*)(int)`,
`int N::A::*`, `std::nullptr_t`.  Each integer type has its own name as declared, whatever its
width: `long`, `signed char`, `char16_t`, `unsigned short`, `wchar_t*`
(`#!case TestCPP65GeneratorTypeNames`, `#!case TestCPP816TypeNames`).  C++14 leaves the name to
the implementation ([type.info] p9).  Some kinds of class have names no program can write
(`#!case TestCPPObjectsTypeInfoNames`):

| Class | Name |
|---|---|
| a lambda's closure | `<lambda>` |
| a class without a name | `<unnamed>` |
| a class in an unnamed namespace | `(anonymous namespace)::Hidden` |
| a local class | its own name only: `Local`, not `F()::Local` |

## dynamic_cast

<!-- tests TestCPP65IRDynamicCast TestCPP816DynamicCast TestCPP65IRDynamicCastUnits
TestCPP816DynamicCastUnits TestCPPObjectsDynamicCastArguments -->

`dynamic_cast<T*>(p)` is done in one of three ways:

- **To the class or a base of it**, accessible and not ambiguous, it is the conversion: a null
  pointer stays null and nothing is read from the object.
- **To `void*`**: a null pointer stays null; otherwise the vtable pointer at the class's place is
  loaded, and the offset to the top in its header (`p - 8`) is added to the vtable pointer's
  address, which gives the start of the whole object.
- **Any other** cast calls `R_DynamicCast`.

`R_DynamicCast` is written into each unit that casts, by the compiler and not by Libc65
([`CCPP65IRFrontEnd::DynamicCastRoutine`]), in a COMDAT section the linker keeps one of.  It is
called as a C++ function of four arguments, by its register entry
([Calling Conventions](calling.md)):

```text
void* R_DynamicCast(void* object, const void* from, const void* to, long place);
```

`object` is the pointer cast; `from` is the type info of its class (the static type) and `to` the
target class's; `place` is where a `from` is in a `to`, when `from` is a base of `to` exactly once,
publicly and through no virtual base, and -1 otherwise.  The fourth argument is 4 bytes on both
processors.  In `#!case TestCPP65IRDynamicCast`'s cast of a `CB*` to a `CC*` it is 8 on the 65C64
and 6 on the W65C816, and a cast from a `CA*` across to a `CB*` passes -1
(`#!case TestCPPObjectsDynamicCastArguments`).  The routine:

1. Gives null for a null `object`.
2. Reads the place of `from`'s vtable pointer from the first entry of `from`'s type info (bits 16 to
   31), loads the vtable pointer there, and with its header's two words finds the start of the
   whole object and the whole object's type info.
3. Goes through the whole object's entries.  An entry of `to` whose subobject, with `place` added,
   is `object` is the answer at once.  Otherwise the answer is the one entry of `to` found, if it is
   reached through public bases only, and if `object` is itself a public `from` in the whole object
   (an entry of `from` at its address, flagged public).  Two entries of `to`, or one that isn't
   public, give null.

So a cast down a single public path is found at once, a cast across to a sibling base works when
the whole object has one public subobject of the target (`#!case DynamicCastAccessAndAmbiguity`),
and a target that is an ambiguous base (`CBase` in `#!case TestCPP65IRDynamicCast`'s diamond)
gives null.

`dynamic_cast<T&>(x)` finds its object as `dynamic_cast<T*>(&x)` would.  If there is none it throws
[`std::bad_cast`] in a program built with exceptions, through `___ThrowBadCast`, and without them
stops the program at `R_BadCast` (`#!case DynamicCastReference`).

The search compares type info addresses only, and every unit's type info for a class is the same
one after linking, so a cast works whichever units wrote the class's vtable and type info and
whichever unit casts (`#!case TestCPP65IRDynamicCastUnits`, `#!case TestCPP816DynamicCastUnits`).
While an object is being constructed or destroyed, its vtable pointers hold the constructing
class's vtable or construction vtable, whose headers give that class's type info and offsets, so a
cast sees the object as that class (`#!case SpecialDynamicCastInConstructor`).

## Static local guards

<!-- tests TestCPP65GeneratorStaticLocalGuard TestCPPObjectsGuardReset TestCPP816SharedGuards
DclStaticReference* -->

A static local is data with a label of its own.  One whose type is a class, or a reference, or
whose initialiser isn't a constant, is made the first time its declaration is reached, and has a
guard.  The guard is labelled `G` and the static local's number and name (`G0_v`, for the object
`S0_v`), in zeroed data local to the unit.  It is one byte on the 65C64, and six on the W65C816
unless the static local is `thread_local` (below).  A `thread_local` one's object and guard are in
its thread's block on the W65C816, so each thread makes its own
([Start-up and Exit](startup.md#each-threads-own)).

A static local of a scalar type with a constant initialiser is in initialised data and has no
guard and no check.  A static local of a class type is guarded even when its initialiser is
constant (`static P p(3);` with a `constexpr` constructor): it is made the first time its
declaration is reached, on purpose.  C++14 has such an object constant initialised before its block
is first entered ([stmt.dcl] p4).  The difference shows only in the guard's test each time and in a
declaration reached again while the object is made.

The guard holds 0 before the object is made, 1 while it is being made and 2 once it is.  Reaching
the declaration:

1. 0: the guard is set to 1, the object is made, a class object whose class has a destructor is
   put on the exit list so it is destroyed when the program ends ([Start-up and Exit](startup.md)),
   and the guard is set to 2.
2. 2: nothing is done.
3. 1: the declaration has been reached again while its object is being made, by its own
   initialiser (`#!case TestCPP65GeneratorStaticLocalGuard`) or by an interrupt handler that runs
   while it is made.  The program stops at `R_RecursiveInit`.  C++14 leaves this undefined
   ([stmt.dcl] p4).

If the initialiser throws, the guard is set back to 0, and the next time the declaration is
reached the object is made again (`#!case StaticLocalRetried`, `#!case TestCPPObjectsGuardReset`).

On the 65C64 nothing makes the guard safe for threads: it has one.  On the W65C816, where a program
the kernal runs can have more ([`CCPPTarget::HasSharedGuard`]), a static local that isn't
`thread_local` has a guard of six bytes that records which thread is making the object: the state
byte, a byte of 0, then the maker's `__ThreadDelta`
([Start-up and Exit](startup.md#each-threads-own)), which is each thread's own.  The compiled code
still tests for 2 itself; any other value goes to the runtime's `R_GuardAcquire` (Libc65's
`IRW65C816Runtime-Common.asm`), which reads and writes the guard with interrupts held off, so no
other thread runs between its look and its change:

- 0: it takes the guard for this thread (1) and the object is made, then `R_GuardRelease` sets 2.
- 2: made, by another thread since the compiled code's test.
- Being made by this thread: the declaration reached again, as above; the program stops in
  `R_GuardAcquire`, as it does at `R_RecursiveInit` (`#!case TestCPP816SharedGuards`).
- Being made by another thread: the state becomes 3 and the thread sleeps on the guard (the kernal's
  wait on an address) until the maker's `R_GuardRelease`, or `R_GuardAbort` when the initialiser
  throws, wakes it, then looks again, as C++14 asks ([stmt.dcl] p4).

A `thread_local` static local keeps the byte guard: each thread has its own.

A static local that is a reference is data that holds the address of what it is bound to.  It is
bound the first time its declaration is reached and not again (`#!case DclStaticReferenceOnce`,
[`CCPP65IRFrontEnd::VariableStorage`]).  It may refer to:

- a global (`#!case DclStaticReference`);
- what a function returns (`#!case DclStaticReferenceCall`);
- a function (`#!case DclStaticReferenceFunction`) or an array (`#!case DclStaticReferenceArray`).

It may be named in a lambda (`#!case DclStaticReferenceLambda`), be a template's instance's or an
inline function's (`#!case DclStaticReferenceTemplate`), and be `thread_local`
(`#!case DclStaticReferenceThread`).

One bound to a temporary keeps it in static storage until the program ends:

- a number (`#!case DclStaticReferenceNumber`);
- an object (`#!case DclStaticReferenceObject`), one made from a list
  (`#!case DclStaticReferenceAggregate`), or one with a destructor
  (`#!case DclStaticReferenceDestroyed`);
- by an rvalue reference too (`#!case DclStaticReferenceRvalue`).

A static local of an inline function or a template's instance is one object in the whole
program: its object and its guard are labelled for the function (`_h__Fi__S0_w` and
`_h__Fi__G0_w`), global, in COMDAT sections (`#!case TestCPPObjectsGuardReset`).

## new[] and delete[]

<!-- tests TestCPPObjectsArrayCount -->

`new T[n]` keeps the count in front of the elements ([`CCPPBinder::KeepsArrayCount`]).  The count is
a 4 byte unsigned integer on both processors, the word before the first element.  The allocation
function is asked for `n × sizeof(T) + 4` bytes; the count is stored at the start of what it gives
and the result is 4 bytes after it.  An array placed at an address, `new (address) T[n]`, has no
count unless `T` is a class that has a destructor, or whose `operator delete[]` takes a size
(`#!case TestCPPObjectsArrayCount`).

Elements aligned to more than 4, an `alignas(8)` class's, have that many bytes in front of them
instead of 4 ([`CCPPBinder::ArrayCountBytes`]): the count is still the word before the first
element, and the bytes before it are unused, so the elements are aligned in memory that is.  For
such an array read 8 for the 4 that is asked for and given back below; the count is still read
from `p - 4` ([alignment](casts-and-memory.md#alignment)).

When `n × sizeof(T)`, with the count, is more than a [`size_t`] holds (16 bits on the W65C816,
32 on the 65C64), no allocation function is called and nothing is made: the result is null, or in a
program built with exceptions [`std::bad_array_new_length`] is thrown (`#!case BadArrayNewLength`).
An allocation function declared `noexcept` that gives null makes the result null and nothing is
made.

`delete[] p` reads the count from `p - 4`, destroys the elements last first, and gives `p - 4` to
`operator delete[]`: the class's own if it has one, with `n × sizeof(T) + 4` if it takes a size,
else the global one that does (`#!case NewArrayForms`).

`new T[n][m]` is laid out as an array of `n × m` elements, and its count is that many
(`#!case NewArrayOfArraysOrder`).

## Closures

<!-- tests TestCPPObjectsClosureFields -->

A lambda's closure is a class without a name.  Its fields are what it captures, in the order
captured: the captures written in the lambda's brackets in the order written, then what a default
capture (`=` or `&`) takes, in the order the body first uses it.  What each field is:

- a variable captured by copy: a field of its type (an init-capture's is its deduced type);
- a variable captured by reference: a reference field, 4 bytes;
- `this`: a pointer field.

On the 65C64 the closure is laid out as a class with those members
([Data Layout](data.md#class-layout)).  On the W65C816 it is not, on purpose: each field is at a
multiple of its size, up to 4, as on the 65C64, and not at the W65C816's even offsets.  `[c, l]`
with a `char c` and a `long l` is 8 bytes on both processors with `l` at 4, where a
`struct { char c; long l; }` is 6 bytes on the W65C816 (`#!case TestCPPObjectsClosureFields`).

A closure that captures nothing is
empty, 1 byte (`#!case LambdaClosureType`, `#!case LambdaCaptureTypes`).

The lambda's body is the closure's `operator()`, an inline member function, `const` unless the
lambda is `mutable`; the captures are read through its `this`.  A lambda that captures nothing has a
conversion to a pointer to a function, which gives the address of a static member function of the
closure, `__invoke`, with the same parameters and body (`#!case LambdaToFunctionPointer`); a generic
lambda's conversion gives its instance's (`#!case LambdaGenericConversion`).  A lambda in an inline
function or a template's instance has a closure named for that function, the same class in every
unit; any other lambda's closure is its unit's own.  The labels are on [Names](names.md).

## std::initializer_list

<!-- tests TestCPPObjectsInitializerListLayout DclStaticInitList* -->

A list in braces that initialises a `std::initializer_list<E>` is an array of `E`, which the
compiler makes and then fills the list from.  The compiler fills a class with two non-static data
members, no bases and no virtual functions: the first a pointer to the first element, the second
either their count (an integer) or a pointer past the last
([`CCPPDesugarings::InitializerListLayout`]).
Libc65's `<initializer_list>` has the pointer then a [`size_t`] count: 6 bytes on the W65C816 (the
count at 4, 16 bits) and 8 on the 65C64.  A program whose `std::initializer_list` is laid out any
other way is refused where a list would be made for it, and taken where none is
(`#!case TestCPPObjectsInitializerListLayout`).

The array is in the frame of the function that makes the list, each element copy initialised from
its expression without narrowing.  For a local list its elements live as long as the list; for
any other they are temporaries of the full expression (`#!case InitializerListForms`,
`#!case InitializerListObjectsDestroyed`, `#!case SupportInitializerList`).

The array of a `std::initializer_list` of static storage has static storage too, so it lives as long
as the list ([dcl.init.list] p6):

- a global's (`#!case DclStaticInitList`), a static local's (`#!case DclStaticInitListLocal`), and
  that of one that is a member of a global (`#!case DclStaticInitListMember`);
- a `constexpr` list is a constant, and its elements too (`#!case DclStaticInitListConstexpr`);
- elements with a destructor are destroyed when the program ends
  (`#!case DclStaticInitListDestroyed`);
- an element that is an aggregate keeps the temporaries its reference members are bound to
  (`#!case DclStaticInitListAggregates`).

## Objects of a class with a vtable

<!-- tests ObjectBesideVtable* -->

A vtable and a type information object are written when something first needs them, which may be in
the middle of an object's own bytes.  They are kept apart until those bytes are finished
([`CCPPUnitData::FlushClasses`]), so an object's data is never split.  That holds for:

- a global made by `D()` (`#!case ObjectBesideVtable`) or by a `constexpr` constructor
  (`#!case ObjectBesideVtableConstexpr`);
- one with default member initialisers, and an array of them
  (`#!case ObjectBesideVtableInitialised`);
- a `const` one and the data after it (`#!case ObjectBesideVtableConst`);
- a temporary used in a constant (`#!case ObjectBesideVtableConstant`);
- a static local (`#!case ObjectBesideVtableStaticLocal`);
- an array made partly at run time (`#!case ObjectBesideVtableRunTime`).

## Routines the compiler writes

The routines on this page are written into each unit that needs them, in COMDAT sections the linker
keeps one of, so no library is needed for them.  [Runtime Routines](runtime.md) has the rest.

| Routine | Called | Does |
|---|---|---|
| `R_Pure` | as a pure virtual function's vtable entry | stops, after [`std::terminate`] with exceptions |
| `R_BadCast` | without exceptions: a failed `dynamic_cast<T&>`, `typeid` of a null `*p` | stops |
| `R_RecursiveInit` | by a static local reached while it is being made | stops |
| `R_DynamicCast` | by a `dynamic_cast` that searches | gives the object as the target class, or null |
