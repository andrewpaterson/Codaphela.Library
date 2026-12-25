## [`CJobs`]

Runs jobs, each a function called once with its data.  It is an interface: code that wants work done in parallel takes
a CJobs and gives it jobs, and needn't have threads of its own or know whether there are any.  A job is a
[`JobFunction`], `void Job(void* pvData)`, and the pointer it is called with.

How it is driven:

- The caller gives jobs with Run.  Jobs may run at the same time as each other and as the caller, on other
  threads, but they start in the order Run was given them.
- The caller calls Wait, which returns when every job given so far has finished.  What a job reads and writes
  through its pointer must stay alive until then.
- NumThreads says how many jobs can run at once, for a caller deciding how finely to split its work.

Two classes are one: [`CSerialJobs`] runs each job as it is given, on the caller's thread, and ThreadLib's
[`CWorkerThreadJobs`] runs them on a pool of threads.  Code written to a CJobs is the same over both.  The rasteriser,
the mesh baker, the compiler's builder and Logicim's circuits take one.

A job has no result and no way to fail: what it has to say goes through its pointer.  There is no way to take a job
back once given, and none to wait for one job alone, though a [`CJobsGroup`] waits for some.

### [`CJobs::Run`]

Gives a job to be run: fJob is called once, with pvData.  It may have run before Run returns or may run later, on
this thread or another.

- `fJob`: the job's function.
- `pvData`: what it is called with; the caller keeps it alive until Wait has returned.

### [`CJobs::Wait`]

Returns once every job given so far has finished.

### [`CJobs::NumThreads`]

How many jobs can run at the same time.

## [`CSerialJobs`]

Runs each job as it is given, on the caller's thread.  The jobs run in the order given, one after another, and nothing
runs at the same time as anything.  It has no fields and needs no Init or Kill.

It is for work that is written to a [`CJobs`] and has no threads to use:

- Code that was given no CJobs makes one of these, as the mesh baker and the compiler do.
- A test uses one to take threads out of a question.
- A program for the 65C64 or the W65C816 has no other: ThreadLib, which has the pool of threads, isn't built for them.
  A W65C816 program can start threads of its own ([`CNativeThread`]).

### [`CSerialJobs::Run`]

Calls fJob(pvData) and returns when it has: the job has finished when Run returns.

### [`CSerialJobs::Wait`]

Does nothing: every job finished in its Run.

### [`CSerialJobs::NumThreads`]

Returns 1.
