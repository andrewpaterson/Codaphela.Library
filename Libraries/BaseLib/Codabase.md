## [`CCodabase`]

A durable database of records kept by index and name, with transactions.  A record is a block of bytes of any size
kept by a 64 bit index ([`OIndex`]); some records also have a unique name.  The Codabase knows nothing of what the
bytes are: StandardLib's [`CObjects`] keeps each object as one record.  It is a [`CDataConnection`], and it is also
where write and read transactions begin.

The records and names themselves are kept by its [`CNamedIndexedData`] (the store), in durable files under the
directory's `Primary` and `Backup` folders.  What this class adds is everything about who may change the store and
when: one mutex over the store, the commits, the direct session, the transactions' locks and reserved names, and the
old versions that read transactions read.

How it is driven:

1. [`CCodabaseFactory::Create`] calls Init, which does no disk work, and Start, which recovers a commit a crash
   interrupted and loads the store.
2. Open starts the direct session; the direct calls (Add, Set, Put, Get, Remove and the rest) then go through it,
   from any thread.  Close commits it.  CommitSoFar commits it and goes on.
3. Or BeginWriteTransaction and BeginReadTransaction make transactions, each used and killed by its caller, with or
   without a session open on another thread.
4. Kill throws away whatever wasn't committed, as a crash would.  It ends the transactions still alive: every call on
   one fails from then on, and it still has to be killed.

The store is only ever changed inside a commit.  A commit applies one write transaction's changes to the store,
flushes it, ends the durable bracket ([`CDurableFileController::End`]), which is what puts the changes on the disk,
and begins the next bracket, all with the store mutex held.  So between commits the store holds exactly what is
committed, and a bracket is always open while the Codabase is started, since even reading the store needs one.

The direct session is a write transaction ([`CWriteTransaction`]) with start number 0, which makes it the oldest:
when it conflicts with another transaction it waits and never dies.  Only one session is open at a time, and a
second Open waits for the first to close.  Without a session, direct reads see the committed store and direct writes
fail, logged.  A session's writes are kept in the session, in memory, until Close or CommitSoFar: Flush writes the
store's caches, not the session.

Write transactions run at the same time as each other and as the session.  They lock the records they use in mcLocks
(wait-die) and reserve the names they add in mcReservedNames; both are held until the transaction commits or aborts.
A read transaction ([`CReadTransaction`]) takes no locks: it reads the store as it was at the last commit when it
began, from mcVersions where a later commit has changed a record.

Two mutexes serialise it.  mcMutex, the store mutex, is held for each read of the store and for a whole commit,
fsyncs included: nothing below this class is thread safe, and even a read changes the caches.  mcSessionMutex is
held for each direct call while it looks for the session and goes through it.  A call that takes both takes the
session mutex first.

If a commit fails part way (a full disk, a failed write) the Codabase is marked failed.  It then refuses Open, new
write transactions and commits until it is killed and started again, when Start recovers the files.  Reads go on
working, but some of the failed commit's changes may be in the caches, so they can show records that were never
committed.

Before Start there is no store.  A direct read then fails with a logged error, a count is 0, and the checks and
IsWriteThrough answer false.

Traps:

- A direct call holds the session mutex while the session waits for a record's lock.  Every other thread's direct call
  waits behind it, reads too.  If the thread whose write transaction holds that lock then makes a direct call, the two
  wait for each other for ever.  A thread with a write transaction should use the transaction, not the Codabase.
- Start doesn't learn whether the store loaded, since [`CNamedIndexedData::Init`] returns nothing.
- The commit number starts at 0 each time the Codabase is initialised; it isn't kept on disk.
- Iterating directly without a session locks each call, not the whole iteration, so it can miss or see what other
  threads commit between its calls.

One process owns a Codabase's directory, and nothing stops a second from opening it.

### [`CCodabase::mcNamedIndexedData`]

The store: the committed records and names, with their caches.  Start initialises it over mcFileController, and
every use of it is under mcMutex.

### [`CCodabase::mcFileController`]

The durable file controller of the directory's `Primary` and `Backup` folders, whose bracket every store file is
changed in.  Init initialises it, Start recovers with it and opens the first bracket, each commit ends one bracket
and begins the next (CommitLocked), and Kill aborts the open one.

### [`CCodabase::mcIndexConfig`]

The config for the store's records and index tree, kept from Init until Start hands it to the store.  If the
Codabase is killed without being started, Kill frees it.

### [`CCodabase::mcNamedConfig`]

The config for the store's names, kept and freed as mcIndexConfig is.

### [`CCodabase::mbStarted`]

Whether Start has initialised the store.  Open and the Begin functions refuse a Codabase that isn't started, and
Kill reads it to know whether there is a store and a bracket to throw away.  The functions that read the store
directly look at it first (IsStarted).

### [`CCodabase::mbControllerInitialised`]

Whether Init could initialise the file controller.  Start fails, logged, if it couldn't.

### [`CCodabase::mcMutex`]

The store mutex.  It guards the store, the versions, the commit number, the open snapshots, the reserved names, the
start numbers, the list of write transactions and mbFailed.  A commit holds it from its first change until the
commit is on the disk.

### [`CCodabase::mbFailed`]

Whether a commit failed part way.  CommitWriteSet and CommitLocked set it; once set, Open, BeginWriteTransaction and
every commit fail, logged, until the Codabase is started again.

### [`CCodabase::mcVersions`]

The records and names as they were before commits changed them, for the open read transactions
([`CCodabaseVersions`]).  ApplyLocked adds to it, the Snapshot functions read it, and RemoveOldVersions drops what no
open snapshot needs.

### [`CCodabase::miCommitNumber`]

The number of the last commit that reached the disk.  The commit being applied is this plus one.  CommitLocked adds
one when a commit is durable, which is the moment new read transactions start to see it.

### [`CCodabase::maiSnapshots`]

The snapshot of every open read transaction, one entry each, so the same number can be there twice.
BeginReadTransaction adds to it and EndRead takes one out.

### [`CCodabase::mcLocks`]

The lock manager the write transactions lock records in.  It has a mutex of its own: a transaction waiting for a
lock doesn't hold the store mutex.

### [`CCodabase::mcReservedNames`]

The names being added by write transactions that haven't committed, each to its transaction's start number.
ReserveName adds to it and ReleaseNames takes out.

### [`CCodabase::miLastStartNumber`]

The start number given to the last write transaction.  They are numbered from 1; the session is 0.

### [`CCodabase::mapcWriters`]

Every write transaction that BeginWriteTransaction made and that hasn't been killed.  The session isn't in it.
HasWriterOnThisThread searches it, and RemoveWriter takes a transaction out.

### [`CCodabase::mapcReaders`]

Every read transaction that BeginReadTransaction made and that hasn't been killed.  EndRead takes one out, and
DetachTransactions ends those left.

### [`CCodabase::mcSessionMutex`]

The session mutex, which guards mpcSession and miSessionThread.  Every direct call holds it for the whole call, so
calls through the session run one at a time.

### [`CCodabase::mcSessionFinished`]

The condition variable an Open waits on while another session is open.  Close wakes every waiter.

### [`CCodabase::mpcSession`]

The direct session, or NULL when none is open.  Open allocates it, and Close and Kill kill and free it.

### [`CCodabase::miSessionThread`]

The thread that opened the session, or 0.  Open and BeginWriteTransaction read it to refuse a thread that would wait
for itself.

### [`CCodabase::Init`]

Initialises the Codabase over szDirectory, not started.  It initialises the file controller over the directory's
`Primary` and `Backup` folders with the sync setting, keeps the two configs for Start, and initialises the mutexes,
the versions, the locks, the reserved names and the lists, all empty.  It reads nothing from the disk: a commit a
crash interrupted is recovered by Start.

- `eSync`: whether each commit is synced to the disk ([`EDurableSync`]).
- `cIndexConfig`: the config for the records and their index tree.
- `cNamedConfig`: the config for the names.

### [`CCodabase::Start`]

Recovers the files and loads the store.  With the store mutex held, it recovers a commit that was interrupted
([`CDurableFileController::Recover`]), begins a bracket, initialises the store in it, ends that bracket and begins
the one that stays open until the first commit.

- Returns: false, logged, if the Codabase is already started, the controller couldn't be initialised or the recovery
  failed; false if a bracket couldn't be begun or ended.

### [`CCodabase::Kill`]

Throws away what wasn't committed and frees everything.  It kills an open session, which aborts it, and ends the
transactions still alive (DetachTransactions).  If the Codabase was started it aborts the open bracket
([`CDurableFileController::Abort`]), so nothing uncommitted reaches the disk, and kills the store; if not, it frees
the two configs Start never handed over.  Then it kills the controller, the versions, the locks and the rest.

### [`CCodabase::Open`]

Starts the direct session.  It waits while another thread's session is open, then allocates a write transaction
with start number 0 and makes it the session, noting the calling thread.

- Returns: false, logged, if the Codabase isn't started, the calling thread has a write transaction (the session
  could wait for it for ever), the calling thread already has the session open, or a commit has failed.

### [`CCodabase::Close`]

Commits the session ([`CWriteTransaction::Commit`]), kills and frees it, and wakes the threads waiting in Open.  The
session is closed whether or not the commit succeeds.

- Returns: false, logged, if no session is open; false if the commit failed, when the session's writes are lost.

### [`CCodabase::BeginWriteTransaction`]

Allocates a write transaction with the next start number, adds it to mapcWriters and returns it.  It doesn't wait
for other transactions: they wait, or die, when they lock records.  The caller kills and frees it.

- Returns: the transaction; NULL, logged, if the Codabase isn't started, the calling thread has the session open, or
  a commit has failed.

### [`CCodabase::BeginReadTransaction`]

Allocates a read transaction whose snapshot is the last commit, and adds the snapshot to maiSnapshots so commits
keep old versions for it.  It never waits for a writer.  The caller kills and frees it.

- Returns: the transaction; NULL, logged, if the Codabase isn't started.

### [`CCodabase::GetLockManager`]

Returns the lock manager.  The tests ask it how many records are locked.

### [`CCodabase::IsFailed`]

Whether a commit failed part way, so that the Codabase refuses writes until it is started again.

### [`CCodabase::NumVersions`]

Returns how many old versions are kept for read transactions ([`CCodabaseVersions::NumVersions`]).  The tests check
with it that versions are dropped when no read transaction needs them.

### [`CCodabase::ValidateConfigInitialised`]

Passes on [`CNamedIndexedData::ValidateConfigInitialised`], under the store mutex: whether the store's configs are
initialised, and false before Start.  A test of the factory calls it.

### [`CCodabase::ValidateConfigKilled`]

Passes on [`CNamedIndexedData::ValidateConfigKilled`]: whether the store's configs have been killed.  It is asked
after Kill, so it locks nothing.

### [`CCodabase::ValidateIdentifiers`]

Passes on [`CNamedIndexedData::ValidateIdentifiers`], under the store mutex: whether every stored name leads to a
record that has that name, and every named record's name leads back to it.  Before Start it is false.

### [`CCodabase::Add`]

Adds a record through the session ([`CWriteTransaction::Add`]).  Nothing reaches the store until the session
commits.

- Returns: false, logged, if no session is open; otherwise what the session returns.

### [`CCodabase::Set`]

Changes a record's bytes through the session ([`CWriteTransaction::Set`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.

### [`CCodabase::Put`]

Adds a record or changes its bytes through the session ([`CWriteTransaction::Put`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.

### [`CCodabase::Get`]

Copies a record's bytes into pvData.  With a session open it reads through the session
([`CWriteTransaction::Get`]), which sees the session's own writes and locks the record, so it can wait for a write
transaction.  Without one it reads the committed store under the store mutex.

- Returns: false if there is no such record, or, with an error logged, before Start.

### [`CCodabase::GetName`]

Gives the name of the record of index oi, through the session if one is open and from the committed store if not.

- Returns: false if there is no such record, or, with an error logged, before Start.

### [`CCodabase::GetIndex`]

Returns the index of the record with the name, through the session if one is open and from the committed store if
not.

- Returns: [`INVALID_O_INDEX`] if no record has the name, or, with an error logged, before Start.

### [`CCodabase::Contains`]

Whether there is a record of index oi, or one with the name, through the session if one is open and in the committed
store if not.  Before Start it logs an error and returns false.

### [`CCodabase::Remove`]

Removes a record through the session ([`CWriteTransaction::Remove`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.

### [`CCodabase::Flush`]

Writes what the store's caches hold unwritten into the open bracket ([`CNamedIndexedData::Flush`]), under the store
mutex.  It doesn't commit, and it doesn't touch a session's writes, which are in the session until Close.  The form
without bClearCache passes false.

- Returns: false if a write failed, or, with an error logged, before Start.

### [`CCodabase::IsWriteThrough`]

Whether the store writes each change at once rather than keeping it in its caches ([`IWT_Yes`]).  Before Start it is
false.

### [`CCodabase::CommitSoFar`]

Commits what the session has written so far and goes on with the session ([`CWriteTransaction::CommitSoFar`]): as
Close then Open would, but with no other thread's session between.

- Returns: false, logged, if no session is open; false if the commit failed, when the session is finished and must
  be closed.

### [`CCodabase::NumIndices`]

Returns how many records there are: the store's count, plus the change an open session would make (the records it
adds less the ones it removes).  Before Start it is 0, as every count here is.

### [`CCodabase::NumIndicesCached`]

Returns how many records the store counts as having their index entry in memory
([`CNamedIndexedData::NumIndicesCached`]), plus the records an open session adds, which are counted as cached though
they are in the session.  Records the session only changed aren't added.

- `iSize`: count only the records whose stored size, header and name included, is this many bytes.

### [`CCodabase::NumDataCached`]

Returns how many records the store counts as having their bytes in its data cache
([`CNamedIndexedData::NumDataCached`]), plus the records an open session adds, counted as NumIndicesCached counts
them.  Nothing calls it.

- `iSize`: count only the records whose stored size is this many bytes.

### [`CCodabase::NumNames`]

Returns how many names there are: the store's count, plus the change an open session would make.

### [`CCodabase::NumNamesCached`]

Returns how many names the store counts as in memory ([`CNamedIndexedData::NumNamesCached`]), plus the names an
open session adds.

### [`CCodabase::Dump`]

Prints the store's names and indices ([`CNamedIndexedData::Dump`]), and nothing before Start.  Nothing calls it: it is
for debugging.

### [`CCodabase::StartIndexIteration`]

Starts going over every record and gives the first.  With a session open it is the session's iteration
([`CWriteTransaction::StartIndexIteration`]), which doesn't use psIterator; without one it is the committed store's,
which walks its tree with psIterator.

- Returns: the first index, or [`INVALID_O_INDEX`] if there are no records or, with an error logged, before Start.

### [`CCodabase::IndexIterate`]

Gives the next record of the iteration, from the session if one is open and from the committed store if not.  Each
call is locked on its own.  An iteration must be finished in the state it was started in: the session's and the
store's iterations keep their place differently.

- Returns: the next index, or [`INVALID_O_INDEX`] when there are no more or, with an error logged, before Start.

### [`CCodabase::StartNameIteration`]

Starts going over every name and gives the first with its index, from the session if one is open and from the
committed store if not.

- Returns: false if there are no names or, with an error logged, before Start.

### [`CCodabase::NameIterate`]

Gives the next name of the iteration with its index, from the session if one is open and from the committed store
if not.

- Returns: false when there are no more or, with an error logged, before Start.

### [`CCodabase::StoredGet`]

Copies a record's bytes from the committed store, under the store mutex, whether or not a session is open.  The
write transactions read through it for records they haven't changed.  The form with puiDataSize sets it to the
record's length and copies at most uiMaxDataSize bytes; the other copies the whole record.

- Returns: false if the store doesn't hold the record.

### [`CCodabase::StoredContains`]

Whether the committed store holds a record of index oi, asked under the store mutex.

### [`CCodabase::StoredGetName`]

Appends to pszName the name the committed store has for the record of index oi, under the store mutex.

- Returns: false if the store doesn't hold the record.

### [`CCodabase::StoredGetIndex`]

Returns the index the committed store has for szName, under the store mutex.

- Returns: [`INVALID_O_INDEX`] if the store doesn't hold the name.

### [`CCodabase::StoredIndices`]

Adds every index the committed store holds to paoi, in one walk under the store mutex.  A write transaction starts
its index iteration from this list.

### [`CCodabase::StoredNames`]

Adds every name the committed store holds to paszNames, in one walk under the store mutex.

### [`CCodabase::SnapshotGet`]

Copies the bytes the record of index oi had at snapshot iSnapshot, under the store mutex (SnapshotGetLocked).  The
read transactions read through it.

- `bAllData`: true to copy the whole record whatever uiMaxDataSize is.
- Returns: false if the record didn't exist at the snapshot.

### [`CCodabase::SnapshotContains`]

Whether a record of index oi existed at snapshot iSnapshot, asked under the store mutex.

### [`CCodabase::SnapshotGetName`]

Appends to pszName the name the record of index oi had at snapshot iSnapshot: the old version's name if the record
has changed since, and the store's if it hasn't.

- Returns: false if the record didn't exist at the snapshot.

### [`CCodabase::SnapshotGetIndex`]

Returns the index szName had at snapshot iSnapshot, under the store mutex (SnapshotGetIndexLocked).

- Returns: [`INVALID_O_INDEX`] if no record had the name then.

### [`CCodabase::SnapshotIndices`]

Adds to paoi every index that existed at snapshot iSnapshot: the store's indices that existed then, and the indices
with old versions that the store no longer holds but that existed then.  Each index is added once; the list isn't
sorted.

### [`CCodabase::SnapshotNames`]

Adds to paszNames every name that existed at snapshot iSnapshot, from the store's names and the names with old
versions.  A name that is in both is added twice; [`CTransactionIteration::SortNames`] takes the repeat out.  The
store's names are gathered in one locking of the store mutex and checked in a second, so a commit can come between;
the check against the snapshot is what decides.

### [`CCodabase::EndRead`]

Takes pcTransaction out of mapcReaders and one entry for its snapshot out of maiSnapshots, and drops the old versions
no open snapshot needs.  [`CReadTransaction::Kill`] calls it.

### [`CCodabase::DetachTransactions`]

Ends each write transaction in mapcWriters ([`CWriteTransaction::Detach`]) and each read transaction in mapcReaders
([`CReadTransaction::Detach`]).  They stay in memory: whoever began them still kills and frees them.  Kill calls it,
while the locks and names they hold are still there to be let go of.

### [`CCodabase::LockObject`]

Locks the record of index oi for transaction iTransaction in mode eMode ([`CLockManager::Lock`]).  It can wait.  It
doesn't take the store mutex.

- Returns: LR_Granted, or LR_Died if the transaction must abort.

### [`CCodabase::ReleaseLocks`]

Releases transaction iTransaction's locks on the records listed in paoiLocked ([`CLockManager::Release`]).

### [`CCodabase::ReserveName`]

Reserves szName for transaction iTransaction, which is about to add a record with it.  Under the store mutex, so
that no other transaction can add the name between the check and the reservation, it fails if the committed store
holds the name or another transaction has it reserved, and otherwise records the transaction as its owner.  It
never waits, so it can't deadlock.

- `bRemovedByTransaction`: true if the transaction removed the name itself, which skips the check of the store.
- Returns: false, logged, if the name is taken.

### [`CCodabase::ReleaseNames`]

Takes out of mcReservedNames each name in paszNames that transaction iTransaction owns.  A transaction calls it when
it commits, aborts or dies.

### [`CCodabase::CommitWriteSet`]

Commits a write transaction's changes.  With the store mutex held for all of it, it applies the removals, then the
additions and changes (ApplyLocked), so a name taken from one record can be given to another, and then commits
(CommitLocked).  If a change can't be applied it marks the Codabase failed, since some of the changes may be in the
caches already.

- `pcRecords`: the transaction's changes, each index to its [`CWriteRecord`].
- Returns: false, logged, if a commit has failed before, a change couldn't be applied, or the commit failed.

### [`CCodabase::RemoveWriter`]

Takes pcTransaction out of mapcWriters, under the store mutex.  [`CWriteTransaction::Kill`] calls it; for the
session, which was never in the list, it finds nothing.

### [`CCodabase::CommitLocked`]

Commits the open bracket and begins the next.  The store mutex must be locked.  It flushes the store unless it
writes through, ends the bracket, begins a new one, and only then adds one to the commit number and drops the old
versions no open snapshot needs.  If any step fails it marks the Codabase failed: the files may be part way through
the commit and the caches may not match them.

- Returns: false, logged, if the commit failed or one had failed before.

### [`CCodabase::ApplyLocked`]

Applies one half of a write transaction's changes to the store.  The store mutex must be locked.

With bRemovals true it removes from the store each record the transaction removed or replaced.  With bRemovals
false it writes each record the transaction didn't remove: it changes the bytes of one the store holds, and adds
one it doesn't, with its name if it has one.

If any read transaction is open, it first keeps each record it is about to change as it is in the store
([`CCodabaseVersions::SaveRecord`]), and the present owner of a name it is about to add
([`CCodabaseVersions::SaveName`]).  With none open it keeps nothing, and none can begin while the mutex is held.

- Returns: false, logged, at the first change the store refuses; the changes before it stay applied.

### [`CCodabase::BeginDirectCall`]

Locks the session mutex.  Every direct call and Close call it first, so the calls that look for the session and go
through it run one at a time.

### [`CCodabase::EndDirectCall`]

Unlocks the session mutex, which BeginDirectCall locked.

### [`CCodabase::NeedsSession`]

Logs that writing directly needs Open first, as an error of the function named szMethod.

- Returns: false always.

### [`CCodabase::IsStarted`]

Whether Start has made the store (mbStarted).  If it hasn't, it logs that a Codabase that isn't started can't be read,
as an error of the function named szMethod.  The direct reads, the iterations and Flush ask it before they use the
store; with a session open the reads and iterations go through the session and don't ask.

- Returns: false if the Codabase isn't started.

### [`CCodabase::HasWriterOnThisThread`]

Whether a write transaction that the calling thread began is still alive, found by searching mapcWriters under the
store mutex.

### [`CCodabase::WouldWaitForThisThread`]

Whether transaction iTransaction, asking for the record of index oi in mode eMode on the calling thread, would wait
for a write transaction that the same thread began.  That one could never let go of its lock, since the thread is the
one waiting.  It looks for a younger transaction of the thread in mapcWriters whose lock on the record
([`CLockManager::GetMode`]) isn't compatible with eMode.  A conflict with an older one isn't a wait: the transaction
dies.

### [`CCodabase::RemoveOldVersions`]

Drops the old versions that no open read transaction can see: those replaced at or before the lowest open snapshot,
or all of them if none is open ([`CCodabaseVersions::RemoveUpTo`]).  The store mutex must be locked.

### [`CCodabase::SnapshotGetLocked`]

Copies the bytes the record of index oi had at snapshot iSnapshot.  The store mutex must be locked.  If the record
has an old version for the snapshot, it copies from that, or fails if the version says the record didn't exist;
otherwise the store still has the record as it was, and it reads the store.

- `puiDataSize`: set to the record's length.  It may be NULL.
- `bAllData`: true to copy the whole record; false to copy at most uiMaxDataSize bytes.
- Returns: false if the record didn't exist at the snapshot.

### [`CCodabase::SnapshotContainsLocked`]

Whether a record of index oi existed at snapshot iSnapshot: what its old version for the snapshot says, or whether
the store holds it if it has none.  The store mutex must be locked.

### [`CCodabase::SnapshotGetIndexLocked`]

Returns the index szName had at snapshot iSnapshot: the name's old version for the snapshot, or the store's answer
if it has none.  The store mutex must be locked.

- Returns: [`INVALID_O_INDEX`] if no record had the name then, or the name is NULL or empty.
