## [`CNativeThread`]

An operating system thread, which must be joined or detached.  Start runs a function on a new thread with one
pointer of the caller's; the function is a [`NativeThreadFunction`], `void Function(void* pvData)`, and the thread
ends when it returns.  ThreadLib's threads and worker pool are built on it, and the emulator's runner, the sound
mixer and the IDE's build start their own.

How it is driven: Init, Start, then exactly one of Join (wait for the thread to end) and Detach (let it go), then
Kill.  Killing one that was started and is neither joined nor detached is a logged error.  A detached
CNativeThread can be killed and freed while its thread still runs: what the thread needs was copied to the heap
before it started ([`SNativeThreadStart`]), and the thread reads nothing from the CNativeThread.

The system's own thread object is kept in maThread, so the header includes none of the system's.  Each target has
a file of its own:

- Linux (`NativeThread_Linux.cpp`): a pthread.
- Windows (`NativeThread_Windows.cpp`): a thread handle.
- A W65C816 program built with threads (`NativeThread_W65C816.cpp`): one of the HCP65's kernal's threads, all on
  one processor.
- The 65C64, and a W65C816 program without threads (`NativeThread_65C64.cpp`): there is one thread, and Start
  fails.

Beside the class, the header declares what a running thread asks of the system:

- [`ThreadYield`] gives up the rest of the thread's time slice.
- [`ThreadSleep`] sleeps for a number of milliseconds.  A time of 0 or less only yields, as ThreadYield.  On the kernal
  it sleeps in ticks of 1/256 second, at least one for any time above zero.
- [`NumHardwareThreads`] says how many threads can run at once: the processors on the hosts, 1 on the HCP65.
- [`CurrentThreadId`] returns a number for the running thread, never 0.  On Linux and the kernal it asks the system
  once a thread and keeps the answer, because [`CRecursiveLock`] asks each time it is taken; a process just forked
  on Linux forgets it.

Threads have no names, priorities or processors of their own, and a thread can't be stopped from outside: its
function has to return.

### [`CNativeThread::maThread`]

The system's thread: a `#!text pthread_t` on Linux, a `#!text HANDLE` on Windows, the kernal's 16 bit thread ID on
the HCP65.  It is [`NATIVE_THREAD_HANDLE_SIZE`] (8) bytes, checked against each system's type when its file is
compiled.  Start sets it; Init, Join and Detach clear it.

### [`CNativeThread::mbStarted`]

Whether a thread was started and has been neither joined nor detached.  Start sets it; Init, Join and Detach clear
it.

### [`CNativeThread::Init`]

Initialises it with no thread.

### [`CNativeThread::Kill`]

Logs an error if a thread was started and neither joined nor detached, then clears the object as Init does.  The
thread itself runs on: nothing can join it any more.  The 65C64's doesn't log, as no thread starts there.

### [`CNativeThread::Start`]

Starts a thread that calls fFunction(pvData).  It copies the two into an [`SNativeThreadStart`] on the heap, asks the
system for a thread that runs it, and marks the object started.  Start(fFunction, pvData) is Start(fFunction, pvData,
0).  An object that has a thread already, neither joined nor detached, isn't started again: that would lose the first
thread's handle.

- `pvData`: what the function is called with; it must stay alive as long as the thread uses it.
- `uiStackSize`: the thread's stack in bytes, on the HCP65's kernal only, where the stack is part of the program's
  bank 0 and so at most the 65,535 bytes a [`size`] holds: 0 asks for BaseLib's 3 KB (`#!text
  KERNAL_THREADS_STACK_SIZE`).  The hosts ignore it: their threads have the system's default stack.
- Returns: false, with an error logged, if the object has a thread already or the system couldn't start one; always
  false on the 65C64, which runs one thread.

### [`CNativeThread::Join`]

Waits for the thread to end, then lets go of the system's thread object.  It does nothing if no thread is started,
so it is safe after a Start that failed.  What the thread's function left is the caller's to read: the function
returns nothing.

### [`CNativeThread::Detach`]

Lets the thread go: it runs on with nothing waiting for it, and the system frees it when it ends.  The object is
as it was before Start.  It does nothing if no thread is started.

### [`CNativeThread::IsStarted`]

Whether a thread was started and has been neither joined nor detached.  It doesn't say whether the thread is
still running.

## [`SNativeThreadStart`]

What a new thread runs: its function and the caller's pointer.  [`CNativeThread::Start`] makes one on the heap
with [`NewNativeThreadStart`] and gives it to the system as the new thread's argument.  The thread's first act
([`RunNativeThreadStart`]) is to copy it, free it and call the function.  So the thread owns it from the moment it
starts, and reads nothing from the [`CNativeThread`], which may be gone by then.  If the system can't start the
thread, Start frees it.

### [`SNativeThreadStart::fFunction`]

The function the thread calls.

### [`SNativeThreadStart::pvData`]

The pointer the function is called with.
