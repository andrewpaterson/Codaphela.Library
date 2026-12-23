# Memory

Everything in BaseLib that allocates does it through a [`CMallocator`], given to it when it is initialised: an
array, a map or a list holds one in its [`CMalloc`] base and never calls [`malloc`] itself.  So a collection can be
pointed at a pool, a counting or tracking allocator, a scratch pad, or a memory that knows the collection's
allocation pattern, without changing its code.

## Mallocators

A [`CMallocator`] has Malloc, Realloc and Free, a short name, and says whether it is local: one owned by a collection
([`CLocalMallocator`], which can write and read its settings) or a global one.

[`CMallocators`] ([`gcMallocators`]) registers mallocators by short name, so a collection written to a file names
its mallocator and has one when it is read ([`CMallocators::Write`], [`CMallocators::Read`]).  A global one comes
back as the same object.  A local one comes back as a new object with the settings that were written.

Not every mallocator is registered.  [`MemoryInit`] registers the system, null and global memory allocators, and
[`LocalMallocatorsInit`] the free list, memory and scratch pad ones.  The slab, reuse, data memory, counting and
tracking allocators aren't, so a collection that uses one of those can be written and can't be read back.

| Mallocator | What it is |
|---|---|
| [`CSystemAllocator`] ([`gcSystemAllocator`]) | The default for every collection.  On the hosts [`CThreadMallocator`]; on the 65C64 and the W65C816 Libc65's [`malloc`]; and [`malloc`] in an AddressSanitizer build, so that ASan and LeakSanitizer see the blocks (or when `SYSTEM_ALLOCATOR_USES_MALLOC` is defined, to run under valgrind). |
| [`CGlobalMemoryAllocator`] ([`gcMemoryAllocator`]) | The global [`CGeneralMemory`], [`gcMemory`], set up by [`MemoryInit`].  [`MemoryValidate`] logs an error and returns false if that hasn't been called. |
| [`CMemoryAllocator`] | A [`CGeneralMemory`] of its own. |
| [`CDataMemoryAllocator`] | A [`CDataMemory`] of its own (each [`CMarkup`] has one). |
| [`CSlabAllocator`] ([`gcSlabAllocator`]) | Whole 64KB slabs, each on a 64KB boundary. |
| [`CReuseAllocator`] | One buffer's allocator: keeps the block it gave out, so a string emptied and filled over and over is allocated once. |
| [`CCountingAllocator`], [`CTrackingAllocator`], [`CNullAllocator`], [`CScratchPadAllocator`], [`CFreeListAllocator`] | Counting, leak tracking, nothing, a scratch pad, one free list. |

## The general and data memories

[`CGeneralMemory`] and [`CDataMemory`] sit behind many small allocations of similar sizes (the Codabase's objects,
markup trees, maps of strings).  Each has a free list for each size class ([`CMemoryFreeListParams`]: element sizes
up to a limit, each class a range of sizes), and puts anything larger in a linked list of its own.  An allocation
has a small header before it.  A general memory's is an [`SGeneralMemoryAllocation`]: its size, an allocation count
for breaking on the n-th, and four characters of debug name, 24 bytes on 64 bit and 16 on 32 bit, padded so that 8
byte aligned elements have 8 byte aligned data.  A data memory's is an [`SDataMemoryAllocation`]: its size and the
node it is in, with no count and no name.

[`CFreeList`] keeps fixed size elements in nodes, a bit for each element saying whether it is used.  Its counts are
kept, not walked: a node has its used count and is on a list of nodes that aren't full, so Add, Remove,
[`CFreeList::NumElements`] and [`CFreeList::HasElements`] are O(1), and the first clear bit is found with a count
trailing zeros instruction ([`FindFirstClearBit(uint32)`]).  Removing an element by its address alone
([`CFreeList::Remove(void*)`]) is the exception: it walks the nodes to find the one the address is in, unless the
list is slabbed.

[`CGeneralMemory`]'s free lists put each node in a 64KB slab from [`gcSlabAllocator`] ([`CSlabAllocator`]:
`VirtualAlloc` on Windows, `posix_memalign` on Linux), so the node an allocation is in is found by masking its
address ([`CFreeList::GetSlabNode`]) and the allocation's header needs no pointer to it.  A free list for a size
class is found through an index by the class's params, not a search.  [`CDataMemory`] isn't slabbed: there is one
per markup, map of strings or variable list, and a slab for each size class would cost each of them 64KB per class.
Empty free lists are kept until [`CGeneralMemory::Compact`] or [`CDataMemory::Compact`] frees them.

## CTrueMallocator

[`CTrueMallocator`] is a general purpose allocator over regions of memory it is given: a two level segregated fit
(TLSF) allocator.  A free block is on one of a list for each size range, found from two levels of bitmaps (the power
of two of its size, then which of 16 parts of that power), so Malloc and Free take the same time however many blocks
there are.  Blocks have boundary tags (the previous block's size while it is free, and the block's own size with two
flag bits), so a freed block is joined to free blocks either side of it at once, and each region ends in a used
block of no size.  Blocks are aligned to 8 bytes (16 in a 64 bit build), and the largest is 1GB, so sizes and their
rounding fit in 32 bits.

- Malloc rounds the size up to the next list's, so any block on the list it finds fits.  If no list from there on
  has one, it looks through the request's own list (which can hold smaller blocks) for one that is big enough, so
  that what [`CTrueMallocator::LargestFree`] says can be had can be.
- Realloc shrinks in place, and grows in place when the block after it is free and big enough.
- [`CTrueMallocator::MallocWithin`] is Malloc for memory that mustn't cross a boundary in its addresses: a W65C816
  bank, which an index register doesn't count past.  Only its tests call it: [`CBankMallocator`] keeps a block
  inside a bank by giving the allocator each bank as a region of its own.
- [`CTrueMallocator::IsValid`] walks every block, list and bitmap.

It uses nothing else from BaseLib but [`Atomic.h`], so a program that only uses Libc65 links it alone, and
it isn't a [`CMallocator`] for the same reason.  It isn't safe between threads.  Three allocators are built on it:

- Libc65's [`malloc`] on the 65C64.  On the W65C816 it is [`CBankMallocator`]: a [`CTrueMallocator`] region for each
  64KB bank that small blocks are in, so no block crosses a bank, and runs of whole banks for what doesn't fit one.
  Banks are asked of a [`CBankSource`] as they are needed (under the HCP65 kernal, mapped into the program by system
  calls) and given back as they empty, but for a spare.
- [`CThreadMallocator`] ([`gcThreadMallocator`]), the hosts' system allocator: an arena per thread, each a
  [`CTrueMallocator`] over 4MB chunks from the operating system, so a thread allocates without a lock.  In front of
  each arena are lists of freed blocks by size, a push and a pop with no joining or splitting.  A block's arena is
  found from its address (chunks are aligned and name their arena); a block freed by another thread goes on its
  arena's remote list with a compare and exchange.  Blocks too big for an arena are each the operating system's, and
  the last few freed are kept for the next of about the same size, since getting memory from the operating system
  costs far more than anything else here.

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
moved, or shared between processes that map it at different addresses.  Only the size of an element's descriptor
is kept outside it, in the object.

Two classes use it:

- A [`CMemoryCache`] makes room for a new element by evicting the oldest ones that lie where it goes.  It calls a
  [`CMemoryCacheEvictionCallback`] with each first, which is where a changed record is written to its file.  The
  Codabase's caches of records are these ([The Codabase](codabase.md)).
- A [`CMemoryQueue`] never evicts: a push that would lie over an element still queued fails, and the caller waits
  or makes the block bigger.  ThreadLib's queue between processes is one in shared memory.

Elements leave in the order they came, not by how lately they were used.  The bytes left at the block's end each
time round aren't used, so a queue can refuse an element smaller than its free bytes.  A cache refuses only an
element bigger than all of it.

## Memory from the system

[`SystemMemory.h`] is what an allocator builds on: [`SystemMemoryMap`] returns zeroed memory straight from the
operating system, in multiples of 64 KB ([`SYSTEM_MEMORY_PAGE`]) and on a boundary the caller names, and
[`SystemMemoryUnmap`] gives it back.  64 KB is a multiple both of a Linux page and of what Windows hands addresses
out in.  The 65C64 and the W65C816 have neither function.  [`SystemMemoryPages`] rounds a number of bytes up
to whole multiples.

[`SystemMemoryAvailable`] says how many bytes the process can still take before the system swaps or kills it,
with any limit the process runs under counted.  It is for choosing how much work to run at once, not for
allocating: the indexer chooses its threads by it.

[`Memory32.h`] gives every target the names Libc65 has for counts past 64 KB (`#!text memcpy32`,
`#!text memmove32`, `#!text memset32`, `#!text memcmp32`, `#!text memchr32`, `#!text malloc32`, `#!text calloc32`,
`#!text realloc32`, `#!text fread32`, `#!text fwrite32`, [`strlen32`]).  Off the W65C816 they are the plain functions
([Types and Objects](types.md#the-c-librarys-functions-on-the-w65c816)).

## Finding leaks and bad frees

- A [`CCountingAllocator`] wraps another mallocator and counts what is allocated and freed through it.  A test
  checks the count is zero when it ends.  A [`CTrackingAllocator`] keeps every pointer, so it can say which are
  left.
- A [`CGeneralMemory`] numbers its allocations, and can break on the n-th: a leak that a first run names by
  number is caught being made in a second.
- A debug build fills an allocation of the general and data memories with `0xef` ([`MEMORY_FREED_FILL`]) when it
  is freed by itself into a free list, so a use after the free reads something that is plainly wrong.  A large
  block isn't filled, nor is a node freed whole, and [`CGeneralMemory::RemoveMultiple`] fills with `0xcc`.
- [`LeakDetection`] asks the tool the program was built with for its report: MSVC's debug heap, or the leak
  sanitiser in an AddressSanitizer build.  Elsewhere it does nothing.  [`BreakOnAllocation`] is MSVC's only.

## Kept and not used

- A [`CMemoryManager`] is a heap in a range of memory it is given, its blocks in one linked list with a small cache
  of the empty ones.  Only its test uses it.
- A [`CMemoryBlock`] is one block that is made bigger as asked.  Only its test uses it, as only its test uses
  [`CTemporaryMemory`].

## What profiling found

TestBaseLib and TestStandardLib were profiled on Linux (64 bit, `-O2`, with `perf`) on 2026-10-21.  Measured then,
64 bit `-O2`, nanoseconds an operation before and after the free list rework: bulk FIFO frees 67 to 44, churn 35 to
16, ping-pong 49 to 14, realloc 205 to 124, a growing heap 1715 and 3005 to 49 and 39.  A 40 byte allocation costs
64 bytes (it was 81); the price is that a tiny heap takes a 64KB slab for each size class it uses.

- [`CountBits`] counted bit by bit; it counts 32 bit words with a population count.  [`CFreeList::HasElements`], run
  on every [`CGeneralMemory`] free, used it: FIFO frees became twice as fast before the rework made it O(1).
- The free lists' counts and not-full list (above), the index of free lists by params, and the slabs, which took the
  node pointer out of every allocation's header.
- Pre-existing bugs found on the way and fixed: growing a large allocation left out its header (in both memories);
  [`CGeneralMemory`]'s FreeFreeList rebuilt its order key wrongly when the header wasn't a multiple of the
  alignment; [`CIndexTreeDataNode`]'s RemapListNode never moved the orderer's head and tail.
- A debugging walk of the evicted data written for the descriptor cache bug (WriteEvictedData3) was removed with all
  its pass-throughs.
- System time was larger than user time in TestStandardLib (1.8 million system calls, 169,000 after; the suite 4.4 s
  to 1.3 s): check `strace -c` as well as `perf`.  [`CSequence`] hands out indexes in blocks ([`SEQUENCE_BLOCK_SIZE`],
  256), writing "reserved up to" once a block rather than once an index; [`CFileUtil::TouchDir`] stats a directory
  that exists instead of making it; [`CLogFile`] grows its last write in place, doubling ([`CListVariable::Grow`]),
  instead of joining writes with a [`memmove`] each time.

Measured 2026-10-24 on the 65C64 simulator, in instructions: [`CTrueMallocator`] took TestStandardLib65's
TestArrayObject from over 60G to 23.4G, TestSetObject from over 60G to 20.7G (with a word-wise [`memmove`]) and
TestMapObject from 28G to 11.3G.  TestSetUnknown and TestCompressionZLib barely changed: their time is in free list
bit scans and [`memcpy`].

## Not done

- [`CMallocators::Read`] reads a mallocator's name from the file into a buffer of 1,024 bytes.  It logs an error for
  a name that long or longer, and then reads it all the same.  A file with a long name there writes past the buffer
  on the stack: a file from an untrusted source can corrupt the program.  This is read from the code.
- [`CMallocators::Write`] casts any mallocator that says it is local to a [`CLocalMallocator`].  The counting,
  tracking and reuse allocators can say they are local and aren't one.  This is read from the code.
- [`CThreadMallocator::Free`] and [`CThreadMallocator::Realloc`] look at the arena a pointer's chunk names before
  they check that the chunk is theirs.  A pointer from another allocator can so be freed into an arena, where it
  should be a logged error.  A block freed twice isn't noticed, and is handed out twice.  This is read from the
  code.
- [`CFreeListAllocator::Realloc`] of [`NULL`] allocates nothing, which is how an array asks for its first block, so
  an array can't use this mallocator.  This is read from the code.
- [`CMemoryAllocator`], [`CGlobalMemoryAllocator`] and [`CDataMemoryAllocator`] crash on a Realloc or a Free of
  [`NULL`]: [`CGeneralMemory::Grow`] and [`CGeneralMemory::Remove`], and the data memory's, read the header before
  the pointer without looking at it.  So no array can use these three either.  Seen in a test.
- [`CMemoryFreeListParams::Read`] takes the header size and every size class from the file as they are.  A file
  that is corrupt, or made to be, gives classes whose elements don't fit their free lists, and the memory then
  writes past its elements.  A memory allocator's saved settings from a source that isn't trusted shouldn't be
  read.  This is read from the code.
- [`CDataMemory::RemoveMultiple`] never returns once it frees a large block: it doesn't step to the next pointer.
  [`CDataMemory::Add`] of no bytes crashes.  Both were seen in a test.
- [`CDataMemoryAllocator::Read`] reads its size classes into the ones every data memory shares
  ([`gcDataMemoryFreeListParams`]), initialising them again under the others.  This is read from the code.
- [`CGeneralMemory::Add`] with an alignment ignores the offset asked for, and aligns the header where it should
  align the block: 8 bytes aligned to 16 came back 8 past a multiple of 16 in a 64 bit build.
- [`CMemoryManager`] keeps the low 16 bits of a block's size, so after a block of 100,000 bytes the next is placed
  inside it.  Seen in a test.
- [`CCircularMemoryList::Remap(void*, lsize)`] takes the whole block's size as the elements', so the list thinks it
  has more bytes than the block holds.  Only tests call it.  This is read from the code.
- [`CScratchPad::Add`] writes its header without checking that it got memory.  This is read from the code.
- A [`CTrackingAllocator`] keeps the [`NULL`] of a failed allocation as a pointer it tracks.
- No [`CMallocator`] over [`CTrueMallocator`]; one could be added.
- StandardLib's CIterableList::Remove is a linear scan (128 microseconds a Kill at 200,000 objects), but only test
  classes are iterable; whether to change it is open.
- TestStandardLib65 still leaves out four tests that take more than the 4G instructions it gives a program
  (TestCompressionZLib, TestArrayObject, TestSetObject, TestMapObject), and two more on the W65C816 (TestSetUnknown,
  TestMapUnknownUnknown): TestStandardLib's main puts their calls inside `#ifndef NO_65X` and `#ifndef NO_816`
  ([`Tests/TestStandardLib/TestStandardLib/TestStandardLib.cpp`]).
