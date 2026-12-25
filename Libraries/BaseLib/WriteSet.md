## [`CWriteRecord`]

The change a write transaction makes to one record, its name after it.  A [`CWriteSet`] keeps one for each record the
transaction has added, changed or removed, in a map by index ([`CWriteSet::mcRecords`]).  The map's value is the
CWriteRecord followed by the record's name with its terminating zero.  The record's bytes are not in the map: a map
value's length is a [`size`], which is 16 bits on the W65C816, so they are a block of their own from `#!text malloc`.

[`CCodabase::ApplyLocked`] reads the records when the transaction commits.

### [`CWriteRecord::bRemoved`]

Whether the commit removes the record from the store.  A removed record has no name and no bytes here.

### [`CWriteRecord::bReplacesStored`]

Whether the transaction removed the stored record of this index and then added this one in its place.  The commit
then removes the stored record, with its name, before it adds this one, rather than changing the stored record's
bytes.

### [`CWriteRecord::iNameLength`]

How many chars the record's name has, not counting its zero; 0 for a record without a name.

### [`CWriteRecord::uiDataSize`]

How many bytes the record has.

### [`CWriteRecord::mpvData`]

The record's bytes, a block the write set allocated, or NULL when uiDataSize is 0.

### [`CWriteRecord::GetName`]

Returns the record's name: the chars straight after the CWriteRecord in the map's value, zero terminated.

### [`CWriteRecord::NumBytes`]

Returns the bytes of the change: an index, the name's chars and the record's bytes.  A removal's are the index alone,
so they are never 0.

### [`CWriteRecord::GetData`]

Returns mpvData, the record's bytes.

### [`CWriteRecord::FreeData`]

Frees the record's bytes and sets mpvData to NULL.  The write set calls it before it takes the record out of its map
or kills the map.

## [`CWriteSet`]

A write transaction's changes for one commit, with their locks and names.  A
[`CWriteTransaction`] allocates one as it begins and puts everything it does in it.  When the direct session starts a
commit without waiting for it ([`CWriteTransaction::StartCommit`]), the set is handed to the commit thread as it is,
and the session goes on with another.

It only keeps what it is told: the transaction locks the records, reserves the names and decides what is seen, and
[`CCodabase::ApplyLocked`] writes the changes to the store.

One thread changes it at a time.  Two threads may read its changes at once, as nothing that reads them changes the
maps.

### [`CWriteSet::mcRecords`]

The changes: each index added, changed or removed, to its [`CWriteRecord`] and name.  PutRecord and RemoveRecord
change it, and [`CCodabase::CommitWriteSet`] is given it to apply.

### [`CWriteSet::mcNames`]

The names added or removed: each to the index it now names, or to [`INVALID_O_INDEX`] for a name that was removed.

### [`CWriteSet::maszReserved`]

The names the transaction has reserved in the Codabase for this set, sorted.

### [`CWriteSet::mcLocked`]

The records the transaction has locked for this set: each index to the mode it holds.

### [`CWriteSet::muiRecordBytes`]

The bytes of the changes in mcRecords, each as [`CWriteRecord::NumBytes`] has it.  PutRecord adds a change's,
RemoveRecord takes them off, and ClearRecords sets it to 0, so asking for the total looks at no change.

### [`CWriteSet::Init`]

Initialises the set with no changes, names or locks.

### [`CWriteSet::Kill`]

Frees the changes, with their bytes, and the lists of names and locks.  It gives back no lock and no name: whoever took
them does ([`CWriteTransaction::ReleaseSet`]).

### [`CWriteSet::ClearRecords`]

Throws every change away: frees the records' bytes and empties mcRecords and mcNames.  The locks and the reserved names
stay listed.

### [`CWriteSet::GetRecord`]

Returns the set's change to the record of index oi, or NULL if it has none.

### [`CWriteSet::PutRecord`]

Sets the set's change to the record of index oi, replacing any it had.  It copies the bytes into a new block first,
since pvData may point into the change being replaced, puts the new change over the old one in mcRecords, with the name
after it, and then frees the old one's bytes.

- `bRemoved`: whether the change is a removal.
- `bReplacesStored`: whether the stored record is removed first, as [`CWriteRecord::bReplacesStored`] says.
- `szName`: the record's name, or NULL for none.  It must not point into the change being replaced.
- Returns: false, logged, if the block or the map entry couldn't be allocated; the old change is then as it was.

### [`CWriteSet::RemoveRecord`]

Takes the set's change to the record of index oi out of mcRecords and frees its bytes.

- Returns: false if it had no change to that record.

### [`CWriteSet::RemovesStored`]

Whether the set takes away the record that was stored at oi, and its name with it: its change there is a removal, or a
record added in the place of one removed.

### [`CWriteSet::GetRecords`]

Returns mcRecords, for a commit or a count to go through.

### [`CWriteSet::NumRecords`]

Returns how many records the set changes.

### [`CWriteSet::NumBytes`]

Returns muiRecordBytes, the bytes of the changes.

### [`CWriteSet::GetName`]

Returns where the index is that the set gives szName, or [`INVALID_O_INDEX`] there if it removed the name.

- Returns: NULL if the set doesn't change the name.

### [`CWriteSet::PutName`]

Notes in mcNames that szName names index oi from now on, or nothing if oi is [`INVALID_O_INDEX`].  A name the set
already changes takes the new index in place, which needs no memory.

- Returns: false, logged, if there is no memory to add the name; the set then doesn't change it.

### [`CWriteSet::RestoreName`]

Puts back what mcNames said of szName before a PutName, when the change to its record that goes with it couldn't be made
([`CWriteTransaction::AddLocked`], [`CWriteTransaction::RemoveLocked`]).  It can't fail, as it needs no memory.

- `bChanged`: whether the set changed the name before.  If not, it is taken out of mcNames.
- `oi`: the index the name had in the set then, when bChanged is true.

### [`CWriteSet::GetNames`]

Returns mcNames, for a count to go through.

### [`CWriteSet::GetChangedIndices`]

Adds to paoi the index of every record the set changes, those it removes too.

- Returns: false if there was no memory for some of them.

### [`CWriteSet::GetChangedNames`]

Adds to paszNames every name the set adds or removes.

- Returns: false if there was no memory for some of them.

### [`CWriteSet::GetLocked`]

Returns the mode the set lists index oi as locked in, or [`LM_None`].

### [`CWriteSet::PutLocked`]

Lists index oi as locked in mode eMode, in place of the mode it was listed with.  An index listed with LM_None isn't
locked: its place is kept for a lock that is asked for.

- Returns: false if there is no memory to list a new index.

### [`CWriteSet::HasReserved`]

Whether szName is in maszReserved.

### [`CWriteSet::AddReserved`]

Adds szName to maszReserved, unless it is there.

- Returns: false if there is no memory to add it.

### [`CWriteSet::GetReserved`]

Returns maszReserved, the names reserved, in order.

### [`CWriteSet::StartLocked`]

Puts the first index in mcLocked in poi, and sets psIterator to it for IterateLocked.  An index listed with LM_None is
given too.

- Returns: false if none is listed.

### [`CWriteSet::IterateLocked`]

Moves psIterator to the next index in mcLocked and puts it in poi.

- Returns: false if there are no more.

### [`CWriteSet::ClearResources`]

Empties mcLocked and maszReserved, once what they listed has been given back.

### [`CWriteSet::FreeRecords`]

Frees the bytes of every change.  The changes themselves stay in mcRecords, with NULL bytes, until it is emptied or
killed.
