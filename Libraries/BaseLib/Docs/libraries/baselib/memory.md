# Memory

BaseLib's collections allocate through a [`CMallocator`], given to them when they are initialised: an array, a map or
a list holds one in its [`CMalloc`] base and never calls [`malloc`] itself.  So a collection can be pointed at a
pool, a counting or tracking allocator, a scratch pad, or a memory that knows the collection's allocation pattern,
without changing its code.

The stacks, the temporary buffers and the caches on this page aren't collections of that kind.  They take their
blocks from [`malloc`].

## Mallocators

A [`CMallocator`] has Malloc, Realloc and Free, a short name, and says whether it is local: one made for the
collections that use it ([`CLocalMallocator`], which can write and read its settings) or a global one.

[`CMallocators`] ([`gcMallocators`]) registers mallocators by short name, so a collection written to a file names
its mallocator and has one when it is read ([`CMallocators::Write`], [`CMallocators::Read`]).  A global one comes
back as the same object.  A local one comes back as a new object with the settings that were written.

Not every mallocator is registered.  [`MemoryInit`] registers the system, null and global memory allocators, and
[`LocalMallocatorsInit`] the free list, memory and scratch pad ones.  The others aren't:

- A collection on a slab or a data memory allocator can be written and can't be read back.
- One on a reuse allocator can't be written.
- One on a counting or a tracking allocator is written as the mallocator that wraps, and is read back on that one
  alone.

| Mallocator | What it is |
|---|---|
| [`CSystemAllocator`] ([`gcSystemAllocator`]) | The default for every collection.  On the hosts [`CThreadMallocator`]; on the 65C64 and the W65C816 Libc65's [`malloc`]; and [`malloc`] in an AddressSanitizer build, so that ASan and LeakSanitizer see the blocks (or when `SYSTEM_ALLOCATOR_USES_MALLOC` is defined, to run under valgrind). |
| [`CGlobalMemoryAllocator`] ([`gcMemoryAllocator`]) | The global [`CGeneralMemory`], [`gcMemory`], set up by [`MemoryInit`].  [`MemoryValidate`] logs an error and returns false if that hasn't been called. |
| [`CMemoryAllocator`] | A [`CGeneralMemory`] of its own. |
| [`CDataMemoryAllocator`] | A [`CDataMemory`] of its own (each [`CMarkup`] has one). |
| [`CSlabAllocator`] ([`gcSlabAllocator`]) | Whole 64KB slabs, each on a 64KB boundary. |
| [`CReuseAllocator`] | One buffer's allocator: keeps the block it gave out, so a string emptied and filled over and over is allocated once. |
| [`CCountingAllocator`] | Wraps another mallocator and counts the bytes allocated through it. |
| [`CTrackingAllocator`] | Wraps another mallocator and keeps each pointer it gives out until that is freed. |
| [`CNullAllocator`] ([`gcNullAllocator`]) | Allocates nothing: Malloc and Realloc return NULL. |
| [`CScratchPadAllocator`] | A [`CScratchPad`] of its own: no memory comes back until the pad is reset. |
| [`CFreeListAllocator`] | A [`CFreeList`] of its own: each allocation is one element, and one bigger than an element is refused. |

### A collection read from a file

A local mallocator read with a collection is a new object, and whoever reads the collection ends it.  They give Read a
[`CLifeInit`], which it sets to the mallocator's life ([Who ends an object](types.md#who-ends-an-object)), so they have
the new mallocator's life as whoever made the first one had that one's:

<!-- cpp
#include "BaseLib/ArrayInt.h"
#include "BaseLib/FileReader.h"
CFileReader*	pcFile;
-->

```cpp
CArrayInt				ai;
CLifeInit<CMallocator>	cLifeInit;
CLife<CMallocator>		cLife;
CMallocator*			pcMalloc;

if (ai.Read(pcFile, &cLifeInit))
{
	cLifeInit.ConfigureLife(&cLife, &pcMalloc);
	ai.Add(5);
	ai.Kill();
	cLife.Kill();
}
```

- The life is ended last, after the collection and any other that was given the mallocator.
- The code is the same for a global mallocator, whose life ends nothing.
- A Read that fails leaves no life to end.
- A Read that is given no [`CLifeInit`] refuses a file with a local mallocator, as nothing would end it.

## General and data memories

[`CGeneralMemory`] and [`CDataMemory`] are for many small allocations of similar sizes, such as StandardLib's objects
and a markup tree.  Each has a free list for each size class ([`CMemoryFreeListParams`]: element sizes up to a limit,
each class a range of sizes), and puts anything larger in a linked list of its own.

An allocation has a small header before it:

| Memory | Header | What it holds |
|---|---|---|
| [`CGeneralMemory`] | [`SGeneralMemoryAllocation`], 24 bytes in a 64 bit build and 16 in a 32 bit one | The size, the allocation's number (for breaking on the n-th) and four characters of debug name. |
| [`CDataMemory`] | [`SDataMemoryAllocation`], 16 bytes in a 64 bit build and 8 in a 32 bit one | The size and the node the allocation is in. |

The general memory's header is a multiple of 8 bytes, so that data asked for on an 8 byte boundary is on one.

[`CFreeList`] keeps fixed size elements in nodes, a bit for each element saying whether it is used.  Its counts are
kept, not walked: a node has its used count and is on a list of nodes that aren't full, so Add,
[`CFreeList::NumElements`] and [`CFreeList::HasElements`] are O(1), and the first clear bit is found with a count
trailing zeros instruction ([`FindFirstClearBit(uint32)`]).  Removing an element is O(1) too when the caller has its
node ([`CFreeList::Remove(SFNode*, void*)`]).  Given the address alone, [`CFreeList::Remove(void*)`] walks the nodes
to find the one the address is in.

[`CGeneralMemory`]'s free lists put each node in a 64KB slab from [`gcSlabAllocator`].  So the node an allocation is
in is found by masking its address ([`CFreeList::GetSlabNode`]), and the allocation's header needs no pointer to it.
[`CSlabAllocator`] gets a slab from:

- Windows: `VirtualAlloc`.
- Linux: `posix_memalign`.
- The 65C64 and the W65C816: [`malloc`] of twice a slab, with the slab on its boundary inside it.

[`CDataMemory`] isn't slabbed.  There is one in each markup and each variable list, and a slab for each size class
would cost each of them 64KB a class.

The free list for a size class is found through an index by the class's params, not a search.  Empty free lists are
kept until [`CGeneralMemory::Compact`] or [`CDataMemory::Compact`] frees them.

## General purpose allocators

### CTrueMallocator

[`CTrueMallocator`] is a general purpose allocator over regions of memory it is given: a two level segregated fit
(TLSF) allocator.

Free blocks are kept on lists, one for each range of sizes.  Two levels of bitmaps say which lists have a block: the
first is by the power of two of the size, the second by which of 16 parts of that power.  So Malloc and Free take
the same time however many blocks there are.

Blocks have boundary tags: the previous block's size while that is free, and the block's own size with two flag
bits.  So a freed block is joined at once to a free block on either side of it.  Each region ends in a used block of
no size.  Blocks are aligned to 8 bytes (16 in a 64 bit build), and the largest is 1GB, so sizes and their rounding
fit in 32 bits.

- Malloc rounds the size up to the next list's, so any block on the list it finds fits.  If no list from there on
  has one, it looks through the request's own list (which can hold smaller blocks) for one that is big enough.  So a
  Malloc of the size [`CTrueMallocator::LargestFree`] returns succeeds.
- Realloc shrinks in place, and grows in place when the block after it is free and big enough.
- [`CTrueMallocator::MallocWithin`] is Malloc for memory that mustn't cross a boundary in its addresses: a W65C816
  bank, which an index register doesn't count past.  Only its tests call it: [`CBankMallocator`] keeps a block
  inside a bank by giving the allocator each bank as a region of its own.
- [`CTrueMallocator::IsValid`] walks every block, list and bitmap.

It uses nothing else from BaseLib but [`Atomic.h`], so a program that only uses Libc65 links it alone, and
it isn't a [`CMallocator`] for the same reason.  It isn't safe between threads.

Libc65's [`malloc`] on the 65C64 is one [`CTrueMallocator`] over the heap.  The two allocators below are built on
it too.

### Bank allocator

[`CBankMallocator`] is Libc65's [`malloc`] on the W65C816, and the HCP65 kernal's main memory heap.  Its memory is
64KB banks.

- Each bank that small blocks are in is a region of a [`CTrueMallocator`], so no block crosses a bank.
- What doesn't fit in one bank gets a run of whole banks.
- Banks are asked of a [`CBankSource`] as they are needed: under the HCP65 kernal, a program's are mapped into it by
  system calls.  They are given back as they empty, all but one, which is kept spare.

### Thread allocator

[`CThreadMallocator`] ([`gcThreadMallocator`]) is the hosts' system allocator.  Each thread has an arena, a
[`CTrueMallocator`] over 4MB chunks from the operating system, so a thread allocates without a lock.

- In front of each arena are lists of freed blocks by size.  Using them is a push or a pop, with no joining or
  splitting.
- A block's arena is found from its address: chunks are aligned and name their arena.  A block freed by another
  thread goes on its arena's remote list with a compare and exchange.
- An allocation of more than 1MB is a piece of memory of its own from the operating system.  The last few freed are
  kept for the next of about the same size, since getting memory from the operating system costs far more than
  anything else here.

## Memory given back all at once

Much work makes many small things and then is done with all of them: a parse, a compile of one unit, a frame.  For
that there is memory that is only added to, and given back whole.

- A [`CMemoryStack`] is one block.  [`CMemoryStack::Add`] returns the next bytes of it, or [`NULL`] when they
  don't fit.  Nothing is freed singly: [`CMemoryStack::Remove`] only counts, and the memory is used again when the
  count reaches zero or the stack is cleared.
- A [`CMemoryStackExtended`] is a list of such blocks, chunks of one size.  An Add that fits no chunk gets a new
  one, and one bigger than a chunk gets a block of its own.  [`CMemoryStackExtended::Clear`] frees every chunk but
  the first.  [`CMemoryStackExtended::Recycle`] keeps the chunks, up to a limit in bytes, for the Adds that follow,
  so work done over and over allocates once.
- A [`CScratchPad`] is a [`CMemoryStackExtended`] with a small header before each piece, in chunks of 6 MB (32 KB on
  the W65C816).  A [`CScratchPadAllocator`] makes it a mallocator, so a collection can be built in one and never
  freed: its Free only marks the piece unused, and the memory comes back when the pad is reset.

A mark ([`CMemoryStack::Mark`], [`CMemoryStackExtended::Mark`]) remembers how much was used, and Rollback gives back
everything added since.  Only the stacks' test marks one: the C++ compiler's token memory has a Mark and a
Rollback over its stack that nothing calls.

The hash maps of text keep their keys in a [`CMemoryStackExtended`] ([Collection Types](collections.md)), and the
C++ compiler's back end keeps its working arrays for one function in a scratch pad.

## Memory that is usually small

A [`CStackMemory`] is for a buffer that nearly always fits in a few hundred bytes and now and then doesn't.  It is
an array on the stack, 512 bytes unless the template says otherwise.  [`CStackMemory::Init(lsize)`] returns that
array when the size asked for fits and allocates with `#!text malloc` when it doesn't, and
[`CStackMemory::Kill`] frees only the second.  So the usual case costs no allocation.

A [`CTemporaryMemory`] is one block kept between uses: [`CTemporaryMemory::Size`] returns it, made bigger first if
it is too small.  What was in it is lost when it grows.

## A cache and a queue in one block

A [`CCircularMemoryList`] is a ring of elements of any size in one block of memory, oldest to newest.  A new
element goes straight after the newest, or back at the block's start when it doesn't fit before the block's end.
The list's ends and each element's links are in the block, as offsets and not addresses, so the block can be
moved, or shared between processes that map it at different addresses.  The object itself keeps only where the
block is and the size of an element's descriptor.

Two classes use it:

- A [`CMemoryCache`] makes room for a new element by evicting the oldest ones that lie where it goes.  It calls a
  [`CMemoryCacheEvictionCallback`] with each first, which is where a changed record is written to its file.  The
  Codabase's caches of records are these ([Codabase](codabase.md)).
- A [`CMemoryQueue`] never evicts: a push that would lie over an element still queued fails, and the caller waits
  or makes the block bigger.  ThreadLib's queue between processes is one in shared memory.

Elements leave in the order they came, not by how lately they were used.  The bytes left at the block's end each
time round aren't used, so a queue can refuse an element smaller than its free bytes.

[`CMemoryCache::Allocate`] returns NULL when the cache refuses an element:

- The element is bigger than all of the cache.
- The eviction callback returned false for an element in the way, which then stays.  The ones evicted before it are
  gone.
- The cache's memory couldn't be allocated.  [`CMemoryCache::Init`] logs that as an error, and the cache's size is 0.

## Memory from the system

[`SystemMemory.h`] is what an allocator builds on: [`SystemMemoryMap`] returns zeroed memory straight from the
operating system, in multiples of 64 KB ([`SYSTEM_MEMORY_PAGE`]) and on a boundary the caller names, and
[`SystemMemoryUnmap`] gives it back.  64 KB is a multiple both of a Linux page and of what Windows hands addresses
out in.  The 65C64 and the W65C816 have neither function.  [`SystemMemoryPages`] rounds a number of bytes up
to whole multiples.

[`SystemMemoryAvailable`] says how many bytes the process can still take before the system swaps or kills it.  On
Linux that is no more than the memory limits of the process's cgroups (version 2) leave.  On Windows it is the
physical memory available, and no limit on the process is counted.  It is for choosing how much work to run at once,
not for allocating: the indexer chooses its threads by it.

[`Memory32.h`] gives every target the names Libc65 has for counts past 64 KB (`#!text memcpy32`,
`#!text memmove32`, `#!text memset32`, `#!text memcmp32`, `#!text memchr32`, `#!text malloc32`, `#!text calloc32`,
`#!text realloc32`, `#!text fread32`, `#!text fwrite32`, [`strlen32`]).  Off the W65C816 they are the plain functions
([Types and Objects](types.md#c-librarys-functions-on-the-w65c816)).

## Finding leaks and bad frees

- A [`CCountingAllocator`] wraps another mallocator and counts the bytes allocated through it and not yet freed.  A
  test checks the count is zero when it ends.
- A [`CTrackingAllocator`] wraps another too, and says how many allocations are left
  ([`CTrackingAllocator::AllocatedCount`]), but not which.
- A [`CGeneralMemory`] numbers its allocations, and can break on the n-th: a leak that a first run names by
  number is caught being made in a second.
- A debug build fills an allocation of the general and data memories with `0xef` ([`MEMORY_FREED_FILL`]) when it
  is freed into a free list, singly or with others, so a use after the free reads something that is plainly wrong.
  The size in its header is left as it was.  A large block isn't filled.
- [`LeakDetection`] asks the tool the program was built with for its report: MSVC's debug heap, or the leak
  sanitiser in an AddressSanitizer build.  Elsewhere it does nothing.  [`BreakOnAllocation`] is MSVC's only.

## Kept and not used

- A [`CMemoryManager`] is a heap in a range of memory it is given, its blocks in one linked list with a small cache
  of the empty ones.  Only tests use it.
- A [`CMemoryBlock`] is one block that is made bigger as asked.  Only tests use it, and [`CTemporaryMemory`].

## What a general memory costs

Nanoseconds an operation on a [`CGeneralMemory`], measured on 64 bit Linux with `-O2` on 2026-10-21:

| Operation | Nanoseconds |
|---|---|
| Bulk frees, first in first out | 44 |
| Churn: allocations and frees mixed | 16 |
| Ping-pong: an allocation, then its free | 14 |
| Realloc | 124 |
| A growing heap | 39 to 49 |

A 40 byte allocation takes 64 bytes in a 64 bit build, its header included.  A tiny heap still takes a 64KB slab for
each size class it uses.

## Not done

- A block freed twice through [`CThreadMallocator`] isn't noticed when it was handed out again between the two.
- A collection that uses a [`CReuseAllocator`] can't be written to a file.
- Collections written with one local mallocator are read back with one each.
- The files StandardLib and SupportLib read their meshes, channels and maps from can't name a local mallocator: they
  give the collections' Reads no life to set.
- No [`CMallocator`] over [`CTrueMallocator`]; one could be added.
- StandardLib's CIterableList::Remove is a linear scan (128 microseconds a Kill at 200,000 objects), but only test
  classes are iterable; whether to change it is open.
- TestStandardLib65 leaves out tests that allocate so much that they take more instructions than it gives a program:
  TestArrayObject, TestSetObject and TestMapObject on both processors, and TestCompressionZLib on the W65C816.
  TestStandardLib's calls to them are inside `#ifndef NO_65X` and `#ifndef NO_816`
  ([`Tests/TestStandardLib/TestStandardLib/TestStandardLib.cpp`]).
