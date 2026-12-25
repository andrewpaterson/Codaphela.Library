## [`CTemporaryMemory`]

One block kept between uses and made bigger when more is asked for.  Size returns a block of at least the size
given, allocating a larger one only when the one it has is too small, so code that needs working memory again and
again allocates only when its need grows.  The block is never made smaller, and what was in it is lost when it
grows.  Only TestTemporaryMemory uses it.

### [`CTemporaryMemory::mpvTemp`]

The block, or NULL before the first Size.

### [`CTemporaryMemory::muiTempSize`]

The block's size in bytes: the largest size asked for since there was last no block.

### [`CTemporaryMemory::Init`]

Initialises it with no block.

### [`CTemporaryMemory::Kill`]

Frees the block and sets the size to 0.

### [`CTemporaryMemory::Size`]

Returns a block of at least uiSize bytes.  If uiSize is more than the block has, it frees the block and allocates
one of uiSize with `#!text malloc`, without copying anything across; otherwise it returns the block as it is.

If the allocation fails there is no block, the old one having been freed, and the next call tries again.

- Returns: the block; NULL if it couldn't be allocated, or for a size of 0 before any block has been made.

### [`CTemporaryMemory::Get`]

Returns the block as it is, without changing its size, or NULL if there is none.
