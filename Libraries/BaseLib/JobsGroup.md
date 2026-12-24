## [`CJobsGroup`]

Some of the jobs given to another [`CJobs`], waited for by themselves.  [`CJobs::Wait`] returns when every job given so
far has finished, whoever gave it, so two threads that share a pool would each wait for the other's jobs.  With a group
each, over the one pool, each waits for its own.

It is a CJobs itself, so what takes one is given a group and needn't know.  Sculpt's makers each bake with one.

- The jobs start in the order the other CJobs is given them, whichever group's they are.  A group given many has the
  threads until they've started, and another's wait their turn.
- A job must not wait for a group over the pool it runs on: with every thread waiting there'd be none to run the jobs.
- The other CJobs outlives the group.

### [`CJobsGroup::Init`]

- `pcJobs`: what its jobs are given to.

### [`CJobsGroup::Kill`]

Waits for its jobs first.

### [`CJobsGroup::Run`]

As [`CJobs::Run`], on the other CJobs.

### [`CJobsGroup::Wait`]

Returns once every job this group was given has finished, whatever others are running.

### [`CJobsGroup::NumThreads`]

The other CJobs'.  Other groups may have some of them.

## [`CJobsUnfinished`]

How many jobs have been given and not finished: what a [`CJobs`] over threads waits by.  [`CJobsGroup`] and ThreadLib's
[`CWorkerThreadJobs`] each have one.

### [`CJobsUnfinished::Given`]

One more job.  Called before the job is given, as it may have finished by the time it has been.

### [`CJobsUnfinished::Finished`]

One job fewer, from the thread that ran it.  The last wakes whoever waits.

### [`CJobsUnfinished::Wait`]

Returns once there are none.
