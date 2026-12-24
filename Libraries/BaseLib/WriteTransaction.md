## [`CWriteRecord`]

The change a write transaction makes to one record, its name after it.  A [`CWriteTransaction`] keeps one for each
record it has added, changed or removed, in a map by index ([`CWriteTransaction::mcRecords`]).  The map's value is
the CWriteRecord followed by the record's name with its terminating zero.  The record's bytes are not in the map: a
map value is at most 64KB, so they are a block of their own from `#!text malloc`.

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

The record's bytes, a block the transaction allocated, or NULL when uiDataSize is 0.

### [`CWriteRecord::GetName`]

Returns the record's name: the chars straight after the CWriteRecord in the map's value, zero terminated.

### [`CWriteRecord::NumBytes`]

Returns the bytes of the change: an index, the name's chars and the record's bytes.  A removal's are the index alone,
so they are never 0.

### [`CWriteRecord::GetData`]

Returns mpvData, the record's bytes.

### [`CWriteRecord::FreeData`]

Frees the record's bytes and sets mpvData to NULL.  The transaction calls it before it takes the record out of its
map or kills the map.

## [`SWriteCounts`]

How a write transaction's commit will change the store's counts.  [`CWriteTransaction::CountChanges`] fills one,
and [`CCodabase`] adds its numbers to the store's so that its counts include what the direct session has written
and not yet committed.

### [`SWriteCounts::iIndices`]

The change in the number of records: one more for each record the transaction adds that the store doesn't hold, one
less for each stored record it removes.

### [`SWriteCounts::iNames`]

The change in the number of names, counted the same way.

### [`SWriteCounts::iNewIndices`]

How many records the transaction adds that the store doesn't hold.

### [`SWriteCounts::iNewIndicesOfSize`]

How many of those new records will take the number of bytes asked for once stored: the name header, the name and
the bytes together ([`NamedIndexedHeaderSize`]).

### [`SWriteCounts::iNewNames`]

How many names the transaction adds that the store doesn't hold.

## [`CWriteTransaction`]

Changes to a Codabase kept private until Commit applies them in one commit.  It is a [`CDataConnection`], so code
written for a connection runs on one unchanged.  Abort, or Kill before Commit, throws the changes away.

[`CCodabase::BeginWriteTransaction`] allocates one and gives it the next start number; its caller commits or aborts
it, then kills and frees it ([`SafeKill`]).  The Codabase's direct session is one too, with start number 0, made by
[`CCodabase::Open`].  A transaction reaches its Codabase only through the Codabase's functions for transactions (the
Stored reads, LockObject, ReserveName, CommitWriteSet).

What it keeps until it commits:

- Its changes (mcRecords): a [`CWriteRecord`] for each record it has added, changed or removed.
- The names it has added or removed (mcNames).
- The names it has reserved in the Codabase (maszReserved) and the records it has locked (mcLocked).

A read looks in its own changes first and in the committed store second, so the transaction sees what it has
written and nothing another uncommitted transaction has.

Write transactions run at the same time, each on its own thread; nothing in a transaction is locked, so it is used
by one thread at a time.  Each record is locked in the Codabase's [`CLockManager`] before it is used, shared to read
it and exclusive to change it, and stays locked until the transaction commits or aborts.  A call that fails after
it has locked its record leaves the record locked too.

A transaction that would have to wait for an older one dies instead (wait-die).  Its changes are thrown away, its
locks and names released, and the call that found the conflict returns false.  HasDied tells this from other
failures, and Restart begins the transaction again with the start number it had, so it is older than every
transaction begun since and is granted its locks in the end.  A transaction that is neither active nor dead has
committed or aborted: every call on it fails, logged.

A name being added is reserved in the Codabase until the commit, so another transaction adding the same name fails
when it adds it and not at commit.

What isn't protected: looking up a name (GetIndex, Contains with a name, the name iteration) locks nothing when it
finds nothing, so another transaction can add that name, or a record the index iteration has passed, before this one
commits.

Traps:

- Set without a size reads as many bytes from the caller as the record already has.
- The index iteration takes a shared lock on every record it passes, so going over the whole store locks all of it
  until the commit.  If the transaction dies part way, or isn't given a record's lock, the iteration returns
  [`INVALID_O_INDEX`] as it does at the end: ask HasIterationFailed.
- Kill calls its Codabase, so a transaction is killed before the Codabase is.

### [`CWriteTransaction::mpcCodabase`]

The Codabase the transaction reads, locks in and commits to.  Init sets it, and Kill and Detach clear it.

### [`CWriteTransaction::miStartNumber`]

The transaction's age, given by the Codabase when it began: a lower number is older, and 0 is the direct session.
The lock manager and the reserved names know the transaction by it.  Restart keeps it.

### [`CWriteTransaction::miThread`]

The thread that began the transaction ([`CurrentThreadId`]).  [`CCodabase::Open`] refuses to start a session on a
thread that has a write transaction, which it finds by this.

### [`CWriteTransaction::mcRecords`]

The transaction's changes: each index it has added, changed or removed, to its [`CWriteRecord`] and name.
PutRecord and RemoveRecord change it, and [`CCodabase::CommitWriteSet`] is given it to apply.

### [`CWriteTransaction::mcNames`]

The names the transaction has added or removed: each to the index it now names, or to [`INVALID_O_INDEX`] for a
name it removed.  FindName looks here before it asks the store.

### [`CWriteTransaction::maszReserved`]

The names the transaction has reserved in the Codabase, sorted.  ReserveNewName adds to it and ReleaseResources
gives the names back and empties it.

### [`CWriteTransaction::mcLocked`]

The records the transaction has locked: each index to the mode it holds.  LockOrDie reads it to skip the lock
manager for a lock already held strongly enough, and ReleaseResources releases what it lists.

### [`CWriteTransaction::mbActive`]

Whether the transaction can still be used: true from Init or Restart until it commits, aborts or dies.

### [`CWriteTransaction::mbDied`]

Whether the transaction died of a lock conflict and hasn't been restarted.

### [`CWriteTransaction::muiRecordBytes`]

The bytes of the changes in mcRecords, each as [`CWriteRecord::NumBytes`] has it.  PutRecord adds a change's,
RemoveRecord takes them off, and ClearRecords sets it to 0, so asking for the total looks at no change.

### [`CWriteTransaction::meWorldState`]

Whether the changes are a whole world ([`EWorldState`]).  CommitRecords commits only a whole one.  It starts whole,
and only [`CObjects`] says otherwise, so a transaction used without it always commits.

### [`CWriteTransaction::mbWholeWaiting`]

Whether changes that weren't whole were written over changes that were whole and hadn't been committed.  If they are
then dropped, a flush that succeeded is lost with them, and CommitRecords says so.

### [`CWriteTransaction::mcIteration`]

The lists of indices and names its iterations step through ([`CTransactionIteration`]).

### [`CWriteTransaction::mbIterationFailed`]

Whether the index iteration ended at a record it couldn't lock or read.  IndexIterate sets it, and gives no more
records while it is set; StartIndexIteration clears it.

### [`CWriteTransaction::Init`]

Initialises the transaction for pcCodabase with start number iStartNumber: active, with no changes, names or locks,
and the calling thread as its thread.

### [`CWriteTransaction::Kill`]

Aborts the transaction if it is still active, takes it out of the Codabase's list of write transactions if the
Codabase is still there ([`CCodabase::RemoveWriter`]), and frees its changes and everything else it holds.

### [`CWriteTransaction::Detach`]

Aborts the transaction because its Codabase is being killed.  It isn't active after that and can't be restarted, even
if it had died.  Its owner still kills it, which only frees what it holds.  [`CCodabase::DetachTransactions`] calls
it.

### [`CWriteTransaction::Commit`]

Commits the transaction's changes in one durable commit and finishes it (CommitRecords).

- Returns: false if the commit failed, or the transaction wasn't active.  The transaction is finished either way.

### [`CWriteTransaction::CommitSoFar`]

Commits the changes made so far in one durable commit, as Commit does, releases its names and locks, and goes on
empty with the same start number: what it does from here is the next commit's.  [`CCodabase::CommitSoFar`] calls it
on the direct session.

- Returns: false if the commit failed, when the transaction is finished and not emptied.

### [`CWriteTransaction::UncommittedBytes`]

Returns the bytes of the changes not committed yet (muiRecordBytes), or 0 for a transaction that isn't active.

### [`CWriteTransaction::SetWorldState`]

Sets meWorldState, which says whether the changes may be committed.

- Once it is [`WS_Discarded`] it stays so until the transaction ends: what is written afterwards doesn't make up for
  what was thrown away.
- A world that is [`WS_Whole`] stays whole when the rest is discarded, as nothing of it is missing.
- When it goes from whole to [`WS_Partial`] it records in mbWholeWaiting whether there were changes already.

### [`CWriteTransaction::Abort`]

Gives up the transaction if it is active: releases its reserved names and locks and marks it finished.  Its
changes stay in memory until Kill, but nothing can read or commit them.  It does nothing to a transaction that has
finished or died.

### [`CWriteTransaction::IsActive`]

Whether the transaction can still be used.

### [`CWriteTransaction::HasDied`]

Whether the transaction died of a lock conflict and hasn't been restarted.

### [`CWriteTransaction::Restart`]

Makes a transaction that died active again.  It keeps its start number; Die already emptied it, so it starts with no
changes, names or locks.

- Returns: false, logged, if the transaction hasn't died.

### [`CWriteTransaction::GetStartNumber`]

Returns the transaction's start number.

### [`CWriteTransaction::GetThread`]

Returns the thread that began the transaction.

### [`CWriteTransaction::Lock`]

Locks the record of index oi in mode eMode without reading or writing it.  It is how a caller takes an update lock
(LM_Update) on a record it will read and then change.

- Returns: false if the transaction isn't active, or didn't get the lock (LockOrDie).

### [`CWriteTransaction::Add`]

Adds a record of index oi with a copy of the bytes, and with a name if one is given.  It locks the index
exclusively, then fails if the transaction already sees a record of that index or of that name, or if the name
can't be reserved because the store holds it or another transaction is adding it (AddLocked).  A NULL or empty name
adds the record without one.

- Returns: false, logged, if the index isn't valid, there are no bytes, the name is too long (AddLocked), or the
  index or name is taken; false without a log if the transaction died.

### [`CWriteTransaction::Set`]

Changes the bytes of a record the transaction sees, keeping its name.  The forms with an index lock it exclusively;
the forms with a name find the record and lock it first (FindAndLock).  The forms without a size, and a size of 0,
keep the record's length and read that many bytes from pvData.

- Returns: false, logged, if there is no such record or pvData is NULL; false without a log if the transaction
  died.

### [`CWriteTransaction::Put`]

Writes the record of index oi whether it exists or not, after locking the index exclusively.

The form without a name changes the record's bytes if the transaction sees it (SetLocked) and adds it without a
name if not (AddLocked).

The forms with a name follow [`CNamedIndexedData::Put`]'s rules:

- The index and the name both exist: they must be the same record, whose bytes it changes.
- Neither exists: it adds the record under the name.  A NULL or empty name adds it without one.
- The name exists and the index doesn't, or the index exists without that name: an error.  So a record that exists
  can't be given a name, and one that has a name can't be put with a NULL one.

- Returns: false, logged, on those errors, on an index no record can have ([`INVALID_O_INDEX`] or [`NULL_O_INDEX`]),
  and on empty bytes or a name that is too long (AddLocked) for a new record.

### [`CWriteTransaction::Get`]

Copies a record's bytes into pvData, after taking a shared lock on its index.  It gives the transaction's own
change if it has one, nothing if the transaction removed the record, and otherwise the committed store's record
([`CCodabase::StoredGet`]).  The forms with a name find the record and lock it first (FindAndLock).

The forms without a size copy the whole record: pvData must have room for it.  The forms with puiDataSize set it to
the record's length and copy at most uiMaxDataSize bytes, or none into a NULL pvData.

- Returns: false if the transaction sees no such record, isn't active, or died taking the lock.

### [`CWriteTransaction::GetName`]

Gives the name of the record of index oi as the transaction sees it, after taking a shared lock on the index.  The
form with pszName appends the name; the form with szName copies it there, cut to fit uiMaxNameLength chars with
their zero, and sets puiNameLength ([`CopyTransactionName`]).

- Returns: false if the transaction sees no such record; true for a record without a name, whose name is empty.

### [`CWriteTransaction::GetIndex`]

Returns the index the name has as the transaction sees it (FindName).  It locks nothing.

- Returns: [`INVALID_O_INDEX`] if the name isn't there, the transaction removed it, or the transaction isn't
  active.

### [`CWriteTransaction::Contains`]

Whether the transaction sees a record of index oi, or one with the name.  The form with an index takes a shared lock
on it first, even if no record has it; the forms with a name lock nothing.

### [`CWriteTransaction::HasRecord`]

Whether the transaction sees a record of index oi, without locking it.  False if it isn't active.

### [`CWriteTransaction::Remove`]

Removes a record the transaction sees, after locking it exclusively (RemoveLocked).  The forms with a name find the
record first.  Its name is marked as removed in this transaction, which may then add it again.

- Returns: false if the transaction sees no such record, isn't active, or died.

### [`CWriteTransaction::Flush`]

Does nothing and returns true: nothing reaches the Codabase before Commit.

### [`CWriteTransaction::IsWriteThrough`]

Whether the Codabase's store writes each change at once ([`CCodabase::IsWriteThrough`]); false once the Codabase has
been killed.

### [`CWriteTransaction::StartIndexIteration`]

Starts going over every record the transaction sees, lowest index first, and gives the first.  It initialises
psIterator, which is all it does with it, fills its list with the store's indices ([`CCodabase::StoredIndices`]) and
the indices of its own changes, sorts it, and returns what IndexIterate returns.

- Returns: the first index, or [`INVALID_O_INDEX`] if it sees no records.

### [`CWriteTransaction::IndexIterate`]

Gives the next record of the list that the transaction still sees: its index, its length in piDataSize, and at most
iMaxDataSize of its bytes in pvData.  Each index it tries is read with the sized Get, which locks it shared; one the
transaction removed, or another has removed since, is passed over.  One it can't lock or read ends the iteration,
because going on would leave a record out and say nothing.  It stops if the transaction dies.

- `psIterator`: not used.
- Returns: the next index, or [`INVALID_O_INDEX`] when the list is used up, a record couldn't be locked or read
  (HasIterationFailed), or the transaction is no longer active.

### [`CWriteTransaction::HasIterationFailed`]

Whether the index iteration ended at a record it couldn't lock or read, or the transaction died.  An iteration that
returned [`INVALID_O_INDEX`] with this false has given every record.

### [`CWriteTransaction::StartNameIteration`]

Starts going over every name the transaction sees, in sorted order, and gives the first.  It initialises psIterator,
fills its list with the store's names ([`CCodabase::StoredNames`]) and the names it has added or removed, sorts it,
and returns what NameIterate returns.

- Returns: false if it sees no names.

### [`CWriteTransaction::NameIterate`]

Gives the next name of the list that the transaction still sees, with its index.  It copies the name to szKey, cut
to [`MAX_KEY_SIZE`] chars with their zero, and sets poi.  It locks nothing.  At the end it sets poi to
[`INVALID_O_INDEX`].

- `psIterator`: not used.
- `szKey`: where the name is copied.  It may be NULL.
- `poi`: where the index is put.  It may be NULL.
- Returns: false when the list is used up or the transaction is no longer active.

### [`CWriteTransaction::CountChanges`]

Fills psCounts with how the commit would change the store's counts of records and names, by comparing each change
with what the committed store holds now.

- `iCachedSize`: a stored record's size in bytes; the new records of exactly that size are counted in
  [`SWriteCounts::iNewIndicesOfSize`].

### [`CWriteTransaction::CheckActive`]

Whether the transaction can be used.  It logs an error if the transaction has committed or aborted, and says nothing
if it died, since its caller sees that from HasDied and restarts it.

### [`CWriteTransaction::LockOrDie`]

Locks the record of index oi in mode eMode for the transaction.  If it already holds the lock at least that
strongly it does nothing.  Otherwise it asks the Codabase ([`CCodabase::LockObject`]), which may wait, and records
the mode in mcLocked.  If the lock manager says the transaction must die, it dies here (Die).

Two write transactions of one thread can't wait for each other.  If the older asks for a record the younger holds, it
is refused the lock, logged, and stays active ([`CCodabase::WouldWaitForThisThread`]).

A request can also be refused as it waits (LR_Refused), when it has come to wait, through other threads'
transactions, for another write transaction of the thread that asks ([`CCodabase::LockWaiting`]).  It is logged, and
the transaction, or the direct session, stays active with what it has written and locked.

- Returns: false if the transaction died or was refused the lock.

### [`CWriteTransaction::FindAndLock`]

Finds the record szName names and locks it in mode eMode.  The name can move to another record while the lock is
waited for, so it looks the name up again once it has the lock, and starts over if the name now names another index.

- `poi`: set to the index found, or to [`INVALID_O_INDEX`].
- Returns: false if the name names nothing or the transaction died.

### [`CWriteTransaction::Die`]

Ends the transaction after a lock conflict: releases its reserved names and locks, throws its changes away, and
marks it dead and not active.

### [`CWriteTransaction::CommitRecords`]

Hands the changes to [`CCodabase::CommitWriteSet`], which applies and commits them under the store mutex, then
releases the transaction's reserved names and locks, which is only once the commit is durable.  With no changes it
hands nothing on and writes nothing, and succeeds unless an earlier commit failed ([`CCodabase::IsFailed`]).

Changes that aren't a whole world (meWorldState) aren't handed on.  With bGoOn they are kept, for the flush that
completes them.  Without it they are dropped and the transaction is finished.

- `bGoOn`: if true and the commit succeeded, the changes are emptied and the transaction stays active; otherwise it
  is marked finished.
- Returns: false if the transaction wasn't active, the commit failed, or the changes weren't whole.  That is logged,
  except for dropping changes whose rest was discarded, which returns true unless some of them had been flushed
  (mbWholeWaiting).

### [`CWriteTransaction::ClearRecords`]

Throws every change away: frees the records' bytes and empties mcRecords and mcNames.

### [`CWriteTransaction::ReleaseResources`]

Gives back the transaction's reserved names ([`CCodabase::ReleaseNames`]) and releases every lock listed in mcLocked
([`CCodabase::ReleaseLocks`]), then empties both lists.

### [`CWriteTransaction::ReserveNewName`]

Reserves szName in the Codabase for this transaction ([`CCodabase::ReserveName`]) and notes it in maszReserved.  It
tells the Codabase when the transaction removed the name itself, since the store then still holds it.

- Returns: false if the store holds the name or another transaction has reserved it.

### [`CWriteTransaction::GetRecord`]

Returns the transaction's change to the record of index oi, or NULL if it has made none.

### [`CWriteTransaction::PutRecord`]

Sets the transaction's change to the record of index oi, replacing any it had.  It copies the bytes into a new
block first, since pvData may point into the change being replaced, then frees the old change and puts the new one,
with the name after it, in mcRecords.

- `bRemoved`: whether the change is a removal.
- `bReplacesStored`: whether the stored record is removed first, as [`CWriteRecord::bReplacesStored`] says.
- `szName`: the record's name, or NULL for none.  It must not point into the change being replaced.
- Returns: false, logged, if the block or the map entry couldn't be allocated; the old change is gone by then in
  the second case.

### [`CWriteTransaction::RemoveRecord`]

Takes the transaction's change to the record of index oi out of mcRecords and frees its bytes.

- Returns: false if it had no change to that record.

### [`CWriteTransaction::FreeRecords`]

Frees the bytes of every change.  The changes themselves stay in mcRecords, with NULL bytes, until it is emptied or
killed.

### [`CWriteTransaction::Exists`]

Whether the transaction sees a record of index oi: its own change says so if it has one, and the committed store if
not ([`CCodabase::StoredContains`]).

### [`CWriteTransaction::FindName`]

Returns the index szName names as the transaction sees it: what mcNames says if the transaction added or removed the
name, and the committed store's answer if not ([`CCodabase::StoredGetIndex`]).

- Returns: [`INVALID_O_INDEX`] if the name names nothing, is NULL or is empty.

### [`CWriteTransaction::GetCurrentName`]

Appends to pszName the name of the record of index oi as the transaction sees it: its own change's name if it has
one, and the stored record's if not ([`CCodabase::StoredGetName`]).

- Returns: false if the transaction removed the record or the store doesn't hold it.

### [`CWriteTransaction::GetDataSize`]

Sets puiDataSize to the length of the record of index oi as the transaction sees it.

- Returns: false if the transaction removed the record or the store doesn't hold it.

### [`CWriteTransaction::SetData`]

Replaces the transaction's change to the record of index oi with one that has the new bytes and the record's
present name and bReplacesStored (PutRecord).  It copies the name first, because the change it comes from is the one
replaced.

### [`CWriteTransaction::AddLocked`]

Adds a record of index oi to the transaction's changes, once the index is locked exclusively.  It fails if the
transaction sees a record of that index or of that name, reserves the name (ReserveNewName), and puts the change,
marked as replacing the stored record if the store holds one of that index, which can only be one this transaction
removed.  Then it notes the name in mcNames.

The longest name is one char shorter than [`MAX_KEY_SIZE`], since the store keeps a name's zero with it.  A longer one
is refused here, because the store would refuse it only as the transaction commits, and a commit that fails part way
stops the Codabase's writes.

- Returns: false, logged, if the index or the name is taken, or the name is too long.

### [`CWriteTransaction::SetLocked`]

Changes the bytes of the record of index oi in the transaction's changes, once the index is locked exclusively
(SetData).  A uiDataSize of 0 means the record's present length.

- Returns: false, logged, if the transaction sees no such record or pvData is NULL.

### [`CWriteTransaction::RemoveLocked`]

Removes the record of index oi in the transaction's changes, once the index is locked exclusively.  It marks the
record's name as removed in mcNames.  If the committed store holds the record, it puts a removal as the change;
if the record was only ever added by this transaction, it takes the change out.

- Returns: false if the transaction sees no such record.

### [`CWriteTransaction::Finish`]

Marks the transaction as no longer active.
