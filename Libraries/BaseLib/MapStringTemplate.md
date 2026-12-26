## [`CMapStringTemplate`]

A sorted map from text to a D by value, not for new code (Collection Choice).  It is a [`CMapStringBlock`] whose values
are all `sizeof(D)` bytes: each call passes the size on and casts the value back to a D.  The key's text and the D are
copied into one node, so a D is kept by value; a map of pointers is a `CMapStringTemplate<CThing*>`, and what they
point at is the caller's.  Nothing is constructed or destructed: a D's bytes are copied in and freed with the node.

Its Get and its two Puts hide [`CMapStringBlock`]'s forms of those names, which take a size.  Init, Kill, Remove,
HasKey, Write, the choice of case and the walk are the base's, and the base's rules hold: a key is at most
[`MAX_KEY_SIZE`] bytes with its terminator, and an empty text can't be a key.

It is not for new code: the Collection Choice page names [`CHashMapString`]`<D>` in its place, which hashes a key once
and allocates no node for it.  It is kept where the keys are walked in order.  [`CMapStringPrimitive`] (and through it
[`CMapStringInt`]) and [`CMapStringIntAndPointer`] derive from it.  The Codabase keeps names in them ([`CCodabase`],
[`CCodabaseVersions`], [`CWriteSet`]), StandardLib its classes by name ([`CClasses`]), and the assembler's profiler its
functions and lines ([`CAsmProfile`]).

StandardLib's [`CMapStringUnknown`] holds a `CMapStringTemplate<CUnknown*>` and is the map's data free and data IO
callbacks.

A pointer Get or Put returns points into the key's node, and lasts until the key is removed or put again.  A walk
([`CMapBlock::StartIteration`]) is in the keys' order only while every key is in one of the map's arrays, as
[`CMapTemplateTemplate`] says.

### [`CMapStringTemplate::Get`]

Finds szKey's value ([`CMapStringBlock::Get`]).

- Returns: the value where the map holds it, or NULL if the map hasn't the key or szKey is NULL.

### [`CMapStringTemplate::Put(const char*)`]

Makes a node for szKey with room for a D left uninitialised, for the caller to fill
([`CMapStringBlock::Put(const char*, size)`]).  A map Init'd to overwrite replaces a key it has; one that doesn't
logs an error and keeps the old value.

- Returns: the room for the value; NULL if szKey is NULL or empty, too long, there already and the map doesn't
  overwrite, or the node couldn't be allocated.

### [`CMapStringTemplate::Put(const char*, D*)`]

Puts szKey in the map with a copy of the D psData points to, as Put(const char*) does.  If psData is NULL the value
is left uninitialised.

- Returns: false where Put(const char*) returns NULL.

### [`CMapStringTemplate::Read`]

Reads a map [`CMapStringBlock::Write`] wrote, as [`CMapStringBlock::Read`] does, but refuses a file in which a value
isn't `sizeof(D)` bytes.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, or a key or a value's size was refused.  The map holds nothing then and
  needn't be killed.
