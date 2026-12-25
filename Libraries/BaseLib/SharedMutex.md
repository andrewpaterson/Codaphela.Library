## [`CSharedMutex`]

A reader/writer lock between the threads of one process.  It is held by any number of threads at once
(LockShared, for those that only read) or by one alone (Lock, for one that writes).  Neither hold is recursive,
and a shared hold can't be made into an exclusive one: a thread that asks for it alone while holding it shared
waits for itself.

A thread waiting to hold it alone makes the threads that ask for it shared after it wait too: Linux's lock is asked to,
where the C library is glibc, and the kernal's counts the waiting writers.  So readers can't starve a writer, at a cost:
one long shared hold with a writer waiting holds up every reader that comes after.  Which thread Windows' SRW lock lets
in first is Windows' own choice.

The system's own object is kept in maMutex, so the header includes none of the system's:

- Linux: a `#!text pthread_rwlock_t`, made with glibc's writer-preferring kind; glibc's default lets readers in
  past a waiting writer for ever.
- Windows: an `#!text SRWLOCK`.
- A W65C816 program built with threads: five 16 bit words.  A lock word (`#!text KernalWordLock`) guards counts of
  the threads holding it shared, whether one holds it alone, and how many wait to; the waiters sleep in the kernal
  on a fifth word, which every release that may let one in changes.
- The 65C64, and a W65C816 program without threads: nothing; every function is empty.

Each hold is let go by its own function, Unlock for Lock and UnlockShared for LockShared.  Linux lets either go
with the same call, but Windows and the kernal don't: the wrong one corrupts the lock there.  The IDE's indexes
and the compiler's header map and imports are guarded this way.

### [`CSharedMutex::maMutex`]

The system's lock, [`SHARED_MUTEX_HANDLE_SIZE`] (64) bytes, checked against each system's type when its file is
compiled.

### [`CSharedMutex::Init`]

Initialises the lock, held by no thread.  It must be called before any other function.

### [`CSharedMutex::Kill`]

Destroys the system's lock (Linux's; the others have nothing to destroy).  No thread may hold it.

### [`CSharedMutex::Lock`]

Takes the lock alone, sleeping until no thread holds it, shared or alone.  While it waits, later LockShared calls
wait behind it (on Windows, if the system chooses to).

### [`CSharedMutex::Unlock`]

Lets go of a hold taken with Lock, and wakes the threads waiting.

### [`CSharedMutex::LockShared`]

Takes the lock shared, with any other threads that hold it shared.  It sleeps while a thread holds it alone, and while
one waits to, as Lock says.

### [`CSharedMutex::UnlockShared`]

Lets go of a hold taken with LockShared.  When the last shared hold goes, a thread waiting to hold it alone can.
