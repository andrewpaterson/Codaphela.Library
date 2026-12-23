## [`CMemoryStack`]

One block of memory handed out a piece after another and given back whole.  Add returns the next bytes of the
block, each piece starting where the last ended, and nothing is freed singly: the block is used again from its
start when it is cleared.  It is for work that makes many small things and is then done with all of them.

[`CMemoryStackExtended`] is its user: each of that class's chunks is one, and Init, Add, Clear, Mark and Rollback
are called from there.  Nothing else in the libraries holds one.

The block is allocated with `#!text malloc` at the first Add (or by Allocate), not by Init, so a stack that is
never added to costs nothing.  Its size is fixed: an Add that doesn't fit returns NULL.  Pieces aren't aligned or
cleared.

It counts its pieces, but doesn't know where each one starts.  So Remove only counts down, and gives the memory
back when the count reaches 0; taking the newest piece's bytes back is what Mark and Rollback are for.

### [`CMemoryStack::mpvMemory`]

The block, or NULL until the first Add or Allocate has allocated it.

### [`CMemoryStack::miMemorySize`]

The block's size in bytes, set by Init whether or not the block has been allocated yet.

### [`CMemoryStack::miUsedMemory`]

How many bytes of the block have been handed out: where the next piece starts.

### [`CMemoryStack::miElements`]

How many pieces have been added and not removed.

### [`CMemoryStack::Init`]

Initialises the stack for a block of iSize bytes, empty, without allocating the block.

### [`CMemoryStack::Allocate`]

Initialises the stack as Init does and allocates the block at once.  Nothing calls it.

- Returns: the block; NULL if it couldn't be allocated.

### [`CMemoryStack::Clear`]

Empties the stack, so the next piece starts at the block's start.  The block is kept, and its bytes aren't
changed.

### [`CMemoryStack::Kill`]

Frees the block and sets the size to 0.

### [`CMemoryStack::Add`]

Returns the next iSize bytes of the block and counts a piece, allocating the block first if this is the first
Add.

- Returns: the piece; NULL if it doesn't fit in what is left, or if the block couldn't be allocated.

### [`CMemoryStack::Remove`]

Takes pieces off the count: Remove() one, Remove(iNumToRemove) that many, or all if there are fewer.  No bytes are
given back until the count reaches 0, when the stack is cleared.  So after Remove the next Add still goes after the
newest piece ever added.

- `iNumToRemove`: how many pieces, not how many bytes.

### [`CMemoryStack::Mark`]

Returns the bytes used and the piece count as they are now, to give to Rollback later.

### [`CMemoryStack::Rollback`]

Sets the bytes used and the piece count back to what psMark recorded, which gives back every piece added since.
It doesn't check that the mark was taken from this stack or before now.

### [`CMemoryStack::GetTotalMemory`]

Returns the block's size in bytes.

### [`CMemoryStack::GetUsedMemory`]

Returns how many bytes have been handed out.

### [`CMemoryStack::GetRemainingMemory`]

Returns how many bytes are left for Add.

### [`CMemoryStack::GetData`]

Returns the block's start, which is the first piece, or NULL if the block hasn't been allocated.

### [`CMemoryStack::NumElements`]

How many pieces have been added and not removed.
