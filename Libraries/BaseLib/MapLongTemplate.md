## [`CMapLongTemplate`]

A sorted map from an int64 key to a D, the keys compared as numbers.  It is [`CMapPrimitiveTemplate`] with an
[`int64`] key, and Init and Read give the map [`CompareLong`], so the keys sort as signed numbers rather than by
their bytes.  Everything else, Get, Put, HasKey, Remove and the walk, is CMapPrimitiveTemplate's and
[`CMapBlock`]'s.  [`CMapIntTemplate`] is the same with an `int` key.

The Codabase keeps what it holds by [`OIndex`] in them ([`CIndexedMap`], [`CCodabaseVersions`], [`CWriteSet`],
[`CLockManager`]), and the compiler a scope's symbols by their names' numbers ([`CCPPScope`]).  [`CMapLongLong`] is the
form whose values are int64s.  The Collection Choice page lists it as a map for keys walked in order; anything else is
a [`CHashMapLongTemplate`], a drop-in for it.

A walk is in the keys' order only while every key is in one of the map's arrays, as [`CMapTemplateTemplate`] says.

### [`CMapLongTemplate::Init`]

Initialises the map empty, its keys compared by [`CompareLong`], from [`gcSystemAllocator`] or pcMalloc.  Unlike
[`CMapIntTemplate::Init`], bOverwrite has no default.

- `bOverwrite`: whether Put replaces a key the map has; if not, Put logs an error and keeps the old value.

### [`CMapLongTemplate::Read`]

Reads a map [`CMapBlock::Write`] wrote, its keys compared by [`CompareLong`] as Init has them.  It initialises the map
itself, so the map mustn't have been Init'd.  The file doesn't say whether Put overwrites, so a map read always does,
even if the one written refused a key it had.

[`CIndexedMap::ReadDescriptors`] reads its descriptors' file this way.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, or a key or a value in it isn't its type's size
  ([`CMapTemplateTemplate::Read`]).
