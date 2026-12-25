## [`CHashMapPrimitiveTemplate`]

CHashMapTemplate with its key given by value: an integer, enum or pointer.  Each call takes the key K by value and
passes its address on to [`CHashMapTemplate`], which hashes it and copies its bytes into the map; the value V is
still given and returned by pointer.  It is to the hash map what [`CMapPrimitiveTemplate`] is to
[`CMapTemplateTemplate`].

Every function is written in the class, one line each, so each is inlined into its caller.  They hide the base's
forms of the same names, which take the key by pointer.  Init, Kill, ReInit, RemoveAt, Reserve, NumElements, GetKey,
GetValue, the data free callback, Write and Read are the base's, and so are the order of the entries and how long
a pointer to a value lasts.

The header declares two forms with the key's type fixed, each an empty class over this one:
[`CHashMapIntTemplate`]`<V>` has an [`int32`] key and [`CHashMapLongTemplate`]`<V>` an [`int64`] key.  They take the
places of [`CMapIntTemplate`] and [`CMapLongTemplate`] where the keys aren't walked in order.

Collection Choice lists it for any key that is an integer, an enum or a pointer.  The compiler keeps an enumerator's
value by the enumerator's address in one ([`CCPPEnums`]) and the headers read under `#pragma once`
([`CPPIncludes`]).

### [`CHashMapPrimitiveTemplate::Get`]

Finds the value of tKey.

- Returns: the value in its entry, or NULL if the map hasn't the key.  It lasts until the next Put or Remove.

### [`CHashMapPrimitiveTemplate::Put(K)`]

Finds the value of tKey, or adds the key with a new value, zeroed ([`CHashMapTemplate::Put(const K*)`]).  A value
already there is left as it is.

- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapPrimitiveTemplate::Put(K, const V*)`]

Makes tKey's value a copy of the V at pValue, whether the map had the key or not.

- Returns: false if there is no memory for a new entry.

### [`CHashMapPrimitiveTemplate::FindOrAdd`]

Finds the value of tKey, or adds the key with a new value, zeroed, and says which
([`CHashMapTemplate::FindOrAdd`]).

- `pbAdded`: gets whether the key was added, or NULL.
- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapPrimitiveTemplate::HasKey`]

Whether the map has tKey.

### [`CHashMapPrimitiveTemplate::Remove`]

Removes tKey and its value, handing the value to the map's data free callback first if it has one.  The entry that
was last takes the removed one's index.

- Returns: false if the map hadn't the key.

### [`CHashMapPrimitiveTemplate::Find`]

Finds tKey's entry.

- Returns: the entry's index, or `SIZE::NotFound` if the map hasn't the key.

### [`CHashMapPrimitiveTemplate::FindOrAddIndex`]

Finds tKey's entry, or adds one with a new value, zeroed, and returns its index
([`CHashMapTemplate::FindOrAddIndex`]).  Unlike the base's, its pbAdded has no default.

- `pbAdded`: gets whether the key was added, or NULL.
- Returns: the entry's index, or `SIZE::NotFound` if there is no memory for a new one.

## [`CHashMapIntTemplate`]

A hash map from an int32 key to a V, in place of CMapIntTemplate.  It is
[`CHashMapPrimitiveTemplate`]`<int32, V>` and adds nothing.  It has [`CMapIntTemplate`]'s Get, Put, HasKey and Remove
by key, but it isn't the same map:

- Init takes no overwrite: Put(K, const V*) always replaces a key's value, and Put(K) hands back the value a key
  already has.
- A new value is zeroed, where the sorted map leaves it uninitialised.
- It is walked by index, in the order the keys were added, not with an [`SMapIterator`] in the keys' order.
- A pointer to a value lasts only until the next Put or Remove, where the sorted map's lasts as long as its key.
- Its key is an [`int32`], the sorted map's an `int`; and the files the two write aren't each other's.

[`CLinePositionCache`] and [`CPositions`] find a row or a column by its coordinate in them.

## [`CHashMapLongTemplate`]

A hash map from an int64 key to a V, in place of CMapLongTemplate.  It is
[`CHashMapPrimitiveTemplate`]`<int64, V>` and adds nothing; it differs from [`CMapLongTemplate`] as
[`CHashMapIntTemplate`] differs from [`CMapIntTemplate`], except that both have [`int64`] keys.  Two numbers packed
into one key, `(file << 32) | line`, make a key for which no text is built, allocated or compared, which Collection
Choice names in place of a string map keyed by "file:line".  [`CImageFileDrive`] keeps a written sector's bytes by its
number in one, and the compiler uses it widely.
