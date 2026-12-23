## [`CMapIntTemplate`]

A sorted map from an int key to a D, the keys compared as numbers.  It is [`CMapPrimitiveTemplate`] with an `int`
key, and Init and Read give the map [`CompareInt`], so the keys sort as signed numbers rather than by their bytes.
Everything else, Get, Put, HasKey, Remove and the walk, is CMapPrimitiveTemplate's and [`CMapBlock`]'s.
[`CMapLongTemplate`] is the same with an [`int64`] key.

[`CMapIntInt`] and [`CMapIntString`] are forms of it with the value's type fixed.  StandardLib finds a class by its
type's number in one ([`CClasses`], [`CObjectSchema`]).  Collection Choice lists it as a map for keys walked in
order; anything else is a [`CHashMapIntTemplate`], which takes its place.

A walk is in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapIntTemplate::Init`]

Initialises the map empty, its keys compared by [`CompareInt`], from [`gcSystemAllocator`] or pcMalloc
([`CMapBlock::Init`]).

- `bOverwrite`: whether Put replaces a key the map has, true unless given; if not, Put logs an error and keeps the
  old value.

### [`CMapIntTemplate::Read`]

Reads a map [`CMapBlock::Write`] wrote, its keys compared by [`CompareInt`] as Init has them
([`CMapTemplateTemplate::Read`]).  It initialises the map itself, so the map mustn't have been
Init'd.  It doesn't set whether Put overwrites ([`CMapBlock::ReadMapBlockHeader`] leaves it as it was), so it isn't
clear what a Put of a key already there does in a map read into an object never Init'd.  Only TestBaseLib calls it.

- Returns: false if the file couldn't be read, or a key or a value in it isn't its type's size
  ([`CMapTemplateTemplate::Read`]).
