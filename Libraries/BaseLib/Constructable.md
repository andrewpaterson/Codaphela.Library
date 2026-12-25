## [`_CForceVirtualSuper1`]

The first of the two empty bases that force multiple inheritance.  [`CConstructable`] derives from it and from
[`_CForceVirtualSuper2`], and nothing else uses it.  It has one virtual function so that it has a virtual function
table, which makes it a real base and not an empty one the compiler can fold away.

### [`_CForceVirtualSuper1::_ForceVirtual1`]

Does nothing.  It is private and nothing calls it: it is here to give the class a virtual function table.

## [`_CForceVirtualSuper2`]

The second of the two empty bases that force multiple inheritance.  It is the same as [`_CForceVirtualSuper1`] under
another name, so that [`CConstructable`] has two bases.

### [`_CForceVirtualSuper2::_ForceVirtual2`]

Does nothing.  It is private and nothing calls it: it is here to give the class a virtual function table.

## [`CConstructable`]

A class that can say its name and its size.  A class derived from it writes [`CONSTRUCTABLE`] with its own name in
its body, which defines ClassName and ClassSize as overrides and a static StaticClassName beside them.  The name is
how an object's class is kept in a file and an object of it made again: [`CMallocators`] and [`CDataOrderers`] keep
their kinds by ClassName, and make the local mallocator or the orderer a file names with [`CConstructors::Construct`].
StandardLib's [`CUnknown`] is a CConstructable, so every object there has both.

It derives from two classes that hold nothing but a virtual function each ([`_CForceVirtualSuper1`] and
[`_CForceVirtualSuper2`]).  The header's reason is to always force virtual multiple inheritance style function calls:
every class under it is then one of multiple inheritance, so a pointer to a member function of any of them has the
one size and form.

The header's macros:

- [`CONSTRUCTABLE`] is for a class derived from CConstructable, and [`CONSTRUCTABLE_MACRO`] for one whose name is
  itself a macro, which is expanded before it is made into the string.
- [`NAMED_CLASS`] gives the same three functions, not as overrides, to a class that isn't a CConstructable: a value
  type such as [`CChars`].
- [`DESTRUCTABLE`] gives a class a destructor that calls its Kill.  It is written on every class that needs one: a
  destructor on a base class would call only the base class's Kill.

### [`CConstructable::ClassName`]

Returns the class's name as written in its [`CONSTRUCTABLE`], the name of the object's own class and not of the
type it is held as.

### [`CConstructable::ClassSize`]

Returns the size in bytes of the object's own class, `#!text sizeof` of the name in its [`CONSTRUCTABLE`].
[`CConstructors::Add`] takes it as how many bytes of an object to keep.
