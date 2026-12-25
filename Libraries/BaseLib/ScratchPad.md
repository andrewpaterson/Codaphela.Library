## [`SSPNode`]

The header before each piece of a scratch pad: its size and whether it is used.  [`CScratchPad::Add`] writes one
straight before the bytes it returns, and [`CScratchPadAllocator`] finds it again from the pointer.

### [`SSPNode::iSize`]

How many bytes the piece was asked for, not counting this header.  [`CScratchPadAllocator::Realloc`] reads it to
know how much to copy, and it is the size [`CCountingAllocator`] reads through
[`CScratchPadAllocator::SizeOffset`].

### [`SSPNode::bUsed`]

Set true by [`CScratchPad::Add`], and false by [`CScratchPadAllocator::Free`] and
[`CScratchPadAllocator::Realloc`] for the piece left behind.  Nothing reads it: a freed piece's bytes aren't used
again until the pad is reset.

## [`SScratchPadParams`]

A scratch pad's settings as a file holds them: its chunk size.  [`CScratchPadAllocator::Write`] writes one and
[`CScratchPadAllocator::Read`] reads it back to make a pad with the same chunks.

### [`SScratchPadParams::iChunkSize`]

The pad's chunk size in bytes, as four bytes in every build so that files are the same everywhere.

## [`CScratchPad`]

Scratch memory for one pass: pieces added in turn and all given back together.  It is a
[`CMemoryStackExtended`] with an [`SSPNode`] before each piece: Add returns the next bytes of a chunk, nothing is
freed singly, and Reset or Recycle gives everything back at the end of the pass.  The chunks are 6MB by default
and 32KB on the W65C816 ([`SCRATCH_PAD_CHUNK_SIZE`]), where each chunk is allocated whole out of 16MB in all.

Its use is through [`CScratchPadAllocator`], which makes it a mallocator, so that arrays and strings built during
a pass are never freed one at a time.  The C++ compiler's unit workspace works in one and recycles it before each unit.
The compiler's W65C816 back end works in another, which it recycles when it is killed.

Pieces aren't aligned beyond where the last one ended plus the header, and aren't cleared.  A pointer from Add is
good until Reset, Recycle or Kill.

### [`CScratchPad::mcScratchPad`]

The chunks the pieces are in.

### [`CScratchPad::miSourceChunkSize`]

The chunk size Init was given, kept for GetParams.

### [`CScratchPad::Init`]

Initialises the pad with no chunks; the first Add allocates one.  Init() takes [`SCRATCH_PAD_CHUNK_SIZE`].

- `uiChunkSize`: the size of each chunk in bytes.

### [`CScratchPad::Kill`]

Frees every chunk and every spare chunk.

### [`CScratchPad::Add`]

Returns a piece of uiSize bytes: it takes uiSize and a header's bytes from the stack
([`CMemoryStackExtended::Add`]), writes the header with the size and marked used, and returns the bytes after it.
A piece larger than a chunk gets a block of its own.

- Returns: the piece; NULL if a block had to be allocated and couldn't be, or uiSize and the header are more than an
  lsize holds.

### [`CScratchPad::Reset`]

Gives back every piece, freeing every chunk but the first ([`CMemoryStackExtended::Clear`]).  Nothing calls it:
the pads in use are recycled.

### [`CScratchPad::Recycle`]

Gives back every piece, as Reset, but keeps up to uiMaxKept bytes of chunks as spares for the Adds after
([`CMemoryStackExtended::Recycle`]), so a pad used for pass after pass doesn't allocate its chunks each time.

### [`CScratchPad::GetMemorySize`]

Returns the sizes of the chunks in use added up, in bytes; spare chunks aren't counted.

### [`CScratchPad::GetUsedSize`]

Returns how many bytes of the chunks have been handed out, the pieces' headers included.

### [`CScratchPad::GetParams`]

Sets psParams to the pad's settings: the chunk size Init was given, cut to 32 bits.
