## [`CMemoryStackExtended`]

Memory added a piece at a time in chunks and given back all at once.  It is a list of [`CMemoryStack`] blocks,
chunks of one size, so unlike a single stack it never refuses a piece: an Add that fits no chunk gets a new chunk,
and one larger than a chunk gets a block of its own size.  A piece never moves, so pointers into it stay good
until the memory is given back.

It is given back all at once by Clear, Recycle or Kill, or from the end by Remove and Rollback:

- Clear frees every chunk but the first.
- Recycle keeps chunks, up to a limit in bytes, as spares for the Adds that follow, so work done over and over
  doesn't allocate its memory each time.
- Mark records how much of each chunk is used and Rollback gives back everything added since.
- Remove only counts pieces down, and clears when none are left ([`CMemoryStack::Remove`]).

Who uses it: [`CScratchPad`] is one with a header before each piece; the hash maps of text keep their keys in one
([`CHashStringBase`]); [`CNumberControl`] keeps its numbers in one; and the C++ compiler and the Java parser keep their
tokens and syntax trees in them.  Only TestMemoryStack marks and rolls back: the compiler's [`CPPTokenMemory`]
passes Mark and Rollback on to its stack, and nothing calls them there.

Pieces aren't aligned or cleared.  Add looks for room in every chunk, newest first, so a small piece can go into
an older chunk: the pieces aren't in order in memory, and Rollback relies on the marks of every chunk, not on an
end.

### [`CMemoryStackExtended::mcStacks`]

The chunks in use, in the order they were made.  Each is muiChunkSize bytes, or the size of the one piece it was
made for if that was larger.

### [`CMemoryStackExtended::mcSpares`]

Empty chunks of muiChunkSize that Recycle kept.  AddChunk takes from it before allocating, and Kill frees them.

### [`CMemoryStackExtended::muiChunkSize`]

The size in bytes of each chunk.  Init sets it.

### [`CMemoryStackExtended::muiElements`]

How many pieces have been added and not removed.

### [`CMemoryStackExtended::Init`]

Initialises the stack with no chunks; the first Add allocates one.

- `iChunkSize`: the size of each chunk in bytes.

### [`CMemoryStackExtended::Clear`]

Gives back every piece.  It frees every chunk but the first, which it empties and keeps, so a stack used again has
one chunk ready and needs no memory for it.  The spares are left as they are.  [`CScratchPad::Reset`] and
[`CHashStringBase::ReInit`] call it.

### [`CMemoryStackExtended::Recycle`]

Gives back every piece, as Clear, but keeps chunks for the Adds after.  Each chunk that has its memory and is exactly
muiChunkSize is emptied and moved to the spares, while the spares' bytes stay within uiMaxKept; the rest, and the blocks
made for larger pieces, are freed.  No chunk is left in use.  It is reached through [`CScratchPad::Recycle`]: the
compiler's unit workspace recycles its scratch pad before each unit, and the W65C816 back end its arena when it is
killed.

- `uiMaxKept`: the most bytes of chunks to keep as spares, those already kept counted.  Spares already kept aren't
  freed here, even if they come to more than this; Kill frees them.

### [`CMemoryStackExtended::Kill`]

Frees every chunk and every spare.

### [`CMemoryStackExtended::Add`]

Returns a piece of iSize bytes.  A piece larger than a chunk gets a block of exactly its size, added to the
chunks.  Otherwise it goes in the newest chunk that has room, looking back through all of them, or in a new chunk
(AddChunk).

- Returns: the piece; NULL if a block or a place for it on the list of chunks had to be allocated and couldn't be.

### [`CMemoryStackExtended::AddString`]

Adds a copy of szText's uiLength characters with a zero after them, and returns it: one element of uiLength + 1 bytes.

- Returns: the copy, or NULL if there is no memory for it.

### [`CMemoryStackExtended::Remove`]

Takes pieces off the count: Remove() one, Remove(iNumToRemove) that many, or all if there are fewer.  No bytes
are given back until the count reaches 0, when it calls Clear.  [`CNumberControl::Remove`] calls it.

- `iNumToRemove`: how many pieces, not how many bytes.

### [`CMemoryStackExtended::Mark`]

Records in psMark the piece count and how much of each chunk is used ([`CMemoryStack::Mark`]).  It initialises
psMark, whose array the caller frees with [`CStackMarkExtended::Kill`] when the mark is done with.

### [`CMemoryStackExtended::Rollback`]

Gives back every piece added since psMark was taken.  It sets each chunk the mark recorded back to the bytes it
had used, empties the chunks added since (they stay, with their memory), and restores the piece count.  A mark
taken with no pieces clears the stack instead.

The mark must be from this stack, with nothing but Adds since.  After a Clear or Recycle the chunks it names are
gone, which isn't checked.

### [`CMemoryStackExtended::GetTotalMemory`]

Returns the sizes of the chunks in use added up, in bytes.  Spares aren't counted, and a chunk counts whether or
not its block has been allocated yet.

### [`CMemoryStackExtended::GetUsedMemory`]

Returns how many bytes of the chunks have been handed out.

### [`CMemoryStackExtended::GetStack`]

Returns the chunk at iIndex, or NULL if there is none.  [`CPPTokenMemory`] walks its tokens chunk by chunk with
it.

### [`CMemoryStackExtended::NumStacks`]

How many chunks are in use, blocks made for larger pieces included.

### [`CMemoryStackExtended::NumElements`]

How many pieces have been added and not removed.

### [`CMemoryStackExtended::NumSpares`]

How many empty chunks Recycle has kept.

### [`CMemoryStackExtended::AddChunk`]

Adds a chunk of muiChunkSize to the chunks in use: the last spare if there is one, and otherwise a new one, whose
block is allocated when the first piece is added to it.

- Returns: the chunk; NULL if the list couldn't grow.

### [`CMemoryStackExtended::AddToNew`]

Adds a piece of uiSize bytes to pcStack, a chunk just put on the list, or NULL if none could be, and counts it.  If the
chunk's block can't be allocated the chunk is taken off again, so a failed Add leaves the stack as it was.

- Returns: the piece; NULL if there is no memory.
