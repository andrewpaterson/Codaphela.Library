## [`CMapTemplateTemplate`]

A sorted map from an M to a D, both copied in, each key given by pointer.  It is a [`CMapBlock`] whose keys are all
`sizeof(M)` bytes and values all `sizeof(D)`: each call passes the sizes on, and casts the value back to a D.  Each
key and its value are copied into one allocation, a node, made from the map's allocator; the map's sorted array holds
pointers to the nodes.

It has no Init of its own: it is CMapBlock's.  [`CMapBlock::Init(bool)`] and the others without a compare compare the
keys by their bytes ([`MemCmp`]).  That finds equal keys, but a struct's padding bytes are compared too, and on a
little-endian host an integer's bytes don't sort as the number does.  The classes over it pass a compare:
[`CMapIntTemplate`] [`CompareInt`], [`CMapLongTemplate`] [`CompareLong`] and [`CMapPtrPtr`] [`ComparePtrPtr`].

Few use it directly: it is the base of [`CMapPrimitiveTemplate`], which gives the key by value, and of [`CMapPtrPtr`];
besides those only TestBaseLib's tests declare one.  The Collection Choice page lists it as a map for keys walked in
order, and a hash map for anything else ([`CHashMapTemplate`]).

A walk ([`CMapBlock::StartIteration`]) goes through the sorted array and then each holding array, each in the keys'
order.  So it is in the keys' order only while every key is in one array: no more than 256 put since Init, or none put
since the arrays were last merged ([`CMapBlock::Pack`], [`CMapBlock::Write`], or the fourth holding array filling).

A pointer Get or Put returns points into the key's node, and lasts until the key is removed or put again: a map that
overwrites frees the old node and makes a new one.  [`CMapBlock::Kill`] frees the nodes; a D needing more than its
bytes freed is the caller's, or a data free callback's ([`CMapBlock::SetDataFreeCallback`]).

### [`CMapTemplateTemplate::Get`]

Finds the value of the key psKey points to.

- Returns: the value where the map holds it, or NULL if the map hasn't the key.

### [`CMapTemplateTemplate::Put(M*)`]

Makes a node for the key psKey points to, with room for a D left uninitialised, for the caller to fill.  A map
Init'd to overwrite replaces a key it has; one that doesn't logs an error and keeps the old value.

- Returns: the room for the value; NULL if the key is there already and the map doesn't overwrite, or the node
  couldn't be allocated.

### [`CMapTemplateTemplate::Put(M*, D*)`]

Puts the key psKey points to in the map with a copy of the D psData points to, as Put(M*) does.  If psData is NULL
the value is left uninitialised.

- Returns: false where Put(M*) returns NULL.

### [`CMapTemplateTemplate::HasKey`]

Whether the map has the key psKey points to.

### [`CMapTemplateTemplate::Remove`]

Removes the key psKey points to and frees its node, telling the map's data free callback first if it has one.

- Returns: false if the map hadn't the key.

### [`CMapTemplateTemplate::PutInSorted`]

Makes a node at place iIndex of the sorted array, and hands back where its key and value go, for the caller to fill
([`CMapBlock::PutInSorted`]).  It is for loading a map whose header has been read ([`CMapBlock::ReadMapBlockHeader`]):
[`CMapObject::Load`] calls it, through its [`CMapPtrPtr`], for each saved key in order.  Nothing sorts what is put
this way, so the keys must go in the order the compare sorts them.

- `iIndex`: the place in the sorted array.  One just past the last adds a place; at any other the node takes the place
  of the one there, which is freed.
- `ppsKey`: gets where the key goes.
- `ppsData`: gets where the value goes.
- Returns: false if iIndex is further past the sorted array, or there isn't the memory.

### [`CMapTemplateTemplate::Read`]

Reads a map [`CMapBlock::Write`] wrote, as [`CMapBlock::Read(CFileReader*, DataCompare, CLifeInit<CMallocator>*)`]
does, but refuses a file in which a key isn't `sizeof(M)` bytes or a value `sizeof(D)`.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the map.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read or a size was refused.  The map holds nothing then and needn't be
  killed.
