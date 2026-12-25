## [`CReadTransaction`]

Reads a Codabase as it was at the last commit before it began.  That commit's number is its snapshot.  It never
sees a change committed after its snapshot, not even part of one being written.  It locks no records, so it never
waits for a write transaction and never dies.  It only reads: it is a [`CDataReader`], with nothing to commit.

[`CCodabase::BeginReadTransaction`] allocates one and adds its snapshot to the Codabase's list of open snapshots.
While any is open, each commit keeps the records it changes as they were ([`CCodabaseVersions`]).  Every read here
goes to one of the Codabase's snapshot functions, which gives the old version if the record has changed since the
snapshot and the store's own if it hasn't.  Kill ends the transaction, which lets the Codabase drop the versions
only it needed; its caller then frees it ([`SafeKill`] does both).

Each read locks the Codabase's store mutex for the call.  A commit holds that mutex while it is written, so a read
waits for a commit in progress but never for a transaction that hasn't committed.

A transaction is for one thread at a time.  After Kill, or once its Codabase has been killed (Detach), every call on
it fails, logged.

It has one index iteration and one name iteration at a time ([`CTransactionIteration`]), and they don't use the
iterator they are given.

### [`CReadTransaction::mpcCodabase`]

The Codabase the transaction reads.  Init sets it, and Kill and Detach clear it.

### [`CReadTransaction::miSnapshot`]

The number of the last commit when the transaction began: it sees that commit and none after it.

### [`CReadTransaction::mbActive`]

Whether the transaction has begun and neither been killed nor lost its Codabase (Detach).

### [`CReadTransaction::mcIteration`]

The lists of indices and names its iterations step through.

### [`CReadTransaction::mbIndicesFailed`]

Whether the index iteration hasn't given every record: its list isn't whole, a record in it couldn't be read, or the
transaction had ended when it was started.  StartIndexIteration sets it afresh, IndexIterate sets it at a record it
passes over, and HasIterationFailed returns it.

### [`CReadTransaction::mbNamesFailed`]

Whether the name iteration hasn't given every name, as mbIndicesFailed says for the index iteration.  StartNameIteration
sets it afresh, NameIterate sets it at a name it passes over, and HasIterationFailed returns it.

### [`CReadTransaction::Init`]

Initialises the transaction for pcCodabase at snapshot iSnapshot, active, with empty iteration lists.
[`CCodabase::BeginReadTransaction`] calls it, having recorded the snapshot as open.

### [`CReadTransaction::Kill`]

Ends the transaction.  If the Codabase hasn't ended it already, it tells the Codabase its snapshot is no longer open
([`CCodabase::EndRead`]), which frees the old versions no other read transaction needs.  It frees the iteration
lists and forgets the Codabase.

### [`CReadTransaction::Detach`]

Ends the transaction because its Codabase is being killed: its reads fail from then on, and Kill only frees what it
holds.  [`CCodabase::DetachTransactions`] calls it.

### [`CReadTransaction::CheckActive`]

Whether the transaction can still read.  Every read asks it first.  It logs an error if not.

### [`CReadTransaction::GetSnapshot`]

Returns the snapshot: the number of the last commit the transaction sees.

### [`CReadTransaction::Get`]

Copies into pvData the bytes a record had at the snapshot ([`CCodabase::SnapshotGet`]).  The forms with a name find
the record's index first, as GetIndex does.

The forms without a size copy the whole record: pvData must have room for it.  The forms with puiDataSize set it to
the record's length and copy at most uiMaxDataSize bytes, the whole record if that is 0, or none into a NULL pvData.

- `pszName`: a NULL one names nothing.
- Returns: false if no record of that index or name existed at the snapshot.

### [`CReadTransaction::GetName`]

Gives the name the record of index oi had at the snapshot ([`CCodabase::SnapshotGetName`]).  The form with pszName
appends it; the form with szName copies it there, cut to fit uiMaxNameLength chars with their zero, and sets
puiNameLength to its whole length ([`CopyTransactionName`]).  When there is no such record that form makes szName
empty and the length 0.

- Returns: false if no record of that index existed at the snapshot, or there is no memory for its name; true for a
  record without a name, whose name is empty.

### [`CReadTransaction::GetIndex`]

Returns the index of the record that had the name at the snapshot ([`CCodabase::SnapshotGetIndex`]).

- Returns: [`INVALID_O_INDEX`] if no record had the name then, or the name is NULL or empty.

### [`CReadTransaction::Contains`]

Whether a record of index oi existed at the snapshot ([`CCodabase::SnapshotContains`]), or a record had the name
then.

### [`CReadTransaction::StartIndexIteration`]

Starts going over every record that existed at the snapshot, lowest index first, and gives the first.  It
initialises psIterator, which is all it does with it, fills its list with the indices
([`CCodabase::SnapshotIndices`]), sorts it, and returns what IndexIterate returns.  Starting again forgets an index
iteration in progress.

- Returns: the first index, or [`INVALID_O_INDEX`] if there were no records.

### [`CReadTransaction::IndexIterate`]

Gives the next record of the list: its index, its length in piDataSize, and at most iMaxDataSize of its bytes in pvData,
none if that is 0, read as the sized Get reads them.  It passes over an index whose record it can't read, and notes that
it has (mbIndicesFailed).

- `psIterator`: not used.
- Returns: the next index, or [`INVALID_O_INDEX`] when the list is used up: ask HasIterationFailed whether it had them
  all.

### [`CReadTransaction::StartNameIteration`]

Starts going over every name that existed at the snapshot, in sorted order, and gives the first.  It initialises
psIterator, fills its list with the names ([`CCodabase::SnapshotNames`]), sorts it, and returns what NameIterate
returns.  Starting again forgets a name iteration in progress.

- Returns: false, with poi set to [`INVALID_O_INDEX`], if there were no names or its Codabase was killed.

### [`CReadTransaction::NameIterate`]

Gives the next name of the list and the index it had at the snapshot.  It copies the name to szKey, which
has room for [`MAX_KEY_SIZE`] chars and a zero, and sets poi.  At the end it sets poi to [`INVALID_O_INDEX`], since some
callers test only that.  A name whose index can't be read is passed over, and it notes that (mbNamesFailed).

- `psIterator`: not used.
- `szKey`: where the name is copied.  It may be NULL.
- `poi`: where the index is put.  It may be NULL.
- Returns: false when the list is used up: ask HasIterationFailed whether it had them all.

### [`CReadTransaction::HasIterationFailed`]

Whether the last index iteration or the last name iteration to be started didn't give everything there was at the
snapshot: something couldn't be read, there was no memory for the list, or the transaction had ended.
