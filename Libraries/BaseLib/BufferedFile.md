## [`CBufferedFile`]

A file that buffers the reads and writes of another file in memory.  It wraps a [`CAbstractFile`] (a [`CDiskFile`],
say) and is one itself, so a [`CFileBasic`] reads and writes through it as through any file.  Small reads are taken
from a buffer it fills from the wrapped file a buffer at a time, and small writes are gathered in the buffer and
passed on when it is full, or at a Seek, Flush, Close or read.  A read or write larger than the buffer goes straight
to the wrapped file.  Only tests use it: TestBufferedFile, and TestStandardLib's tests that save collections through
[`BufferedFile`] over a disk file.

The helper [`BufferedFile`] makes one with NewMalloc, initialises it around a file and marks it for its holder
to free ([`CAbstractFile::mbBasicFileMustFree`]): `cFile.Init(BufferedFile(DiskFile(szName)))` gives a CFileBasic
that frees the buffered file at Kill, and the buffered file frees the disk file.  The buffer is
[`BUFFERED_FILE_CACHE_SIZE`] (64 KB) unless a size is given.

The buffer holds one thing at a time ([`EBufferType`]): nothing, bytes read ahead, or bytes written and not yet passed
on.  It keeps two positions: the one its caller sees (Tell), and where the wrapped file's own position is.  When a
read follows a write, or a write a read, it seeks the wrapped file to the caller's position first
([`CBufferedFile::meLastOp`], an [`EBufferLastOperation`]).

Its bugs (the first two, and Truncate's Size, seen in a run over a 4 byte buffer and a memory file):

- A Write too large for the buffer, after a Read, leaves the position wrong.  The Write seeks the wrapped file back to
  the caller's position but leaves the wrapped file's position where the read left it, then adds the bytes written
  to that.  Over "abcdefghijkl", reading 2 bytes then writing 5 left Tell at 9, not 7, and the next read returned
  "jkl", not "hij".
- A Write too large for the buffer doesn't grow Size, so a file written only in large writes keeps the length it was
  opened with (0 for a new one).
- Truncate doesn't change Size, and doesn't empty a buffer of bytes read ahead, so a Read after it can return those
  bytes from where the buffer had reached.

Kill doesn't write what is in the buffer: Close or Flush first.  Nothing locks it: one thread at a time.

### [`CBufferedFile::mpcFile`]

The file wrapped, which Init sets.  Every call is passed on to it, and Kill frees it if a helper made it.

### [`CBufferedFile::mpvMem`]

The buffer, miAllocatedSize bytes, which Init allocates and Kill frees.  It holds bytes read ahead of the caller or
bytes written and not yet passed on, as meType says.

### [`CBufferedFile::miAllocatedSize`]

The buffer's size in bytes, which Init sets: 0 if the buffer couldn't be allocated, and then every Read and Write
goes straight to the wrapped file.  A Read or Write of more bytes than this goes straight to it too.

### [`CBufferedFile::miBufferSizeRead`]

How many bytes BufferSourceFileRead last read into the buffer: less than its size near the end of the file.  Read
uses it while the buffer holds bytes read ahead.

### [`CBufferedFile::miBufferPos`]

Where in the buffer the next byte is: in bytes read ahead, the next one Read hands out; in bytes written, how many
the buffer holds.  CopyFromBuffer, BufferSourceFileRead, Write and WriteUnwritten move it.

### [`CBufferedFile::meType`]

What the buffer holds ([`EBufferType`]): BT_Empty, BT_Read for bytes read ahead, or BT_Write for bytes written and
not yet passed on.  Open, Seek, a Read or Write too large for the buffer, and WriteUnwritten set it to BT_Empty;
BufferSourceFileRead to BT_Read and a buffered Write to BT_Write.

### [`CBufferedFile::mulliFilePos`]

Where the wrapped file's position is, as far as the buffered file knows.  Open sets it to 0, Seek and
MatchFilePosToCurrentPos to the caller's position, and each read or write of the wrapped file adds what it moved.
A Read or Write that seeks the wrapped file because the last call was the other kind doesn't set it: the first of
the class's bugs.

### [`CBufferedFile::mulliCurrentPos`]

The position the caller sees, which Tell returns.  Open sets it to 0, Seek and Truncate to where they went, and
every Read and Write adds what it read or wrote.

### [`CBufferedFile::mulliLength`]

The file's length, which Size returns.  Open sets it from the wrapped file, and a Write the buffer takes moves it
out when it writes past it.  A Write too large for the buffer and Truncate don't change it.

### [`CBufferedFile::meLastOp`]

The last call made on the wrapped file ([`EBufferLastOperation`]): none since Open, a seek, a read or a write.  Read
and Write read it, to seek the wrapped file to the caller's position when a read follows a write or a write follows a
read.

### [`CBufferedFile::Init`]

Initialises it around pcFile and allocates the buffer: iBufferSize bytes, or BUFFERED_FILE_CACHE_SIZE (64 KB) without
it.  If the allocation fails the buffer's size is 0.  It doesn't set the positions or what the buffer holds, which
Open sets, so Tell and Size mean nothing before Open.

- `pcFile`: the file to wrap; it may be opened or not, as Open opens it.
- `iBufferSize`: the buffer's size in bytes.

### [`CBufferedFile::Kill`]

Frees the buffer, frees the wrapped file if a helper made it ([`CAbstractFile::mbBasicFileMustFree`]), and forgets
it.  It doesn't write what is in the buffer.  It reads the wrapped file's flag without checking that there is one, so
it crashes on a CBufferedFile initialised around NULL.

### [`CBufferedFile::Open`]

Opens the wrapped file in eFileMode, empties the buffer, sets both positions to 0 and takes the length from the
wrapped file.  It sets them whether or not the wrapped file opened.

- Returns: whether the wrapped file opened.

### [`CBufferedFile::Close`]

Writes what is in the buffer (WriteUnwritten), then closes the wrapped file.

- Returns: whether the wrapped file closed; a failed write of the buffer isn't reported.

### [`CBufferedFile::Read`]

Reads iCount elements of iSize bytes into pvDest.  It writes what is in the buffer first, and seeks the wrapped file
to the caller's position if the last call on it was a write.  Then:

- More bytes than the buffer holds are read straight from the wrapped file, and the buffer is emptied.
- Otherwise, from bytes already read ahead if there are enough.  If there aren't, it hands out those there are, fills
  the buffer again (BufferSourceFileRead) and hands out the rest from it.
- With nothing read ahead, it fills the buffer and hands out from it.

At the end of the file it reads what there is.  A last element only partly there isn't counted, but its bytes are
copied and the position moves past them.

- Returns: how many whole elements it read.

### [`CBufferedFile::Seek`]

Writes what is in the buffer, seeks the wrapped file, takes the position from it, and empties the buffer.

- Returns: whether the wrapped file's seek succeeded.

### [`CBufferedFile::Write`]

Writes iCount elements of iSize bytes from pvSource.  It seeks the wrapped file to the caller's position first if
the last call on it was a read.  Then:

- More bytes than the buffer holds are passed straight to the wrapped file, after what was in the buffer.  This
  doesn't grow Size, and after a Read it leaves the position wrong (the class's bugs).
- Otherwise they go into the buffer.  If it already holds written bytes and they don't fit, it fills the buffer,
  writes it (WriteUnwritten) and puts the rest at its start.  Bytes read ahead are dropped for the written ones.

- Returns: iCount if the bytes went into the buffer; 0 if writing a full buffer failed; for a large write, what the
  wrapped file's Write returned.

### [`CBufferedFile::Tell`]

Returns the position the caller sees: where the next Read or Write starts.

### [`CBufferedFile::IsOpen`]

Whether the wrapped file is open.

### [`CBufferedFile::Size`]

Returns the file's length as Open found it, grown by the Writes the buffer took.  A Write too large for the buffer,
and Truncate, aren't counted (the class's bugs).

### [`CBufferedFile::Truncate`]

Writes what is in the buffer, truncates the wrapped file to iSize, and if that succeeds sets the position to iSize
and seeks the wrapped file there.  It doesn't change Size, and a buffer of bytes read ahead isn't emptied.

- Returns: false if writing the buffer, the truncation or the seek failed.

### [`CBufferedFile::Flush`]

Writes what is in the buffer, then flushes the wrapped file.

- Returns: false if either failed.

### [`CBufferedFile::Delete`]

Deletes the wrapped file, if it isn't open.

- Returns: false if it is open or the wrapped file's Delete failed.

### [`CBufferedFile::GetFilename`]

Returns the wrapped file's name.

- Returns: NULL if there is no wrapped file, or it has no name.

### [`CBufferedFile::MatchFilePosToCurrentPos`]

Seeks the wrapped file to the caller's position, if its own position is somewhere else, so that the next read from
it starts there.  Read calls it before reading straight from the wrapped file, and BufferSourceFileRead before
filling the buffer.

### [`CBufferedFile::BufferSourceFileRead`]

Fills the buffer from the wrapped file at the caller's position: as many bytes as the buffer holds, fewer at the end
of the file.  It marks the buffer as bytes read ahead, its next byte the first.

### [`CBufferedFile::CopyFromBuffer`]

Copies iByteSize bytes of the buffer, from its next byte, into pvDest at iDestOffset, and moves the buffer's next byte
and the caller's position past them.  It doesn't check that the buffer holds that many: Read works out how many it
does.

### [`CBufferedFile::WriteUnwritten`]

Writes the bytes the buffer holds to the wrapped file, if it holds written bytes, and empties it.  The bytes are
dropped from the buffer even if the write fails.

- Returns: false if the write failed; true if it succeeded or there was nothing to write.
