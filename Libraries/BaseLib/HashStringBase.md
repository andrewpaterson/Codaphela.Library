## [`CHashStringBase`]

What CHashMapString and CHashSetString share: text keys copied into the map.  It holds a hash map or set whose key is
an [`SHashText`], a pointer and a length, and a stack of memory the texts are copied into.  A call takes a text,
makes an SHashText of it on the stack and looks that up; only when a key is new is its text copied, and the kept
key pointed at the copy.  `MAP` is a [`CHashMapTemplate`] or a [`CHashSetTemplate`] keyed by SHashText, and `SIZE`
its size policy; [`CHashMapString`] and [`CHashSetString`] are the two classes made from it.

Each call that takes a text has two forms.  One takes a C string and measures it; it must not be NULL.  The other
takes a length, and its text needn't be terminated, so a piece of a longer text can be looked up where it lies.  An
empty text is a key like any other.

The copies are terminated, so GetKey gives a C string.  They are kept in a [`CMemoryStackExtended`], in chunks of
2,048 bytes ([`HASH_MAP_STRING_CHUNK`]) unless Init is given another size; a text longer than a chunk gets a chunk
of its own.  The chunks come from `#!text malloc`, not from the allocator Init is given, which the entries and the
table use.

A key's text lasts until Kill or ReInit, even after the key is removed: Remove takes the entry out and leaves the
text.  So a map whose keys come and go keeps every text it was ever given until it is re-initialised, and a key
removed and put again is copied again.

The order of the keys, their indices and what a remove does to both are the map's ([`CHashBlockBase`]): a key's
index is its place in the order added until something is removed, when the last key takes the removed one's index.

It has no Write and Read: an entry holds a pointer to its text.

### [`CHashStringBase::mcMap`]

The hash map or set, keyed by [`SHashText`].  Each key points at its text in mcText.

### [`CHashStringBase::mcText`]

The keys' texts, each with its terminator, in no order to rely on: a short one goes in the room left at the end of an
earlier chunk.  FindOrAddIndex adds to it; only ReInit and Kill take anything out.

### [`CHashStringBase::Init`]

Initialises the map empty.  Init() allocates the entries and the table from [`gcSystemAllocator`], and keeps the
texts in chunks of 2,048 bytes.

- `pcMalloc`: the allocator for the entries and the table, not for the texts.
- `uiTextChunkSize`: how many bytes of text a chunk holds.

### [`CHashStringBase::Kill`]

Kills the map, then frees every chunk of text.  A pointer GetKey returned is dead after it.

### [`CHashStringBase::ReInit`]

Empties the map ([`CHashMapTemplate::ReInit`], [`CHashSetTemplate::ReInit`]) and gives the texts back
([`CMemoryStackExtended::Clear`], which keeps the first chunk for the texts to come).  A pointer GetKey returned is
dead after it.

### [`CHashStringBase::FindOrAddIndex`]

Finds szKey's entry, or adds one for it.  For a new key it then copies the text into mcText with a terminator and
points the entry's key at the copy; a map's new value is zeroed.  The form without uiLength measures szKey.

If the text can't be copied, it removes the entry again and fails.  A map with a data free callback has it called with
the entry's zeroed value, as it is for any key removed before a value was put with it.

- `szKey`: the text; it needn't be terminated when uiLength is given.
- `uiLength`: the text's length in characters.
- `pbAdded`: gets whether the key was added: false if there was no memory for it.  May be NULL.
- Returns: the key's index, or `SIZE::NotFound` if there is no memory for it.

### [`CHashStringBase::Find`]

Finds szKey's entry.  The form without uiLength measures szKey.

- Returns: the key's index, or `SIZE::NotFound` if the map hasn't the key.

### [`CHashStringBase::HasKey`]

Whether the map has szKey.  The form without uiLength measures szKey.

### [`CHashStringBase::Remove`]

Removes szKey's entry; its text stays in mcText.  The key that was last takes the removed one's index.  The form
without uiLength measures szKey.

- Returns: false if the map hadn't the key.

### [`CHashStringBase::RemoveAt`]

Removes the entry at uiIndex, which isn't checked; its text stays in mcText.  The key that was last takes uiIndex.
[`UpdateFileStamps`] removes the files that have gone this way, walking the indices from the last down.

### [`CHashStringBase::Reserve`]

Makes room for uiNumElements entries in the map's table and entries.  It reserves nothing for their texts.

- Returns: false if there is no memory for them.

### [`CHashStringBase::NumElements`]

How many keys the map holds.

### [`CHashStringBase::IsEmpty`]

Whether the map holds no keys.

### [`CHashStringBase::GetKey`]

Returns the text of the key at uiIndex, which isn't checked: the map's own copy, terminated.  It lasts until Kill
or ReInit, whatever is put or removed meanwhile.

### [`CHashStringBase::GetKeyLength`]

Returns the length of the key at uiIndex, which isn't checked, in characters, the terminator not counted.
