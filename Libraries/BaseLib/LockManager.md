## [`SLockRequest`]

One transaction's request for a lock on a record, held or waiting.  A [`CLockEntry`] keeps the requests that hold its
record's lock in one array and those that wait for it in another.

### [`SLockRequest::iTransaction`]

The start number of the transaction the request is for.  A lower number is an older transaction, and the direct
session's is 0.

### [`SLockRequest::eMode`]

How strongly the lock is held or wanted: LM_Shared, LM_Update or LM_Exclusive.

### [`SLockRequest::pcWake`]

For a waiting request, the condition variable its thread waits on, which is a local of that thread's
[`CLockManager::Lock`] call.  It is NULL for a request that holds the lock.

## [`CLockEntry`]

The transactions that hold one record's lock and those waiting for it.  [`CLockManager::GetEntry`] allocates one the
first time a record is locked, and [`CLockManager::RemoveEntryIfUnused`] frees it when nothing holds or waits for
the record, so entries exist only for records in use.

Its two arrays are of requests ([`SLockRequest`]), one transaction's request for the lock each.

### [`CLockEntry::masHolders`]

The requests that hold the lock, one for each transaction, in the order they were granted.

### [`CLockEntry::masWaiters`]

The requests waiting for the lock, in the order they will be granted: a new request goes at the end, and a request
from a transaction that already holds the lock (an upgrade) goes at the front.

### [`CLockEntry::Init`]

Initialises the two arrays, empty.

### [`CLockEntry::Kill`]

Frees the two arrays.

### [`CLockEntry::IsUnused`]

Whether the entry has no holders and no waiters.

## [`CLockManager`]

Locks records by index for write transactions, with wait-die.  [`CCodabase`] holds one, and a
[`CWriteTransaction`] locks each record before it reads or changes it ([`CWriteTransaction::LockOrDie`], through
[`CCodabase::LockObject`]) and keeps the lock until it commits or aborts ([`CWriteTransaction::ReleaseResources`]).
Locks belong to transactions, named by their start numbers, not to threads.  Names aren't locked here.

A lock has a mode ([`ELockMode`]), each stronger than the one before:

- LM_Shared: "I read it".
- LM_Update: "I read it and will probably write it".  Readers carry on, but only one transaction can hold it, so two
  readers can't both wait to upgrade.
- LM_Exclusive: "I am writing it".

| Requested \ Held | Shared | Update | Exclusive |
|---|---|---|---|
| Shared | yes | yes | no |
| Update | yes | no | no |
| Exclusive | no | no | no |

Lock grants a request at once if nothing conflicts with it.  What conflicts is every other holder whose mode the
request can't share, and every waiting request ahead of it that it can't share with.  Counting the waiters stops a
waiting writer from being passed for ever by new readers.

Deadlocks are prevented with wait-die.  A request that conflicts waits only if its transaction is older than every
transaction it conflicts with; otherwise Lock returns LR_Died ([`ELockResult`]) and the transaction must abort.  A
younger transaction so never waits for an older one, and no ring of waiting transactions can form.  A transaction
that restarts with its start number gets older against the others and is granted in the end.

Each waiting request waits on a condition variable of its own and is woken only when its record's entry changes.
There is no time limit: a request waits for as long as the holders keep the lock.

One mutex guards everything, and a waiting request gives it up while it waits.  The entries are allocated one by one
and are in memory only.

### [`CLockManager::mcMutex`]

The mutex that guards the entries.  Every public function locks it for its whole call; Lock gives it up while it
waits.

### [`CLockManager::mcEntries`]

The entries: each index that is locked or waited for, to its [`CLockEntry`].

### [`CLockManager::Init`]

Initialises the mutex and the map of entries, empty.

### [`CLockManager::Kill`]

Frees every entry and kills the map and the mutex.  It doesn't wake waiting requests: none may be waiting when it is
called.

### [`CLockManager::Lock`]

Locks the record of index oi for transaction iTransaction in mode eMode, waiting if it must and may.

If the transaction already holds the lock at least that strongly, it returns at once.  Otherwise it adds a request
to the entry's waiters, at the front if the transaction holds the lock in a weaker mode and at the end if not, and
then, each time it is woken:

- With no conflict (FindConflicts), it takes the request out of the waiters and grants it (Grant).
- With a conflict and a transaction younger than any it conflicts with, it takes the request out and returns
  LR_Died.  A weaker lock the transaction held stays held until it is released.
- Otherwise it waits on the request's condition variable, which gives up the mutex until WakeWaiters signals it.

On the way out it wakes the entry's other waiters, since the queue has changed, and frees the entry if nothing is
left in it.

- `iTransaction`: the transaction's start number; lower is older.
- Returns: LR_Granted, or LR_Died if the transaction must abort.

### [`CLockManager::Release`]

Releases transaction iTransaction's lock on each record listed in paoiLocked (ReleaseFromEntry), waking the
requests waiting for each.  A record the transaction doesn't hold is passed over.  It doesn't take out a waiting
request: that belongs to the thread waiting in Lock.

### [`CLockManager::ReleaseAll`]

Releases every lock transaction iTransaction holds, by listing every entry's index and calling Release.  It looks
at every locked record, so a transaction that knows what it locked calls Release; only the tests call this.

### [`CLockManager::GetMode`]

Returns the mode in which transaction iTransaction holds the record of index oi.

- Returns: the mode, or LM_None if the transaction doesn't hold the lock, waiting or not.

### [`CLockManager::NumLocked`]

Returns how many records have an entry: those some transaction holds or waits for.

### [`CLockManager::IsCompatible`]

Whether a lock held in mode eHeld lets another transaction hold it in mode eRequested: shared with shared, shared
with update, and update with shared.  Everything else is false, LM_None included.

### [`CLockManager::GetEntry`]

Returns the entry of the record of index oi.  The mutex must be locked.

- `bCreate`: whether to allocate an empty entry and put it in the map if the record has none.
- Returns: the entry, or NULL if there is none and bCreate is false.

### [`CLockManager::RemoveEntryIfUnused`]

Frees pcEntry and takes it out of the map if it has no holders and no waiters.  The mutex must be locked.

### [`CLockManager::FindRequest`]

Looks in pasRequests for transaction iTransaction's request.

- Returns: its place in the array, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CLockManager::FindConflicts`]

Works out whether a request by transaction iTransaction for mode eMode conflicts with pcEntry as it stands.  A
conflict is another transaction's holding request that isn't compatible with eMode, or another transaction's waiting
request before iWaitPosition that isn't compatible with it one way or the other.

- `iWaitPosition`: the request's own place among the waiters; only the waiters before it count.
- `pbOlderThanAll`: set to false if any transaction it conflicts with has a lower start number, and to true if not.
- Returns: true if anything conflicts.

### [`CLockManager::Grant`]

Makes transaction iTransaction a holder of pcEntry in mode eMode: it raises the mode of the request the transaction
already holds, or adds a holding request.

### [`CLockManager::WakeWaiters`]

Signals the condition variable of every request waiting in pcEntry, so each checks again whether it can have the
lock.  The mutex must be locked.

### [`CLockManager::ReleaseFromEntry`]

Takes transaction iTransaction's holding request out of pcEntry and wakes the entry's waiters, then frees the entry
if nothing is left in it.  It does nothing to an entry the transaction doesn't hold.  The mutex must be locked.
