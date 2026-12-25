## [`SThreadMallocatorChunk`]

What a chunk of an arena's memory, or a block of its own, starts with.  A [`CThreadMallocator`] takes memory from
the operating system in two shapes, and both start with one of these on a [`THREAD_MALLOCATOR_CHUNK`] boundary
(4MB):

- An arena's chunk: 4MB, this struct and then a region of the arena's block allocator
  ([`CThreadMallocatorArena::AddChunk`]).
- A block of its own, for a request too big for an arena: this struct, then a block's header
  ([`STrueMallocatorBlock`]) so that its size is found as any block's is, then the data.  Its arena is
  [`THREAD_MALLOCATOR_NO_ARENA`].

Because of the boundary, the struct for any pointer the allocator returned is found by masking the pointer
([`ThreadMallocatorChunk`]): that is how [`CThreadMallocator::Free`] learns whose a block is with no lock and no
search.  It works for a block of its own too, since its data starts just after the struct.

It is four lsize long, so what follows it is aligned as blocks are in 32 bit and in 64 bit builds.

### [`SThreadMallocatorChunk::pcArena`]

The arena the chunk belongs to, or [`THREAD_MALLOCATOR_NO_ARENA`] for a block of its own, which is never a
thread's arena.  [`CThreadMallocator::Free`] compares it with the running thread's arena to choose how to free.

### [`SThreadMallocatorChunk::uiBytes`]

How many bytes were taken from the operating system, this struct included: what is given back when the memory
is unmapped.  For a block of its own it is also how the block's size is worked out, and what
[`CThreadMallocator::TakeKept`] matches a request against.

### [`SThreadMallocatorChunk::uiMagic`]

[`THREAD_MALLOCATOR_MAGIC`], written when the memory is mapped.  [`CThreadMallocator::Free`] and
[`CThreadMallocator::Realloc`] check it before anything else in the chunk.  When it is missing they log an error and
leave the pointer alone: the memory is most likely the host's `#!text malloc`'s.

### [`SThreadMallocatorChunk::uiUnused`]

Padding, never written or read: it makes the struct four lsize long.

## [`CThreadMallocatorArena`]

A thread's heap: a block allocator over chunks, behind lists of freed blocks.  [`CThreadMallocator`] gives each
thread that allocates an arena of its own, so the thread allocates and frees with no lock.  The arena is a
[`CTrueMallocator`], its protected base, with three things added:

- Chunks.  Its memory is 4MB chunks mapped from the operating system, each a region of the block allocator
  (AddChunk).  A chunk left with nothing allocated is kept for the next allocation; when a second one empties it
  is unmapped (FreeToChunk).
- Front lists.  In front of the block allocator is a list of freed blocks for each size, 16 sizes to each power
  of two up to [`THREAD_MALLOCATOR_FRONT_BLOCK`] (64KB with the header).  Free pushes a block onto its list and
  the next request of that size pops it: no joining and no splitting.  A request's block is rounded up to a
  list's size ([`ThreadMallocatorBlockFor`]) so that anything on the list fits.  When the lists hold
  [`THREAD_MALLOCATOR_FRONT_BYTES`] (2MB), whole lists are emptied back into the block allocator in turn, until
  half is left, so sizes that are no longer wanted don't stay there.
- A remote list.  A block freed by another thread than the arena's is pushed onto it with a compare and exchange
  (FreeRemote).  The arena's thread takes the whole list back when one of its front lists is empty.

It is driven by [`CThreadMallocator`], its friend, which finds the running thread's arena in
[`gpcThreadMallocatorArena`].  There [`CThreadMallocator::Malloc`] pops a front list itself and calls Malloc when that
list is empty or the request is too big for one, [`CThreadMallocator::Free`] calls Free for the thread's own blocks and
FreeRemote for another arena's, and [`CThreadMallocator::Realloc`] calls Realloc.  Only requests of up to
[`THREAD_MALLOCATOR_ARENA_BYTES`] (1MB) come here.

A thread takes an arena the first time it allocates ([`CThreadMallocator::TakeArena`]): one no thread has, or a
new one, mapped from the operating system and initialised.  When the thread ends,
[`CThreadMallocator::ReleaseArena`] empties the arena (Empty) and leaves it, with whatever is still allocated in
it, for the next thread that starts.  Arenas are never unmapped.

A block on a front list or on the remote list is still a used block to the block allocator.  So the base's
counts ([`CTrueMallocator::NumAllocations`]) include them, and a chunk with such a block in it isn't empty,
until they are flushed.

Everything is for the arena's own thread, but for FreeRemote, and mpcNext and mbInUse, which
[`CThreadMallocator`] reads and writes under its lock.  The public functions are for tests, and only of an arena
no thread is using or of the running thread's own.  The class isn't built for the 65C64 or the W65C816.

### [`CThreadMallocatorArena::mapvFrontLists`]

The front lists' heads, one for each size ([`ThreadMallocatorFrontList`] gives a block's index); NULL for an
empty list.  A list is linked through the first word of each block's data.

### [`CThreadMallocatorArena::muiFrontBytes`]

The sizes of the blocks on the front lists added up, their headers included.  PushFront adds to it; PopFront and
FlushFront take off it.

### [`CThreadMallocatorArena::miFlushList`]

The front list the next flush starts at: where the last one stopped.  FlushFront moves it on and wraps it.

### [`CThreadMallocatorArena::muiNumChunks`]

How many chunks the arena has.  AddChunk adds one; FreeToChunk and Empty take one off as they unmap a chunk.

### [`CThreadMallocatorArena::mpsFreeChunk`]

The chunk that was kept when it was left with nothing allocated, or NULL.  Blocks may have been allocated in it
since, so the code checks it is still empty before relying on it.

### [`CThreadMallocatorArena::mpcNext`]

The next arena in [`CThreadMallocator`]'s list of every arena, or NULL.  [`CThreadMallocator::TakeArena`] sets it
once, when the arena is made, under the mallocator's lock; an arena never leaves the list.

### [`CThreadMallocatorArena::mbInUse`]

Whether a thread has the arena.  [`CThreadMallocator::TakeArena`] sets it and
[`CThreadMallocator::ReleaseArena`] clears it, under the mallocator's lock;
[`CThreadMallocator::EmptyIdleArenas`] sets it while it empties an idle arena.

### [`CThreadMallocatorArena::mpvRemote`]

The blocks other threads have freed and this arena's thread hasn't taken back, a list through the first word of
each block's data; NULL if there are none.  It is only read and written whole, atomically.

### [`CThreadMallocatorArena::Init`]

Initialises the arena empty: the block allocator with no regions ([`CTrueMallocator::Init`]), every front list
empty, no chunks and no remote blocks, not in use.  [`CThreadMallocator::TakeArena`] calls it on a new arena.

### [`CThreadMallocatorArena::NumChunks`]

Returns how many chunks the arena has.

### [`CThreadMallocatorArena::FrontBytes`]

Returns the bytes of the blocks on the front lists, their headers included.

### [`CThreadMallocatorArena::HasFreeChunk`]

Whether the arena is keeping a chunk with nothing allocated in it: there is a kept chunk and it is still empty.

### [`CThreadMallocatorArena::HasRemote`]

Whether other threads have freed blocks into the arena that it hasn't taken back.
[`CThreadMallocator::EmptyIdleArenas`] asks it to find the idle arenas worth emptying.

### [`CThreadMallocatorArena::Malloc`]

Allocates uiBytes for the arena's thread, when they are too many for a front list or the list they would come from is
empty.  In order:

1. It takes back what other threads freed (TakeRemote), which may put a block on that list; if it did, that block is
   returned.
2. It asks the block allocator ([`CTrueMallocator::Malloc`]).
3. If that fails and the front lists hold anything, it empties them all into the block allocator, where they
   join into bigger blocks, and asks again.
4. It adds a chunk (AddChunk) and asks again.

- `uiBytes`: for a front list's size, that list's block size less the header, so the block made is one the list
  takes back.
- `iList`: the front list the request would have come from, or -1 if it is too big for one.
- Returns: the memory; NULL if the operating system has no more.

### [`CThreadMallocatorArena::Free`]

Frees pv, a block of this arena, for the arena's thread.  A block that is free already is logged and left alone
(FreedTwice).  Any other is marked as freed ([`ThreadMallocatorFreedMark`]).  A block of up to
[`THREAD_MALLOCATOR_FRONT_BLOCK`] is pushed onto the front list for its size; if the lists already hold
[`THREAD_MALLOCATOR_FRONT_BYTES`] it first flushes them down to half that.  A bigger block goes straight to the block
allocator (FreeToChunk).

### [`CThreadMallocatorArena::Realloc`]

Makes room for uiBytes in pv, a block of this arena, for the arena's thread.  A block that already has the room
and isn't more than twice too big is returned as it is.  Otherwise [`CTrueMallocator::ReallocInPlace`] cuts it down
or grows it into a free block after it.

- Returns: pv; NULL, with pv as it was, if the block has to move.  [`CThreadMallocator::Realloc`] then allocates
  afresh, copies and frees pv.

### [`CThreadMallocatorArena::PushFront`]

Puts the block pv at the head of front list iList and adds uiBlock to the bytes the lists hold.

- `uiBlock`: the block's size with its header.

### [`CThreadMallocatorArena::PopFront`]

Takes the first block off front list iList, takes its size off the bytes the lists hold and clears its mark of a freed
block.  [`CThreadMallocator::Malloc`] calls it first for every request small enough.

- Returns: the block, or NULL if the list is empty.

### [`CThreadMallocatorArena::FreeRemote`]

Marks pv, a block of this arena, as freed and pushes it onto the remote list, with a compare and exchange that is tried
again until it takes.  A block that is free already is logged and left alone (FreedTwice).  It is the one function a
thread other than the arena's calls: [`CThreadMallocator::Free`] calls it for a block whose arena isn't the running
thread's.  The block isn't free to anyone until the arena's thread takes it back.

### [`CThreadMallocatorArena::TakeRemote`]

Takes the whole remote list in one exchange, clears each block's mark and frees it as the arena's own (Free), so most go
onto the front lists.

- Returns: whether the list had any blocks.

### [`CThreadMallocatorArena::FlushFront`]

Empties front lists back into the block allocator, a whole list at a time, starting where the last flush stopped,
until the lists hold uiBytesLeft or less or every list has been visited.  Each block is freed with FreeToChunk,
so it joins its free neighbours and can empty a chunk.

- `uiBytesLeft`: how much to leave on the lists; 0 empties them all.

### [`CThreadMallocatorArena::AddChunk`]

Maps a new 4MB chunk on a 4MB boundary ([`SystemMemoryMap`]), writes its [`SThreadMallocatorChunk`] naming this
arena, counts it, and adds the rest of it to the block allocator as a region.

- Returns: false if the operating system has no more memory.

### [`CThreadMallocatorArena::FreeToChunk`]

Frees pv into the block allocator ([`CTrueMallocator::Free`]), where it joins the free blocks either side of it.
If that leaves pv's chunk with nothing allocated, the chunk becomes the kept chunk, unless another chunk is kept
and still empty: then this one is taken out of the block allocator and unmapped ([`SystemMemoryUnmap`]).  Keeping
one stops a thread whose memory rises and falls across a chunk's end from mapping and unmapping a chunk each
time.

### [`CThreadMallocatorArena::Empty`]

Empties the arena for a thread that is ending: takes back what other threads freed (TakeRemote) and flushes every front
list into the block allocator (FlushFront).  Each chunk that is left with nothing allocated is unmapped, except the kept
one.  With bGiveBackChunk it unmaps the kept chunk too, if it is empty.  What is still allocated stays.
[`CThreadMallocator::ReleaseArena`] and [`CThreadMallocator::EmptyIdleArenas`] call it.

- `bGiveBackChunk`: true for [`TME_GiveBack`], false for [`TME_KeepChunk`].

### [`CThreadMallocatorArena::MallocFromChunks`]

Allocates uiBytes from the arena's own free blocks ([`CTrueMallocator::Malloc`]) and clears the block's second word,
where the mark of a freed block may be left.

- Returns: the memory; NULL if no free block is big enough.

### [`CThreadMallocatorArena::FreedTwice`]

Logs an error that the block at pv is free already ([`CLogger::Error2`]).  The block is left as it is: putting it on
a list a second time would hand it out twice.

### [`CThreadMallocatorArena::IsValid`]

Whether the arena is consistent: the block allocator is valid ([`CTrueMallocator::IsValid`]), every block on a
front list is on the list for its size and in a chunk of this arena, and the lists' blocks add up to
muiFrontBytes.  An arena with no chunks is valid if its front lists hold nothing.  It is only an answer while no
other thread is freeing into the arena; [`CThreadMallocator::IsThreadArenaValid`] calls it.

## [`CThreadMallocator`]

An allocator for any number of threads: each thread has an arena of its own.  It is `#!text malloc`,
`#!text realloc` and `#!text free` built on [`CTrueMallocator`], and what [`gcSystemAllocator`] allocates with on
a host unless the build chooses the host's `#!text malloc`.  There is one, [`gcThreadMallocator`].

How it is driven: Malloc, Realloc and Free, from any thread, with no Init.  All zeros is its starting state, so
it works before anything else has run, and it is never killed: its memory lasts as long as the process.  It isn't
built for the 65C64 or the W65C816, which use a [`CTrueMallocator`] alone.

How it works:

- Every thread that allocates has an arena ([`CThreadMallocatorArena`]), found in
  [`gpcThreadMallocatorArena`].  Only its thread allocates from an arena or frees into it, so nothing there is
  locked, and most requests are a pop from one of the arena's front lists and most frees a push onto one.
- A block's arena is found from its address.  Chunks start on [`THREAD_MALLOCATOR_CHUNK`] boundaries and a chunk
  begins by naming its arena ([`SThreadMallocatorChunk`]).  A block freed by another thread than its arena's is
  pushed onto the arena's remote list, with no lock.
- A request for more than [`THREAD_MALLOCATOR_ARENA_BYTES`] (1MB) is a block of its own, mapped from the
  operating system.  The last few freed are kept, [`THREAD_MALLOCATOR_KEPT_BLOCKS`] of them (8) and
  [`THREAD_MALLOCATOR_KEPT_BYTES`] (64MB) between them at most, and handed out again to whoever next wants about
  as much.  Asking the operating system for memory, and its handing it over a page at a time as each page is
  first written, costs far more than anything else here.
- A thread that ends leaves its arena, with whatever is still allocated in it, to the next thread that starts.
  What it does with the arena first is one of [`EThreadMallocatorEnded`], set with SetThreadEnded:
  [`TME_GiveBack`], the default, takes back what other threads freed into it, empties its front lists and gives
  every chunk with nothing allocated back to the operating system, and does the same to every arena whose thread
  has ended that other threads have freed into since.  That keeps no memory for threads that are gone, and costs
  a thread that starts later the fresh chunks it maps and writes to.  A program that starts and ends threads
  often may keep the one empty chunk ([`TME_KeepChunk`]) or leave the arena as it is ([`TME_Leave`]).

Two locks are all it has: mcLock over the list of arenas, taken when a thread takes or leaves an arena, and
mcKeptLock over the kept blocks, taken when a block of its own is allocated or freed.

Memory from the host's `#!text malloc` isn't this allocator's and must go back to `#!text free`, and this
allocator's must come back here.  Free and Realloc log a pointer that isn't theirs and leave it alone, when they
can tell: they tell by reading the start of the 4MB the pointer is in, so a pointer whose 4MB starts in memory
that isn't mapped is a crash, not a log line.

The free functions beside the class do the arithmetic: [`ThreadMallocatorChunk`] masks a pointer to its chunk,
[`ThreadMallocatorBlock`] reads a block's size, and [`ThreadMallocatorBlockFor`] and
[`ThreadMallocatorFrontList`] turn a request into a block size and its front list, both going by the block's
highest set bit ([`ThreadMallocatorHighestBit`]).

### [`CThreadMallocator::mcLock`]

The lock over the list of arenas and each arena's [`CThreadMallocatorArena::mbInUse`].

### [`CThreadMallocator::mpcArenas`]

The head of the list of every arena there is, in use or not, linked by [`CThreadMallocatorArena::mpcNext`].
TakeArena pushes a new arena on, and none is ever taken off.

### [`CThreadMallocator::mcKeptLock`]

The lock over mapsKept, muiKeptBytes and muiKeptNext.

### [`CThreadMallocator::mapsKept`]

The freed blocks of their own that are kept to be handed out again, each by the [`SThreadMallocatorChunk`] it
starts with; NULL where there is none.

### [`CThreadMallocator::muiKeptBytes`]

How many bytes the kept blocks are between them, as the operating system counts them.

### [`CThreadMallocator::muiKeptNext`]

The index in mapsKept of the block that goes next when FreeBlockOfItsOwn needs room.  It goes round the slots in
turn.

### [`CThreadMallocator::miThreadEnded`]

What a thread that ends does with its arena, an [`EThreadMallocatorEnded`] kept as an int32 so that it is read
and written whole.  It starts as 0, [`TME_GiveBack`].

### [`CThreadMallocator::Malloc`]

Allocates uiBytes for the running thread.  If the thread has an arena and the request is no more than
[`THREAD_MALLOCATOR_ARENA_BYTES`], it rounds the request up to a block size.  A block of up to
[`THREAD_MALLOCATOR_FRONT_BLOCK`] is popped off its front list, or allocated by
[`CThreadMallocatorArena::Malloc`] if the list is empty; a bigger one is allocated by the arena as it is.  A
thread with no arena yet, and a request over the limit, go to MallocWithoutArena.

- Returns: memory aligned to [`TRUE_MALLOCATOR_ALIGNMENT`], whose bytes are whatever was there; NULL if there is
  no memory.  A request for 0 bytes returns memory too, which must be freed.

### [`CThreadMallocator::Realloc`]

Changes pv's memory to hold uiBytes, keeping as much of what is in it as fits.  A NULL pv is Malloc, and 0 bytes
is Free.  A block of the running thread's arena is reallocated by [`CThreadMallocatorArena::Realloc`], where it
is if there is room.  Any other block, a block of its own, one of another thread's arena or one its arena
couldn't grow, stays as it is if it is big enough and no more than about twice what is asked; else new memory
is allocated, the bytes copied and pv freed.

A pointer that isn't this allocator's is logged and left alone (NotAllocatedHere).

- Returns: the memory, which may have moved; NULL, with pv as it was, if there is no memory or pv isn't this
  allocator's; NULL, with pv freed, for 0 bytes.

### [`CThreadMallocator::Free`]

Gives pv's memory back, from any thread.  It finds pv's chunk by masking the address and chooses by the chunk's
arena: the running thread's own frees into the arena ([`CThreadMallocatorArena::Free`]), a block of its own goes
to FreeBlockOfItsOwn, and another thread's is pushed onto that arena's remote list
([`CThreadMallocatorArena::FreeRemote`]).  NULL is ignored.

A chunk without [`THREAD_MALLOCATOR_MAGIC`] isn't this allocator's: the pointer is logged and left alone
(NotAllocatedHere).

A block freed twice is logged and left alone while its memory is still mapped and hasn't been handed out again:

- A free block of an arena has a mark in its second word ([`ThreadMallocatorFreedMark`]), which
  [`CThreadMallocatorArena::Free`] and [`CThreadMallocatorArena::FreeRemote`] look for.
- A block of its own is found among the kept blocks (FreeBlockOfItsOwn).

If the memory has gone back to the operating system the second Free is a crash.  A block that was handed out again
between the two is a block in use, so the second Free frees it under whoever has it now.

### [`CThreadMallocator::Size`]

Returns how many bytes pv's memory can hold: what was asked for, rounded up.  It reads the block's header with
an atomic load, so any thread may ask, whatever the block's arena.

### [`CThreadMallocator::Flush`]

Empties what other threads have freed into the running thread's arena, and then the arena's front lists, into
the arena's block allocator ([`CThreadMallocatorArena::TakeRemote`], [`CThreadMallocatorArena::FlushFront`]).
The arena's counts are then of what is really allocated.  The tests call it before they count; a thread with no
arena has nothing to flush.

### [`CThreadMallocator::NumThreadAllocations`]

Returns how many blocks are allocated in the running thread's arena, 0 if it has none.  Blocks on its front
lists count, and blocks other threads have freed that it hasn't taken back, until Flush.  Blocks of their own
don't.

### [`CThreadMallocator::NumThreadChunks`]

Returns how many chunks the running thread's arena has mapped, 0 if it has no arena.

### [`CThreadMallocator::IsThreadArenaValid`]

Whether the running thread's arena passes its own check ([`CThreadMallocatorArena::IsValid`]); true if the
thread has no arena.  It is only an answer while no other thread is freeing what this thread allocated.

### [`CThreadMallocator::NumArenas`]

Returns how many arenas there are, in use or not, counted under mcLock.

### [`CThreadMallocator::NumArenasInUse`]

Returns how many arenas a thread has, or EmptyIdleArenas is emptying, counted under mcLock.

### [`CThreadMallocator::KeptBytes`]

Returns how many bytes the kept blocks are between them, read under mcKeptLock.

### [`CThreadMallocator::SetThreadEnded`]

Sets what a thread that ends from now on does with its arena.  Any thread may set it at any time; a thread reads
it as it ends.

- `eEnded`: [`TME_GiveBack`], [`TME_KeepChunk`] or [`TME_Leave`].

### [`CThreadMallocator::GetThreadEnded`]

Returns what a thread that ends does with its arena, as SetThreadEnded set it.

### [`CThreadMallocator::ReleaseArena`]

Leaves pcArena for another thread.  Unless the setting is [`TME_Leave`] it first empties the arena
([`CThreadMallocatorArena::Empty`]), giving back its empty chunk too for [`TME_GiveBack`].  It then marks the
arena not in use under mcLock, and unless the setting is [`TME_Leave`] empties the other arenas no thread has
(EmptyIdleArenas).  What is still allocated in the arena stays where it is.

The running thread must be the one that has the arena.  It is public for the thread's holder, a thread local
object in [`ThreadMallocator.cpp`] whose destructor calls it when the thread ends; outside the class nothing else
calls it.

### [`CThreadMallocator::TakeArena`]

Takes an arena for the running thread, under mcLock: the first on the list that no thread has, else a new one,
mapped from the operating system, initialised and pushed onto the list.  It marks the arena in use.

- Returns: the arena; NULL if a new one couldn't be mapped.

### [`CThreadMallocator::EmptyIdleArenas`]

Empties every arena that no thread has and that other threads have freed into since its thread ended: it marks
each in use, as TakeArena does, empties it ([`CThreadMallocatorArena::Empty`]) and marks it not in use again.
Without this, memory a thread handed on to others would stay in its arena's chunks after they freed it, until a
thread took that arena, which may be never.  It makes one pass, so an arena freed into again while it is
emptied waits for the next thread to end.

- `bGiveBackChunk`: true to give each arena's one empty chunk back to the operating system too.

### [`CThreadMallocator::MallocWithoutArena`]

Allocates uiBytes when the running thread has no arena or the request is more than an arena gives.  A request
over [`THREAD_MALLOCATOR_ARENA_BYTES`] goes to MallocBlockOfItsOwn.  Otherwise it takes an arena (TakeArena),
makes it the thread's, and calls Malloc again.  Taking the first arena is also what makes the thread's holder,
whose destructor leaves the arena when the thread ends.

A thread that is ending and has left its arena already, because something destroyed after the holder allocates,
borrows an arena for the one allocation and leaves it again.

- Returns: the memory; NULL if there is none.

### [`CThreadMallocator::MallocBlockOfItsOwn`]

Allocates a block too big for an arena.  It works out the whole pages the request needs with the chunk's and
the block's headers, takes a kept block of about that size if there is one (TakeKept), and else maps the pages
on a [`THREAD_MALLOCATOR_CHUNK`] boundary and writes the chunk's header, with
[`THREAD_MALLOCATOR_NO_ARENA`] as its arena.  It then writes a block's header after it, so that Size reads this
block's size as any other's.  A kept block keeps the size it was mapped with, which can be nearly twice what is
asked for.

- Returns: the memory; NULL if it couldn't be mapped, or uiBytes is within two chunks of the most an lsize
  holds.

### [`CThreadMallocator::FreeBlockOfItsOwn`]

Frees a block of its own.  One bigger than half of [`THREAD_MALLOCATOR_KEPT_BYTES`] is unmapped at once.  One that is
among the kept blocks already has been freed twice: that is logged and nothing else is done.  Any other is kept: under
mcKeptLock it takes an empty slot of mapsKept, and while there is none, or the kept blocks with this one would be more
than [`THREAD_MALLOCATOR_KEPT_BYTES`], it takes out the block at muiKeptNext and moves that on.  The blocks taken out
are unmapped after the lock is released.

### [`CThreadMallocator::TakeKept`]

Takes the smallest kept block of at least uiBytes that is less than twice that, under mcKeptLock.

- `uiBytes`: the whole size wanted, headers included, in whole pages.
- Returns: the block's chunk header, the block no longer kept; NULL if no kept block is that size.

### [`CThreadMallocator::NotAllocatedHere`]

Logs an error that pv wasn't allocated by this allocator ([`CLogger::Error2`]).  The memory is left alone, and so
leaked: most likely it is the host's `#!text malloc`'s, given to [`gcSystemAllocator`] or to something that frees
through it, and freeing it into whatever its memory happens to say would be worse.
