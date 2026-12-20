# Objects and Threads

StandardLib's object system ([Objects](objects.md)) keeps, for every object, what points at it, how far it is from the
root and whether it is being freed.  Every [`Ptr`] copy changes some of that.  Until November 2026 all of it assumed one
thread, and programs with threads kept objects off them.

The plan it was built from, [`StandardLib/ThreadSafetyPlan.txt`], is finished.  It is kept as the record that the
code and tests cite by section and step: the full audit of every way in, and each step's measurements, are there.

## The contract

The object system promises:

1. Its own bookkeeping (froms, stack pointers, distances, flags, the memory index, weak froms, the allocator) is
   never corrupted, whatever threads do with pointers, collections, [`OMalloc`] and [`CObjects::Get`].
2. An object is never freed while any thread holds a [`Ptr`] to it, or while it is reachable from the root.
3. Freeing stays exact and immediate: when the last holder lets go, the object is freed then, or, if another thread
   let go, queued for the home thread (below).

It does not promise that an object's own fields are safe to read on one thread while another writes them.  That is
the class's business (a [`CMutex`] of its own), as with any data, and it includes a collection's contents: two
threads adding to one [`CArrayObject`] need a lock of their own, though the froms of what they add are always right.

Two rules for users follow:

1. A thread that uses an object across a point where another thread could let go of it holds a [`Ptr`] of its own.
   `pWindow->mpCanvas->Draw()` through a field, with no stack [`Ptr`], is only safe while whatever guards `mpCanvas`
   is held.
2. With a database, [`CObjects::Flush`], and the save of a dirty stored object as it is freed, read the object's
   fields on the thread doing it.  So an object whose fields other threads write guards them with a
   [`CObjectsFieldsLock`] of its own: a field its class returns from [`CBaseObject::FieldsLock`].  Or the program
   flushes between jobs.

Every save holds the fields lock while it reads the object.  The object's threads hold it while they assign the
fields, and while holding it may use objects as any thread may (point and copy a [`Ptr`], allocate, load).  Assigning
a primitive field never waits for the object system, as marking an object dirty isn't a way in.  A save clears the
dirty flag before it reads, so no assignment is lost.

A flush takes each object's fields lock before the object system's lock, the order the threads take them in.  The
saves that stay inside the object system's lock take the fields lock after it:

- the save as an object is freed (no other thread holds the object, so none holds its lock);
- an eviction: [`CObjects::UnloadAll`], refused while another thread holds any [`Ptr`], or a held stored object
  killed and replaced by a hollow ([`CBaseObject::Kill`]), refused while another thread holds a [`Ptr`] to it;
- write-through.

What a thread holding an object's fields lock must not do is wait for another thread that saves that object from
inside the object system's lock.  A Debug build says so when such a save finds the lock held by another thread
([`ObjectsNumThreadErrors`] counts it).

## Using objects from threads

The thread that called [`ObjectsInit()`] is the home thread.  Four ways to give threads work, cheapest first:

| Pattern | The worker threads | Example |
|---|---|---|
| Plain data | Never touch objects. | LogiCim's KiCad import lays out each board's circuit, plain data, as a job. |
| Plain pointers below one [`Ptr`] | Not registered; read, through raw pointers and `operator->`, what the home thread holds while it waits.  No [`Ptr`] is copied. | [`CMeshBake::SetJobs`]: a bake's rows in bands on a [`CJobs`]. |
| Registered threads | [`ObjectsThreadInit()`] / [`ObjectsThreadKill()`]; may copy and drop [`Ptr`]s freely, load stored objects. | A bake whose texture takes a [`Ptr`] at every sample. |
| Workers with object systems of their own | [`ObjectsWorkerInit()`] / [`ObjectsThreadKill()`]; build graphs in parallel and hand them over with [`ObjectsAdopt`]. | Sculpt's baker, the emulator's model loaders. |

The pattern to prefer for reading is the second: one [`Ptr`] at the top, plain pointers below it, no locking at
all and full speed on every core.  A Debug build reports any way into the object system taken by a thread that isn't
the home thread while the locking is off ([`ObjectsNumThreadErrors`] counts them), so a texture that does copy a
[`Ptr`] where it is sampled is caught by the tests.

For the last two patterns:

- The home thread switches the locking on, [`ObjectsLocking(bool)`] with true, before any other thread touches an
  object, and off when they have all gone.  Registration can't do it: the registering thread would race a home
  thread half way through something it began with the lock off.  [`ObjectsLocking(bool)`] refuses from any other
  thread, from inside a Free or an Init, and (off) while other threads are registered.
- Each other thread registers before it touches an object and unregisters when done, having let go of every
  [`Ptr`] (a Debug build reports any it kept).  Pools do it for their threads:
  [`CWorkerThreadPool::Init`] and [`CWorkerThreadJobs::Init`] take a function each thread calls on starting and one
  it calls on ending, which are [`ObjectsThreadInit()`] or [`ObjectsWorkerInit()`] and [`ObjectsThreadKill()`].
  A thread that isn't registered is told when it comes in with the locking on (every build).
- Only the home thread runs [`CBaseObject::Free`] (a worker is the home thread of its own object system).  What
  another thread lets go of is freed when the home thread next takes the lock (or, if it only reads, at its next
  read: with frees waiting it takes the lock instead) or calls [`ObjectsCollect()`].  A home thread that waits for
  its threads without doing either frees nothing meanwhile.
- A Free runs with the lock held, so it must not wait for a thread that uses objects, nor take a lock another thread
  holds while it uses objects.  A class with a lock of its own can check the second where it takes that lock:
  [`ObjectsAssertNoFree`] says, in a Debug build, when it is reached from inside a Free.  This is why the emulator's
  [`CBoardSceneDraw::StopLoading`] and Sculpt's baker's Stop wait for their threads and mustn't be called from a Free.

## Three levels

Each level is complete and was built in turn (decision 2; level 3 once it was needed).

| Level | What it is | What it is for |
|---|---|---|
| 1 | One recursive spinning lock for the process, taken by every way in. | Correctness; threads that seldom touch a [`Ptr`].  Holds about four threads at one copy per 0.8 us of work. |
| 2 | Stack pointers to rooted objects taken and dropped as readers, without the lock; each registered thread keeps its stack froms in a table of its own. | Threads that read objects and copy pointers: they cost each other nothing. |
| 3 | A worker thread has a [`CObjects`] of its own; the finished graph is adopted by the main one. | Building objects in parallel, which levels 1 and 2 serialise. |

### Level 1: the lock and its guards

[`StandardLib/ObjectsLock.h`] says how it works.  Every public way in was audited (step 8 of the plan; the table is
there) as one of:

| Mark | Meaning | Guard |
|---|---|---|
| W | Changes what the object system keeps, or frees, loads or saves. | `OBJECTS_WRITE()` |
| R | Only reads it. | `OBJECTS_READ()` |
| I | Machinery that is public only because C++ makes it so, reached from a W or an R. | `OBJECTS_INSIDE()`: Debug asserts the lock is held |
| - | Touches only the caller's own object or what never changes once an object exists. | none |
| H | The home thread alone, no other thread registered: set-up and shut-down. | none |

The audit missed [`WriteNamedObjectFile`] and [`ReadNamedObjectFile`], free functions written the day the guards went
in.  A Debug run of TestSculptLib opening a page with the locking on found them (2026-12-07): both are W, each
guarding the object system it writes from or reads into.

The guard ([`CObjectsGuard`]) is one inline test of [`gbObjectsLocking`] with the locking itself out of line, so a
program with one thread pays a test and a branch never taken.  Nothing at all is in `operator->`
([`CPointer::Dereference`]): a lock there took it from 1.3 to 9.2 ns, and even an unused test cost 0.5 ns.  The lock
([`gcObjectsLock`], a [`CRecursiveSpinLock`]) is recursive because a Free, an Init or a Save is the user's code and
comes back in, and it spins then yields because a fought-over pthread mutex puts waiters to sleep: 12 threads
copying pointers through one took 5 to 6 us a copy.  It is one lock for the process, not one for each
[`CObjects`]: a pointer must be locked before its object can be asked which [`CObjects`] it is in, and stack
pointers and threads are the process's anyway.

Two rules came out of proving the guards with a mutation harness (step 16):

- A way in that only passes what it is given to other ways in has no guard of its own (a pointer's Kill is its
  object's Kill; a Dump is its Print written to the console).
- A way in that reads a pointer out of the object system's own tables (the memory index, a weak reference) and must
  hold the object before the lock is let go does it with the machinery beneath ([`CPointer::AssignObjectInside`],
  [`CPointer::PointToInside`]), not another way in, so it takes the lock exactly once.

The audit also found reads that wrote: getting a collection's element or using a pointer wrote the element or
pointer back whether or not it had just loaded a hollow, so two threads reading were two threads writing.  They
write only what changed now (and since step 24d, nothing: the remap has rewritten the pointer already).

[`CUnknowns`] is not under the object lock: unknowns that aren't objects are made with no object system in sight,
so it has a spin lock of its own round its allocator, its count and its iterables ([`CUnknownsGuard`], taken only
while the locking is on).

### Level 2: readers and writers

[`StandardLib/ObjectsThreads.h`] says how it works.  Most pointer traffic walks nothing: a stack [`Ptr`] taken to, or
dropped from, an object that stays attached to the root.  Those are readers; anything that changes a heap from,
walks, frees, loads or evicts is a writer and runs alone, as in level 1.  Marking an object dirty, which every
assignment that changes a primitive field does, is neither (2026-12-09): it isn't a way in.

- A reader sets its own flag, on a cache line of its own, and looks at the lock ([`ObjectsReadBegins`]).  If the lock
  is held it drops the flag, waits and tries again; after four tries it takes the lock (writers that follow each
  other closely would otherwise keep it waiting for good).  It doesn't take the lock at once: readers that did would
  each be a writer to the rest.
- A writer takes the lock and waits for every other thread's flag to drop ([`ObjectsWriteBegins`]).  The lock's own
  word is the writers' flag.  Each side sets its own before it looks at the other's, so one always sees the other.
- [`CBaseObject::SetDirty`] with true reads the object's flags whole and returns if it is dirty already, as it is
  after the first assignment; otherwise it sets the bit with an atomic OR ([`AtomicOrShort`]), with no lock and no
  reader's flag, so it never waits.  Every other change to the flags is an atomic OR or AND too
  ([`CBaseObject::SetFlagWhole`]), so a writer changing another bit can't undo the mark.  Clearing the bit is a
  save's, and a writer's, and a save clears it before it reads the fields.
- Where a worker's stack froms are kept is what decides scaling.  On the object, under a small lock picked by the
  object's address, they scale when threads hold different objects and not at all when they hold the same one.  So
  each registered thread keeps a table of (its stack pointer, the object) and writes nothing to the object; the home
  thread keeps its froms on the objects as with one thread.  A walk asking "has this object a stack from?" looks in
  the tables of the threads that keep any (counted, so idle registered threads cost nothing), and only of objects
  found detached from the root.  Stack pointers to unattached objects stay on the object, under the lock.
- The home thread reads too: with the locking on and nobody else working, its copy and drop went from 25.6 to 17 ns.
  A home thread that only read would never free what others let go of, so with frees waiting it takes the lock.
- Nothing reads where the database is written through to ([`CObjects::IsWriteThrough`]): pointing a pointer at an
  object there can save it, so that is level 1.

A pointer's own ways in (constructors, destructor, assignments, and `AssignObject`, which is how a collection hands
out an element) do their own locking with no guard object ([`CPointer::PointToReading`]): one thread with the
locking off is back to 324 instructions a copy and drop.

### Level 3: a worker's own object system

[`StandardLib/ObjectsWorker.h`] says how it works.  Levels 1 and 2 serialise every heap pointer change and every
allocation and free (each a writer), so threads that build graphs gain nothing; [`ObjectsWorkerInit()`] gives the
thread an [`SObjectsWorker`]: a [`CObjects`] with its own root, classes and [`CStackPointers`], no database, and
unknowns of its own that share the main unknowns' allocator and constructors ([`CUnknowns::InitSharing`]).
[`ObjectsCurrent()`] is the running thread's object system ([`gcObjects`] unless it has one), and [`OMalloc`],
[`ORoot`] and the like go to it.  The worker is its home thread: Free runs there and nothing is queued; its own
objects' ways in take no lock ([`ObjectsEnterFor`] decides by the object system a way in is about).

- Indexes: a worker takes 256 at a time from the main object system's sequence ([`CObjectsWorkerSequence`],
  [`CObjects::ReserveIndexes`]) under the sequence's own lock ([`CObjects::mcIndexLock`]), not the main lock, so its
  objects are unique in the process and keep their index when adopted.
- A worker's object may point at a main object (decision 11).  The field is held as the worker's stack pointers hold
  main objects, in its thread table ([`CPointer::PointFieldAcross`], [`CCollection::AddAcrossFrom`]), never as a heap
  from on the main object, whose froms are the main lock's.  No walk crosses: to a worker's walk the main object is
  a leaf, to a main walk the field is a stack pointer.  A main object pointing at an unadopted worker object is an
  error, said in Debug ([`CEmbeddedObject::ValidateWorkersOwn`]).
- [`ObjectsAdopt`] ([`CObjects::Adopt`], [`StandardLib/ObjectsAdopt.cpp`]), by the worker under the main lock: the
  graph is the top and every worker object it reaches.  A name the main object system has (in memory or its
  database) refuses the whole graph and nothing moves (decision 14).  Otherwise each object moves to main's memory
  index, classes (completed now if main has none, embedded classes first) and unknowns ([`CUnknowns::MoveTo`]); its
  pointers at main objects become ordinary heap froms; weak references within the graph move and those across its
  edge are cleared; the worker's stack pointers and outside objects that held it become stack froms.  The graph is
  unattached in main until something attached points at it.  Anything else the worker made stays with it.
- [`ObjectsThreadKill()`] discards and kills what is left in a worker's object system.

Before level 3 the memory index (a trie by the index's bytes, about 1800 instructions to put and 1600 to take out,
37% of an OMalloc and free) was replaced by [`CIndexedObjects`] (decision 15): an index's bits above 16 pick a
directory, the next 8 a page and the low 8 a slot, so a get is three loads; the last page used is tried first, and
an emptied page is kept for the next one needed.  Iteration goes in index order from an index
([`SIndexesIterator`]), so objects can come and go as it runs and one left early has nothing to free.  A hash table
got faster in a model but has no order, and Flush, Kill, Evict and validation go in index order.

## Stored objects: forwarding hollows

With a database, using a [`Ptr`] to a hollow loads the object ([`CObjects::Dehollow`]); every pointer to the hollow is
rewritten to the object and, with one thread, the hollow is freed there and then.  With threads that breaks: another
thread may have read the hollow's address in `operator->` and not yet called into it, and nothing can be put in
`operator->`.  So a hollow loaded while another thread is registered forwards:

- It is remapped as before ([`CObjectRemapFrom::RemapFroms`]) but put aside on its [`CObjects`] with the object it
  was loaded as; nothing is added to the hollow, whose size the 65 targets assert.  Its Dehollow
  ([`CObjects::Dehollow(CHollowObject*)`]) takes the lock before reading anything and answers the object, loading
  nothing.
- Each thread counts its reads and its takings of the lock ([`SObjectsReader`]); it can't do either inside the
  window.  The home thread's [`ObjectsCollect()`] marks the counts, and a later one frees what was forwarding at the
  mark once every count has moved ([`CObjects::FreeForwarders`]).  Not when the home thread takes the lock, as queued
  frees are: that can be inside the hollow's own Dehollow.  With no other thread registered they all go, and a
  loaded hollow is freed at once, as before.
- The words a load rewrites are read and written whole as relaxed atomics on the hosts ([`CPointer::LoadObject`],
  [`CPointer::UnsafePointTo`], a collection's elements, and an index object's values through
  [`IndexTreeCopyData`], 2026-12-08); a pointer's load is an acquire.  On x86-64 these are the
  instructions used before.  Dereference no longer writes back what a load answered.
- Unloading everything ([`CObjects::UnloadAll`]) is refused while another thread holds any stack pointer: in practice it is
  done between jobs.  The Kill of a held stored object is refused while another thread holds a stack pointer to it
  or one of its embedded objects ([`CObjects::ValidateNoOtherThreadHolds`]).

Sets and maps used to keep their members in address order, and a fat hollow was allocated at the object's size so
a load kept the address.  Loaded in place, though, the object's vtable is there from the start of its load, so
another thread could call into a half loaded object.  Decision 10 orders sets and map keys by object index instead
([`CEmbeddedObject::CompareIndex`]: an embedded object by its container's index, then its place), so a load changes
no order; fat hollows are retired and their size left the record format.  The order is also the order objects were
made in, the same on every run under every allocator (address order broke four tests when the allocator changed).
A hollow made for a name alone takes the database's index for that name from the start.

Saves (plan step 38, 2026-12-09).  [`CObjects::Flush`] gathers the dirty objects' indexes, taking the lock once
([`CObjects::GatherDirty`]).  Then, for each, it takes a [`Ptr`] to the object if it is still in memory and dirty
([`CObjects::GetDirtyFromMemory`]).  It calls [`CBaseObject::Flush`], which takes the object's fields lock and then
the object system's lock ([`CBaseObject::FlushInside`]).

The [`Ptr`] keeps the object while neither lock is held.  If the object's other holders let go meanwhile, it is saved
and then freed, on the home thread.  An object freed before it is held was saved as it was freed.  What was assigned
before a flush began is saved by it; an object made dirty after its gathering is saved by the next flush.

A fields lock is a [`CRecursiveSpinLock`].  All zeros is unlocked, so an object copied from its class's prototype
(allocated or loaded) has one ready without an Init.  A thread holding it may flush the object.

A destroy ([`CObjects::Destroy(CArrayOIndex*)`]) doesn't save the objects it changed inside the lock.  It leaves them
dirty for the next flush; until then, the database's records of them still point at the destroyed.

Separate from the Codabase transaction work ([Codabase](../baselib/codabase.md)): every thread here shares one
[`CObjects`] and one data connection, called only with the lock held.  A thread wanting a database view of its own
(a read-only snapshot) would want a [`CObjects`] of its own over its transaction: a worker with a database, not built.

## The allocator

Nearly half of an OMalloc and free (15400 instructions in callgrind, 2026-11-17) was glibc malloc, realloc and free
under [`gcSystemAllocator`], for the memory index's nodes and scratch arrays.  My ruling (decision 5) was to
make [`CTrueMallocator`] faster than malloc and safe for threads, or fall back to a lock.  It could be made so.

[`CThreadMallocator`] ([`BaseLib/ThreadMallocator.h`]) gives each thread an arena: a [`CTrueMallocator`] over 4 MB
aligned chunks from the system.  So a block's arena is found from its address.

In front of each arena are lists per block size: 16 sizes to each power of two, up to 64 KB, and 2 MB in all.  So the
common malloc is a pop and the common free a push.  A block freed by another thread goes on its arena's remote list,
with one compare and exchange.  The owner takes the list back when a front list runs dry.

A chunk left with nothing allocated goes back to the system.  One is kept, so that memory rising and falling across a
chunk's end doesn't map and unmap each time.  Blocks over 1 MB are mapped from the system, and the last few are kept
for reuse.

A thread that ends leaves its arena to the next one.  [`CThreadMallocator::SetThreadEnded`] says what is done to the
arena first:

- By default its remote list is taken back, its front lists are emptied and its empty chunks are given back.  The
  same is done to any arena whose thread has ended that other threads have freed into since.
- Or the same, but its one empty chunk is kept.
- Or it is left as it is.

[`gcSystemAllocator`] uses it on the hosts, except in ASan builds, which use malloc so that the sanitisers see the
blocks.  The global unknowns are allocated by it too (decision 9, [`UnknownsInit()`]).  The 65C64 and the W65C816
keep [`CTrueMallocator`] alone.

With the allocator no longer thrown away whole, LeakSanitizer saw what had leaned on that: [`CObjects::Kill`] now
gives each object's memory back, and a [`CObject`] made by [`CUnknowns`] without Objects is given back to its
unknowns when killed.  [`CMallocator::FreeMultiple`] now returns how many it freed.

## The 65C64 and W65C816

They run one thread.  The guards and every function a way in names compile to nothing or to stubs in the
`__LIBC65__` branches of [`StandardLib/ObjectsLock.h`] and [`StandardLib/ObjectsThreads.h`]; [`ObjectsOwn()`] is
NULL and [`ObjectsAdopt`] refuses.  Object sizes don't change on any target (the 65 suites' size asserts; the
slots-moved bit of a large set, which threads iterating read, became a byte of its own in the padding after the
flags, which fits on all three targets).

## How it was proved

[`TestStandardLib/TestObjectsThreads.cpp`] holds the threads tests: Ptrs copied on many threads to one object and to
objects being re-pointed; unrooted graphs built and dropped on threads; the last Ptr dropped on a worker (freed on
the home thread, once, in Nes order); weak Get against the last strong Ptr going; stored trees walked and loaded by
8 threads; stored sets and maps iterated while others load their members; flush while threads read; and workers
building and adopting named trees, with and without a database.  Every test ends with exact counts and
[`CObjects::ValidateObjectsConsistency`].  One test calls every guarded way in with the locking on and checks it came
in exactly once ([`ObjectsNumWaysIn`]) and reached nothing without the lock ([`ObjectsNumThreadErrors`]).

Each level was proved by mutation: a harness (kept outside the repositories with the prototypes, in
`~/Codaphela/documents/ThreadSafetyPrototype/mutation`) takes out each guard or protocol step in turn and requires a
test to fail.  Level 1: 106 of 109 guards killed.  Level 2: 97 of 100, and 10 of 11 protocol slips always fail (the
eleventh, a reader not looking at the lock again after waiting, is found by ThreadSanitizer in about one run in
three).  Forwarding hollows: 21 of 22.  Level 3: all 16.  Survivors, and why they stay:

| Survivor | Why it stays |
|---|---|
| The guard of [`CObjects::Destroy`] | "Stored? destroy it in the database, else kill it" is one step and both branches are guarded ways in. |
| The guard of [`CRoot::UnsafeGet`] | The set's own UnsafeGet takes the lock once to hold what it read. |
| The guard of [`CObjects::DumpMemoryUseIteration`] | Writes the memory index to the console; not run in a test. |
| A pointer's load made relaxed | The race (a key a load rewrote, followed before the object's index is seen) was seen once in 12 runs before the fix and not in 6 tries after; readers mostly synchronise through the reader protocol anyway. |

ThreadSanitizer (`BASELIB_TSAN`) and ASan builds of TestStandardLib, TestSupportLib and TestSculptLib report nothing;
the threads tests were run 16 times under ThreadSanitizer and 10 under ASan.  The final full sweep (2026-11-19, of
CommonLibraries 1e0edb4d6): 147 builds, every StandardLib suite and every suite built on it passing in every
configuration, the 65 suites with their sizes unchanged.

## In the applications

Each application uses one pattern, and each showed something different.  Dates are 2026-11-19 unless given; the
applications' own timings were taken in the running apps, their builds not recorded.

**Sculpt's baker** (HCP65-Sculpt, `Libraries/SculptLib/SculptBaker.h`) is a [`CObject`] owning a thread started
with [`ObjectsWorkerInit()`].  So the stack a mesh is made with, and the meshes made on the way, are the worker's and
are freed there.  The finished mesh, and the rasteriser's cooked mesh made on the same thread, are adopted before the
bake is said to be baked.

A new bake replaces one waiting.  A bake at the whole density that is being made is stopped
([`CMeshBake::SetStop`]); a coarse one is finished, so something shows.  The page polls every 2 ms, as WindowLib has
no cross-thread wake.  The app switches the locking on at start unless `HCP65_SCULPT_NO_BAKER` is set.  The longest
frame with the marble material went from about 70 ms to 13 ms (TestSculptLib's page test, `SCULPT_BAKE_REPORT`).

Inside a bake, the rows are shared out on a [`CWorkerThreadJobs`] by plain pointers (step 17).  A unit sphere's
marble at 128 texels a unit with 4 samples took 638 ms on one thread and 58 ms on 24 (Release, 64 bit, 2026-11-17).
With registered threads and a texture that takes a [`Ptr`] at every sample, it took 57 ms, against 54 with plain
pointers.

The baker proved level 3 under a real load, and level 2's claim that workers may copy Ptrs to rooted objects freely.

**The emulator's board models** load on 4 loader threads ([`CWorkerThreadJobs::Init`] with
[`ObjectsWorkerInit()`] and [`ObjectsThreadKill()`]).  Each model's load is a main object ([`CBoardSceneLoad`])
whose Load runs on one of them.  It reads a KiCad VRML export into the worker's object system, then adopts the editor
and its render mesh.

[`CBoardSceneDraw::Load(const char**, const bool*, const bool*)`] starts the loaders on demand, switching the
locking on.  When nothing is loading, [`CBoardSceneDraw::StopLoading`] kills them, and switches the locking off again
if starting them switched it on.

Nine models from the exports took 21 s on 4 loaders (72 s summed), and 0.9 s from saved .DRG files.  The cooking and
render meshes were then moved onto the loaders too ([`CRenderScene::SetMesh`], [`CBoardSceneDraw::GiveRenderMesh`]).
That took the longest gap between window ticks from 406-452 ms to 140-144 ms.

The models proved adoption of large graphs, and switching the locking on and off around a burst of work.  At my
ruling they have no test of their own; they were checked with a scratch harness under ASan and ThreadSanitizer.

**LogiCim's KiCad import** (LogiCim, `Libraries/KicadImporterLib/KicadSchemBoards.h`): an import is built on the
caller's thread in the old order (all the work that touches the registry, fonts and other boards, about 0.1 s), then
each board's layout, 99% of the time and only its own circuit, is a job on a [`CJobs`].  It uses no object system on
the threads at all: the plain data pattern.  Output is byte for byte the same with 13 boards on 13 threads; the
13-board import went from 12.2 s to about 6 s.  A [`CProgressDialog`] shows progress and cancels (a stop flag, as
[`CMeshBake::SetStop`]), stopping in 0.2 to 1.0 s.  Clicked on a display (Xephyr, 2026-12-08, Release x64, the
import 1.4 s there): the dialog went in 0.06 s and the layout threads were quiet within 0.2 s of the click, at three
points in the import, the project left as it was and LogiCim closing cleanly after.  It proved that the first question is whether the threads need
objects at all.

## Measurements

The numbers that chose the design (Release, 64 bit, -O3 with LTO; ns for each operation on each thread; the plan
has the rest).  Short operations move a nanosecond or two between builds from where code lands in memory alone, so
those were judged by callgrind instruction counts: the guards add 23 instructions to a stack Ptr's copy and drop of
349 (2026-11-17).

| Ptr copy + drop, at 1 / 4 / 12 threads (2026-11-17 prototype) | own object | one shared object |
|---|---|---|
| pthread mutex | 42 / 624 / 5372 | 34 / 659 / 6509 |
| spinning lock | 29 / 380 / 2500 | 30 / 644 / 3129 |
| lock on the object | 42 / 40 / 47 | 40 / 584 / 1396 |
| per-thread table | 17 / 17 / 14 | 16 / 17 / 25 |

| As built | Result |
|---|---|
| Guards, locking off, one thread (2026-11-17) | Stack Ptr copy + drop 14.2 -> 14.8 ns; OMalloc + free 789 -> 805 ns; a naive guard object cost +25% and +37% on `operator->` |
| Level 2 readers, 1 / 4 / 11-12 / 23 other threads (step 19) | 13 / 14 / 16 / 22 ns a copy and drop; level 1 was 77 ns / 1.7 us / 11 us |
| OMalloc + free on 1 / 2 / 4 threads at level 2 (step 22) | 0.8 / 1.7 / 4-5 us: four threads do less than one |
| OMalloc + free on 1 / 4 / 12 workers at level 3 (step 25f, 2026-11-19) | 367 / 380 / 422 ns (before the index lock and own unknowns: 415 / 1252 / 13821) |
| Adopt (step 25f) | 147 ns an object |
| Two-level memory index (step 25a) | OMalloc + free 9097 -> 5441 instructions (-40%), 478 -> 299 ns; a tree built -40%, freed -32% |
| [`CThreadMallocator`] against glibc 2.39 (prototype, 2026-11-17) | 1.2 to 4.8 times faster in all 8 single-thread patterns; flat from 1 to 12 threads |
| Global unknowns on it (step 23, decision 9) | OMalloc + free 586 -> 490 ns (-16%); a tree built +0.9%, freed +2.6% in instructions |
| Sets by index (step 24a, decision 10) | Contains 1.6-1.9 times as long (4 ns more at 10 members, 90 at 100000); an Add +41% at 1000, +8% at 100000 |
| [`CThreadMallocator`] realloc doubling a block from 16 to 4096 bytes behind another (2026-12-09) | 22 ns, glibc 30 to 34, over 20000 rounds; the first few thousand walk a fresh chunk and fault it in (about 100 ns a realloc over 2000, which was measured before as three times glibc) |
| [`CThreadMallocator`] over 30 minutes, sizes rising and falling twice (2026-12-08) | most resident the same or less the second time at 1, 4 and 12 threads (440 then 351 MB at 12, malloc 396 then 377): no growth; Debug 2 to 3 times Release |
| Marking dirty with no way in at all (2026-12-09, the same commit but the change, Release x64) | an [`Int32`] assignment 42 -> 33 instructions, 1.3 -> 1.2 ns; OMalloc + free 5360 -> 5331 instructions but 318 -> 328 ns median (2 to 3%: the flags' locked ORs and ANDs, about eight an object's life) |
| A flush saving each object on its own, fields lock first (2026-12-09, step 38, the same commit but the change, Release x64) | about 2450 -> 2530 instructions an object saved (+3%); the clock about 2.2 us an object either way, the database's work, with the locking off or on |
| An [`Int32`] assigned on 1 / 4 / 12 threads, each its own objects (2026-12-08 and 12-09) | as a writer 7.6 / 387 / 2756 ns; marking dirty as a reader 1.4 / 1.4 / 2.0 ns; one object shared under a mutex 18 / 330 / 3009 -> 11 / 210 / 1043 ns; one thread the same 42 instructions, OMalloc + free about 20 more (0.4%) |
| Windows, MSVC against g++ under WSL on one machine (2026-12-07) | Stack Ptr copy + drop on one thread 53.0 against 33.9 ns, 41.6 once [`CFreeList`] divided once in 32 bits; with threads Windows does as well or better (others' copies 621 / 920 / 2148 ns at 1 / 4 / 12 threads while this one writes, Linux 953 / 1248 / 2633); [`CThreadMallocator`] 3 to 9 times faster than Microsoft's malloc and scaling as on Linux |

## Decisions

Mine, asked one at a time with measurements.

1. The contract: the object system protects itself and lifetimes; a class protects its own fields (2026-11-17).
2. Level 1 first, a spinning lock, not [`CMutex`]; then level 2's per-thread stack froms (2026-11-17).
3. Free runs on the home thread, queued from other threads; the thread that disconnects a graph still does the walk
   that finds it dead, "that's as expected" (2026-11-17).
4. Threaded programs with a database: stored objects one thread at a time and eviction only between jobs, for now;
   nothing added to `operator->` (2026-11-17).  The first part was lifted by forwarding hollows (2026-11-18).
5. "The TrueMallocator exists, see if you can make it faster than malloc and thread safe.  Fall back to lock now and
   measure if not." (2026-11-17): it could, so no fallback.
6. Threads register explicitly; an unregistered thread touching objects is an error (2026-11-17).
7. The half nanosecond is accepted on the hosts: one configuration, guards always built; compiled out only for the
   65C64 and the W65C816 (2026-11-17).
8. Allocation off the lock (plan step 21) is not built (2026-11-18): every free is a writer, so allocating as a reader
   can't let threads make and free more objects, and a lock of the memory index's own is too wide a change for 1.3
   to 1.5 times.  Level 3 is the way to build objects in parallel.
9. The global unknowns go onto the new allocator, "Switch anyway", for the 16% on OMalloc and free (2026-11-18).
   I was first told a tree's build and free would be 17 and 23% slower; measured like for like (one commit, the
   whole test program, instruction counts and a cache simulation) they are about the same.  There is no follow-up
   to "keep same-sized blocks together": the cache simulation refuted the need.
10. Sets and maps are ordered by object index, not address, so a load never changes an order; fat hollows retired
    and their size taken out of the record format, as nothing outside the tests reads it yet (2026-11-18).
11. A worker's objects may point at main objects, held as its stack pointers hold them and made ordinary pointers at
    Adopt; main objects may not point into a graph not yet adopted (2026-11-18).
12. [`ObjectsAdopt`] moves the top and every object it reaches that is still the worker's; anything else stays with
    the worker, which carries on (2026-11-18).
13. A worker's object system has no database: its objects take their indexes from the main sequence and are saved
    when the main one flushes after Adopt (2026-11-18).
14. A name clash is found at Adopt, which refuses the whole graph, not at creation (my choice against the
    recommendation, 2026-11-18).
15. The memory index is replaced before level 3 is built on it (2026-11-18).
16. In the applications (2026-11-19): Sculpt's baker on by default with the locking on while the app runs; Sculpt's
    page polls every 2 ms for a finished bake; the emulator has 4 loader threads (3.4 GB peak the first time the
    exports are converted); the board scene has no test; a LogiCim import can be cancelled, its progress in the
    dialog rather than the status bar; threads inside one board's layout, not now.
17. [`ORoot`] keeps finding the root by name, a writer (2026-12-08, "Close as won't do"): it is called about twenty
    times a run, at a program's start and end, never in a loop or on a thread, and a kept pointer would be one more
    thing to clear when the root is killed, evicted or reloaded.
18. A thread holding a class's fields lock never waits on a flush for an assignment (2026-12-09, "Fix it in code"):
    marking an object dirty isn't a way in, the flags are written by atomic read-modify-writes, and saves clear the
    dirty flag first.  What else a thread does under that lock is a rule, with a Debug check ("Rule + Debug check").
    Saves that take the fields lock before the object system's, lifting the rule, are planned ("Plan it now", plan
    step 38).
19. Saves take an object's fields lock before the object system's lock (2026-12-09, plan step 38, "Now"), so a thread
    holding one may use objects.  The lock is the object's own ("Per object"), which makes the save as an object is
    freed safe inside the lock, and a recursive spin lock ("A spin lock"), ready as copied from the prototype.  The
    save takes it itself, round the whole object ("Object system"), as a class's Save runs after its fields are
    written.  A destroy leaves the objects it changed for the next flush ("Leave for next flush").  Every flag write
    stays atomic ("Keep all atomic").

## Not done

- Evicting part of memory while threads run (a game's paging): an object another thread uses mustn't be evicted, and
  the only sign of use the object system sees is a stack [`Ptr`].  Needs a design of its own, made when the first
  program puts a database under threads (the plan's step 33, 2026-12-08).
- A worker with a database of its own (a thread's own snapshot of the database), the meeting point with Codabase
  transactions.  Waits for the same program.
- No application calls [`ObjectsCollect()`] from a tick (2026-11-26).  Queued frees don't need it, but forwarding
  hollows are freed only by it, by [`ObjectsLocking(bool)`] going off, or by [`ObjectsKill`]; no application yet
  shares stored objects among threads.  Added by the first program that does (step 33).
- A tree loaded by its name alone while its holders are hollows isn't attached and goes again when the pointer to it
  does: the open item on objects loaded by name, not a threads one ([Objects](objects.md)).
- [`CThreadMallocator`] empties a thread's arena as the thread ends (2026-12-09, [`CThreadMallocatorArena::Empty`],
  [`CThreadMallocator::EmptyIdleArenas`]): with every thread ended, 42 to 48 MB resident after 12 threads where it was
  257 (glibc 35).  The cost is a thread that starts after one ended: it maps and touches fresh chunks, so the speed
  patterns that start threads for each measurement are up to 2.6 times slower (one thread's blocks freed by another,
  88 ns to 34); threads that live (a pool) don't pay it.  A program that starts and ends threads often chooses with
  [`CThreadMallocator::SetThreadEnded`]: keeping each arena's empty chunk (108 MB, 52 ns) or leaving the arena as it
  is.  While threads run it still holds more than glibc when demand falls (their front lists and kept chunks).
- MSVC's stack Ptr copy and drop on one thread is 41.6 ns to g++'s 34 on the same machine (2026-12-07): what is
  left is mostly the copy's side of [`CFreeList`], its Add.  A reciprocal multiply in place of its divide looked
  worth 1.8 ns more on MSVC; tried on g++ (2026-12-08) it was four instructions more and a tenth of a nanosecond
  less, inside the noise, and on MSVC under Wine (2026-12-09) 26.2 ns median against 26.1 without it, so it wasn't
  kept.
- The contract's other half, that a class protects its own fields and which thread a function runs on, is checked
  by the IDE's Analyse command since 2026-12-08 (the plan's step 26): the thread objects are marked
  ([`BaseLib/ThreadRole.h`]), and ThreadRole reports a job waiting for its own thread, LockConsistency a field used on
  two threads with no lock held at both (both found the IDE's faults of 2026-11-29 in the commits before their fixes).
  LockConsistency also sees order (a field written before a thread starts, or after it is waited for and before it is
  given work again, isn't a race) and reports a wait for a thread made holding a lock its jobs take (steps 27 and 28).
  What they leave out is on the IDE's [design page](../../ide/design/analysis.md): a caller's lock isn't seen in its
  callee, a loop isn't seen in the order, and a function reached only through a virtual with many overrides reads as
  the window's.
