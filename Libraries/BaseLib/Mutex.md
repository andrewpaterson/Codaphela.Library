## [`CMutex`]

A mutex between the threads of one process, which is not recursive.  One thread holds it at a time: Lock waits,
asleep, until it is free, and Unlock lets it go.  It is the lock for anything held longer than a few instructions;
a [`CSpinLock`] is for those, a [`CSharedMutex`] for readers that may share, and a [`CRecursiveLock`] for work
that calls back into itself.

Not recursive means a thread that locks one it already holds waits for itself, for ever.  Only the thread that
locked it may unlock it.

The system's own object is kept in maMutex, so the header includes none of the system's:

- Linux: a `#!text pthread_mutex_t` of the default kind.
- Windows: an `#!text SRWLOCK`, always taken exclusively.
- A W65C816 program built with threads: a 16 bit word, 0 free, 1 held, 2 held with a thread waiting
  (`#!text KernalWordLock`).  Taking a free one is one atomic compare and exchange and no kernal call; a thread
  that finds it held marks it 2 and sleeps on it in the kernal, and an unlock that finds 2 wakes one sleeper.
- The 65C64, and a W65C816 program without threads: nothing.  With one thread there is nothing to lock, and every
  function is empty.

[`CConditionVariable`] is a friend: its Wait reaches the system's mutex in maMutex.  There is no try and no
timeout.

### [`CMutex::maMutex`]

The system's mutex, [`MUTEX_HANDLE_SIZE`] (48) bytes, checked against each system's type when its file is compiled.

### [`CMutex::Init`]

Initialises the mutex, unlocked.  It must be called before Lock: unlike a [`CSpinLock`], a mutex of all zeros
isn't promised to be an unlocked one.

### [`CMutex::Kill`]

Destroys the system's mutex (Linux's; the others have nothing to destroy).  It must not be locked.

### [`CMutex::Lock`]

Takes the mutex, sleeping until it is free if another thread holds it.

### [`CMutex::Unlock`]

Lets the mutex go, so one waiting thread can take it.  The calling thread must hold it.
