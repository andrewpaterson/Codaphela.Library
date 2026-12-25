## [`STrueMallocatorBlock`]

A block of a region: its header, then its data or its links while it is free.  A [`CTrueMallocator`] cuts each
region of memory into blocks that lie one straight after another: the next block in memory starts uiSize bytes
on from this one.  The header is the first two fields ([`TRUE_MALLOCATOR_HEADER`] bytes), and a used block's data
starts where psNextFree is, so the pointer [`CTrueMallocator::Malloc`] returns is the header's address and that
many bytes.

While a block is free its data holds its two links in a free list, which is why no block is smaller than this
struct ([`TRUE_MALLOCATOR_MIN_BLOCK`]).  A free block also writes its size into the next block's uiPreviousSize,
so that when the next block is freed it finds this one's start and the two are joined.

### [`STrueMallocatorBlock::uiPreviousSize`]

The size of the block before this one in memory, while that block is free: the [`TRUE_MALLOCATOR_PREVIOUS_FREE`]
bit of uiSize says when.  [`CTrueMallocator::MarkFree`] writes it.  While the block before is used the field
means nothing.

### [`STrueMallocatorBlock::uiSize`]

The block's size in bytes with its header, a multiple of [`TRUE_MALLOCATOR_ALIGNMENT`], and two flags in its low
bits: [`TRUE_MALLOCATOR_FREE`] while this block is free and [`TRUE_MALLOCATOR_PREVIOUS_FREE`] while the block
before it is.

On the hosts the allocator's thread writes it as a whole word when it changes the second flag, and
[`CTrueMallocator::Size`] reads it as a whole word, because [`CThreadMallocator`] asks a block's size from other
threads.

### [`STrueMallocatorBlock::psNextFree`]

The next block on this block's free list, or NULL at its end, while the block is free.  A used block's data
starts here.

### [`STrueMallocatorBlock::psPreviousFree`]

The block before this one on its free list, or NULL if this is the list's head, while the block is free.

## [`STrueMallocatorRegion`]

What a region of memory starts with: the next region and its end block.  A region is the memory given to
[`CTrueMallocator::AddRegion`], its start brought up to [`TRUE_MALLOCATOR_ALIGNMENT`]: this struct, then the
blocks, then a header alone that ends it.  That end block is marked used and has no size, so the last real block
never tries to join anything past the region.

### [`STrueMallocatorRegion::psNext`]

The next region of the allocator's list ([`CTrueMallocator::mpsRegions`]), or NULL.  A new region goes at the
list's head.

### [`STrueMallocatorRegion::psEnd`]

The end block: a block's header at the region's last aligned [`TRUE_MALLOCATOR_HEADER`] bytes.  Its
[`STrueMallocatorBlock::uiSize`] is only ever the [`TRUE_MALLOCATOR_PREVIOUS_FREE`] bit, and its
[`STrueMallocatorBlock::uiPreviousSize`] the last block's size while that block is free.  Walks over a region's
blocks stop at it.

## [`CTrueMallocator`]

A two level segregated fit allocator over regions of memory it is given.  It is a general purpose heap (TLSF)
that asks nothing of the operating system: its owner hands it memory with AddRegion and takes it back with
RemoveRegion.  Three allocators are built on it: Libc65's heap on the 65C64, over one region;
[`CBankMallocator`], with a region for each 64KB bank; and [`CThreadMallocatorArena`], which derives from it and
adds a region for each chunk of memory it maps.

How it is driven: Init, then AddRegion for each piece of memory (Init(pvMemory, uiBytes) does both for one);
then Malloc, Realloc and Free; RemoveRegion for a region that has emptied; Kill.  The memory stays its owner's
throughout: Kill gives nothing back.

How it works:

- A region is cut into blocks ([`STrueMallocatorBlock`]), each a header and its data.  Blocks and their data
  start on [`TRUE_MALLOCATOR_ALIGNMENT`] boundaries: 16 bytes in a 64 bit build, 8 otherwise.
- A free block is on one of many lists by its size.  The first level is the power of two of the size and the
  second which sixteenth of that power; blocks smaller than [`TRUE_MALLOCATOR_SMALL_BLOCK`] are all in the first
  level's first row, a list for each size.  A bit for each first level and for each list says whether it has a
  block, so finding a list that fits is two bit scans, the same however many blocks there are.
- Malloc rounds the size up to the next list's, so any block on the list it finds is big enough, takes the
  list's first block and frees what is left over of it.
- Free joins the block to a free block either side of it at once, so two free blocks are never neighbours.
  Blocks are never joined across regions.

Sizes are lsize.  The largest block is [`TRUE_MALLOCATOR_MAX_SIZE`], 1GB, so that sizes and their rounding fit
in 32 bits; a region bigger than that has only its first 1GB used.

It uses nothing else of BaseLib but [`Atomic.h`], so a program that only uses Libc65 links it alone, and for
the same reason it isn't a [`CMallocator`].  It isn't safe between threads, with one exception: Size may be asked
of a used block by another thread than the one allocating and freeing.

Nothing checks the pointers it is given.  Freeing one it didn't allocate, or one twice, damages the lists;
IsValid is how a test finds that.

### [`CTrueMallocator::mpsRegions`]

The regions, a list through [`STrueMallocatorRegion::psNext`], the newest first.  AddRegion adds to it and
RemoveRegion takes out of it.

### [`CTrueMallocator::muiFirstBitmap`]

A bit for each first level that has a free block on any of its lists.  InsertFree sets a bit and RemoveFree
clears it when the level's last list empties.

### [`CTrueMallocator::mauiSecondBitmaps`]

For each first level, a bit for each of its 16 lists that has a free block.

### [`CTrueMallocator::mapsFree`]

The heads of the free lists, indexed by [`TRUE_MALLOCATOR_LIST`] of the first and second level; NULL for an
empty list.  A list is linked through its blocks' [`STrueMallocatorBlock::psNextFree`] and
[`STrueMallocatorBlock::psPreviousFree`].

### [`CTrueMallocator::muiNumAllocations`]

How many blocks are used: Malloc and MallocWithin add one and Free takes one off.

### [`CTrueMallocator::muiAllocatedBytes`]

The used blocks' sizes added up, their headers included.

### [`CTrueMallocator::muiPeakBytes`]

The most muiAllocatedBytes has been since Init.  Allocated raises it.

### [`CTrueMallocator::Init`]

Init() initialises the allocator with no memory: every list empty, the bitmaps and counts 0, and no regions.

Init(pvMemory, uiBytes) does that and then adds the memory as the first region (AddRegion).

- Returns: Init(pvMemory, uiBytes) false if the memory is too little for a block.

### [`CTrueMallocator::Kill`]

Sets the list of regions to NULL and the first level's bitmap and the counts to 0.  It frees nothing: the
regions' memory was never its own.  It leaves the second level's bitmaps and the lists' heads as they were, so
the allocator must be initialised again before it is used again.

### [`CTrueMallocator::AddRegion`]

Adds the memory from pvMemory for uiBytes as a region to allocate from.  It brings the start up and the end down
to [`TRUE_MALLOCATOR_ALIGNMENT`], writes the region's header at the start and the end block at the end, and
makes everything between one free block on its list.

Regions needn't be next to each other.  It doesn't check that the memory isn't a region already or doesn't
overlap one.

- `uiBytes`: how much memory; at most [`TRUE_MALLOCATOR_MAX_SIZE`] of blocks is used, and the rest is ignored.
- Returns: false, with nothing changed, if there is too little memory for the region's header, one smallest
  block and the end block.

### [`CTrueMallocator::RemoveRegion`]

Stops managing the region that was added with pvMemory: takes its one free block off its list and the region out
of the list of regions.  The memory is the caller's again.  Only a region with nothing allocated in it can go.

- `pvMemory`: the same pointer AddRegion was given.
- Returns: false if it isn't one of the regions, or something is still allocated in it.

### [`CTrueMallocator::IsRegionFree`]

Whether nothing is allocated in the region that was added with pvMemory: its first block is free and reaches the
end block.  It doesn't check that pvMemory is a region; given anything else it reads whatever is there.

### [`CTrueMallocator::Malloc`]

Allocates uiBytes.  It finds a free block that fits (FindFree), takes it off its list, cuts it down to the size
needed when what is left over can be a block (Split), and counts it.  The memory is aligned to
[`TRUE_MALLOCATOR_ALIGNMENT`] and isn't cleared.  Asked for no bytes it still returns a smallest block.

- Returns: the memory; NULL if no free block is big enough, or uiBytes is more than a block can be.

### [`CTrueMallocator::MallocWithin`]

Allocates uiBytes whose addresses don't cross a multiple of uiBoundary: Malloc for a region that spans such
boundaries, as a W65C816's banks would in one region, where an index register doesn't count past a bank's end.
Where the block FindFree returns would cross a boundary the memory starts on the boundary instead, and what is
before it in that block stays a free block.  If that block has no such place it looks at every free block of
every region for one that has, so it can take much longer than Malloc.

Only its tests call it: [`CBankMallocator`] keeps blocks inside a bank by making each bank a region.

- `uiBoundary`: a power of two, at least [`TRUE_MALLOCATOR_MIN_BLOCK`].
- Returns: the memory; NULL if uiBytes is more than uiBoundary, uiBoundary isn't such a power of two, or no free
  block has a place for it.

### [`CTrueMallocator::Realloc`]

Changes pv's memory to uiBytes, keeping what is in it.  It shrinks the block where it is, freeing the cut off
part when that can be a block.  It grows the block where it is when the block after it is free and the two are
big enough.  Otherwise it allocates a new block, copies the old data and frees the old block.

A NULL pv is Malloc.  No bytes doesn't free pv: the block shrinks to the smallest.

- Returns: the memory, which may have moved; NULL, with pv as it was, if there is no room or uiBytes is more than
  a block can be.

### [`CTrueMallocator::Free`]

Gives pv's memory back: takes it off the counts, joins its block to the block after it and the block before it
where those are free, and puts the result on its free list.  A NULL pv is ignored.  It doesn't check that pv is
a used block of this allocator.

### [`CTrueMallocator::Size`]

Returns how many bytes pv's memory can hold: its block's size less the header, which is what was asked for
rounded up, and more when a left over part was too small to cut off.  It is the one function another thread may
call, of a block that thread is using, while this allocator's thread allocates and frees.

### [`CTrueMallocator::NumAllocations`]

Returns how many blocks are used.

### [`CTrueMallocator::AllocatedBytes`]

Returns the bytes the used blocks take, their headers included: more than the bytes asked for.

### [`CTrueMallocator::PeakBytes`]

Returns the most AllocatedBytes has been since Init: how much memory the heap needed.

### [`CTrueMallocator::LargestFree`]

Returns the most bytes one Malloc could get now: the data of the largest free block, found by looking through
the highest list that has a block.

- Returns: 0 if no block is free.

### [`CTrueMallocator::Contains`]

Whether pv is inside the blocks of one of the regions.  It says the address is this allocator's, not that it is
an allocation's start or that its block is used.

### [`CTrueMallocator::IsValid`]

Whether everything is consistent: each block's size and flags agree with its neighbours, no two free blocks are
next to each other, every free block is on the list for its size and only free blocks are on lists, the bitmaps
match the lists, and the counts match the used blocks.  It walks every block and every list, so it is for tests.

- Returns: false if anything disagrees, and false for an allocator with no regions.

### [`CTrueMallocator::GetRegion`]

Returns the region AddRegion made of pvMemory: pvMemory brought up to [`TRUE_MALLOCATOR_ALIGNMENT`], as AddRegion
brought it.  It doesn't look in the list of regions.

### [`CTrueMallocator::FirstBlock`]

Returns psRegion's first block, which starts straight after the region's header.

### [`CTrueMallocator::IsValidRegion`]

Walks psRegion's blocks and checks each: its size is at least the smallest, aligned and inside the region; its
flag for the block before agrees with that block; and a free block isn't after another free one, has its size in
the next block's [`STrueMallocatorBlock::uiPreviousSize`], and is on the list for its size.  It also checks the
end block.

- `puiNumUsed`: the region's used blocks are added to this count.
- `puiUsedBytes`: their sizes are added to this.
- `puiNumFree`: the region's free blocks are added to this count.
- Returns: false at the first block that fails.

### [`CTrueMallocator::IsValidLists`]

Checks the bitmaps against the lists and the lists' blocks: a first level's bit is set just when one of its
lists' bits is, a list's bit just when the list has a block, every block on a list is free, and each block's
next links back to it.

- `uiNumFree`: how many free blocks the regions have.
- Returns: false if anything disagrees, or the lists hold a different number of blocks.

### [`CTrueMallocator::BlockSize`]

Returns the size of the block that holds uiBytes of data: uiBytes and the header, rounded up to
[`TRUE_MALLOCATOR_ALIGNMENT`], and at least [`TRUE_MALLOCATOR_MIN_BLOCK`].

- Returns: 0 if the block would pass [`TRUE_MALLOCATOR_MAX_SIZE`].

### [`CTrueMallocator::Mapping`]

Works out which free list a block of uiSize bytes belongs on.  A block smaller than
[`TRUE_MALLOCATOR_SMALL_BLOCK`] is in first level 0, its second level its size in units of the alignment.  For
any other the first level follows the size's highest set bit and the second level is the four bits below that
bit.  The shifts are done 16 bits at a time, which is cheaper on the W65C816.

- `piFirst`: is given the first level.
- `piSecond`: is given the second level, 0 to 15.

### [`CTrueMallocator::FindFree`]

Returns a free block of at least uiSize bytes, still on its list.  It rounds uiSize up to the next list's size
and takes the first block of the first list from there on that has one, by the bitmaps: every block there fits.
If none has one, it looks through the blocks on uiSize's own list, which can be smaller than uiSize, for one that
is big enough, so that what LargestFree says can be had can be.

- `uiSize`: the block's size with its header, as BlockSize returns it.
- Returns: NULL if no free block is big enough.

### [`CTrueMallocator::LeadWithin`]

Works out, for MallocWithin, how far into the free block psBlock a block of uiSize must start for its uiBytes of
data not to cross a multiple of uiBoundary.

- Returns: 0 if the data fits where the block starts; else the distance to the boundary the data would cross, or
  to the one after it when that distance is too small to leave a free block behind; and
  [`TRUE_MALLOCATOR_MAX_SIZE`] if psBlock hasn't room for the block there.

### [`CTrueMallocator::InsertFree`]

Puts the free block psBlock at the head of the list for its size and sets the list's and its first level's bits.

### [`CTrueMallocator::RemoveFree`]

Takes the free block psBlock off its list, and clears the list's bit, and its first level's bit, when they have
no block left.

### [`CTrueMallocator::Next`]

Returns the block after psBlock in memory: psBlock's size further on.

### [`CTrueMallocator::MarkFree`]

Makes psBlock a free block of uiSize bytes, keeping its flag for the block before it, and tells the block after
it: writes uiSize into that block's [`STrueMallocatorBlock::uiPreviousSize`] and sets its flag.  It doesn't put
psBlock on a list; InsertFree does.

### [`CTrueMallocator::Split`]

Cuts the used block psBlock down to uiSize bytes when what is left over is at least
[`TRUE_MALLOCATOR_MIN_BLOCK`], and frees the rest: joined to the block after it if that is free, and put on its
list.  A smaller left over part stays with the block.

### [`CTrueMallocator::ReallocInPlace`]

Changes pv's memory to uiBytes where it is: cuts the block down and frees the rest, or grows it into the block after
it when that is free and the two are big enough.  Realloc calls it before it moves a block, and
[`CThreadMallocatorArena::Realloc`] calls it alone.

- Returns: false, with the block as it was, if it would have to move or uiBytes is more than a block can be.

### [`CTrueMallocator::Allocated`]

Adds uiBytes to the bytes allocated, and raises the peak if the total passes it.
