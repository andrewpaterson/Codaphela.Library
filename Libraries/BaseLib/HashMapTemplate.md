## [`SHashSetLayout`]

Where a hash set entry's key goes: after the hash, at its own alignment.  A hash table's entry starts with its
hash, a [`uint32`]; the key follows at the first offset its type may be at, and the entry is padded so that entries
can follow each other in an array.  [`CHashSetTemplate::Init`] asks it for the offsets it gives to
[`CHashBlockBase::Init`], and [`SHashMapLayout`] builds on it.  Its functions are static and work from `sizeof` and
`alignof` only, so the compiler folds each to a constant.

### [`SHashSetLayout::Align`]

Returns uiOffset rounded up to a multiple of uiAlignment, which must be a power of two.

### [`SHashSetLayout::KeyOffset`]

Returns where the key is in an entry: four bytes in, past the hash, rounded up to K's alignment.  So a key aligned
to 8 bytes is at 8, and the four bytes between are padding.

### [`SHashSetLayout::EntrySize`]

Returns a set entry's size: the key's offset and size, rounded up to the stricter of K's alignment and the hash's.

## [`SHashMapLayout`]

Where a hash map entry's key and value go: each after the last, aligned.  The key is where [`SHashSetLayout`] puts
it, after the hash; the value follows the key at the first offset V may be at.  [`CHashMapTemplate::Init`] asks it
for the offsets and the entry size it gives to [`CHashBlockBase::Init`].  An entry of a map from an `int` to an `int`
is 12 bytes; one from a pointer to a pointer on a 64 bit host is 24, four of them padding after the hash.

### [`SHashMapLayout::Align`]

Returns uiOffset rounded up to a multiple of uiAlignment ([`SHashSetLayout::Align`]).

### [`SHashMapLayout::KeyOffset`]

Returns where the key is in an entry, which is where a set's is ([`SHashSetLayout::KeyOffset`]).

### [`SHashMapLayout::ValueOffset`]

Returns where the value is in an entry: the key's offset and size, rounded up to V's alignment.

### [`SHashMapLayout::EntrySize`]

Returns a map entry's size: the value's offset and size, rounded up to the strictest alignment of K, V and the hash.

## [`CHashMapTemplate`]

A hash map from a K to a V, its entries kept in the order they were added.  It is the typed face of a
[`CHashBlockBase`]: each call hashes the key inline with `HASH::Hash`, passes the hash and the key's address on to
the block, and casts what comes back to a K or a V.  The block does the work, and says how the table is laid out and
what a remove does to the order.

Its four parameters:

- K is the key, given by pointer and copied in by its bytes.
- V is the value, kept in the entry beside the key.
- `HASH` says what a key hashes to and how two are compared.  The default, [`SHashOf`], is for a key whose bytes are
  all it is; a struct with padding, or a key that points at what it means ([`SHashText`]), needs its own.
- `SIZE` is [`SArrayNaturalSize`] (counted in [`size`]) or [`SArrayLargeSize`] ([`lsize`]); `Count` is its count
  type, and its `NotFound` what Find returns for no entry.

It is driven as the other collections are: Init, or Read in place of Init; then Put, Get and the rest; then Kill.
The entries are walked by index, from 0 to NumElements, with GetKey and GetValue: that is the order they were added
in until something is removed, on every build.  A Remove moves the last entry into the removed one's place, so a walk
that removes as it goes starts at the last index and works down, as [`DirectoryWatcher.cpp`] does.

A pointer to a key or a value lasts only until the next Put or Remove.  Something that must stay where it is is
allocated apart and kept as a pointer value.

A new value is set to zeros.  If V isn't trivially default constructible, its default constructor is then run in
place ([`CPostMalloc::PostMalloc`]), which is how a V with virtual functions gets its table; that is all the map
derives from [`CPostMalloc`] for.  Nothing is destructed: a value that owns memory is freed by the caller before the
map is killed, or by a [`CDataFree`] (SetDataFreeCallback).

[`CHashMapPrimitiveTemplate`] gives the key by value, and [`CHashMapString`] is a map of this over [`SHashText`]
that keeps the texts.  Used directly it maps pointers, structs and texts kept elsewhere: [`CWeakFroms`] maps a
weakly held object to what holds it, and the compiler's [`CDefineMap`] a name to its define.  Collection Choice
lists it for a key that is a struct, or text kept elsewhere.

There is no way to ask whether a Put may replace: Put always finds or adds, where [`CMapBlock`] can be told to
refuse a key it has.

### [`CHashMapTemplate::mcBlock`]

The hash table: the entries and their slots.  Init gives it the layout of an entry ([`SHashMapLayout`]) and the
key compare.

### [`CHashMapTemplate::Init`]

Initialises the map empty.  It gives the block an entry's size and the key's and value's offsets and sizes
([`SHashMapLayout`]), and the compare `HASH::Equals()` returns.  It allocates nothing until the first Put or
Reserve.  Init() allocates from [`gcSystemAllocator`].

- `pcMalloc`: the allocator for the entries and the table.

### [`CHashMapTemplate::Kill`]

Frees the entries and the table ([`CHashBlockBase::Kill`]), handing each value to the data free callback first if
there is one.

### [`CHashMapTemplate::ReInit`]

Empties the map and frees its memory, keeping its allocator and data free callback ([`CHashBlockBase::ReInit`]).
Each value is handed to the callback first if there is one.

### [`CHashMapTemplate::Get`]

Finds the value of the key pKey points to.

- Returns: the value in its entry, or NULL if the map hasn't the key.

### [`CHashMapTemplate::Put(const K*)`]

Finds the value of the key pKey points to, or adds the key with a new value, zeroed (FindOrAdd).  A value already
there is left as it is, so this is also how a value is fetched to be changed.

- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapTemplate::Put(const K*, const V*)`]

Makes the value of the key pKey points to a copy of the V at pValue, whether the key was there or not.  The bytes
are copied over a value already there: that value isn't handed to the data free callback first.

- Returns: false if there is no memory for a new entry.

### [`CHashMapTemplate::FindOrAdd`]

Finds the value of the key pKey points to, or adds the key with a new value, and says which.  A new value is zeroed
and, if V has a constructor to run, constructed in place.  It isn't an overload of Put because, in a map whose V is
`bool`, Put(pKey, &bValue) would then be this call.

- `pbAdded`: gets whether the key was added, or NULL.
- Returns: the value in its entry, or NULL if there is no memory for a new one.

### [`CHashMapTemplate::HasKey`]

Whether the map has the key pKey points to.

### [`CHashMapTemplate::Remove`]

Removes the key pKey points to and its value ([`CHashBlockBase::Remove`]).  The value is handed to the data free
callback first if there is one.  The entry that was last takes the removed one's index.

- Returns: false if the map hadn't the key.

### [`CHashMapTemplate::RemoveAt`]

Removes the entry at uiIndex, as Remove does, without looking its key up ([`CHashBlockBase::RemoveAt`]).  The entry
that was last takes uiIndex.  The index isn't checked.

### [`CHashMapTemplate::Find`]

Finds the entry of the key pKey points to.

- Returns: the entry's index, for GetKey, GetValue and RemoveAt, or `SIZE::NotFound` if the map hasn't the key.

### [`CHashMapTemplate::FindOrAddIndex`]

Finds the entry of the key pKey points to, or adds one for it, as FindOrAdd does, and returns its index rather than
its value.  [`CHashStringBase::FindOrAddIndex`] calls it and then points the new key at its copy of the text.

- `pbAdded`: gets whether the key was added, or NULL.
- Returns: the entry's index, or `SIZE::NotFound` if there is no memory for a new one.

### [`CHashMapTemplate::Reserve`]

Makes room for uiNumElements entries, so that neither the table nor the entries' memory grows again while that
many are added ([`CHashBlockBase::Reserve`]).

- Returns: false if there is no memory for them.

### [`CHashMapTemplate::NumElements`]

How many keys the map holds.

### [`CHashMapTemplate::IsEmpty`]

Whether the map holds no keys.

### [`CHashMapTemplate::GetKey`]

Returns the key of the entry at uiIndex, which isn't checked.  The key mustn't be changed in a way that changes its
hash or what it is equal to: the table wouldn't find it again.

### [`CHashMapTemplate::GetValue`]

Returns the value of the entry at uiIndex, which isn't checked.

### [`CHashMapTemplate::SetDataFreeCallback`]

Sets what is handed each value as its key is removed, and each value left when the map is killed or
re-initialised; NULL for nothing.  It is called after Init, which clears it.  TestBaseLib and [`CHashMapString`]'s
own SetDataFreeCallback are all that call it.

### [`CHashMapTemplate::Write`]

Writes the map: an entry's sizes, the number of entries and the entries' bytes ([`CHashBlockBase::Write`]).  It is
only for keys and values with no pointers in them.  Only TestBaseLib calls it.

- Returns: false if a write failed.

### [`CHashMapTemplate::Read`]

Initialises the map and reads into it what Write wrote ([`CHashBlockBase::Read`]).  The map mustn't have been
Init'd: Read calls Init() itself, which would forget, without freeing, what an initialised map holds.  So the map
always allocates from [`gcSystemAllocator`], and has no data free callback until one is set after.  The values are
the file's bytes: no constructor is run on them, so a V with virtual functions has whatever table address was
written.  Whether it succeeds or not, the map is initialised afterwards and is to be killed.

- Returns: false if the file couldn't be read, or was written by a map with other key, value or entry sizes.
