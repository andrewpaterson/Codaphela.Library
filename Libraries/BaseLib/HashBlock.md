## [`CHashBlockBase`]

A hash table of entries of one size, kept in the order they were added.  It is the untyped part of every hash map
and set: it knows an entry's size and where in the entry the key and the value are, and nothing of what they are.
[`CHashMapTemplate`] and [`CHashSetTemplate`] each hold one, work out the layout ([`SHashMapLayout`],
[`SHashSetLayout`]), hash the key inline and pass the hash in with every call; the text maps ([`CHashMapString`],
[`CHashSetString`]) are over those.

Its code is compiled once, in [`HashBlock.cpp`], for each of the two size policies: [`CHashBlock`] counts in [`size`]
([`SArrayNaturalSize`]) and [`CHashLargeBlock`] in [`lsize`] ([`SArrayLargeSize`]).  `Count` is the policy's count
type.  The templates hold a `CHashBlockBase<SIZE>`, not either class by name.

It keeps two blocks of memory, both from the allocator Init is given:

- The entries, in one array in the order they were added.  An entry is its hash (a [`uint32`], first), its key and
  its value.  Walking the map is indexing the array from 0 to NumElements, and an entry's index is its own until
  something is removed.  The array starts with room for 8 entries and doubles.  It is copied to the new block, not
  reallocated, so a Put that can't get the memory leaves the entries as they were.
- The table of slots, a power of two long.  A slot holds an entry's index plus one, or 0 when it is empty.  A key's
  slot is found by linear probing from the hash's low bits.  The table starts at 16 slots, is never more than half
  full, and doubles when another entry would make it so.  The entries are placed again from their kept hashes, so no
  key is hashed or read again.

A look-up compares an entry's kept hash first, and its key only when the hashes are equal.  Keys are equal when
their bytes are, unless Init is given a [`HashEquals`], which then decides.  The caller's hash is trusted: two calls
for one key must pass the same hash.

Removing an entry leaves no gap in either block.  In the table the slots after it are moved back as far as their
entries' home slots allow, so that no probe stops short of its entry; in the array the last entry is copied into
the removed one's place.  So after a remove the order is no longer the order added, and the entry that was last has
the removed one's index.

A pointer to an entry, its key or its value lasts only until the next Put or Remove: a Put may move the array, and a
Remove moves the last entry.  The memory is given back by ReInit and Kill, not as entries are removed.

Where [`size`] is 16 bits (the W65C816), a natural block holds at most [`MAX_SIZE`] bytes of entries and at most a
quarter of [`MAX_SIZE`] entries (Fits); a Put past either fails as it does with no memory.  On the hosts nothing is
checked.

Nothing is constructed or destructed.  A value that owns memory is the caller's to free, or a [`CDataFree`]'s
(SetDataFreeCallback), which is handed each value as its entry is removed and each value left at ReInit and Kill.
It is handed the value itself; [`CMapBlock`]'s is handed the node.

### [`CHashBlockBase::mpuiEntries`]

The entries' block: room for muiAllocatedEntries entries of muiEntrySize bytes each, the first muiNumEntries of them
in use, in the order added.  It is NULL until the first Put, Reserve or Read needs it, and after ReInit.

### [`CHashBlockBase::muiNumEntries`]

How many entries the block holds.  Put adds one and RemoveAt takes one off; Read sets it to the file's count.

### [`CHashBlockBase::muiAllocatedEntries`]

How many entries mpuiEntries has room for.  GrowEntries sets it and FreeEntries sets it to 0.

### [`CHashBlockBase::muiEntrySize`]

An entry's size in bytes: the hash, the key, the value and any padding between and after them.  Init sets it.

### [`CHashBlockBase::mauiSlots`]

The table: muiNumSlots slots, each an entry's index plus one, or 0 for an empty slot.  It is NULL until the first
Put, Reserve or Read makes it (Grow), and after ReInit.

### [`CHashBlockBase::muiNumSlots`]

How many slots the table has: 0, or a power of two that is at least twice muiNumEntries.  HomeSlot and the probes
use it less one as a mask.

### [`CHashBlockBase::muiKeyOffset`]

Where the key is in an entry, in bytes from the entry's start.  Init sets it.

### [`CHashBlockBase::muiKeySize`]

The key's size in bytes.  Put copies this many bytes of a new key in, and KeysEqual compares this many when there is
no mfEquals.

### [`CHashBlockBase::muiValueOffset`]

Where the value is in an entry, in bytes from the entry's start.  GetValue adds it to the entry's address.  A set,
which has no value, gives its entry size here ([`CHashSetTemplate::Init`]).

### [`CHashBlockBase::muiValueSize`]

The value's size in bytes, or 0 for a set.  It is read for two things only: with 0 the data free callback is never
called, and Write and Read put it in the file and check it.

### [`CHashBlockBase::mfEquals`]

The function that says whether the key asked about is the key kept in an entry, or NULL for keys that are equal
when their bytes are.  Init sets it; the templates pass what their `HASH::Equals()` returns.

### [`CHashBlockBase::mpcDataFree`]

What is handed each value as it is removed or the block is emptied, or NULL for nothing.  Init sets it to NULL and
SetDataFreeCallback sets it, so the callback is given after Init.

### [`CHashBlockBase::_Init`]

Sets every field to 0 or NULL, the allocator too.  It allocates nothing, and leaves the block unable to hold
anything until Init is called.  Nothing calls it.

### [`CHashBlockBase::Init`]

Initialises the block empty, for entries of the layout given.  It allocates nothing: the first Put or Reserve does.
The form without pcMalloc allocates from [`gcSystemAllocator`].  It clears the data free callback.

- `pcMalloc`: the allocator for the entries and the table.
- `uiEntrySize`: an entry's size in bytes, the hash's four first.
- `uiKeyOffset`: where the key is in an entry.
- `uiKeySize`: the key's size.
- `uiValueOffset`: where the value is in an entry.
- `uiValueSize`: the value's size, 0 for a set.
- `fEquals`: compares the key asked about with an entry's, or NULL to compare their bytes.

### [`CHashBlockBase::Kill`]

Hands each value to the data free callback if there is one (FreeValues), frees the entries and the table, and
forgets the allocator.

### [`CHashBlockBase::ReInit`]

Empties the block and frees its memory, as Kill does, but keeps the allocator, the layout, the key compare and the
data free callback, so that it can be put into again without an Init.

### [`CHashBlockBase::Find`]

Finds the entry with the key pvKey points to.  With no table yet it finds nothing; otherwise it probes (FindSlot).

- `uiHash`: the key's hash, as the map's `HASH::Hash` gives it.
- Returns: the entry's index, or the policy's `NotFound` ([`ARRAY_ELEMENT_NOT_FOUND`],
  [`ARRAY_LARGE_ELEMENT_NOT_FOUND`]) if no entry has the key.

### [`CHashBlockBase::Get`]

Finds the value of the key pvKey points to (Find).

- `uiHash`: the key's hash.
- Returns: the value in its entry, or NULL if no entry has the key.  For a set it is the address just past the
  entry, which is no value.

### [`CHashBlockBase::Put`]

Finds the entry with the key pvKey points to, or adds one for it.  A new entry goes at the end of the array: the
table is grown first if another entry would make it more than half full (Grow), then the array (GrowEntries); the
whole entry is set to zeros, and the hash and a copy of the key are put in it.  So a new value is all zeros, for the
caller to fill.  An entry found is left as it is.

If the array can't be grown after the table was, the table stays grown; the entries are as they were.

- `uiHash`: the key's hash.
- `pvKey`: the key, muiKeySize bytes of it.
- `pbAdded`: gets whether the entry is new, or NULL.  It gets false when the Put fails.
- Returns: the entry's index, or the policy's `NotFound` if there is no memory for it or it doesn't fit (Fits).

### [`CHashBlockBase::Remove`]

Finds the entry with the key pvKey points to and removes it (RemoveAt).

- `uiHash`: the key's hash.
- Returns: false if no entry has the key.

### [`CHashBlockBase::RemoveAt`]

Removes the entry at uiIndex.  It hands the value to the data free callback first, if there is one and entries have
values.  Then it finds the entry's slot by probing from its home slot and empties it (RemoveSlot), copies the last
entry over the removed one and points the last entry's slot at its new index, and counts one entry fewer.  The entry
that was last now has uiIndex; the others keep theirs.

It doesn't check uiIndex: one that is no entry's reads past the entries, and its probe may never end.

### [`CHashBlockBase::Reserve`]

Makes room for uiNumElements entries in the table and in the array, so that neither grows again while that many are
added.  It never makes either smaller.

- Returns: false if that many don't fit (Fits) or there is no memory; the table may have grown all the same.

### [`CHashBlockBase::NumElements`]

How many entries the block holds.

### [`CHashBlockBase::IsEmpty`]

Whether the block holds no entries.

### [`CHashBlockBase::GetHash`]

Returns the hash kept in the entry at uiIndex, which isn't checked.  RemoveAt, RemoveSlot and Rebuild place entries
by it.

### [`CHashBlockBase::GetEntry`]

Returns the entry at uiIndex, its hash first.  The index isn't checked.  Nothing calls it.

### [`CHashBlockBase::GetKey`]

Returns the key in the entry at uiIndex.  The index isn't checked.

### [`CHashBlockBase::GetValue`]

Returns the value in the entry at uiIndex.  The index isn't checked.

### [`CHashBlockBase::GetEntrySize`]

Returns an entry's size in bytes.  Nothing calls it.

### [`CHashBlockBase::NumSlots`]

Returns how many slots the table has, 0 before the first entry.  Nothing calls it.

### [`CHashBlockBase::SetDataFreeCallback`]

Sets what is handed each value as its entry is removed (RemoveAt) and each value left when the block is emptied
(ReInit, Kill, and Read, which empties it first); NULL for nothing.  It is called after Init, which clears it.  The
callback gets the value's address in its entry.

### [`CHashBlockBase::Write`]

Writes the entry size, the key size, the value size and the number of entries, four bytes each, then the entries'
bytes as they are in memory, in order.  The table isn't written.  So it is only for keys and values whose bytes are
all they are: a pointer written is an address read back.

- Returns: false if a write failed.

### [`CHashBlockBase::Read`]

Replaces the entries with those Write wrote, and makes the table again from their hashes (Grow).  Init must have been
called first, with the layout the written block had: the three sizes in the file are checked against it.  It empties
the block (ReInit) before it reads the entries, and grows as it reads them, since the count may be a damaged file's.
The hashes are taken from the file, not worked out again, and nothing checks that two entries haven't the same key.

- Returns: false if a read failed, the sizes differ, the entries don't fit (Fits) or there is no memory.  The block is
  then empty, unless the sizes were wrong or the count too large, when it is as it was.

### [`CHashBlockBase::Entry`]

Returns the address of the entry at uiIndex: mpuiEntries plus uiIndex times muiEntrySize.  Nothing is checked.

### [`CHashBlockBase::GrowEntries`]

Makes room in the array for uiNumEntries entries, if there isn't already.  It allocates twice the room there was (8
at first), doubled again until it is enough, and where [`size`] is 16 bits no more than fits in [`MAX_SIZE`] bytes.
If that can't be allocated it tries for uiNumEntries exactly.  The entries are copied into the new block and the old
one freed.

- Returns: false if that many don't fit (Fits) or neither allocation worked; the entries are then as they were.

### [`CHashBlockBase::FreeEntries`]

Frees the entries' block and sets the counts of entries held and allocated to 0.  It doesn't touch the table: Kill and
ReInit free that themselves.

### [`CHashBlockBase::HomeSlot`]

Returns the slot a hash's probing starts at: the hash's low bits, as many as index the table.  There must be a
table.

### [`CHashBlockBase::FindSlot`]

Probes for the key pvKey points to: from the hash's home slot, slot by slot and round the table's end, until it
comes to an empty slot or to an entry with the same hash and an equal key (KeysEqual).  There must be a table, and it
ends because the table is never full.

- Returns: the slot holding the key's entry, or the empty slot where it would go.

### [`CHashBlockBase::KeysEqual`]

Whether the key asked about is the key kept in an entry.  With an mfEquals it returns what that says.  Without one
it compares the keys' bytes: keys of 8 or of 4 bytes as one number, any other size with the policy's compare.

- `pvKey`: the key the caller asked about.
- `pvEntryKey`: the key in the entry.

### [`CHashBlockBase::Fits`]

Whether uiNumElements entries, and a table for them, can be counted by the policy.  For a policy that doesn't check
sizes (every one on the hosts) it is always true.  Where [`size`] is 16 bits, a natural block's entries must take no
more than [`MAX_SIZE`] bytes, and there must be no more than [`MAX_SIZE`] over four of them (a slot is two bytes and
the table at least twice the entries).

### [`CHashBlockBase::Grow`]

Makes the table big enough to be at most half full with uiNumElements entries in it: 16 slots at first, doubled
until it is.  It allocates the new table, frees the old one and places every entry again (Rebuild).  A table already
big enough is left alone.

- Returns: false if that many don't fit (Fits) or the table couldn't be allocated; the old table is then kept.

### [`CHashBlockBase::Rebuild`]

Empties every slot, then gives each entry, in the array's order, the first empty slot from its hash's home slot.  No
key is compared or hashed: the hashes are the ones kept.

### [`CHashBlockBase::RemoveSlot`]

Empties uiSlot and closes the gap in its run of filled slots.  It goes on through the slots after it until an empty
one, and moves an entry's slot back into the gap, the gap moving to where it was, unless that would put it before
its home slot.  So every entry is still reached by probing from its home slot, and no slot is left marked as
removed.

### [`CHashBlockBase::FreeValues`]

Hands every entry's value to the data free callback, in order, if there is a callback and entries have values.  It
frees nothing itself.  Kill and ReInit call it before they free the entries.

## [`CHashBlock`]

A CHashBlockBase counted in size, as a class that can be declared ahead.  It is
`CHashBlockBase<`[`SArrayNaturalSize`]`>` and adds nothing: its entries and slots are counted in [`size`], so on the
W65C816 it holds at most [`MAX_SIZE`] bytes of entries.  It is a class, not a typedef, so that a header can declare
it without including this one.  Nothing uses the name: [`CHashMapTemplate`] and [`CHashSetTemplate`] hold the
template itself, with their own `SIZE`.

## [`CHashLargeBlock`]

A CHashBlockBase counted in lsize, as a class that can be declared ahead.  It is
`CHashBlockBase<`[`SArrayLargeSize`]`>` and adds nothing: its entries and slots are counted in [`lsize`], for a table
that may pass 64KB on the W65C816.  Like [`CHashBlock`] it is a class so that it can be declared ahead, and nothing
uses the name.
