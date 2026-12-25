## [`CVersion`]

A record as it was before a commit changed it, its name and data after it.  [`CCodabaseVersions::SaveRecord`]
allocates one as a single block: the CVersion, then the record's name with its terminating zero, then the record's
bytes.  The versions of one record are a chain, oldest first.  A version can also say that the record didn't exist
before the commit, for a record the commit added.

### [`CVersion::iValidUntil`]

The number of the commit that changed the record.  A read transaction sees this version if its snapshot is below
this number and not below the number of the version before it in the chain.

### [`CVersion::pcNext`]

The next version of the same record, made by a later commit, or NULL for the newest.

### [`CVersion::bExists`]

Whether the store held the record before the commit.  False for a record the commit added: a reader that finds this
version is told there is no such record.

### [`CVersion::iNameLength`]

How many chars the record's name has, not counting its zero.  0 for a record without a name, or one that didn't
exist.

### [`CVersion::uiDataSize`]

How many bytes the record had.  0 for a record that didn't exist.

### [`CVersion::GetName`]

Returns the record's name: the chars straight after the CVersion in memory, zero terminated.

### [`CVersion::GetData`]

Returns the record's bytes: the memory after the name's terminating zero.

## [`SNameVersion`]

The index a name had before a commit changed it.  A commit changes a name by adding a record with it or removing the
record that has it.  The versions of one name are a chain, oldest first, allocated by
[`CCodabaseVersions::SaveName`].

### [`SNameVersion::iValidUntil`]

The number of the commit that changed the name.

### [`SNameVersion::psNext`]

The next version of the same name, made by a later commit, or NULL for the newest.

### [`SNameVersion::oi`]

The index of the record that had the name before the commit, or [`INVALID_O_INDEX`] if no record had it.

## [`CCodabaseVersions`]

Old versions of records and names, kept while a read transaction needs them.  A read transaction
([`CReadTransaction`]) reads the store as it was at its snapshot, the number of the last commit when it began.  The
store itself only holds the newest of everything, so before a commit changes a record, the record as it is goes in
here, marked with the commit's number.

[`CCodabase`] holds one and drives it, always with its store mutex locked (nothing here locks):

- [`CCodabase::ApplyLocked`] calls SaveRecord before each record a commit changes, adds or removes, and SaveName for
  a name it adds, but only while a read transaction is open.
- The Codabase's snapshot reads ([`CCodabase::SnapshotGetLocked`] and its neighbours) call FindRecord and FindName
  first, and read the store when those find nothing.  That is the usual case: nothing has changed since the snapshot.
- [`CCodabase::RemoveOldVersions`] calls RemoveUpTo after each commit and each time a read transaction ends, with the
  oldest snapshot still open.

A reader with snapshot S uses the first version in a chain whose iValidUntil is greater than S: the record as it was
just before the first commit the reader mustn't see.

The versions are in memory only, each allocated with `#!text malloc`, and are not durable: no read transaction
survives a restart, so none are needed after one.  They grow while a read transaction stays open beside commits.

### [`CCodabaseVersions::mcRecords`]

The record chains: each index that has versions, to the oldest [`CVersion`] of its chain.

### [`CCodabaseVersions::mcNames`]

The name chains: each name that has versions, to the oldest [`SNameVersion`] of its chain.

### [`CCodabaseVersions::Init`]

Initialises the two maps, empty.

### [`CCodabaseVersions::Kill`]

Frees every version (RemoveUpTo with the highest number) and kills the two maps.

### [`CCodabaseVersions::SaveRecord`]

Keeps the record of index oi as pcStore holds it now, as the version valid until commit iValidUntil.  It must be
called before the commit changes the record.  It does nothing if the record already has a version for this commit,
so only the record as it was before the commit's first change is kept.

It reads the record and its name from the store in one read ([`CNamedIndexedData::GetWithName`]), into 2KB on the
stack, and reads a bigger record a second time into memory of its size.  A record the store doesn't hold is kept as
one that didn't exist.  The version goes at the end of the record's chain.  If the record has a name, SaveName keeps
the name's version too.

- `pcStore`: the store the record is read from.
- Returns: false, logging an error and keeping no version, if the store holds the record and it can't be read: the
  commit then fails, as open read transactions couldn't be given the record as it was.  It is false too, with an error
  logged, if there is no memory for the version, or for its name's (the record's own version is then kept).

### [`CCodabaseVersions::SaveName`]

Keeps the index szName has in pcStore now, as the name's version valid until commit iValidUntil, at the end of the
name's chain.  A name the store doesn't hold is kept with [`INVALID_O_INDEX`].  It does nothing if the name already
has a version for this commit.

- Returns: false, logging an error and keeping no version, if the name can't be looked for, as a node of the names
  can't be read, or there is no memory for the version: the commit then fails, as for SaveRecord.

### [`CCodabaseVersions::FindRecord`]

Looks for the version of the record of index oi that a reader with snapshot iSnapshot sees: the first in its chain
whose iValidUntil is greater than iSnapshot.

- Returns: the version, which may say the record didn't exist; NULL if the record hasn't changed since the snapshot,
  when the store's record is the one to read.

### [`CCodabaseVersions::FindName`]

Looks for the version of szName that a reader with snapshot iSnapshot sees, and sets poi to the index the name had
then, which is [`INVALID_O_INDEX`] if it had none.

- Returns: false if the name hasn't changed since the snapshot, when the store's name is the one to read; poi is then
  left alone.

### [`CCodabaseVersions::RemoveUpTo`]

Frees every version, of records and of names, whose iValidUntil is iOldestSnapshot or less, and takes the chains that
are left empty out of the maps.  No reader with that snapshot or a later one can use those versions.  An empty chain it
has no memory to list stays in its map as NULL, which the Find functions pass over and SaveRecord and SaveName put a new
version in place of.

- `iOldestSnapshot`: the lowest snapshot any open read transaction has, or the last commit's number if none is open.

### [`CCodabaseVersions::GetIndices`]

Adds to paoi every index that has a record version.  [`CCodabase::SnapshotIndices`] uses it to find the records
removed since a snapshot, which the store no longer lists.

- Returns: false if there was no memory for some of them.

### [`CCodabaseVersions::GetNames`]

Adds to paszNames every name that has a version.  [`CCodabase::SnapshotNames`] uses it to find the names removed
since a snapshot.

- Returns: false if there was no memory for some of them.

### [`CCodabaseVersions::NumVersions`]

Returns how many versions are kept, record versions and name versions together.  The tests check with it
([`CCodabase::NumVersions`]) that versions are kept only while a read transaction is open.
