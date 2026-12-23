## [`CMapLongTemplate`]

A sorted map from an int64 key to a D, the keys compared as numbers.  It is [`CMapPrimitiveTemplate`] with an
[`int64`] key, and Init and Read give the map [`CompareLong`], so the keys sort as signed numbers rather than by
their bytes.  Everything else, Get, Put, HasKey, Remove and the walk, is CMapPrimitiveTemplate's and
[`CMapBlock`]'s.  [`CMapIntTemplate`] is the same with an `int` key.

The Codabase keeps its records by [`OIndex`] in them ([`CIndexedMap`], [`CCodabaseVersions`], [`CWriteTransaction`],
[`CLockManager`]), and the compiler a scope's symbols by their names' numbers ([`CCPPScope`]).  [`CMapLongLong`] is
the form whose values are int64s.  Collection Choice lists it as a map for keys walked in order; anything else is
a [`CHashMapLongTemplate`], a drop-in for it.

A walk is in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapLongTemplate::Init`]

Initialises the map empty, its keys compared by [`CompareLong`], from [`gcSystemAllocator`] or pcMalloc.  Unlike
[`CMapIntTemplate::Init`], bOverwrite has no default.

- `bOverwrite`: whether Put replaces a key the map has; if not, Put logs an error and keeps the old value.

### [`CMapLongTemplate::Read`]

Reads a map [`CMapBlock::Write`] wrote, its keys compared by [`CompareLong`] as Init has them.  It initialises the map
itself, so the map mustn't have been Init'd.  It doesn't set whether Put overwrites ([`CMapBlock::ReadMapBlockHeader`]
leaves it as it was), so it isn't clear what a Put of a key already there does in a map read into an object never
Init'd.

[`CIndexedMap::InitIndices`] reads its descriptors this way when their file exists, and Inits the map when it
doesn't.

- Returns: false if the file couldn't be read, or a key or a value in it isn't its type's size
  ([`CMapTemplateTemplate::Read`]).
