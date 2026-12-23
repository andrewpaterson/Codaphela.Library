## [`CRecursiveLock`]

A lock the thread that holds it may take again.  It is what guards something whose work calls back into itself: a
logger whose outputs log, an object system whose objects free objects.  It is a LOCK, a [`CMutex`] or a
[`CSpinLock`], whichever suits how long it is held, with the thread that holds it and how many times it has taken
it.  Each Lock is undone by an Unlock, by the same thread; the last Unlock lets the LOCK go.

Two are named: [`CRecursiveMutex`], which the logger holds while it writes a message ([`CLogger`]), and
[`CRecursiveSpinLock`], StandardLib's object system's.

How it knows the holder: miThread is the holder's [`CurrentThreadId`], 0 when no thread holds it.  A thread that
finds its own id there holds the lock, since only the holder writes its id and it writes 0 before it lets go; no
other thread can find its own id there.  So that test needs no lock, only an atomic read.

TryLock, IsLocked and WaitWhileLocked call LOCK's functions of the same names, which only a [`CSpinLock`] has.
They are members of a template, so they are compiled only where called: a [`CRecursiveMutex`] is fine until one of
them is called on it, which doesn't compile.

Unlock doesn't check that the calling thread holds the lock.  One Unlock too many, or one from another thread,
takes the depth below what it should be and lets go of a lock that isn't the caller's.

### [`CRecursiveLock::mcLock`]

The lock underneath, held from a thread's first Lock to its last Unlock.

### [`CRecursiveLock::miThread`]

The id of the thread that holds the lock ([`CurrentThreadId`]), 0 if none does.  The holder writes it, and every
thread reads it, with [`AtomicStore`] and [`AtomicLoad`].

### [`CRecursiveLock::miDepth`]

How many times the holder has locked it and not unlocked it.  Only the holder reads or writes it, so it needs no
atomics.

### [`CRecursiveLock::Init`]

Initialises the lock underneath, held by no thread.

### [`CRecursiveLock::Kill`]

Kills the lock underneath and clears the holder and the depth.  No thread may hold it.

### [`CRecursiveLock::Lock`]

Takes the lock.  If the calling thread holds it already, it adds one to the depth and returns.  Otherwise it
takes the lock underneath, waiting as that lock waits, then writes its id as the holder with a depth of 1.

### [`CRecursiveLock::TryLock`]

Takes the lock if that needs no waiting.  A thread that holds it already adds one to the depth; otherwise it tries
the lock underneath once ([`CSpinLock::TryLock`]).  It compiles only for a LOCK that has a TryLock.

- Returns: true if the calling thread holds the lock now (an Unlock is owed for it), false if another thread does.

### [`CRecursiveLock::Unlock`]

Takes one off the depth, and at 0 clears the holder and lets the lock underneath go.  The calling thread must
hold the lock: it isn't checked.

### [`CRecursiveLock::IsLockedByThisThread`]

Whether the calling thread holds the lock.

### [`CRecursiveLock::Depth`]

How many times the calling thread has locked it and not unlocked it: 0 if it doesn't hold it.

### [`CRecursiveLock::IsLocked`]

Whether any thread holds the lock, as it was when looked at ([`CSpinLock::IsLocked`]).  It compiles only for a
LOCK that has an IsLocked.

### [`CRecursiveLock::WaitWhileLocked`]

Returns once the lock has been seen free, without taking it ([`CSpinLock::WaitWhileLocked`]); it may be held again
by the time the caller looks.  A thread that holds the lock itself never returns from it.  It compiles only for a
LOCK that has a WaitWhileLocked.
