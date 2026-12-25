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

### [`SLockRequest::bRefused`]

For a waiting request, whether the lock manager has refused it (RefuseIfWaitsForThreadLocked): its
[`CLockManager::Lock`] call, woken, takes it out of the queue and returns LR_Refused.

### [`SLockRequest::iThread`]

For a waiting request, the thread that made it, which it holds up.  It is 0 for a request that holds the lock.

## [`SLockOwner`]

A transaction and the thread that began it, which is the one that can end it.  A lock manager knows transactions only
by their numbers, so its owner lists these for it ([`CCodabase::LockOwners`]) when a wait is to be followed through
threads.

### [`SLockOwner::iTransaction`]

The transaction's start number.

### [`SLockOwner::iThread`]

The thread that began it, which is taken to be the one that will end it.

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
younger transaction so never starts to wait for an older one, and no ring of waiting transactions can form.  An older
one's upgrade can go ahead of a younger one's request that waits already; the younger one finds it when it is next
woken, and dies.  A transaction that restarts with its start number gets older against the others and is granted in the
end.

Each waiting request waits on a condition variable of its own and is woken only when its record's entry
changes.  There is no time limit: a request waits for as long as the holders keep the lock.

Wait-die keeps transactions from waiting for each other in a ring, but not threads.  A thread that waits for one
transaction's lock can't end its others, and it can wait for something the lock manager doesn't know of, such as
another thread's direct call on the [`CCodabase`].  A ring through either never ends.  So the lock manager says who
waits for whom, and can end a wait:

- It keeps the record each waiting transaction waits for (mcWaiting).  WaitedFor lists every transaction that a given
  one waits for, through any number of steps.  WaitsForThread says whether one of a given thread's is among them.
  Given who began the transactions, it follows threads too: a transaction that waits for nothing itself can't end
  while its thread is held up by another's request, so what that request waits for is waited for as well.
- A lock manager initialised with a function calls it each time a request that has to wait has joined a queue, which
  is the only time that who waits for whom gains something.  It calls it with the mutex let go of, as the function may
  take mutexes that come before this one.
- RefuseIfWaitsForThread refuses a waiting request that waits for a transaction of the thread given, and
  RefuseOwnCircles refuses each that waits for another of its own thread's.  A refused request's Lock returns
  LR_Refused, and the transaction is left as it was, without the lock.

One mutex guards everything, and a waiting request gives it up while it waits.  The entries are allocated one by one
and are in memory only.

### [`CLockManager::mcMutex`]

The mutex that guards the entries and mcWaiting.  The public functions that use the entries lock it for their whole
call, but for two.  Lock gives it up while it waits, and while it calls mfWaiting.  ReleaseAll locks it to list the
transaction's entries, and again as it releases each.

### [`CLockManager::mcEntries`]

The entries: each index that is locked or waited for, to its [`CLockEntry`].

### [`CLockManager::mcWaiting`]

The record that each waiting transaction waits for, by the transaction's start number.  Lock puts a transaction in
when its request first has to wait and takes it out as it returns.  A transaction waits for one record at a time, as
its thread is in Lock.

### [`CLockManager::mfWaiting`]

The function Lock calls when a request that has to wait has joined a queue, or NULL.  [`CCodabase`] gives its
[`CCodabase::LockWaiting`].

### [`CLockManager::mpvWaitingContext`]

What mfWaiting is called with: the Codabase, for the Codabase's.

### [`CLockManager::Init`]

Initialises the mutex and the maps of entries and of waiting transactions, empty, and keeps fWaiting and
pvContext.  The form without them keeps NULL: nothing is called.

- `fWaiting`: called by Lock, with pvContext, when a request that has to wait has joined a queue.

### [`CLockManager::Kill`]

Frees every entry and kills the two maps and the mutex.  It doesn't wake waiting requests: none may be waiting when it
is called.

### [`CLockManager::Lock`]

Locks the record of index oi for transaction iTransaction in mode eMode, waiting if it must and may.

If the transaction already holds the lock at least that strongly, it returns at once.  Otherwise it adds a request to
the entry's waiters, at the front if the transaction holds the lock in a weaker mode and at the end if not, and then,
each time it is woken:

- With its request marked refused (bRefused), it takes the request out and returns LR_Refused.
- With no conflict (FindConflicts), it takes the request out of the waiters and grants it (Grant).
- With a conflict and a transaction younger than any it conflicts with, it takes the request out and returns
  LR_Died.  A weaker lock the transaction held stays held until it is released.
- Otherwise it waits on the request's condition variable, which gives up the mutex until WakeWaiters signals it.

The first time the request has to wait, it puts the transaction in mcWaiting and, if there is a function to tell
(mfWaiting), unlocks the mutex, calls it, locks the mutex and looks at all of the above again before it waits: the
lock may have been released meanwhile, or the request refused.  The entry can't have been freed, as the request is in
it.

On the way out it takes the transaction out of mcWaiting, wakes the entry's other waiters, since the queue has
changed, and frees the entry if nothing is left in it.

- `iTransaction`: the transaction's start number; lower is older.
- Returns: LR_Granted; LR_Died if the transaction must abort; LR_Refused if the request was refused as it waited;
  LR_NoMemory if there was no memory for the request.  After the last two the transaction holds what it held before.

### [`CLockManager::Release`]

Releases transaction iTransaction's lock on each record listed in paoiLocked, or on the one of index oi
(ReleaseFromEntry), waking the requests waiting for each.  A record the transaction doesn't hold is passed over.  It
doesn't take out a waiting request: that belongs to the thread waiting in Lock.

The last listed is released first.  A transaction lists its records in order of index, and taking an entry from the
end of mcEntries, which is sorted, moves none of the others.

### [`CLockManager::ReleaseAll`]

Releases every lock transaction iTransaction holds, by listing every entry's index and calling Release.  It looks
at every locked record, so a transaction that knows what it locked calls Release; only the tests call this.

### [`CLockManager::GetMode`]

Returns the mode in which transaction iTransaction holds the record of index oi.

- Returns: the mode, or LM_None if the transaction doesn't hold the lock, waiting or not.

### [`CLockManager::NumLocked`]

Returns how many records have an entry: those some transaction holds or waits for.

### [`CLockManager::WaitedFor`]

Adds to paiWaitedFor every transaction that transaction iTransaction waits for, through any number of steps: those its
waiting request conflicts with, those that each of them waits for, and so on (WaitedForLocked).  It adds none if the
transaction isn't waiting.

### [`CLockManager::WaitsForThread`]

Whether transaction iTransaction waits, through any number of steps, for a transaction that thread iThread began.  A
step goes from a transaction to those its waiting request conflicts with, and from one that isn't waiting to what
holds up the thread that is to end it.

- `pasOwners`: the transactions there are and the threads that began them.  One that isn't in it is followed only
  through its own request.

### [`CLockManager::RefuseIfWaitsForThread`]

Refuses transaction iTransaction's waiting request if the transaction waits for one that thread iThread began, as
WaitsForThread says.  It marks the request (bRefused) and signals its condition variable, and the thread waiting in
Lock takes the request out and returns LR_Refused.  The look and the mark are under one hold of the mutex, so the
request refused is the one that was seen to wait.

- Returns: whether it refused the request.

### [`CLockManager::RefuseOwnCircles`]

Refuses each waiting request of pasOwners' transactions that waits, as WaitsForThread says, for another transaction of
the thread that made it: that thread is the one that would have to end what it waits for.  It takes them in the order
of the list, and a request already refused counts as gone, so of two that are in one ring only the first is refused.

### [`CLockManager::IsCompatible`]

Whether a lock held in mode eHeld lets another transaction hold it in mode eRequested: shared with shared, shared
with update, and update with shared.  Everything else is false, LM_None included.

### [`CLockManager::GetEntry`]

Returns the entry of the record of index oi.  The mutex must be locked.

- `bCreate`: whether to allocate an empty entry and put it in the map if the record has none.
- Returns: the entry; NULL if there is none and bCreate is false, or there is no memory for one.

### [`CLockManager::RemoveEntryIfUnused`]

Frees pcEntry and takes it out of the map if it has no holders and no waiters.  The mutex must be locked.

### [`CLockManager::FindRequest`]

Looks in pasRequests for transaction iTransaction's request.

- Returns: its place in the array, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CLockManager::FindConflicts`]

Works out whether a request by transaction iTransaction for mode eMode conflicts with pcEntry as it stands.  A
conflict is another transaction's holding request that isn't compatible with eMode, or another transaction's waiting
request before iWaitPosition that isn't compatible with it one way or the other.  A waiting request that has been
refused isn't one: it is about to leave the queue.

- `iWaitPosition`: the request's own place among the waiters; only the waiters before it count.
- `pbOlderThanAll`: set to false if any transaction it conflicts with has a lower start number, and to true if not.
- `paiConflicts`: if not NULL, the start number of each transaction it conflicts with is added to it, once.
- Returns: true if anything conflicts.

### [`CLockManager::FindWaitingRequest`]

Finds transaction iTransaction's waiting request, through mcWaiting, and gives its entry and its place among the
entry's waiters.  The mutex must be locked.

- Returns: the request, or NULL if the transaction isn't waiting.

### [`CLockManager::FollowWait`]

Takes one step of who waits for whom: adds to paiWaitedFor each transaction that iTransaction's waiting request
conflicts with (FindConflicts).  The mutex must be locked.

- `iThread`: 0, or the only thread whose request is wanted.
- Returns: false, with nothing added, if the transaction isn't waiting, its request has been refused, or it was made
  on another thread.

### [`CLockManager::WaitedForLocked`]

Does WaitedFor's and WaitsForThread's work; the mutex must be locked.  The list is also its own queue of what is still
to be followed: it adds what iTransaction's request waits for, then takes each transaction in the list in turn and
adds what that one waits for (FollowWait).  A transaction already in the list isn't added again, so a ring of waits
ends, and iTransaction itself is taken out at the end.  It is a loop, not a function that calls itself, as a thread's
stack may be small.

With pasOwners, a transaction that isn't waiting is followed through the thread that began it: what that thread's
waiting request, another transaction's, waits for is added.  With NULL only the records are followed.

### [`CLockManager::WaitsForThreadLocked`]

Does WaitsForThread's work; the mutex must be locked.  It answers false without listing anything if the transaction
isn't waiting or the thread began no other, which are the usual cases.

### [`CLockManager::RefuseIfWaitsForThreadLocked`]

Does RefuseIfWaitsForThread's work; the mutex must be locked.

### [`CLockManager::Grant`]

Makes transaction iTransaction a holder of pcEntry in mode eMode: it raises the mode of the request the transaction
already holds, or adds a holding request.

- Returns: false if there is no memory for the holding request.

### [`CLockManager::WakeWaiters`]

Signals the condition variable of every request waiting in pcEntry, so each checks again whether it can have the
lock.  The mutex must be locked.

### [`CLockManager::ReleaseFromEntry`]

Takes transaction iTransaction's holding request out of pcEntry and wakes the entry's waiters, then frees the entry
if nothing is left in it.  It does nothing to an entry the transaction doesn't hold.  The mutex must be locked.
