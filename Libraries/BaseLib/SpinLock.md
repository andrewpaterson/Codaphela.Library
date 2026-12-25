## [`CSpinLock`]

A lock for a few instructions' work, which a waiter spins on.  A thread that finds it held waits by trying again,
not by sleeping: for work as short as changing a list or reading a count, the lock is free again before a thread
could have gone to sleep, and a [`CMutex`] put to that use spends microseconds sleeping and waking for every few
nanoseconds of work.  It is not for anything that blocks or runs long while holding it, and it is not recursive
([`CRecursiveSpinLock`] is): a thread that locks one it holds spins for ever.

The lock is one 32 bit word, 0 unlocked and 1 locked.  All zeros is unlocked, so one in static memory is ready
before anything has run, without Init.

Taking it is one atomic exchange, inline (Lock).  A thread that finds it held (LockContended) looks at it up to
2,000 times, pausing the processor between looks ([`AtomicPause`]); after that the holder has probably been
switched out, and the waiter gives up the rest of its time slice on every look ([`ThreadYield`]).  While it waits
it only reads the word, which doesn't take the cache line from the holder, and tries the exchange again when it
sees the word free.  On the HCP65's kernal there is no spinning: every thread runs on one processor, so the holder
can't let go while the waiter runs, and the waiter yields at once.

Unlock doesn't check who holds the lock: any thread's Unlock frees it.  Waiters aren't queued, so a thread can
wait while others take the lock past it.  StandardLib's objects, the thread allocator's lists and the Vulkan
function table are guarded by these.

### [`CSpinLock::miLocked`]

The lock: 0 unlocked, 1 locked.  The functions that threads share read and write it only through [`AtomicLoad`],
[`AtomicStore`] and [`AtomicExchange`].  Init and Kill, which no other thread may be using the lock during, assign it.

### [`CSpinLock::Init`]

Sets the lock unlocked.  Zeroed memory is the same, so a global needs no Init.

### [`CSpinLock::Kill`]

Sets the lock unlocked.  There is nothing to free.

### [`CSpinLock::Lock`]

Takes the lock.  It exchanges 1 into the word; if the word was 0 the caller has it, and otherwise it calls
LockContended to wait.

### [`CSpinLock::TryLock`]

Takes the lock if it is free, with one exchange and no waiting.

- Returns: true if the caller has the lock now, false if another thread holds it.

### [`CSpinLock::Unlock`]

Frees the lock by storing 0.  The caller must be its holder: it isn't checked.

### [`CSpinLock::IsLocked`]

Whether any thread holds the lock, as it was when it was looked at; it may have changed by the time the caller
acts on the answer.

### [`CSpinLock::WaitWhileLocked`]

Returns once the lock has been seen free, without taking it: it may be held again by the time the caller looks.
It looks up to 2,000 times with a pause between looks, then yields the thread's time slice between looks.  A
thread that holds the lock itself never returns from it.

### [`CSpinLock::LockContended`]

Waits for the lock and takes it, when Lock found it held.  It waits until the word is seen free
(WaitWhileLocked), tries the exchange, and goes round again if another thread got there first.  It is out of line
so that Lock's inline part is only the exchange and a test.
