## [`CMemoryFile`]

A file in memory, which grows as it is written or reads a block it is given.  It is a [`CAbstractFile`] whose bytes
are a [`CArrayLargeChar`], so code that reads or writes a file through a [`CFileBasic`] can be given memory
instead: a format's reader parses a header from a block, a writer builds a file in memory and hands its bytes on
(GetBufferPointer, GetBufferSize), and the tests read and write without touching the disk.

The helper [`MemoryFile`], declared in this header, allocates one with [`NewMalloc`], initialises it, empty or over a
block, and sets mbBasicFileMustFree, so the [`CFileBasic`] it is given to kills and frees it.

A file made over a block (Init with the memory) does nothing with the block until it is opened, and what it does
depends on the mode:

- Opened to read ([`EFM_Read`], [`EFM_Read_Create`]), its array is pointed at the block where it is.  Nothing is
  copied, the block must outlive the file, and the file doesn't free it.
- Opened with a mode that writes, it copies the block into its own array, and forgets the block.
- Opened with [`EFM_Write_Replace`], it forgets the block and starts empty.

How it differs from a file on disk:

- Every mode opens: there is no file that "isn't there", so [`EFM_Read`] of an empty file succeeds.
- Any mode that writes also reads, so a file opened with [`EFM_Write_Create`] can be read.
- A seek past either end stops at that end.
- The bytes stay after Close, and so does the mode: Read and Write go on working on a closed file, because they
  test the mode Open left and not whether the file is open.  Size, Tell, Seek and Truncate work closed too.
- Reading or writing an element of 0 bytes succeeds, where a [`CDiskFile`] fails.

Its bugs:

- Truncate returns whether the file had any bytes before the call, not whether it worked: truncating an empty file
  to 0 or to 10 bytes returns false, though the second makes it 10 bytes long.
- Truncate doesn't move the position.  With the position past the new end, the next Read copies from past the end
  of the array, and the next Write grows the array by the bytes written but copies them to the old position, past
  the array's end.  Seek first: it brings the position back inside the file.
- A file over a block that was opened to read can't then be opened to write.  The array still points at the block
  and can't grow, so the copy fails silently: writes go into the caller's block, and one that reaches past the
  block's end is copied past it though Size stays the same.  If the file was deleted in between (Delete), it stays
  empty and every Write returns 0.

### [`CMemoryFile::miFlags`]

The mode Open left: a bit for reading, a bit for writing, and a bit that says the position is at the end.  Init
sets it to 0, so Read and Write do nothing before the first Open.  Close leaves it, which is why they go on working
after it.  Read, Seek and Write set and clear the end bit, and nothing reads that bit.

### [`CMemoryFile::miPos`]

The file's position, in bytes from its start.  Init and Open set it to 0; Read and Write move it past what they
copied, and Seek sets it.  Tell returns it.

### [`CMemoryFile::mbOpen`]

Whether the file is open.  Open sets it, Close and Kill clear it, and IsOpen returns it.  Only Close and Delete act
on it.

### [`CMemoryFile::mpvInitialMem`]

The block Init was given, or NULL.  An Open that reads points the array at it; an Open that writes copies it into the
array and sets this to NULL.

### [`CMemoryFile::miInitialLength`]

How many bytes the block at mpvInitialMem holds.  Init sets it, and an Open that writes sets it to 0 once the block
is copied or dropped.

### [`CMemoryFile::mbFakeArray`]

Whether the array points at the block the file was given rather than at memory of its own.  An Open that reads a
block sets it, an Open that writes clears it, and Kill doesn't kill the array while it is set.

### [`CMemoryFile::mcArray`]

The file's bytes: its count of elements is the file's length.  Write adds to it, Truncate sets its length, Delete
empties it, and GetBufferPointer and GetBufferSize hand it out.

### [`CMemoryFile::Init`]

Initialises the file closed, at position 0, with an empty array.  Init() gives an empty file; Init(pvInitialMem,
iInitialLength) remembers a block for Open to use, and until Open the file's Size is still 0.

- `pvInitialMem`: the block, which the file never frees.  It must stay where it is while a file that reads it is
  open.
- `iInitialLength`: how many bytes the block holds.

### [`CMemoryFile::Kill`]

Marks the file closed and frees the array, unless the array points at the block the file was given.

### [`CMemoryFile::GetBufferPointer`]

Returns the file's bytes: the array's memory, or the block itself for a file opened to read a block.  The pointer
can change when a Write grows the file.

### [`CMemoryFile::GetBufferSize`]

Returns the file's length in bytes, as Size does.

### [`CMemoryFile::SetBufferPointer`]

Points the array at pvBuffer, keeping the length it had.  It doesn't free the memory the array had, and the array can
no longer grow.  Nothing calls it.

### [`CMemoryFile::SetBufferSize`]

Sets the file's length to iBufferSize without allocating: the array is pointed at its own memory again with that
length, after which it can no longer grow and Kill no longer frees that memory.  Nothing calls it.

### [`CMemoryFile::Open`]

Opens the file at position 0.  A mode that writes makes it readable and writable: [`EFM_Write_Replace`] empties the
array and drops the block Init was given, and the other modes copy that block to the front of the array, once.  A
mode that only reads makes it readable and, if Init was given a block, points the array at the block.

- Returns: false only for a mode that is none of the six ([`EFM_Unknown`]).

### [`CMemoryFile::Close`]

Marks the file closed.  The bytes, the position and the mode are kept.

- Returns: false if the file wasn't open.

### [`CMemoryFile::Read`]

Copies iCount elements of iSize bytes from the position into pvBuffer and moves the position past them.  If fewer
bytes than that are left, it copies the whole elements that are left and moves the position to the end, so the
bytes of a last, partial element are passed over.

- Returns: how many whole elements were copied; 0 if the file was never opened to read.

### [`CMemoryFile::Seek`]

Sets the position to iOffset bytes from the start, the position now or the end, as eSeekOrigin says, stopping at
the start or the end of the file if that is outside it.  An origin that is none of the three leaves the position
where it is.

- Returns: true always.

### [`CMemoryFile::Write`]

Copies iCount elements of iSize bytes from pvBuffer to the position, over the bytes that are there and growing the
array for those that reach past the end, and moves the position past them.

- Returns: iCount; 0 if the file was never opened with a mode that writes, or the array is still empty after
  growing (no memory).

### [`CMemoryFile::Tell`]

Returns the position, in bytes from the start.

### [`CMemoryFile::IsOpen`]

Whether the file is open: Open succeeded and Close hasn't been called since.

### [`CMemoryFile::Size`]

Returns the file's length in bytes: the array's count.  A file made over a block is 0 bytes long until it is opened.

### [`CMemoryFile::Truncate`]

Sets the file's length to iSize bytes, shorter or longer; what the bytes added to a longer file hold isn't set here.
It doesn't move the position, where a [`CDiskFile`] leaves it at the new end.

- Returns: whether the file had any bytes before the call.  This is a bug: it returns the array's old length as a
  bool, so it says nothing about whether the length was set.

### [`CMemoryFile::Flush`]

Does nothing: the bytes are already where they are kept.

- Returns: true always.

### [`CMemoryFile::Delete`]

Empties the file: it frees the array's memory and starts it again with no bytes.  The file must be closed.

- Returns: false if the file is open.

### [`CMemoryFile::GetFilename`]

Returns NULL: a memory file has no name.
