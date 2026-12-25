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
   from any thread.  Close commits it.  CommitSoFar commits it and goes on.  StartCommit does too, without waiting for
   the disk.
3. Or BeginWriteTransaction and BeginReadTransaction make transactions, each used and killed by its caller, with or
   without a session open on another thread.
4. Kill throws away whatever no commit was asked for, as a crash would.  It ends the transactions still alive: every
   call on one fails from then on, and it still has to be killed.

The store is only ever changed inside a commit.  A commit applies one write transaction's changes to the store,
flushes it, ends the durable bracket (EndBracketLocked), which is what puts the changes on the disk,
and begins the next bracket, all with the store mutex held.  So between commits the store holds exactly what is
committed, and a bracket is always open while the Codabase is started, since even reading the store needs one.

The direct session is a write transaction ([`CWriteTransaction`]) with start number 0, which makes it the oldest:
when it conflicts with another transaction it waits and never dies.  Only one session is open at a time, and a
second Open waits for the first to close.  Without a session, direct reads see the committed store and direct writes
fail, logged.  A session's writes are kept in the session, in memory, until Close, CommitSoFar or StartCommit: Flush
writes the store's caches, not the session.

StartCommit hands the session's changes to a thread that commits them ([`CCommitThread`]), and the session goes on over
them.  CommitProgress says when they are durable, or that they failed.  A session has one such commit at a time: another
StartCommit, CommitSoFar and Close wait for it first.

Write transactions run at the same time as each other and as the session.  They lock the records they use in mcLocks
(wait-die) and reserve the names they add in mcReservedNames; both are held until the transaction commits or aborts.
A read transaction ([`CReadTransaction`]) takes no locks: it reads the store as it was at the last commit when it
began, from mcVersions where a later commit has changed a record.

Two mutexes serialise it.  mcMutex, the store mutex, is held for each read of the store and for a whole commit, fsyncs
included: nothing below this class is thread safe, and even a read changes the caches.  mcSessionMutex, the session
mutex, guards the session's fields and the mark that a direct call is under way; it is held only to read and change
them, never through a call.  They are taken in one order: the session mutex, the store mutex, then the lock manager's.
The commit thread's mutex is taken before the store mutex too, and never with the session mutex.

The direct calls, Close among them, run one at a time.  Each begins with BeginDirectCall, which waits while another
thread's call is under way and then marks its own (mbDirectCall), and ends with EndDirectCall.  A call under way holds
no mutex while the session waits for a record's lock.

A thread that has a write transaction and also calls the Codabase directly can make a wait that would never end.  The
direct call that would is refused: it logs an error and returns what it returns when it fails (false,
[`INVALID_O_INDEX`], or 0 for a count).  There are two cases, and in both "waits for" is followed through any number
of transactions and of the threads that they hold up ([`CLockManager::WaitsForThread`]):

- The call waits for another thread's direct call, and that call waits for a record's lock that a write transaction of
  the calling thread has.  BeginDirectCall refuses it.
- The call itself, through the session, waits for a record's lock that a write transaction of its own thread has,
  perhaps through another thread's transaction.  The lock manager refuses the session's request
  ([`CLockManager::RefuseIfWaitsForThread`], LR_Refused), which leaves the session as it was, with what it has written
  and locked.

A thread that has two write transactions or more can make such a wait without a direct call: its older one asks for a
record that another thread's transaction has, which waits, through any number of others, for the thread's younger one.
The older one's call is refused in the same way ([`CLockManager::RefuseOwnCircles`]): it logs an error and returns
false, and its transaction stays active with its changes and locks.

A circle can also close after a call has begun to wait, when some transaction comes to wait for another.  So the lock
manager calls LockWaiting each time a request that has to wait joins a queue, and LockWaiting looks at all of these
again.  Where a circle goes through a direct call, that is what is refused, not a write transaction's call.  In each
case the thread that uses both is the one told, and it can make the call again once its other transaction has
committed or aborted.  A call that closes no circle only waits.

If a commit fails part way (a full disk, a failed write) the Codabase is marked failed.  It then refuses Open, new write
transactions and commits until it is killed and made again (Init and Start), when Start recovers the files.  Reads go on
working, but some of the failed commit's changes may be in the caches, so they can show records that were never
committed.

Before Start there is no store.  A direct read then fails with a logged error, a count is 0, and the checks
answer false.

Traps:

- A refused direct read can't be told from a record that isn't there, except in the log; only the index iteration
  tells (HasIterationFailed).  Whether a call is refused depends on timing, so a program can pass its tests and meet a
  refusal later.  A thread with a write transaction should use the transaction, not the Codabase.
- A write transaction counts as the thread's that began it.  If another thread uses it, a wait through it that would
  never end isn't seen, and a call can be refused though the other thread would have ended the transaction.
- Only a wait of one step is sure never to end.  Through a transaction in between, that one may yet die, so a longer
  circle is refused though something else could still have ended it.
- The commit number starts at 0 each time the Codabase is initialised; it isn't kept on disk.
- Iterating directly without a session locks each call, not the whole iteration, so it can miss or see what other
  threads commit between its calls.

One Codabase at a time has a directory.  Start locks a file in it, `Codabase.lock` ([`CODABASE_LOCK_FILE`]), and fails
if another program, or another Codabase in this one, has it: each has caches and locks of its own, so two would write
over each other.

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

### [`CCodabase::mcLockFile`]

The file `Codabase.lock` in the Codabase's directory, open and locked from Start to Kill ([`CDiskFile::Lock`]), which
is what refuses the directory to anything else.  The operating system lets go of it when the program ends, however it
ends.  It is empty, and stays when the Codabase is killed.

### [`CCodabase::mbStarted`]

Whether Start has initialised the store.  Open and the Begin functions refuse a Codabase that isn't started, and
Kill reads it to know whether there is a store and a bracket to throw away.  The functions that read the store
directly look at it first (IsStarted).

### [`CCodabase::mbControllerInitialised`]

Whether Init could initialise the file controller and make the paths of the lock file and the two folders.  Start fails,
logged, if it couldn't.

### [`CCodabase::mcMutex`]

The store mutex.  It guards the store, the versions, the commit number, the open snapshots, the reserved names, the
start numbers, the lists of write and read transactions and mbFailed.  A commit holds it as it changes the store, and
lets go of it while it writes the files (EndBracketLocked).

### [`CCodabase::mcWritten`]

What LockWritten waits on while a commit is writing the files.  EndBracketLocked and HoldWrites wake it.

### [`CCodabase::mbWriting`]

Whether a commit is writing the files without the store mutex.  EndBracketLocked sets and clears it.  The store may be
read then and not changed.

### [`CCodabase::mbWritesHeld`]

Whether a commit is to wait before it writes the files.  Only HoldWrites sets it.

### [`CCodabase::mbFailed`]

Whether a commit failed part way.  CommitWriteSet and CommitLocked set it; once set, Open, BeginWriteTransaction and
every commit fail, logged, until the Codabase is killed and made again (Init and Start).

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

The session mutex, which guards mpcSession, miSessionThread, mbDirectCall, miDirectCallThread and the two counts of
waiting threads.  It is held while they are read or changed, and through BeginDirectCall's and LockWaiting's look at
who waits for whom, but never through a direct call.

### [`CCodabase::mcSessionFinished`]

The condition variable an Open waits on while a session is open or a direct call is under way.  EndDirectCall wakes
every waiter, so Close's own call wakes them as it ends.

### [`CCodabase::mcDirectCallEnded`]

The condition variable a direct call waits on, in BeginDirectCall, while another thread's is under way.  EndDirectCall
wakes one waiter, and LockWaiting wakes them all, to look again at whether their wait can end.

### [`CCodabase::mcCommitThread`]

The thread that commits what the session has sealed ([`CCommitThread`]).  It isn't started before the first StartCommit.

### [`CCodabase::mpcSession`]

The direct session, or NULL when none is open.  Open allocates it, and Close and Kill kill and free it.  Open and
Close change it with the session mutex held and no other direct call under way, so a direct call reads it without the
mutex.

### [`CCodabase::miSessionThread`]

The thread that opened the session, or 0.  Open and BeginWriteTransaction read it to refuse a thread that would wait
for itself.

### [`CCodabase::mbDirectCall`]

Whether a direct call is under way.  BeginDirectCall sets it and EndDirectCall clears it, and by it the direct calls
run one at a time.

### [`CCodabase::mbIterationRefused`]

Whether the index iteration ended because one of its direct calls was refused (BeginDirectCall).  StartIndexIteration
and IndexIterate set it through SetIterationRefused, and HasIterationFailed returns it.

### [`CCodabase::miDirectCallThread`]

The thread that makes the direct call under way, or 0.  LockWaiting reads it to see whether the session has come to
wait for a write transaction of that thread.

### [`CCodabase::miDirectCallsWaiting`]

How many threads wait in BeginDirectCall.  EndDirectCall and LockWaiting wake nobody when it is 0.

### [`CCodabase::miOpensWaiting`]

How many threads wait in Open.  EndDirectCall wakes nobody on mcSessionFinished when it is 0.

### [`CCodabase::Init`]

Initialises the Codabase over szDirectory, not started.  It initialises the file controller over the directory's
`Primary` and `Backup` folders with the sync setting, keeps the two configs for Start, and initialises the mutexes,
the versions, the locks, the reserved names and the lists, all empty.  It reads nothing from the disk: a commit a
crash interrupted is recovered by Start.

- `eSync`: whether each commit is synced to the disk ([`EDurableSync`]).
- `cIndexConfig`: the config for the records and their index tree.
- `cNamedConfig`: the config for the names.

### [`CCodabase::Start`]

Locks the directory (LockDirectory), recovers the files and loads the store.  If something else has the directory it
does nothing, and can be called again once that has let go.  With the store mutex held, it recovers a commit that was
interrupted ([`CDurableFileController::Recover`]), begins a bracket, initialises the store in it, ends that bracket
and begins the one that stays open until the first commit.

If the store's files can't be read, or the bracket that starts it can't be ended or the next begun, it aborts the
bracket and kills what it made of the store (AbandonStart).  Files that couldn't be read are left as they were; what an
End that failed had written is put right by the next Start's recovery.  The configs go with the store, so a Codabase
that failed so isn't started and can only be killed.

- Returns: false, logged, if the Codabase is already started or failed to start before, the controller couldn't be
  initialised, the directory couldn't be locked, the recovery failed or the store's files make no sense
  ([`CIndexedFiles::ReadIndexedFileDescriptors`]); false if a bracket couldn't be begun or ended.

### [`CCodabase::AbandonStart`]

Aborts the bracket Start began, kills the store it made in it and lets go of the store mutex, which Start holds.  Start
calls it when the store can't be read or its first bracket fails.

### [`CCodabase::LockDirectory`]

Makes the directory if it isn't there, opens `Codabase.lock` in it, making that too, and locks it.  The file is never
deleted: another program may have opened it and be about to lock it, and a third would then make and lock a new one,
so both would have the directory.

- Returns: false if it couldn't be opened, as in a directory that can't be written to, or something else has it
  locked.

### [`CCodabase::NumSessionNewIndicesLocked`]

Returns how many records the open session adds ([`CWriteTransaction::CountChangesLocked`]), or 0 when no session is
open.  NumIndicesCached and NumDataCached add it to the store's counts.  The caller holds mcMutex.

### [`CCodabase::KillTreeObjects`]

Ends a data orderer and an eviction strategy that a config holds, as each was given to it ([`CLife::Kill`]).  An index
tree does it with those it was given, so this is only for a Codabase that is killed without having started.

### [`CCodabase::Kill`]

Throws away what wasn't committed and frees everything.  It kills an open session, which aborts it, and ends the
transactions still alive (DetachTransactions).  If the Codabase was started it aborts the open bracket
([`CDurableFileController::Abort`]), so nothing uncommitted reaches the disk, and kills the store; if not, it frees
the two configs with the eviction strategies they hold (KillTreeObjects), unless a Start that failed has.  Then it
kills the controller, lets go of the directory (mcLockFile), and kills the versions, the locks and the rest.

### [`CCodabase::Open`]

Starts the direct session.  It waits while another thread's session is open or a direct call is under way, then
allocates a write transaction with start number 0 and makes it the session, noting the calling thread.

- Returns: false, logged, if the Codabase isn't started, the calling thread has a write transaction (the session
  could wait for it for ever), the calling thread already has the session open, a commit has failed, or there is no
  memory for the session.

### [`CCodabase::Close`]

Commits the session ([`CWriteTransaction::Commit`]), then takes it out, kills and frees it.  It is a direct call as
the others are (BeginDirectCall), and the end of its call wakes the threads waiting in Open.  Once the commit has been
tried the session is closed, whether or not it succeeded.

- Returns: false, logged, if no session is open, or if the call is refused (BeginDirectCall), when the session stays
  open; false if the commit failed, when the session's writes are lost.

### [`CCodabase::BeginWriteTransaction`]

Allocates a write transaction with the next start number, adds it to mapcWriters and returns it.  It doesn't wait
for other transactions: they wait, or die, when they lock records.  The caller kills and frees it.

- Returns: the transaction; NULL, logged, if the Codabase isn't started, the calling thread has the session open, a
  commit has failed, or there is no memory for the transaction.

### [`CCodabase::BeginReadTransaction`]

Allocates a read transaction whose snapshot is the last commit, and adds the snapshot to maiSnapshots so commits keep
old versions for it.  It waits for no writer, except while a commit is writing the files.  The caller kills and frees
it.

- Returns: the transaction; NULL, logged, if the Codabase isn't started or there is no memory for the transaction.

### [`CCodabase::GetLockManager`]

Returns the lock manager.  The tests ask it how many records are locked.

### [`CCodabase::IsFailed`]

Whether a commit failed part way, so that the Codabase refuses writes until it is killed and made again.

### [`CCodabase::StopCommitAfter`]

Makes the next commit stop part way, as a crash there would leave it ([`CDurableSet::StopEndAfter`]).  The commit
returns false and the Codabase refuses writes (IsFailed).  A test then kills it and starts another on the directory,
which recovers.

- `uiSteps`: how many of the commit's steps are done first.  With as many as it has, or more, it isn't stopped.

### [`CCodabase::HoldStartedCommits`]

Sets whether a commit that StartCommit starts is left unbegun ([`CCommitThread::Hold`]), so that a test can use the
session over it for as long as it needs.  While it is held back, whatever waits for that commit doesn't return:
CommitSoFar, Close and another StartCommit.  Kill makes the commit and ends.

### [`CCodabase::HoldWrites`]

Sets whether a commit waits just before it writes the files, the store mutex let go of, so that a test can read the
store meanwhile for as long as it needs.  While it is held back, whatever would change the store waits (LockWritten),
Close and Kill among it.

### [`CCodabase::IsWriting`]

Returns whether a commit is writing the files, or is held back just before it does (HoldWrites).  The tests ask it.

### [`CCodabase::NumVersions`]

Returns how many old versions are kept for read transactions ([`CCodabaseVersions::NumVersions`]).  The tests check
with it that versions are dropped when no read transaction needs them.

### [`CCodabase::NumUnread`]

Returns how many times a node of the store's indices couldn't be read ([`CNamedIndexedData::NumUnread`]), under the
store mutex.  [`CWriteTransaction`]'s iterations ask it before and after they look for a record or a name: if it has
changed, one that wasn't found may be there.  Another thread's reads count in it too.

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

- Returns: false, logged, if no session is open; otherwise what the session returns.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::Set`]

Changes a record's bytes through the session ([`CWriteTransaction::Set`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::Put`]

Adds a record or changes its bytes through the session ([`CWriteTransaction::Put`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::Get`]

Copies a record's bytes into pvData.  With a session open it reads through the session
([`CWriteTransaction::Get`]), which sees the session's own writes and locks the record, so it can wait for a write
transaction.  Without one it reads the committed store under the store mutex.

- Returns: false if there is no such record, or, with an error logged, before Start.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::GetName`]

Gives the name of the record of index oi, through the session if one is open and from the committed store if not.

- Returns: false if there is no such record, or, with an error logged, before Start.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::GetIndex`]

Returns the index of the record with the name, through the session if one is open and from the committed store if
not.

- Returns: [`INVALID_O_INDEX`] if no record has the name, or, with an error logged, before Start.  It is also
  [`INVALID_O_INDEX`], logged, if the call is refused (BeginDirectCall).

### [`CCodabase::Contains`]

Whether there is a record of index oi, or one with the name, through the session if one is open and in the committed
store if not.  Before Start it logs an error and returns false.  It also returns false, logged, if the call is refused
(BeginDirectCall).

### [`CCodabase::HasRecord`]

As Contains with an index, but the session takes no lock on the record ([`CWriteTransaction::HasRecord`]).

### [`CCodabase::ContainsInside`]

Answers Contains (bLock) and HasRecord: through the session if one is open, else from the committed store under the
store mutex.

### [`CCodabase::Remove`]

Removes a record through the session ([`CWriteTransaction::Remove`]).

- Returns: false, logged, if no session is open; otherwise what the session returns.  It is also false, logged, if the
  call is refused (BeginDirectCall).

### [`CCodabase::Flush`]

Writes what the store's caches hold unwritten into the open bracket ([`CNamedIndexedData::Flush`]), under the store
mutex.  It doesn't commit, and it doesn't touch a session's writes, which are in the session until Close.  The form
without bClearCache passes false.

- Returns: false if a write failed, or, with an error logged, before Start.

### [`CCodabase::CommitSoFar`]

Commits what the session has written so far and goes on with the session ([`CWriteTransaction::CommitSoFar`]): as
Close then Open would, but with no other thread's session between.

- Returns: false, logged, if no session is open; false if the commit failed, when the session is finished and must be
  closed.  It is also false, logged, if what the session holds isn't a whole world (SetWorldState), when it goes on
  with it uncommitted, or if the call is refused (BeginDirectCall).

### [`CCodabase::StartCommit`]

Starts a commit of what the session has written so far and goes on with the session, without waiting for the disk
([`CWriteTransaction::StartCommit`]).  If the last commit started is still under way it waits for that first.

- Returns: false, logged, if no session is open, if what it holds isn't a whole world (SetWorldState), or if the call is
  refused (BeginDirectCall); false if the last commit started failed, when the session is finished and must be closed.
  Whether this one is made is what CommitProgress says.

### [`CCodabase::CommitProgress`]

Returns how far the commit the session started is ([`CWriteTransaction::CommitProgress`]).  With no session open, or if
the call is refused (BeginDirectCall), it returns CP_None.

### [`CCodabase::UncommittedBytes`]

Returns the bytes of the session's changes ([`CWriteTransaction::UncommittedBytes`]).  With no session open, or if the
call is refused (BeginDirectCall), it returns 0.  Other write transactions' changes aren't counted.

### [`CCodabase::SetWorldState`]

Passes eWorldState to the session ([`CWriteTransaction::SetWorldState`]).  With no session open it does nothing, as
nothing waits to be committed.

### [`CCodabase::NumIndices`]

Returns how many records there are: the store's count, plus the change an open session would make (the records it adds
less the ones it removes).  Before Start it is 0, as every count here is.  It returns 0, logged, if the call is
refused (BeginDirectCall).

### [`CCodabase::NumIndicesCached`]

Returns how many records the store counts as having their index entry in memory
([`CNamedIndexedData::NumIndicesCached`]), plus the records an open session adds, which are counted as cached though
they are in the session.  Records the session only changed aren't added.  It returns 0, logged, if the call is refused
(BeginDirectCall).

### [`CCodabase::NumDataCached`]

Returns how many records the store counts as having their bytes in its data cache
([`CNamedIndexedData::NumDataCached`]), plus the records an open session adds, counted as NumIndicesCached counts
them.  Only tests call it.  It returns 0, logged, if the call is refused (BeginDirectCall).

- `iSize`: count only the records whose stored size, header and name included, is this many bytes.

### [`CCodabase::NumNames`]

Returns how many names there are: the store's count, plus the change an open session would make.  It returns 0,
logged, if the call is refused (BeginDirectCall).

### [`CCodabase::NumNamesCached`]

Returns how many names the store counts as in memory ([`CNamedIndexedData::NumNamesCached`]), plus the names an open
session adds.  It returns 0, logged, if the call is refused (BeginDirectCall).

### [`CCodabase::Dump`]

Prints the store's names and indices ([`CNamedIndexedData::Dump`]), and nothing before Start.  It is for debugging, and
only a test calls it.

### [`CCodabase::StartIndexIteration`]

Starts going over every record and gives the first.  With a session open it is the session's iteration
([`CWriteTransaction::StartIndexIteration`]), which doesn't use psIterator; without one it is the committed store's,
which walks its tree with psIterator.

- Returns: the first index, or [`INVALID_O_INDEX`] if there are no records or, with an error logged, before Start.  It
  is also [`INVALID_O_INDEX`], logged, if the call is refused (BeginDirectCall).

### [`CCodabase::IndexIterate`]

Gives the next record of the iteration, from the session if one is open and from the committed store if not.  Each
call is locked on its own.  An iteration must be finished in the state it was started in: the session's and the
store's iterations keep their place differently.

- Returns: the next index, or [`INVALID_O_INDEX`] when there are no more or, with an error logged, before Start.  It
  is also [`INVALID_O_INDEX`], logged, if the call is refused (BeginDirectCall).

### [`CCodabase::HasIterationFailed`]

Whether the index iteration ended because a call of it was refused (BeginDirectCall), or because the session's
iteration failed ([`CWriteTransaction::HasIterationFailed`]).  Without a session it doesn't tell of a record the
committed store couldn't read.

### [`CCodabase::NextStoredIndex`]

The next index of the committed store, whether a session is open or not ([`CDataReader::NextStoredIndex`]).  Each call
is locked on its own.  A refused call (BeginDirectCall), or one before Start, ends the walk with the iterator's
bPassedOver set.

### [`CCodabase::StartNameIteration`]

Starts going over every name and gives the first with its index, from the session if one is open and from the
committed store if not.

- Returns: false if there are no names or, with an error logged, before Start.  It is also false, logged, if the call
  is refused (BeginDirectCall).  poi is then [`INVALID_O_INDEX`].

### [`CCodabase::NameIterate`]

Gives the next name of the iteration with its index, from the session if one is open and from the committed store
if not.

- Returns: false when there are no more or, with an error logged, before Start.  It is also false, logged, if the call
  is refused (BeginDirectCall).  poi is then [`INVALID_O_INDEX`].

### [`CCodabase::StoredGet`]

Copies a record's bytes from the committed store, under the store mutex, whether or not a session is open.  The write
transactions read through it for records they haven't changed.  The form with puiDataSize sets it to the record's length
and copies at most uiMaxDataSize bytes, or the whole record if that is 0; the other copies the whole record.

- Returns: false if the store doesn't hold the record.

### [`CCodabase::StoredContains`]

Whether the committed store holds a record of index oi, asked under the store mutex.

### [`CCodabase::StoredGetName`]

Appends to pszName the name the committed store has for the record of index oi, under the store mutex.

- Returns: false if the store doesn't hold the record, or its name can't be read ([`CNamedIndexedData::GetName`]).

### [`CCodabase::StoredGetIndex`]

Returns the index the committed store has for szName, under the store mutex.

- Returns: [`INVALID_O_INDEX`] if the store doesn't hold the name.

### [`CCodabase::StoredIndices`]

Adds every index the committed store holds to paoi, in one walk under the store mutex.  A write transaction starts
its index iteration from this list.

- Returns: false if a node of the index or a record couldn't be read, which is logged, or there was no memory for an
  index.  paoi then has those that could be read, up to the record.

### [`CCodabase::StoredNames`]

Adds every name the committed store holds to paszNames, in one walk under the store mutex.

- Returns: false if a node of the names' index couldn't be read, which is logged, or there was no memory for a name.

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

- Returns: false if the record didn't exist at the snapshot, or, logged, if there is no memory for its name.

### [`CCodabase::SnapshotGetIndex`]

Returns the index szName had at snapshot iSnapshot, under the store mutex (SnapshotGetIndexLocked).

- Returns: [`INVALID_O_INDEX`] if no record had the name then.

### [`CCodabase::SnapshotIndices`]

Adds to paoi every index that existed at snapshot iSnapshot: the store's indices that existed then, and the indices
with old versions that the store no longer holds but that existed then.  Each index is added once; the list isn't
sorted.

- Returns: false if a node of the index or a record couldn't be read, or there was no memory for an index: paoi hasn't
  them all.

### [`CCodabase::SnapshotNames`]

Adds to paszNames every name that existed at snapshot iSnapshot, from the store's names and the names with old
versions.  A name that is in both is added twice; [`CTransactionIteration::SortNames`] takes the repeat out.  The
store's names are gathered in one locking of the store mutex and checked in a second, so a commit can come between;
the check against the snapshot is what decides.

- Returns: false if StoredNames does, a node of the names couldn't be read, or there was no memory for a name:
  paszNames hasn't them all.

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

- Returns: LR_Granted; LR_Died if the transaction must abort; LR_Refused if the request was refused as it waited,
  which LockWaiting does; LR_NoMemory if there was no memory for the request.

### [`CCodabase::ReleaseLocks`]

Releases transaction iTransaction's locks on the records listed in paoiLocked ([`CLockManager::Release`]).

### [`CCodabase::ReleaseLock`]

Releases transaction iTransaction's lock on the record of index oi ([`CLockManager::Release`]).

### [`CCodabase::ReserveName`]

Reserves szName for pcTransaction, which is about to add a record with it.  Under the store mutex, so that no other
transaction can add the name between the check and the reservation, it fails if the committed store holds the name or
another transaction has it reserved, and otherwise records the transaction as its owner.  It never waits, so it can't
deadlock.

A name the store holds is free all the same if the record it names there goes with pcTransaction's changes
([`CWriteTransaction::RemovesStored`]).

- Returns: false, logged, if the name is taken or there is no memory to reserve it.

### [`CCodabase::ReleaseNames`]

Takes out of mcReservedNames each name in paszNames that transaction iTransaction owns, leaving out those in paszKept.
A transaction calls it when it commits, aborts or dies.

- `paszKept`: names in order that aren't to be given back yet, or NULL.

### [`CCodabase::CommitWriteSet`]

Commits a write transaction's changes.  It waits for a commit that is being written (LockWritten).  Then it applies the
removals, then the additions and changes (ApplyLocked), so a name taken from one record can be given to another, and
then commits (CommitLocked).  If a change can't be applied it marks the Codabase failed, since some of the changes may
be in the caches already.

- `pcRecords`: the transaction's changes, each index to its [`CWriteRecord`].
- Returns: false, logged, if a commit has failed before, a change couldn't be applied, or the commit failed.

### [`CCodabase::RemoveWriter`]

Takes pcTransaction out of mapcWriters, under the store mutex.  [`CWriteTransaction::Kill`] calls it; for the
session, which was never in the list, it finds nothing.

### [`CCodabase::CommitLocked`]

Commits the open bracket and begins the next.  The store mutex must be locked.  It flushes the store, ends
the bracket (EndBracketLocked), begins a new one, and only then adds one to the commit number and drops the old
versions no open snapshot needs.  If any step fails it marks the Codabase failed: the files may be part way through
the commit and the caches may not match them.

- Returns: false, logged, if the commit failed or one had failed before.

### [`CCodabase::EndBracketLocked`]

Ends the durable bracket, letting other threads read the store while the files are written.  The store mutex must be
locked, and the caches flushed.  It starts the end ([`CDurableFileController::StartEnd`]), sets mbWriting, lets go of
the store mutex for [`CDurableFileController::WriteFiles`], and locks it again to finish.

A read meanwhile may load a record from the files and evict others from the caches.  Nothing evicted has to be written,
as the caches were flushed, and a durable file refuses to be written then.

In a program built with Libc65 it is [`CDurableFileController::End`], the store mutex held throughout, as the HCP65
can't have a file open for reading and for writing at once.

- Returns: false, logged, if a file or a mark couldn't be written.

### [`CCodabase::LockWritten`]

Locks the store mutex once no commit is writing the files.  Whatever changes the store or its caches' contents takes it
so (CommitWriteSet, Flush), and whatever mustn't see a commit that isn't on the disk yet: a new read transaction, and
the direct calls made without a session.  The transactions' own reads don't: a record that a commit is writing is still
locked by its transaction.

### [`CCodabase::ApplyLocked`]

Applies one half of a write transaction's changes to the store.  The store mutex must be locked.

With bRemovals true it removes from the store each record the transaction removed or replaced.  With bRemovals
false it writes each record the transaction didn't remove: it changes the bytes of one the store holds, and adds
one it doesn't, with its name if it has one.

If any read transaction is open, it first keeps each record it is about to change as it is in the store
([`CCodabaseVersions::SaveRecord`]), and the present owner of a name it is about to add
([`CCodabaseVersions::SaveName`]).  With none open it keeps nothing, and none can begin while the mutex is held.

- Returns: false, logged, at the first change the store refuses, or the first for which a node of the indices couldn't
  be read, since a record or a name that is there then looks as if it isn't; the changes before it stay applied.

### [`CCodabase::BeginDirectCall`]

Begins a direct call.  Every direct call and Close call it first and EndDirectCall last.  It waits while another
thread's direct call is under way, then sets mbDirectCall and notes the calling thread, so the calls that look for the
session and go through it run one at a time.  The session mutex is held to look and to wait, not through the call.

Before each wait, if the calling thread began a write transaction (HasWriterOnThisThread), it looks whether the wait
could ever end.  It lists the write transactions (LockOwners) and asks the lock manager whether the session waits for
one of this thread's, through any number of transactions ([`CLockManager::WaitsForThread`]).  If it does, the call
under way can't end before this thread ends its transaction, so the call is refused.  A thread with no write
transaction is never refused, and LockWaiting wakes the wait to look again when who waits for whom has gained
something.

- Returns: false if the call is refused, when no call is begun and EndDirectCall isn't to be called.  It logs nothing:
  its caller does, with RefusedDirectCall.

### [`CCodabase::EndDirectCall`]

Ends the direct call that BeginDirectCall began.  With the session mutex held it clears mbDirectCall and
miDirectCallThread, wakes one thread waiting in BeginDirectCall, if any is, and wakes the threads waiting in Open, if
any are.

### [`CCodabase::RefusedDirectCall`]

Logs that another thread's direct call waits for a write transaction of this thread, as an error of the function named
szMethod.  The function's name is made only for the error, by the caller.

- Returns: false always.

### [`CCodabase::SetIterationRefused`]

Sets mbIterationRefused to bRefused, holding mcSessionMutex.

### [`CCodabase::LockOwners`]

Adds to pasOwners each write transaction in mapcWriters and the thread that began it
([`CWriteTransaction::GetThread`]), under the store mutex.  The session isn't in the list.

### [`CCodabase::LockWaiting`]

Looks for waits that can never end, once a request has joined a lock's queue, and has the lock manager refuse one
request of each.  mcLocks calls it ([`CLockManager::Lock`]) on the thread that made the request, with the lock manager's
mutex let go of.  The new request can have closed a circle through a thread.  The static form is the function that Init
gives the lock manager; it calls the other on pvCodabase.

With the session mutex held, it lists the write transactions (LockOwners) and then:

- If a direct call is under way, it has the lock manager refuse the session's waiting request if the session waits for
  a write transaction that the thread making the call began, through any number of transactions
  ([`CLockManager::RefuseIfWaitsForThread`]).  The request that joined may be the session's own, so this is also where
  a direct call is refused as it asks for a lock.  It also wakes the threads waiting in BeginDirectCall, which look
  again.
- It has the lock manager refuse each write transaction's request that waits, in the same way, for another transaction
  of the thread that made it ([`CLockManager::RefuseOwnCircles`]).

It takes the session mutex whether or not a thread waits, so that it can't run between a waiting call's look and its
wait.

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
dies.  It looks at who holds the record only, not at what that holder waits for, so a wait through another thread's
transaction isn't seen here.  LockWaiting sees that.

### [`CCodabase::RemoveOldVersions`]

Drops the old versions that no open read transaction can see: those replaced at or before the lowest open snapshot,
or all of them if none is open ([`CCodabaseVersions::RemoveUpTo`]).  The store mutex must be locked.

### [`CCodabase::SnapshotGetLocked`]

Copies the bytes the record of index oi had at snapshot iSnapshot.  The store mutex must be locked.  If the record
has an old version for the snapshot, it copies from that, or fails if the version says the record didn't exist;
otherwise the store still has the record as it was, and it reads the store.

- `puiDataSize`: set to the record's length.  It may be NULL.
- `bAllData`: true to copy the whole record; false to copy at most uiMaxDataSize bytes, all of them if that is 0.
- Returns: false if the record didn't exist at the snapshot.

### [`CCodabase::SnapshotContainsLocked`]

Whether a record of index oi existed at snapshot iSnapshot: what its old version for the snapshot says, or whether
the store holds it if it has none.  The store mutex must be locked.

### [`CCodabase::SnapshotGetIndexLocked`]

Returns the index szName had at snapshot iSnapshot: the name's old version for the snapshot, or the store's answer
if it has none.  The store mutex must be locked.

- Returns: [`INVALID_O_INDEX`] if no record had the name then, or the name is NULL or empty.
