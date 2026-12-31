# Threads, Timers and Sockets

This page is about what BaseLib gets from the system it runs on and gives the rest of the code in one form: threads,
jobs, locks, atomic reads and writes, the clock, sockets and shared libraries.

Code that differs by target is in a file for each target behind one header: [`Mutex.h`] has `Mutex_Linux.cpp`,
`Mutex_Windows.cpp`, `Mutex_W65C816.cpp` and `Mutex_65C64.cpp`.  Where the W65C816 needs nothing of its own, as for the
clock, the `_65C64` file is for both processors.

How StandardLib's objects are used from threads is its own page,
[Objects and Threads](../standardlib/threads.md).  ThreadLib builds on what is here: a pool of threads, and processes
that talk to each other.

## What each target has

| | Linux | Windows | The HCP65 with threads | The 65C64, and the HCP65 without |
|---|---|---|---|---|
| Threads | pthreads | Windows' | the kernal's, on one processor | one thread: starting another fails |
| Locks | pthreads' | SRW locks | a word the kernal sleeps on | do nothing |
| Atomics | the compiler's | the compiler's | Libc65's, interrupts held off | plain reads and writes |
| Clock | `CLOCK_MONOTONIC` | the performance counter | the kernal's ticks | the kernal's ticks, or none |
| Sockets | yes | yes | no | no |
| Shared libraries | `.so` | `.dll` | none open | none open |

"With threads" is a W65C816 program built with `__HCP65_THREADS__` defined.  Without it the W65C816 gets the 65C64's
files.

A lock or a thread keeps the system's own object in a few bytes of its own ([`MUTEX_HANDLE_SIZE`],
[`NATIVE_THREAD_HANDLE_SIZE`]), sized for the largest target and checked when each is compiled.  So the headers of the
threads, the locks and the sockets include none of the system's.

## Threads

A [`CNativeThread`] is a thread of the system's.  [`CNativeThread::Start`] runs a function on a new thread with one
pointer of the caller's.  A started thread is then joined ([`CNativeThread::Join`] waits for it to end) or detached
([`CNativeThread::Detach`] lets it go).  Killing one that is neither is a logged error.

What the new thread needs is copied to the heap before it starts ([`SNativeThreadStart`]), and the thread frees it.
So a detached [`CNativeThread`] can be freed while its thread runs.

The stack size [`CNativeThread::Start`] can take is the HCP65's only: the hosts' threads have their system's.

Beside it are four functions:

- [`ThreadYield`] gives up the rest of the thread's time slice, and [`ThreadSleep`] sleeps for milliseconds.  On the
  65C64, and the HCP65 without threads, both do nothing.
- [`NumHardwareThreads`] says how many threads can run at once, which is how many a pool starts.
- [`CurrentThreadId`] is a number for the running thread, never 0.  On Linux and the HCP65's kernal it asks the system
  once a thread and keeps the answer, because the recursive lock asks every time it is taken.  On Linux a forked
  process forgets it.

## Jobs

Most code that wants work done in parallel doesn't want threads of its own.  It takes a [`CJobs`] and gives it jobs: a
function and a pointer each.

- [`CJobs::Run`] gives it one.  Jobs may run at the same time as each other and as the caller, and they start in
  the order they were given.
- [`CJobs::Wait`] returns when every job given so far has finished.
- [`CJobs::NumThreads`] says how many can run at once, for a caller deciding how finely to split its work.

[`CSerialJobs`] runs each job inside [`CJobs::Run`], on the caller's thread, so the job has finished when Run returns.
It is for a program with one thread, and for a test that leaves threads out.  ThreadLib's [`CWorkerThreadJobs`] runs
jobs on a pool.  Code written to a [`CJobs`] is the same on both.

[`CJobs::Wait`] waits for every job given, whoever gave it.  Threads that share one pool have a [`CJobsGroup`] each, a
[`CJobs`] over the pool's that waits for its own.

## Locks

| Lock | For | Notes |
|---|---|---|
| [`CMutex`] | anything held for longer than a few instructions | Not recursive.  A waiter sleeps. |
| [`CSpinLock`] | a few instructions: a list changed, a count read | A waiter tries again and doesn't sleep. |
| [`CSharedMutex`] | many readers, few writers | Held shared by any number, or by one alone. |
| [`CRecursiveLock`] | work that calls back into itself | A mutex or a spin lock, with who holds it and how often. |

A [`CConditionVariable`] is how a thread waits for something another thread does.  [`CConditionVariable::Wait`] is
called with a [`CMutex`] locked: it unlocks it, sleeps, and locks it again before it returns.  It can return with no
wake, so the caller tests what it waited for again, in a loop.

**The spin lock.**  A [`CSpinLock`] is one 32 bit word, and all zeros is unlocked, so one in static memory is ready
before anything has run.  A thread that finds it held looks at it 2,000 times, pausing the processor between looks,
and after that gives up its time slice on every look: by then the holder has been switched out.  It only reads the
word until it sees it free, so it doesn't take the cache line from the holder.  On the HCP65's kernal there is no
spinning at all: with one processor the holder can't let go while the waiter runs.

**The shared mutex.**  A thread waiting to hold a [`CSharedMutex`] alone makes later readers wait behind it, so that
they can't keep it waiting for ever.

- On the HCP65's kernal BaseLib's own counts do it.
- On Linux it is asked of glibc, whose default lets later readers in.
- On Windows it is left to the system's SRW lock.

The cost is that one long shared hold with a writer waiting holds up every reader that comes after.  A shared hold
can't be made into an exclusive one.

**The recursive lock.**  [`CRecursiveLock`] keeps the id of the thread that holds it and a depth.  A thread that
finds its own id there adds one to the depth and goes on.  No other thread can find its own id there, so that test
needs no lock.  [`CRecursiveMutex`] is the logger's ([Errors and Logging](errors.md#logger)), and
[`CRecursiveSpinLock`] StandardLib's object system's.

## Atomic reads and writes

[`Atomic.h`] is for memory that more than one thread touches with no lock.  Its functions are inline, since what
uses them (the spin lock, an allocator's lists) is only worth having if it costs a few instructions.  They come in
families that promise different things:

| Family | Promises |
|---|---|
| [`AtomicLoad`], [`AtomicStore`], [`AtomicExchange`], [`AtomicAdd`] (32 bit) | Whole values; an exchange or an add is one step; what a thread did before changing the value is seen by a thread that reads the change; all threads agree on one order of the loads, exchanges and adds. |
| [`AtomicLoadPointer`], [`AtomicStorePointer`], [`AtomicExchangePointer`], [`AtomicCompareExchangePointer`] | What a pointer points at was whole before the pointer was stored, to any thread that loads it. |
| [`AtomicLoadSize`], [`AtomicStoreSize`] | A whole value, and nothing about order: for a number one thread writes and others only watch. |
| [`AtomicIsStopped`] | Whether a flag that another thread sets to stop some work is set; NULL is work that is never stopped. |
| [`AtomicLoadShort`], [`AtomicStoreShort`], [`AtomicOrShort`], [`AtomicAndShort`] | Whole values, and an Or or an And is one step, so threads changing different bits of one word don't undo each other. |

[`AtomicPause`] tells the processor the thread is spinning.

On the 65C64, and the W65C816 without threads, they are plain reads and writes.  That is right for one thread and
wrong against an interrupt handler: a handler that runs between an exchange's read and its write has what it wrote
lost.  Data a handler shares uses Libc65's own atomics, which hold the interrupts off.

## On the HCP65's kernal

With threads, a W65C816 program's threads are the kernal's
([the kernal's threads](../../hcp65/design/kernal.md#threads)), all on one processor.
[`KernalThreads_W65C816.h`] declares the few kernal calls BaseLib uses and builds the locks from two of them: sleep
on a word while it holds a value, and wake the sleepers on a word.

- **A mutex** is a word: 0 free, 1 held, 2 held with someone waiting (`#!text KernalWordLock`).  Taking a free one is
  one atomic compare and exchange and no kernal call.  A thread that finds it held marks it 2 and sleeps on it;
  an unlock that finds 2 wakes one sleeper (`#!text KernalWordUnlock`).
- **A condition variable** is a word that every wake adds one to.  A waiter reads it before it unlocks the mutex
  and sleeps only while it still has that value, so a wake that comes between the unlock and the sleep isn't missed.
  The three steps are `#!text KernalWordSequence`, `#!text KernalWordWait` and `#!text KernalWordWake`.
- **A shared mutex** is counts of readers and waiting writers under a lock word of their own, and a word the
  waiters sleep on.

A thread's stack is in the program's bank 0, and so is its copy of the program's `thread_local` variables.  BaseLib
asks for a stack of 3 KB (`#!text KERNAL_THREADS_STACK_SIZE`).  The kernal's own default is 16 KB, which would leave
room for three threads.

The kernal's clock ticks 256 times a second, so [`ThreadSleep`] of any time above zero is at least one tick.

## Marks for the analyser

[`ThreadRole.h`] has marks that say which thread code runs on.  [`THREAD_NAME`] declares a thread's name, and the
others use it:

- [`THREAD_ROLE`] marks a thread object.
- [`THREAD_RUNS`] marks a function that hands a job on to a thread.
- [`THREAD_WAITS`] marks one that waits for a thread, and [`THREAD_RESUMES`] one that lets it go on.
- [`THREAD_ON`] marks one that must run on a thread.

Each of these is a `#!text static_assert` that names the thread's declaration, so a misspelt name doesn't compile and
nothing is added to the program.  The HCP65 IDE's Analyse command reads them.

## Progress

A [`CWorkProgress`] is how work says how far it has got to whoever shows it.  The work calls
[`CWorkProgress::Step`] with how much is done of how much; that writes a number from 0 to 10,000
([`WORK_PROGRESS_WHOLE`]) into a 16 bit word, which another thread reads when it likes.

Work made of parts gives each part a progress of its own, a share of the whole
([`CWorkProgress::Init(CWorkProgress*, uint16, uint16)`]).  So a function that takes one steps through its own work
and needn't know what it is a part of.

The whole given to that Init may be [`NULL`], and the part made from it then tells no one.  So a function passes the
pointer it was given to its parts' Init without testing it, and calls Step on a part, not through the pointer.

## Time

[`GetDebugTickCount`] is milliseconds and [`GetDebugMicroseconds`] microseconds from a clock that only goes
forward: changing the system's time doesn't move it.  They measure how long something took and say nothing of the
date.  On the HCP65 they are the kernal's ticks, 3.90625 ms each.  A 65C64 program, and one run with no kernal, has no
clock, and both return the same number every time.

A [`CTimer`] is a stopwatch over them.  [`CTimer::Update`] works out the time since it was initialised and since
the last update, in milliseconds and in seconds, and the updates a second.  A frame loop calls it once a frame.
[`gcTimer`] is one for a program to use.

Dates are on [Types and Objects](types.md#dates-and-guids).

## Sockets

[`CSocket`] is a TCP connection, and the two classes under it are the two ways of getting one:

- A [`CConnectSocket`] connects to a server by name and port.  It tries each address the name has, IPv4 or IPv6, until
  one answers.  It passes over an address it can't make a socket for, as an IPv6 one on a machine without IPv6.
- A [`CListenSocket`] waits for connections on a port.  [`CListenSocket::Listen`] accepts one connection into the
  socket itself and stops listening.  [`CListenSocket::Accept`] accepts one into another [`CSocket`] and goes on
  listening, and fails if none comes in the time given.

[`CListenSocket::Init`] listens on one address, `127.0.0.1` for this machine alone, and is listening when it returns.
An address of NULL is every address the machine has, which opens the port to the network.  A port of 0 lets the system
choose, and [`CListenSocket::GetPort`] says which it chose.  The emulator's debugger listens this way.

Sending and receiving are blocking.  [`CSocket::Send`] and [`CSocket::Receive`] move what the system will take in
one call, and [`CSocket::SendAll`] and [`CSocket::ReceiveAll`] go on until every byte has moved or the connection
ends.  [`CSocket::WaitForData`] waits, with a timeout, until a receive wouldn't block.  [`CSocket::SetNoDelay`]
sends small writes at once.

A thread that mustn't wait calls [`CSocket::ReceiveNow`], which receives only what has arrived, and
[`CSocket::SendNow`], which sends only what the system has room for.  A receive that wouldn't block isn't enough for a
whole message: only its first byte may have come.  A [`CListenSocket::Accept`] given no time doesn't wait either.

A program started while a port is listened on or a connection is open doesn't inherit either socket, whichever end
made it ([`CListenSocket::Accept`], [`CListenSocket::Listen`] and [`CConnectSocket::Connect`]).  Each is marked just
after the system makes it, so a program another thread starts in between can still inherit it.

A send on a connection the other end has closed returns an error on both hosts: on Linux the signal that would end
the program is turned off for the call.  [`SocketsInit`] and [`SocketsKill`] start and end Windows' sockets, and do
nothing on Linux.

A [`CSocket`] keeps its system's handle as plain bytes, so that its header needs none of the system's.  On Linux
[`SocketHandle`] reads those bytes as the descriptor.

## Shared libraries

A [`CSharedLibrary`] is code loaded while the program runs.  [`CSharedLibrary::Open`] loads a `.so` or a `.dll` by
name and [`CSharedLibrary::GetFunction`] finds a function in it.  On Linux everything the library needs is found as
it is opened, not when it is first called.  VulkanLib loads the Vulkan library this way.

## Tests

In TestBaseLib:

- TestSpinLock, TestRecursiveLock and TestSharedMutex start threads that fight over each lock.  TestMutex locks and
  unlocks on one thread.
- TestNativeThread checks that a thread that is started can't be started again until it is joined.
- TestSocket checks the calls that don't wait, and what a program started meanwhile inherits.
- TestWorkProgress and TestSharedLibrary check theirs, and TestDate's TestTimer checks [`CTimer`] on the hosts.

ThreadLib's threads and pool are built on [`CNativeThread`], [`CMutex`] and [`CConditionVariable`], so TestThreadLib
runs all three between threads.  It also has the tests of [`CJobsGroup`], and its TestProcessChannel uses the sockets
between processes, as TestEmulatorDebugLib's TestDebugServer does.

HCP65's TestBaseLibHCP65 is TestBaseLib built with threads for the kernal.

## Not done

- A [`CMutex`] has no try and no timeout, and neither has [`CConditionVariable::Wait`].  Threads have no names,
  priorities or processors of their own.
- A [`CListenSocket`] is IPv4 only.
- Nothing is encrypted and no one is asked who they are: a caller that needs either does it over the socket.
- Sockets aren't built for the HCP65.  A program that calls one doesn't link.
- The 65C64 has one thread.  [`CNativeThread::Start`] there logs an error and returns false.
