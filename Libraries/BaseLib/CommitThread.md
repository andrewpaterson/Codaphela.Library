## [`CCommitThread`]

Commits a Codabase's direct session's sealed set on a thread of its own.  A session that starts a commit without
waiting for it ([`CWriteTransaction::StartCommit`]) seals its [`CWriteSet`], hands it to this, and goes on with a new
one.  Each [`CCodabase`] has one, and there is one sealed set at a time.

The thread is started by the first commit handed to it, so a Codabase that never starts one has no thread, and it ends
when the Codabase is killed.  A program built with Libc65 has none, as a second thread would share the only processor:
Start returns false, and the session commits before StartCommit returns.

What happens to a sealed set:

1. Commit gives the thread its changes.  From here on the session only reads the set.
2. The thread applies and commits them ([`CCodabase::CommitWriteSet`]), with none of this class's mutexes held.
3. Once they are durable it gives back the set's locks and reserved names, but for those the session's new set has too
   ([`CWriteTransaction::ReleaseSealed`]).  From then on the session no longer looks in the sealed set (HoldsResources):
   the store has its changes, and another transaction may have changed them since.
4. The session's next direct call takes the result (Take) and kills the set.

If the commit fails, the set's locks and names are kept until the session is told, which then finishes.

mcMutex guards the thread's state, and which of the session's two sets has a lock or a name: the session holds it (Lock)
to take one for its new set while there is a sealed one, so the thread can't give it back in between.  It is taken
before the store mutex and the lock manager's, never while either is held, and never together with the session mutex.

### [`CCommitThread::mpcCodabase`]

The Codabase whose store the thread commits to.

### [`CCommitThread::mcThread`]

The thread, not started until Start.

### [`CCommitThread::mcMutex`]

Guards the fields after it but miHolds, and which locks and names each of the session's sets lists while there are two.

### [`CCommitThread::mcChanged`]

The condition variable the thread waits on for something to do, and Wait for the thread to be done.  Commit, Hold, Stop
and the end of a commit wake every waiter.

### [`CCommitThread::meSealed`]

How far the commit of the session's sealed set is:

- SC_None: there is none, or its end has been told to the session.
- SC_Asked: the session has asked for it, and the thread hasn't begun it.
- SC_Committing: the thread is applying it to the store and writing the files.
- SC_Committed: it is durable, and the session hasn't been told.
- SC_Failed: it failed, and the session hasn't been told.

### [`CCommitThread::mpcSession`]

The session whose sealed set is being committed, or NULL.

### [`CCommitThread::mpcRecords`]

The sealed set's changes, or NULL.  The session's set owns them.

### [`CCommitThread::miHolds`]

Whether the sealed set still has its locks and names: 1 from Commit until the thread gives them back, or until Take when
the commit failed.  It is read and written atomically, as the session asks in every read.

### [`CCommitThread::mbHeld`]

Whether the thread is to leave a commit asked for alone (Hold).

### [`CCommitThread::mbStop`]

Whether the thread is to end, once it has made the commit it has been asked for.

### [`CCommitThread::Init`]

Initialises it for pcCodabase with no thread and no commit.

### [`CCommitThread::Kill`]

Stops the thread and kills the mutex and the condition variable.

### [`CCommitThread::Start`]

Starts the thread if it isn't running.  Only the session's direct calls ask, and they run one at a time.

- Returns: false if there can be no thread: in a program built with Libc65, or, logged, if the system wouldn't start
  one.

### [`CCommitThread::Stop`]

Ends the thread and waits until it has ended.  If a commit has been asked for it is made first, held back or not.  The
thread can't be started again.

### [`CCommitThread::Commit`]

Asks the thread to commit pcRecords, the sealed set's changes, for pcSession, and returns at once.  The session must
have taken the end of the one before.

### [`CCommitThread::Take`]

Returns how far the commit is.  If it has ended, it also forgets it, so the end is returned once and the session may
then kill the sealed set.

### [`CCommitThread::Wait`]

Waits until the commit asked for, if there is one, has ended.

### [`CCommitThread::Hold`]

Sets whether the thread leaves a commit asked for alone.  Tests use it to look at a session over its sealed set for as
long as they need ([`CCodabase::HoldStartedCommits`]).  A Wait then doesn't end before the hold does.

### [`CCommitThread::HoldsResources`]

Whether the sealed set still has its locks and names.  While it has, nobody else can have changed what it changed, so
the session may read it.

### [`CCommitThread::Lock`]

Locks mcMutex, for the session to take or give back a lock or a name while it has a sealed set.

### [`CCommitThread::Unlock`]

Unlocks mcMutex.

### [`CCommitThread::Run`]

The thread.  It waits for a commit to be asked for, makes it with mcMutex unlocked, gives back the sealed set's locks
and names if it succeeded, notes the result and wakes who waits.  It ends when mbStop is set and no commit is asked for.

- `pvCommitThread`: the CCommitThread, for the form [`CNativeThread::Start`] is given.
