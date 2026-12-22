## [`CHashMapString`]

A hash map from text to a V, which keeps its own copy of each key.  It is a [`CHashStringBase`] over a
[`CHashMapTemplate`] keyed by [`SHashText`]: the base copies each new key's text into the map and has the calls that
need only the key (Find, HasKey, Remove, RemoveAt, GetKey, FindOrAddIndex), and this class adds the ones that hand
back a value.  The caller's text needn't last, and needn't be terminated where a length is given.

Its parameters are V, then `SIZE`, then `HASH`, which isn't [`CHashMapTemplate`]'s order: here the size policy
comes before the hash.  `HASH` is [`SHashOfText`] unless named, which compares texts exactly;
[`SHashOfTextIgnoreCase`] takes ASCII letters in either case as alike, and [`SHashOfFileName`] either slash too.
With one of those the map keeps the spelling a key was first put with.

Otherwise it is as the hash map is.  The keys are in the order they were added, on every build, until one is
removed.  A pointer to a value lasts only until the next Put or Remove, though a key's text lasts until Kill or
ReInit.  A new value is zeroed.  Walking it is indexing: GetKey and GetValue from 0 to NumElements.

Collection Choice names it as the map for a key that is text, in place of [`CMapStringInt`] and the other sorted
maps: a look-up hashes the text once and compares it once, and no key is allocated apart.  It is used throughout:
StandardLib finds a built-in class's type by its name with one ([`CClasses`]), the compiler a module's symbols
([`CIRModule`]) and the HCP65 assembler its symbols, counted in [`lsize`] ([`CAsm65Symbols`]).
[`CDirectoryWatcher`] keeps its files' stamps by name with [`SHashOfFileName`].

It has no Write and Read, and unlike [`CMapStringBlock`] it takes an empty text as a key.

### [`CHashMapString::Get`]

Finds szKey's value.  The form without uiLength measures szKey, which must not be NULL.

- `szKey`: the text; it needn't be terminated when uiLength is given.
- `uiLength`: the text's length in characters.
- Returns: the value in its entry, or NULL if the map hasn't the key.

### [`CHashMapString::Put(const char*)`]

Finds szKey's value, or adds the key, its text copied, with a new value, zeroed (FindOrAdd).  A value already
there is left as it is.

- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapString::Put(const char*, const V*)`]

Makes szKey's value a copy of the V at pValue, whether the map had the key or not.  The bytes are copied over a
value already there, which isn't handed to the data free callback first.

- Returns: false if there is no memory for a new entry.

### [`CHashMapString::FindOrAdd`]

Finds szKey's value, or adds the key, its text copied, with a new value, zeroed, and says which
([`CHashStringBase::FindOrAddIndex`]).

- `szKey`: the text, which needn't be terminated.
- `uiLength`: the text's length in characters.
- `pbAdded`: gets whether the key was added, or NULL.  It is left true if the key's entry was made but its text
  couldn't be copied, when NULL is returned.
- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapString::GetValue`]

Returns the value of the entry at uiIndex, which isn't checked.  [`CHashStringBase::GetKey`] gives the same
entry's text.

### [`CHashMapString::SetDataFreeCallback`]

Sets what is handed each value as its key is removed, and each value left when the map is killed or
re-initialised ([`CHashMapTemplate::SetDataFreeCallback`]); NULL for nothing.  Nothing calls it.
