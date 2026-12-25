## [`SWriteCounts`]

How a write transaction's commit will change the store's counts.  [`CWriteTransaction::CountChangesLocked`] fills one,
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

What it keeps until it commits is in its write set ([`CWriteSet`]): a [`CWriteRecord`] for each record it has added,
changed or removed, the names it has added or removed, the names it has reserved in the Codabase and the records it
has locked.

The direct session can start a commit and go on without waiting for the disk (StartCommit).  Its set is then sealed: the
Codabase's commit thread writes it ([`CCommitThread`]), and what the session does next goes in a new set.  There are
two sets until the commit is durable.

A read looks in the transaction's set first, then in the sealed one, and in the committed store last, and a removal in
either set hides what is below it.  So the transaction sees what it has written and nothing another uncommitted
transaction has.

Write transactions run at the same time, each on its own thread; nothing in a transaction is locked, so it is used by
one thread at a time (the commit thread only reads the sealed set, and what the new set has locked and reserved).  Each
record is locked in the Codabase's [`CLockManager`] before it is used, shared to read it and exclusive to change it, and
stays locked until the transaction commits or aborts.  A call that fails after it has locked its record leaves the
record locked too.

A transaction that would have to wait for an older one dies instead (wait-die).  Its changes are thrown away, its locks
and names released, and the call that found the conflict returns false.  HasDied tells this from other failures, and
Restart begins the transaction again with the start number it had, so it is older than every transaction begun since and
is granted its locks in the end.  A transaction that is neither active nor dead has committed or aborted.  Every call on
it that reads, writes or locks a record then fails, logged, and an iteration under way just ends.

A name being added is reserved in the Codabase until the commit, so another transaction adding the same name fails
when it adds it and not at commit.

What isn't protected: looking up a name (GetIndex, Contains with a name, the name iteration) locks nothing.  So before
this transaction commits another can add a name it didn't find, or remove one it did.  Another can also add a record at
an index the index iteration has already gone past.

Traps:

- Set without a size reads as many bytes from the caller as the record already has.
- The index iteration takes a shared lock on every record it passes, so going over the whole store locks all of it
  until the commit.  If the transaction dies part way, or isn't given a record's lock, the iteration returns
  [`INVALID_O_INDEX`] as it does at the end: ask HasIterationFailed.
- Killing the Codabase first ends its transactions (Detach), but each must still be killed.

### [`CWriteTransaction::mpcCodabase`]

The Codabase the transaction reads, locks in and commits to.  Init sets it, and Kill and Detach clear it.

### [`CWriteTransaction::miStartNumber`]

The transaction's age, given by the Codabase when it began: a lower number is older, and 0 is the direct session.
The lock manager and the reserved names know the transaction by it.  Restart keeps it.

### [`CWriteTransaction::miThread`]

The thread that began the transaction ([`CurrentThreadId`]).  [`CCodabase::Open`] refuses to start a session on a
thread that has a write transaction, which it finds by this.

### [`CWriteTransaction::mpcSet`]

The write set that takes what the transaction does now, for its next commit.  Init and StartCommit allocate one, and
Kill, or the end of the commit it was sealed for, frees it.

### [`CWriteTransaction::mpcSealed`]

The write set the commit thread is committing, or NULL.  StartCommit puts mpcSet here, and SettleSealed kills it when
the commit has ended.  Only the direct session has one.  GetSealed gives it to what reads it.

### [`CWriteTransaction::mbActive`]

Whether the transaction can still be used: true from Init or Restart until it commits, aborts or dies.

### [`CWriteTransaction::mbDied`]

Whether the transaction died of a lock conflict and hasn't been restarted.

### [`CWriteTransaction::mbCommitFailed`]

Whether a commit failed, of the transaction's changes (CommitRecords) or of its sealed set (SettleSealed).  The
transaction is finished then: anything it wrote after would be over changes that the store never got.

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

### [`CWriteTransaction::mbStoreUnread`]

Whether an iteration's list hasn't all the indices or names, because the store couldn't read them
([`CCodabase::StoredIndices`], [`CCodabase::StoredNames`]) or there was no memory for the list, or NameIterate passed
a name over as it couldn't read its index.  The iteration gives the others.  It is never cleared: what couldn't be
read is missing from the transaction's later iterations too, and one that only wanted memory isn't told apart from it.

### [`CWriteTransaction::Init`]

Initialises the transaction for pcCodabase with start number iStartNumber: active, with no changes, names or locks,
and the calling thread as its thread.

- Returns: false if there is no memory for its write set, when the transaction isn't active and can only be killed.

### [`CWriteTransaction::Kill`]

Waits for a sealed set's commit, if there is one, then aborts the transaction if it is still active, takes it out of the
Codabase's list of write transactions if the Codabase is still there ([`CCodabase::RemoveWriter`]), and frees its
changes and everything else it holds.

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

- Returns: false if the commit failed, when the transaction is finished and not emptied.  It is false too if the changes
  aren't a whole world, when the transaction keeps them and goes on (RefusePartOfWorld).

### [`CWriteTransaction::StartCommit`]

Starts a commit of the changes made so far and goes on without waiting for the disk: seals mpcSet, hands it to the
commit thread ([`CCommitThread::Commit`]) and gives the transaction an empty set.  [`CCodabase::StartCommit`] calls it
on the direct session.

If the commit before it is still under way it waits for that first, as there is one sealed set at a time.

It does what CommitSoFar does, and so has committed when it returns, for a transaction that isn't the session, where
there can be no commit thread (the HCP65), if there are no changes, and if there is no memory for the empty set.
Changes that aren't a whole world are refused as CommitSoFar refuses them.

- Returns: false if the transaction isn't active or the commit before it failed.  Whether this one is made is what
  CommitProgress, or the next commit, says.

### [`CWriteTransaction::CommitProgress`]

Returns how far the commit StartCommit started is, as the last SettleSealed found it: CP_UnderWay, CP_Failed, or
CP_None if it is durable or there was none.  It is CP_Failed too after a Commit or a CommitSoFar that failed, as
StartCommit can be one.

### [`CWriteTransaction::SettleSealed`]

Kills the sealed set if its commit has ended.  If that failed it also gives back the set's locks and names, and aborts
the transaction (mbCommitFailed).  It does nothing while the commit is under way.

[`CCodabase::BeginDirectCall`] calls it at the start of every direct call.  Within a call only WaitForSealed does,
before anything is read, so a [`CWriteRecord`] that a call has found in the sealed set stays where it is until the call
ends.

### [`CWriteTransaction::ReleaseSealed`]

Gives back the locks and the names the sealed set has and the new one hasn't.  The commit thread calls it once the
commit is durable, with its mutex locked ([`CCommitThread::Lock`]).

### [`CWriteTransaction::UncommittedBytes`]

Returns the bytes of the changes no commit has been asked for yet ([`CWriteSet::NumBytes`] of mpcSet), or 0 for a
transaction that isn't active.  A sealed set's aren't counted.

### [`CWriteTransaction::SetWorldState`]

Sets meWorldState, which says whether the changes may be committed.

- Once it is [`WS_Discarded`] it stays so until the transaction ends: what is written afterwards doesn't make up for
  what was thrown away.
- A world that is [`WS_Whole`] stays whole when the rest is discarded, as nothing of it is missing.
- When it goes from whole to [`WS_Partial`] it records in mbWholeWaiting whether there were changes already.

### [`CWriteTransaction::Abort`]

Gives up the transaction if it is active: releases its reserved names and locks and marks it finished.  Its changes stay
in memory until Kill, but nothing can read or commit them.  It does nothing to a transaction that has finished or died.

A sealed set is committed all the same, and keeps its locks and names until it is.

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

- Returns: false, logged, if the index isn't valid, there are no bytes, the name is too long (AddLocked), the index or
  name is taken, or the lock was refused (LockOrDie); false without a log if the transaction died.

### [`CWriteTransaction::Set`]

Changes the bytes of a record the transaction sees, keeping its name.  The forms with an index lock it exclusively;
the forms with a name find the record and lock it first (FindAndLock).  The forms without a size, and a size of 0,
keep the record's length and read that many bytes from pvData.

- Returns: false, logged, if there is no such record, pvData is NULL or the lock was refused (LockOrDie); false without
  a log if the transaction died.

### [`CWriteTransaction::Put`]

Writes the record of index oi whether it exists or not, after locking the index exclusively.

The form without a name changes the record's bytes if the transaction sees it (SetLocked) and adds it without a
name if not (AddLocked).

The forms with a name follow [`CNamedIndexedData::Put`]'s rules:

- The index and the name both exist: they must be the same record, whose bytes it changes.
- Neither exists: it adds the record under the name.  A NULL or empty name adds it without one.
- The name exists and the index doesn't, or the index exists without that name: an error.  So a record that exists
  can't be given a name, and one that has a name can't be put with a NULL one.

- Returns: false, logged, on those errors, on an index no record can have ([`INVALID_O_INDEX`] or [`NULL_O_INDEX`]), on
  empty bytes or a name that is too long (AddLocked) for a new record, and if the lock was refused (LockOrDie); false
  without a log if the transaction died.

### [`CWriteTransaction::Get`]

Copies a record's bytes into pvData, after taking a shared lock on its index.  It gives the transaction's own
change if it has one, nothing if the transaction removed the record, and otherwise the committed store's record
([`CCodabase::StoredGet`]).  The forms with a name find the record and lock it first (FindAndLock).

The forms without a size copy the whole record: pvData must have room for it.  The forms with puiDataSize set it to
the record's length and copy at most uiMaxDataSize bytes, the whole record if that is 0, or none into a NULL pvData.

- Returns: false if the transaction sees no such record, isn't active, or didn't get the lock (LockOrDie).

### [`CWriteTransaction::GetName`]

Gives the name of the record of index oi as the transaction sees it, after taking a shared lock on the index.  The
form with pszName appends the name; the form with szName copies it there, cut to fit uiMaxNameLength chars with
their zero, and sets puiNameLength ([`CopyTransactionName`]).

- Returns: false if the transaction sees no such record, isn't active, or didn't get the lock (LockOrDie); true for a
  record without a name, whose name is empty.

### [`CWriteTransaction::GetIndex`]

Returns the index the name has as the transaction sees it (FindName).  It locks nothing.

- Returns: [`INVALID_O_INDEX`] if the name isn't there, the transaction removed it, or the transaction isn't
  active.

### [`CWriteTransaction::Contains`]

Whether the transaction sees a record of index oi, or one with the name.  The form with an index takes a shared lock on
it first, even if no record has it, and is false if it didn't get the lock (LockOrDie).  The forms with a name lock
nothing.

### [`CWriteTransaction::HasRecord`]

Whether the transaction sees a record of index oi, without locking it.  False if it isn't active.

### [`CWriteTransaction::Remove`]

Removes a record the transaction sees, after locking it exclusively (RemoveLocked).  The forms with a name find the
record first.  Its name is marked as removed in this transaction, which may then add it again.

- Returns: false if the transaction sees no such record, isn't active, or didn't get the lock (LockOrDie).

### [`CWriteTransaction::Flush`]

Does nothing and returns true: nothing reaches the Codabase before Commit.

### [`CWriteTransaction::StartIndexIteration`]

Starts going over every record the transaction sees, lowest index first, and gives the first.  It initialises
psIterator, which is all it does with it, fills its list with the store's indices ([`CCodabase::StoredIndices`]) and
the indices of its own changes, sorts it, and returns what IndexIterate returns.

- Returns: the first index, or [`INVALID_O_INDEX`] if it sees no records or isn't active.

### [`CWriteTransaction::IndexIterate`]

Gives the next record of the list that the transaction still sees: its index, its length in piDataSize, and at most
iMaxDataSize of its bytes in pvData, none if that is 0.  Each index it tries is read with the sized Get, which locks it
shared; one the transaction removed, or another has removed since, is passed over.  One it can't lock or read ends the
iteration, because going on would leave a record out and say nothing.  It stops if the transaction dies.

- `psIterator`: not used.
- Returns: the next index, or [`INVALID_O_INDEX`] when the list is used up, a record couldn't be locked or read
  (HasIterationFailed), or the transaction is no longer active.

### [`CWriteTransaction::HasIterationFailed`]

Whether the index iteration ended at a record it couldn't lock or read, its list hasn't all the indices or names
(mbStoreUnread), or the transaction died or a commit of it failed.  An iteration that returned [`INVALID_O_INDEX`] with
this false has given every record.

### [`CWriteTransaction::StartNameIteration`]

Starts going over every name the transaction sees, in sorted order, and gives the first.  It initialises psIterator,
fills its list with the store's names ([`CCodabase::StoredNames`]) and the names it has added or removed, sorts it,
and returns what NameIterate returns.

- Returns: false, with poi set to [`INVALID_O_INDEX`], if it sees no names or isn't active.

### [`CWriteTransaction::NameIterate`]

Gives the next name of the list that the transaction still sees, with its index.  It copies the name to szKey, which
has room for [`MAX_KEY_SIZE`] chars and a zero, and sets poi.  It locks nothing.  A name whose index can't be read is
passed over, and HasIterationFailed then says so (mbStoreUnread).  At the end it sets poi to [`INVALID_O_INDEX`].

- `psIterator`: not used.
- `szKey`: where the name is copied.  It may be NULL.
- `poi`: where the index is put.  It may be NULL.
- Returns: false when the list is used up or the transaction is no longer active.

### [`CWriteTransaction::CountChangesLocked`]

Fills psCounts with how the commit would change the store's counts of records and names, by comparing each change with
what the committed store holds now.  A sealed set's changes count too, but for those the new set changes again.

The store mutex must be locked, and the count these are added to read under the same lock.  The commit thread can put
the sealed set's changes in the store at any other time, and they would be counted twice or not at all.

- `iCachedSize`: a stored record's size in bytes; the new records of exactly that size are counted in
  [`SWriteCounts::iNewIndicesOfSize`].

### [`CWriteTransaction::RemovesStored`]

Whether the record the store has at oi goes when the transaction's changes, the sealed set's among them, are committed,
so that the name it has there is free ([`CWriteSet::RemovesStored`]).  [`CCodabase::ReserveName`] asks.

### [`CWriteTransaction::CheckActive`]

Whether the transaction can be used.  It logs an error if the transaction has committed or aborted, or was finished by a
sealed set's commit that failed, and says nothing if it died, since its caller sees that from HasDied and restarts it.

### [`CWriteTransaction::LockOrDie`]

Locks the record of index oi in mode eMode for the transaction.  If it already holds the lock at least that
strongly it does nothing.  Otherwise it lists the record in the write set, in the mode it already holds or LM_None,
and asks the Codabase ([`CCodabase::LockObject`]), which may wait.  Once it has the lock it lists the new mode
(PutLocked).  The place in the list comes first, as a lock that was granted and isn't listed would never be given
back.  If the lock manager says the transaction must die, it dies here (Die).

Two write transactions of one thread can't wait for each other.  If the older asks for a record the younger holds, it
is refused the lock, logged, and stays active ([`CCodabase::WouldWaitForThisThread`]).

A request can also be refused as it waits (LR_Refused), when it has come to wait, through other threads'
transactions, for another write transaction of the thread that asks ([`CCodabase::LockWaiting`]).  It is logged, and
the transaction, or the direct session, stays active with what it has written and locked.

If there is no memory for the lock or its place in the list, that is logged and the transaction stays active too.

- Returns: false if the transaction died, was refused the lock, or there was no memory for it.

### [`CWriteTransaction::LockForPut`]

Takes the exclusive lock on oi that both Puts need, after checking that the transaction is active and that oi is an
index a record can have.

- Returns: false if the transaction isn't active, with an error logged if oi isn't a valid index, or if the lock
  couldn't be had, in which case the transaction is dead (LockOrDie).

### [`CWriteTransaction::HeldLock`]

Returns how strongly the transaction has index oi locked, or [`LM_None`].

A lock that only the sealed set has is listed in the new set too, so that it isn't given back when the sealed set's are:
the session has asked for it again.  If there is no memory to list it, it returns LM_None.  Once the sealed set has
given its locks back it has none to share.

### [`CWriteTransaction::PutLocked`]

Lists index oi as locked in mode eMode in the new set.  With a sealed set it locks the commit thread's mutex to do it,
as that thread reads the list when it gives the sealed set's locks back.

- Returns: false if there is no memory to list it.

### [`CWriteTransaction::FindAndLock`]

Finds the record szName names and locks it in mode eMode.  The name can move to another record while the lock is
waited for, so it looks the name up again once it has the lock, and starts over if the name now names another index.

- `poi`: set to the index found, or to [`INVALID_O_INDEX`].
- Returns: false if the name names nothing, or the transaction died or was refused the lock (LockOrDie).

### [`CWriteTransaction::Die`]

Ends the transaction after a lock conflict: releases its reserved names and locks, throws its changes away, and
marks it dead and not active.

### [`CWriteTransaction::CommitRecords`]

Waits for a sealed set's commit, if there is one.  Then it hands the changes to [`CCodabase::CommitWriteSet`], which
applies and commits them under the store mutex, and releases the transaction's reserved names and locks, which is only
once the commit is durable.  With no changes it hands nothing on and writes nothing, and succeeds unless an earlier
commit failed ([`CCodabase::IsFailed`]).

Changes that aren't a whole world (meWorldState) aren't handed on.  With bGoOn they are kept (RefusePartOfWorld), and
without it dropped (DropPartOfWorld).

- `bGoOn`: if true and the commit succeeded, the changes are emptied and the transaction stays active; otherwise it
  is marked finished, and mbCommitFailed is set if the commit failed.
- Returns: false if the transaction wasn't active, the commit or the sealed set's failed, or the changes weren't whole.

### [`CWriteTransaction::RefusePartOfWorld`]

Logs why changes that aren't a whole world can't be committed yet, or ever if the rest of them were discarded.  The
transaction keeps them.

- Returns: false.

### [`CWriteTransaction::DropPartOfWorld`]

Finishes a transaction whose changes aren't a whole world, without committing them.

- Returns: true if the rest of them was discarded and none of these had been flushed before that (mbWholeWaiting), as
  then dropping them is what was asked for; otherwise false, logged.

### [`CWriteTransaction::WaitForSealed`]

Waits until the sealed set's commit, if there is one, has ended ([`CCommitThread::Wait`]), and settles it
(SettleSealed).

- Returns: false if it failed, which finished the transaction.

### [`CWriteTransaction::ReleaseResources`]

Gives back the reserved names and the locks listed in the new set, and empties its lists.  Those a sealed set lists too
are kept, until that is committed.

### [`CWriteTransaction::ReleaseSet`]

Gives back the reserved names ([`CCodabase::ReleaseNames`]) and the locks ([`CCodabase::ReleaseLocks`]) that pcSet lists
and pcKept doesn't.  The locks are listed to be released together.  One there is no memory to list is released on its
own ([`CCodabase::ReleaseLock`]).

- `pcKept`: the transaction's other write set, or NULL if there is none.

### [`CWriteTransaction::ReserveNewName`]

Lists szName in the write set and reserves it in the Codabase for this transaction ([`CCodabase::ReserveName`]).  It is
listed first, as a name that was reserved and isn't listed would never be given back.  One that then can't be reserved
stays listed, which does nothing: only the names a transaction owns are given back.

With a sealed set it does both with the commit thread's mutex locked: that thread might otherwise give back the same
name, which the sealed set had reserved, between the two.

- Returns: false if the store holds the name, another transaction has reserved it, or there is no memory for it.

### [`CWriteTransaction::GetSealed`]

Returns the sealed set while it still has its locks and names, and NULL when there is none or it has given them back
([`CCommitThread::HoldsResources`]).  The store has its changes by then, and another transaction may have changed them
again, so it must not be read.

What reads both the sealed set and the store reads the store last.  The commit can be made between the two, which leaves
the same change in both; the other way round it could be missed in both.

### [`CWriteTransaction::FindRecord`]

Returns the change to the record of index oi that the transaction sees: the new set's if it has one, else the sealed
set's.

- Returns: NULL if neither changes it, when the store has it as the transaction sees it.

### [`CWriteTransaction::Exists`]

Whether the transaction sees a record of index oi: its own change says so if it has one (FindRecord), and the committed
store if not ([`CCodabase::StoredContains`]).

### [`CWriteTransaction::ExistsBelow`]

Whether there is a record of index oi without the new set's changes: in the sealed set, or if that doesn't change it in
the store.  By the time the new set is committed the sealed set has been, so this is what the store will have then.

### [`CWriteTransaction::FindName`]

Returns the index szName names as the transaction sees it: what the new set, or else the sealed one, says if the
transaction added or removed the name, and the committed store's answer if not ([`CCodabase::StoredGetIndex`]).

- Returns: [`INVALID_O_INDEX`] if the name names nothing, is NULL or is empty.

### [`CWriteTransaction::GetCurrentName`]

Appends to pszName the name of the record of index oi as the transaction sees it: its own change's name if it has
one, and the stored record's if not ([`CCodabase::StoredGetName`]).

- Returns: false if the transaction removed the record, the store doesn't hold it, or its name can't be read or there is
  no memory for it.

### [`CWriteTransaction::GetDataSize`]

Sets puiDataSize to the length of the record of index oi as the transaction sees it.

- Returns: false if the transaction removed the record or the store doesn't hold it.

### [`CWriteTransaction::SetData`]

Replaces the transaction's change to the record of index oi with one that has the new bytes and the record's
present name and bReplacesStored (PutRecord).  It copies the name first, because the change it comes from is the one
replaced.

- Returns: false, logged, if the name can't be read or there is no memory for the change.  The record is then as it was.

### [`CWriteTransaction::AddLocked`]

Adds a record of index oi to the transaction's changes, once the index is locked exclusively.  It fails if the
transaction sees a record of that index or of that name, reserves the name (ReserveNewName), and puts the change,
marked as replacing the stored record if there is one of that index without the new set's changes (ExistsBelow), which
can only be one this transaction removed.  It notes the name in the set before it puts the change, and takes it back
([`CWriteSet::RestoreName`]) if the change couldn't be put.

The longest name is one char shorter than [`MAX_KEY_SIZE`], since the store keeps a name's zero with it.  A longer one
is refused here, because the store would refuse it only as the transaction commits, and a commit that fails part way
stops the Codabase's writes.

- Returns: false, logged, if the index or the name is taken, the name is too long or there is no memory for the change;
  the transaction then sees what it saw before.

### [`CWriteTransaction::SetLocked`]

Changes the bytes of the record of index oi in the transaction's changes, once the index is locked exclusively
(SetData).  A uiDataSize of 0 means the record's present length.

- Returns: false, logged, if the transaction sees no such record or pvData is NULL.

### [`CWriteTransaction::RemoveLocked`]

Removes the record of index oi in the transaction's changes, once the index is locked exclusively.  It marks the
record's name as removed in the new set, and takes that back ([`CWriteSet::RestoreName`]) if the change can't be made.
If the store, or the sealed set, has the record (ExistsBelow) it puts a removal as the change; if the record was only
ever added in the new set, it takes the change out.

- Returns: false if the transaction sees no such record; false, logged, if its name can't be read or there is no memory
  for the change, and the record is then as it was.

### [`CWriteTransaction::CountSetLocked`]

Adds to psCounts how pcSet's changes would change the store's counts.  The store mutex must be locked.

- `pcOver`: the set over it, whose records and names aren't counted here, or NULL.

### [`CWriteTransaction::Finish`]

Marks the transaction as no longer active.
