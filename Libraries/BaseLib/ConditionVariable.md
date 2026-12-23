## [`CConditionVariable`]

What a thread waits on, with a [`CMutex`], until another thread wakes it.  It is how a thread sleeps until
something another thread does: a queue gets an item, a job finishes, a flag is set.  What is waited for is the
caller's own data, guarded by the caller's mutex; the condition variable only does the sleeping and the waking.

How it is driven:

- The waiter locks the mutex, and while what it waits for hasn't happened calls Wait.  Wait unlocks the mutex,
  sleeps, and locks it again before it returns.  It can return with no wake, so the test is a loop, not an `if`.
- The other thread locks the same mutex, makes the change, and calls WakeOne or WakeAll (before or after it unlocks).

The system's own object is kept in maCondition, so the header includes none of the system's:

- Linux: a `#!text pthread_cond_t`.
- Windows: a `#!text CONDITION_VARIABLE`, slept on with the mutex's SRW lock.
- A W65C816 program built with threads: a 16 bit word that every wake adds one to.  A waiter reads it before it
  unlocks the mutex and sleeps in the kernal only while the word still has that value, so a wake that comes between
  the unlock and the sleep isn't missed.
- The 65C64, and a W65C816 program without threads: nothing.  There is one thread, so no other can wake a waiter:
  Wait returns at once.  A caller whose loop waits for another thread's change would spin for ever there.

Wait has no timeout.  ThreadLib's worker pool, the compiler's unit schedule and the Codabase's lock manager wait
on these.

### [`CConditionVariable::maCondition`]

The system's condition variable, [`CONDITION_VARIABLE_HANDLE_SIZE`] (64) bytes, checked against each system's
type when its file is compiled.

### [`CConditionVariable::Init`]

Initialises the system's condition variable, with no waiters.  It must be called before any other function.

### [`CConditionVariable::Kill`]

Destroys the system's condition variable (Linux's; the others have nothing to destroy).  No thread may be waiting
on it.

### [`CConditionVariable::Wait`]

Unlocks pcMutex, sleeps until woken, and locks pcMutex again before it returns.  It can return without a wake, so
the caller tests what it waited for again.

- `pcMutex`: the mutex that guards what is waited for.  The calling thread must hold it, locked once.

### [`CConditionVariable::WakeOne`]

Wakes one of the threads waiting, if any is.  A wake with no thread waiting is lost: it isn't kept for the next
Wait, which is why the waiter tests its own data under the mutex first.

### [`CConditionVariable::WakeAll`]

Wakes every thread waiting.  Each returns from its Wait in turn, as it gets the mutex.
