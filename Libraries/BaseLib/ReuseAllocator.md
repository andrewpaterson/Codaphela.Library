## [`CReuseAllocator`]

One buffer's allocator: it keeps the block it gave out for the next use.  It is for a [`CChars`] or an array that
is emptied and filled over and over, like a line read at a time: the buffer is given this as its
[`CMallocator`], and from then on it grows to its biggest use and isn't allocated again.

How it is driven: Init with a keep limit; initialise the buffer with it ([`CCharsBase::Init(CMallocator*)`], an
array's Init); use the buffer; kill the buffer, then Kill this.  The compiler's unit workspace has one for each
array it fills again for every unit, and the 65 assembler's tokeniser one for its tokens and one for its strings.

It keeps one block, allocated from [`gcSystemAllocator`]:

- Malloc returns the kept block when it is free and big enough, and otherwise replaces it with a bigger one.
- Realloc never makes the kept block smaller.
- Free marks the kept block free and keeps it for the next Malloc.

The keep limit stops one huge use, a ridiculously long line, from holding its memory for good: a kept block
bigger than the limit is freed when it is freed, and shrunk when it is reallocated to a size within the limit.
A limit of 0 keeps a block of any size.

Only one block is kept.  A second one asked for while the first is in use comes from [`gcSystemAllocator`] and
goes back to it when freed, so two buffers on one allocator work, but only one of them reuses its memory.  That
is why a buffer for each level of something nested can't share one.

It isn't safe between threads, and it isn't registered with [`CMallocators`], so a collection that uses it can't
be read back from a file.

### [`CReuseAllocator::mpvBlock`]

The kept block, or NULL if there is none.  It is the allocator's whether it is in use or not, until FreeBlock
frees it.

### [`CReuseAllocator::muiBlockSize`]

How many bytes the kept block was last allocated or reallocated with; 0 for none.

### [`CReuseAllocator::muiKeepLimit`]

The most bytes a block may be and still be kept once it is freed, or 0 for no limit.  Init sets it.

### [`CReuseAllocator::mbInUse`]

Whether the kept block has been handed out by Malloc and not freed.

### [`CReuseAllocator::Init`]

Initialises the allocator with no block and the keep limit uiKeepLimit.

- `uiKeepLimit`: the biggest block to keep, in bytes; 0 keeps any.

### [`CReuseAllocator::Kill`]

Frees the kept block, whether or not it is in use: kill the buffer that uses it first.

### [`CReuseAllocator::Malloc`]

Returns the kept block if it is free and at least uiSize bytes, and marks it in use.  If it is free and too small
it is freed and a new block of uiSize bytes is allocated and kept in its place.  If the kept block is in use, the
memory comes straight from [`gcSystemAllocator`] and isn't kept.

This is a trap: asked for 0 bytes while there is no kept block, it marks the allocator in use and returns the
NULL block.  Free returns early for NULL, so nothing clears the mark, and every later Malloc goes to
[`gcSystemAllocator`]: nothing is reused until Kill.

- Returns: the memory; NULL if [`gcSystemAllocator`] has none, in which case no block is kept.

### [`CReuseAllocator::Realloc`]

Changes pv's allocation to uiSize bytes.  A NULL pv is Malloc, and a pv that isn't the kept block is reallocated
by [`gcSystemAllocator`].  The kept block is returned as it is unless uiSize is more than it holds, when it is
grown, or it is over the keep limit and uiSize is within it, when it is shrunk to uiSize.  A [`CChars`] made
with this allocator is emptied with a Realloc, not a Free, which is why the limit is applied here too.

- Returns: the memory, which may have moved; NULL, with the block as it was, if it couldn't be grown.

### [`CReuseAllocator::Free`]

Marks the kept block free when pv is that block, and frees it only if it is bigger than the keep limit.  Any other
pointer is freed by [`gcSystemAllocator`].

- Returns: true for the kept block; false for NULL; else what [`gcSystemAllocator`]'s Free returned.

### [`CReuseAllocator::IsLocal`]

Returns true.  This is a trap: the class isn't a [`CLocalMallocator`], and [`CMallocators::Write`] casts a
mallocator that says it is local to one, so writing a collection that uses this allocator calls through the wrong
class.

### [`CReuseAllocator::SizeOffset`]

Returns 0: it keeps no header before the block.

### [`CReuseAllocator::ShortName`]

Returns "Reu".  [`CMallocators`] has no mallocator registered under it.

### [`CReuseAllocator::BlockSize`]

Returns the kept block's size in bytes, 0 for none.  The tests check with it that a block was kept or let go.

### [`CReuseAllocator::FreeBlock`]

Frees the kept block with [`gcSystemAllocator`], if there is one, and sets the allocator to no block, not in use.
