## [`CHashSetTemplate`]

A hash set of K, kept in the order added: CHashMapTemplate with no value.  It holds a [`CHashBlockBase`] whose
entries are a hash and a key and nothing else ([`SHashSetLayout`]), hashes each key inline with `HASH::Hash` and
passes the hash on, as [`CHashMapTemplate`] does.  `HASH` and `SIZE` mean what they mean there, and the block says
how the table is laid out.

A key's index is its place in the order added, until something is removed: a Remove moves the last key into the
removed one's place.  So a set also numbers its keys: FindOrAddIndex gives a key its number and GetKey gives the
key back, which is how [`CHashSetString`] interns texts.

Add answers whether a key is new, and Get hands back the key the set kept.  The kept key matters when two keys
that are equal by `HASH::Equals` aren't the same bytes: the compiler keeps each function type once this way, the
set's key a pointer to the type and its `HASH` reading the type ([`CCPP65Types`]).

A pointer to a key lasts only until the next Add or Remove.  There are no values, so there is no data free
callback: a key that owns memory is the caller's to free.  Collection Choice lists it for "only whether a key was
seen", in place of a map to bool.

### [`CHashSetTemplate::mcBlock`]

The hash table: the keys' entries and their slots.

### [`CHashSetTemplate::Init`]

Initialises the set empty.  It gives the block an entry's size and the key's offset and size ([`SHashSetLayout`]),
no value (a size of 0, at the entry's end), and the compare `HASH::Equals()` returns.  It allocates nothing until
the first Add or Reserve.  Init() allocates from [`gcSystemAllocator`].

- `pcMalloc`: the allocator for the entries and the table.

### [`CHashSetTemplate::Kill`]

Frees the entries and the table ([`CHashBlockBase::Kill`]).

### [`CHashSetTemplate::ReInit`]

Empties the set and frees its memory, keeping its allocator ([`CHashBlockBase::ReInit`]).

### [`CHashSetTemplate::Add`]

Adds a copy of the key pKey points to, unless the set has it.

- Returns: true if the key was added; false if the set had it already, or there was no memory for it.  The two
  aren't told apart: FindOrAddIndex tells them.

### [`CHashSetTemplate::Get`]

Finds the key the set keeps that is equal to the one pKey points to.

- Returns: the kept key in its entry, or NULL if the set hasn't one.

### [`CHashSetTemplate::HasKey`]

Whether the set has the key pKey points to.

### [`CHashSetTemplate::Remove`]

Removes the key pKey points to ([`CHashBlockBase::Remove`]).  The key that was last takes the removed one's index.

- Returns: false if the set hadn't the key.

### [`CHashSetTemplate::RemoveAt`]

Removes the key at uiIndex without looking it up ([`CHashBlockBase::RemoveAt`]).  The key that was last takes
uiIndex.  The index isn't checked.

### [`CHashSetTemplate::Find`]

Finds the key pKey points to.

- Returns: the key's index, or `SIZE::NotFound` if the set hasn't the key.

### [`CHashSetTemplate::FindOrAddIndex`]

Finds the key pKey points to, or adds a copy of it at the end ([`CHashBlockBase::Put`]).

- `pbAdded`: gets whether the key was added, or NULL.
- Returns: the key's index, or `SIZE::NotFound` if there is no memory for it.

### [`CHashSetTemplate::Reserve`]

Makes room for uiNumElements keys, so that neither the table nor the entries' memory grows again while that many
are added ([`CHashBlockBase::Reserve`]).

- Returns: false if there is no memory for them.

### [`CHashSetTemplate::NumElements`]

How many keys the set holds.

### [`CHashSetTemplate::IsEmpty`]

Whether the set holds no keys.

### [`CHashSetTemplate::GetKey`]

Returns the key at uiIndex, which isn't checked.  The key mustn't be changed in a way that changes its hash or
what it is equal to.

### [`CHashSetTemplate::Write`]

Writes the set: an entry's sizes, the number of keys and the entries' bytes ([`CHashBlockBase::Write`]).  It is
only for keys with no pointers in them.  Nothing in BaseLib or its tests calls it.

- Returns: false if a write failed.

### [`CHashSetTemplate::Read`]

Initialises the set and reads into it what Write wrote ([`CHashBlockBase::Read`]).  The set mustn't have been
Init'd: Read calls Init() itself, so the set allocates from [`gcSystemAllocator`], and one already initialised
would forget what it holds without freeing it.  Whether it succeeds or not, the set is initialised afterwards and
is to be killed.  Nothing in BaseLib or its tests calls it.

- Returns: false if the file couldn't be read, or was written by a set with another key or entry size.
