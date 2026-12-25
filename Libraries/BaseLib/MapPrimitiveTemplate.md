## [`CMapPrimitiveTemplate`]

CMapTemplateTemplate with its key given by value: an integer, enum or pointer.  Each call takes the key M by value
and passes its address on to [`CMapTemplateTemplate`], which copies its `sizeof(M)` bytes into the map.  The value
D is still given and returned by pointer.  [`CHashMapPrimitiveTemplate`] is the hash map's form of the same idea.

It has no Init of its own, so one used directly is Init'd as a [`CMapBlock`], whose keys are compared by their bytes
unless a compare is given: on a little-endian host a walk then isn't in the numbers' order.  The two forms over it
give the compare: [`CMapIntTemplate`] ([`CompareInt`]) and [`CMapLongTemplate`] ([`CompareLong`]).  Those, and
through them [`CMapIntInt`], [`CMapIntString`], [`CMapLongLong`] and the compiler's symbol tables ([`CCPPScope`]),
are what use it; TestBaseLib also tests it with a [`uint16`] key.

The Collection Choice page lists it as a map for keys walked in order; any other integer, enum or pointer key is a
[`CHashMapPrimitiveTemplate`].  What a walk gives, and how long a pointer into the map lasts, are as
[`CMapTemplateTemplate`] says.

### [`CMapPrimitiveTemplate::Get`]

Finds the value of iKey.

- Returns: the value where the map holds it, or NULL if the map hasn't the key.

### [`CMapPrimitiveTemplate::Put(M)`]

Makes a node for iKey with room for a D left uninitialised, for the caller to fill
([`CMapTemplateTemplate::Put(M*)`]).  A map Init'd to overwrite replaces a key it has; one that doesn't logs an
error and keeps the old value.

- Returns: the room for the value; NULL if the key is there already and the map doesn't overwrite, or the node
  couldn't be allocated.

### [`CMapPrimitiveTemplate::Put(M, D*)`]

Puts iKey in the map with a copy of the D psData points to, as Put(M) does.  If psData is NULL the value is left
uninitialised.

- Returns: false where Put(M) returns NULL.

### [`CMapPrimitiveTemplate::HasKey`]

Whether the map has iKey.

### [`CMapPrimitiveTemplate::Remove`]

Removes iKey and frees its node, telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key.
