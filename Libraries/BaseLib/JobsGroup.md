## [`CJobsGroup`]

Some of the jobs given to another [`CJobs`], waited for by themselves.  [`CJobs::Wait`] returns when every job given so
far has finished, whoever gave it, so two threads that share a pool would each wait for the other's jobs.  With a group
each, over the one pool, each waits for its own.

It is a CJobs itself, so what takes one is given a group and needn't know.  Sculpt's makers each bake with one.

- The jobs start in the order the other CJobs is given them, whichever group's they are.  A group given many has the
  threads until they've started, and another's wait their turn.
- A job must not wait for a group over the pool it runs on: with every thread waiting there'd be none to run the jobs.
- The other CJobs outlives the group.

### [`CJobsGroup::mpcJobs`]

The CJobs that runs the group's jobs, given to Init.  The group doesn't own it.

### [`CJobsGroup::mcUnfinished`]

Counts the group's jobs that haven't finished, for Wait and Kill to wait by.

### [`CJobsGroup::Init`]

Sets the CJobs the group gives its jobs to, with no jobs given yet.

- `pcJobs`: runs the group's jobs, and must outlive the group.

### [`CJobsGroup::Kill`]

Waits for the group's jobs to finish, then kills its count of them.  The other CJobs is left as it is.

### [`CJobsGroup::Run`]

Counts a job as the group's and gives it to the other CJobs, which runs it as [`CJobs::Run`] says.

- `fJob`: the job's function.
- `pvData`: what it is called with; the caller keeps it alive until Wait has returned.

### [`CJobsGroup::Wait`]

Returns once every job this group was given has finished, whatever others the other CJobs is running.

### [`CJobsGroup::NumThreads`]

Returns how many jobs the other CJobs can run at the same time.  Other groups' jobs may have some of its threads.

### [`CJobsGroup::RunJob`]

Runs one of the group's jobs: the function the other CJobs is given in the job's place.  It calls the job's own
function with its data, frees what Run allocated for it, and counts the job finished.  That is the last thing it does,
because the group may be killed as soon as its last job is counted.

- `pvJob`: the job as Run allocated it: its function, its data and the group's count.

## [`CJobsUnfinished`]

Counts the jobs given and not finished, to wait until there are none.  It is what a [`CJobs`] over threads
waits by: [`CJobsGroup`] and ThreadLib's [`CWorkerThreadJobs`] each have one.  Any thread may call Given, Finished and
Wait.

### [`CJobsUnfinished::mcMutex`]

Guards the count, and is what a waiting thread sleeps with.

### [`CJobsUnfinished::mcFinished`]

What waiting threads sleep on.  They are woken when the count reaches 0.

### [`CJobsUnfinished::muiUnfinished`]

How many jobs have been given and haven't finished.

### [`CJobsUnfinished::Init`]

Initialises the mutex and the condition variable, and sets the count to 0.

### [`CJobsUnfinished::Kill`]

Kills the condition variable and the mutex.  It doesn't wait, so its owner calls Wait first.

### [`CJobsUnfinished::Given`]

Adds one to the count.  It is called before the job is given, as the job may have finished by the time it has been.

### [`CJobsUnfinished::Finished`]

Takes one from the count, called by the thread that ran the job.  When that leaves none it wakes every waiting thread.

### [`CJobsUnfinished::Wait`]

Returns once the count is 0, at once if it is already.
