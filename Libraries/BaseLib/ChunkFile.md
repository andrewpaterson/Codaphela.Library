## [`CChunkFile`]

A file that is a tree of named chunks, written in one pass and read by name.  A chunk holds bytes, more chunks, or
both, and several chunks inside one chunk can have the same name.  It is for a program's own records: StandardLib's
objects ([`CChunkFileObjectWriter`]), SupportLib's scenes ([`CSceneFileWriter`], [`CSceneFileReader`]), and the
assemblers' debug records and object files ([`CAsm65Object`]), which HCP65's kernal loads programs from.
[`CChunkFileFileSystem`] names chunks by paths over one, and [`CChunkFileFile`] hands one chunk out as a file.

It is a [`CFileBasic`]: it is given the file to keep everything in, and has the typed reads and writes.  While a
chunk is open, those read and write the chunk's bytes.  The file underneath must be able to seek.

What the file holds:

1. The file's header ([`SChunkFileHeader`], 40 bytes): a number its writer chose (GetUserID), where the names are, a
   hash of the names, and a magic number.
2. The file's own chunk, which holds every other chunk.  A chunk is a header ([`CChunkHeader`], 48 bytes), then its
   data, then, if it holds chunks, its index: an entry for each chunk inside it ([`SChunkIndex`]) with the number of
   its name, its size and where its data is.  A chunk's size is its data's, the chunks inside it included; its own
   index isn't counted.
3. The names: a map from each name to its number ([`CMapStringInt`]).  A name is written once however many chunks
   have it.  Numbers start at 1; the file's own chunk has none.

Writing, in order:

1. Init or InitHashed with the file, then WriteOpen, which replaces the file, writes the header and begins the file's
   own chunk.
2. WriteChunkBegin begins a chunk inside the open one; then its bytes are written with the typed writes, or more
   chunks are begun inside it; WriteChunkEnd ends it and gives it its name.  The name is given at the end.
3. WriteClose ends the file's own chunk, writes the names, writes the header again with where they are, and closes
   the file.  Then Kill.

Reading, in order:

1. Init with the file, then ReadOpen, which reads the header and the names and begins the file's own chunk.
2. ReadChunkBegin begins a chunk inside the open one, by its name or by its place in the index (from 0, in the order
   the chunks were written); the typed reads then read its bytes, or chunks inside it are begun.  ReadChunkEnd ends
   it.  FindFirstChunkWithName and FindNextChunkWithName give the place of each chunk with a name.
3. ReadClose, also after a ReadOpen that failed, then Kill.

The chunks begun and not ended are a stack ([`CChunkStack`] of [`CChunkStackElement`]), the file's own chunk at the
bottom.  The top of the stack is the open chunk, and each one keeps its header and its index.

Init gives a file with no hashes, whose hash fields are zeros, and a program that only calls Init doesn't link the
MD5 code.  InitHashed puts a [`CMD5HashFile`] between this and the file it was given.  Each chunk's header then gets
the hash of the bytes written straight into that chunk, those of the chunks inside it left out, and the file's
header gets the hash of the names.  Reading never checks a hash: a chunk is rarely read from start to end, which is
all a hash could check.  GetMD5Hash gives the open chunk's hash to a caller that wants to.

Its bugs and traps:

- ReadChunkEnd leaves the file's position in the wrong place.  After a chunk with no chunks inside it, the position
  is a chunk header's size (48 bytes) before the end of the chunk's data; after a chunk that holds chunks, it is 4
  bytes past the end of that chunk's index.  This is a bug.  Beginning another chunk seeks, so reading chunk after
  chunk works; reading the containing chunk's own bytes on from where the ended chunk stopped doesn't.
- A ReadChunkBegin that fails because the chunk's header can't be read, or has the wrong magic number, leaves that
  chunk on the stack as the open chunk.  Searches then look in its empty index.
- A ReadOpen that fails after it opened the file leaves the file open, and what it allocated allocated: ReadClose
  frees both.
- SeekStart begins the file's own chunk again on top of whatever chunks are open.
- Init and InitHashed don't initialise the stack, the names or the counts: WriteOpen and ReadOpen do, and
  WriteClose and ReadClose free them.  So StackDepth and the others are not to be called before the file is opened,
  unless _Init was called, and Kill frees neither.
- GetNumChunks returns 0 both for a chunk with no chunks and when no chunk is open.
- The [`CFileBasic`] calls are still public.  A Seek or a Close called directly, in place of ReadChunkBegin or
  ReadClose, goes behind the stack's back.

### [`CChunkFile::mpcHashFile`]

The hashing file InitHashed put between this and the file it was given, or NULL for a file without hashes.  It is
the same file the [`CFileBasic`] part holds, kept again as a [`CHashFile`] for the hashing calls; Kill frees it with
the file it wraps.

### [`CChunkFile::mcChunkStack`]

The chunks begun and not ended, the file's own chunk first and the open chunk last.  WriteOpen and ReadOpen
initialise it, the Begin and End functions push and pop it, and WriteClose and ReadClose free it.

### [`CChunkFile::mmsziNames`]

The map from each chunk name to its number.  When writing, WriteChunkEnd adds a name the first time a chunk is ended
with it, and WriteClose writes the map.  When reading, ReadOpen reads it.  WriteClose and ReadClose free it.

### [`CChunkFile::msHeader`]

The file's header, as it was written or read.  GetUserID returns its user ID.

### [`CChunkFile::miLastName`]

The highest name number in use.  WriteOpen sets it to 0 ([`CFN_Error`]), WriteChunkEnd adds one for each new name, so
the first name is 1, and ReadOpen sets it to the highest number among the names it read.

### [`CChunkFile::muiIndicesRead`]

How many chunk indexes have been read from the file since ReadOpen, which NumIndicesRead returns.  ReadOpen sets it
to 0, and each chunk begun for reading that holds chunks adds one.

### [`CChunkFile::__PrivateReadChunkBegin`]

Begins, for reading, the chunk whose header is at the file's position: it pushes an element on the stack, reads the
header into it, checks the magic number, and, if the header gives an index, reads the index and seeks back to the
start of the chunk's data.  ReadOpen, SeekStart and both ReadChunkBegin call it, having sought to the header.

It doesn't pop the element when it fails, and if the header couldn't be read the element's index isn't initialised.
It doesn't check that the stack could grow, as WriteChunkBegin does.

- Returns: false if the header or the index couldn't be read, or the magic number is wrong.

### [`CChunkFile::__PrivateReadChunkIndex`]

Seeks to iIndexPos and reads a chunk's index entries from there into pcIndex, and counts the read in
muiIndicesRead.

- Returns: false if the entries couldn't be read.

### [`CChunkFile::_Init`]

Sets every field to an empty value: no hashing file, an empty stack, no names, counts of 0 and a header of zeros.
It doesn't take a file, and Init doesn't call it.  [`CChunkFileObjectWriter::Init`] calls it for the chunk file it
holds, before that file is given its file; nothing else does.

### [`CChunkFile::Init`]

Sets the file to pcFile, with no hashes.  It initialises nothing else: WriteOpen or ReadOpen does.

### [`CChunkFile::InitHashed`]

Allocates a [`CMD5HashFile`] over pcFile ([`MD5HashFile`]) and sets that as the file, so that what is written is
hashed.  Kill frees the hashing file, and through it pcFile if it is marked to be freed.  Only the tests call it.

### [`CChunkFile::Kill`]

Kills the [`CFileBasic`] part: it logs an error if the file is still open, and frees the file if it is marked to be
freed.  It doesn't free the stack or the names; WriteClose and ReadClose do.

### [`CChunkFile::ReadOpen`]

Opens the file for reading and begins the file's own chunk.  It initialises the stack and the names, opens the file,
reads the header and checks its magic number, reads the names from where the header says they are, then seeks back
to just after the header and begins the chunk there.

When it fails it stops where it is: the file may be open and the names read.  Call ReadClose all the same.

- Returns: false if the file couldn't be opened, isn't a chunk file, was never closed by WriteClose (its header has
  no names position, so the names don't read), or its own chunk couldn't be begun.

### [`CChunkFile::ReadClose`]

Closes the file and frees the stack, with every open chunk's index, and the names.  It doesn't need the chunks to
have been ended.

- Returns: false if the file wasn't open or couldn't be closed.

### [`CChunkFile::WriteOpen`]

Opens the file for writing, replacing what it held, writes the header and begins the file's own chunk.
WriteOpen(iUserID) puts iUserID in the header, for GetUserID to return to a reader; WriteOpen() puts 0.

When it fails it logs an error, closes the file if it opened it, and frees the stack and the names.

- `iUserID`: a number that says what kind of chunk file this is; the writer's own choice.
- Returns: false if the file couldn't be opened or the header or the own chunk's header couldn't be written.

### [`CChunkFile::WriteClose`]

Finishes the file and closes it.  It ends the file's own chunk, writes the names after it, puts the names' position
(and, with hashes, their hash) in the header and writes the header again at the start of the file.  Then it closes
the file and frees the stack and the names, whether or not the rest worked.

If a chunk was begun and not ended it logs an error and writes none of that: the file is closed without names and
can't be read.

- Returns: false if a chunk was still open, anything couldn't be written, or the file couldn't be closed.

### [`CChunkFile::GetUserID`]

Returns the number the file's writer gave WriteOpen, from the header: once WriteOpen or ReadOpen has succeeded.

### [`CChunkFile::FindFirstChunkWithName`]

Starts a search of the open chunk for the chunks named szName, and returns the first
([`CChunkIndex::FindFirstChunkWithName`]).  The place it returns is what ReadChunkBegin takes.

- Returns: the first such chunk's place in the open chunk's index, or [`CHUNK_FILE_NOT_FOUND`] if the file has no
  such name, the open chunk has no chunk with it, or it holds no chunks.

### [`CChunkFile::FindNextChunkWithName`]

Returns the next chunk of the search FindFirstChunkWithName started in the open chunk.  The search belongs to the
open chunk's index, so it is lost when that chunk is ended, and beginning and ending a chunk inside it doesn't
disturb it.

- Returns: the next such chunk's place, or [`CHUNK_FILE_NOT_FOUND`] when there are no more.

### [`CChunkFile::GetNumChunks`]

How many chunks the open chunk holds.  When writing, that is how many have been ended inside it so far.

- Returns: the count; 0 if the open chunk holds none or no chunk is open.

### [`CChunkFile::GetMD5Hash`]

Returns the 16 bytes of the open chunk's hash, in its header: when reading, the hash the writer put there, or zeros
if it wrote none.  When writing they are zeros, since a chunk's hash is put in its header as the chunk is ended.

- Returns: NULL if no chunk is open.

### [`CChunkFile::ContainsChunks`]

Whether the open chunk holds chunks.  Nothing calls it.

### [`CChunkFile::ReadChunkBegin`]

Begins a chunk inside the open one, for reading: it finds the chunk's entry in the open chunk's index, seeks to the
chunk's header, and begins it (__PrivateReadChunkBegin), which leaves the position at the start of the chunk's data.
ReadChunkBegin(iChunkIndex) takes the chunk's place in the index; ReadChunkBegin(szName) takes the first chunk with
that name, and starts a search as FindFirstChunkWithName does.

- `iChunkIndex`: the chunk's place in the open chunk's index, from 0, as FindFirstChunkWithName and
  FindNextChunkWithName return it.
- Returns: false if the open chunk has no such chunk, or the chunk's header or index couldn't be read; in the second
  case the chunk is left on the stack.

### [`CChunkFile::ReadChunkEnd`]

Ends the open chunk: frees its index and pops it, so the chunk that holds it is the open chunk again.
ReadChunkEnd(iNumChunksToEnd) ends that many chunks, one after the other.

It also seeks, to the wrong place.  This is a bug.  For a chunk that holds no chunks it seeks to where the chunk's
header starts plus the data's size, which is a header's size (48 bytes) short of the data's end.  For one that holds
chunks it seeks to where the index starts plus the entries' size plus 24 bytes, and the index, as the array writes
it, is the entries and 20 bytes more.

- Returns: false if no chunk was open.  It can end the file's own chunk, leaving none open.

### [`CChunkFile::ReadChunkEndAll`]

Ends every chunk but the file's own: it frees their indexes and cuts the stack to one element.  It doesn't seek.
Nothing calls it.

- Returns: false if no chunk was open.

### [`CChunkFile::WriteChunkBegin`]

Begins a chunk inside the open one, for writing, at the file's position: it marks the open chunk as holding chunks,
pushes a new element, and writes a header to hold the chunk's place.  With hashes, it puts the open chunk's hash
aside first and starts a new one for the new chunk.

- Returns: false, with an error logged, if the stack couldn't grow or the header couldn't be written.

### [`CChunkFile::WriteChunkEnd(const char*)`]

Ends the open chunk and names it szChunkName.  It looks the name up in the names, adds it with the next number if it
is new, and ends the chunk with that number (WriteChunkEnd(iChunkName), which does the work).

The file's position must be at the end of the chunk's data when it is called.

- `szChunkName`: the chunk's name; chunks inside one chunk can share one.
- Returns: false if no chunk was open, or the entry, the header or the index couldn't be written.

### [`CChunkFile::StackDepth`]

How many chunks are begun and not ended, the file's own chunk counted: 1 just after WriteOpen or ReadOpen.
[`CChunkFileFileSystem`] counts its open containers against it.

### [`CChunkFile::NumIndicesRead`]

How many chunk indexes have been read from the file since ReadOpen.  The tests check with it that a container read
for many chunks has its index read once.

### [`CChunkFile::ChunkSize`]

Returns the size of the open chunk's data in bytes, from its header: when reading.  When writing it is 0 until the
chunk is ended.  [`CChunkFileFile::Open`] takes it as the length of the file it makes of the chunk.

- Returns: 0 if no chunk is open.

### [`CChunkFile::ChunkStart`]

Returns where in the file the open chunk's data starts: just after its header.

- Returns: 0 if no chunk is open.

### [`CChunkFile::GetTailChunkNameForIndex`]

Returns the name of the chunk at place iIndex in the open chunk's index, by looking through the names for the
entry's number ([`CMapStringPrimitive::GetWithValue`]), which takes as long as there are names.
[`CChunkFileFileSystem::IterateName`] makes each chunk's path with it.

- Returns: the name, as the map holds it, until the file is closed; NULL if the open chunk has no such entry.

### [`CChunkFile::SeekStart`]

Seeks to just after the file's header and begins the file's own chunk again, for reading.  It doesn't end the chunks
that are open first: the stack gets one deeper.  [`CChunkFileFileSystem::StopIteration`] calls it.

- Returns: false if the chunk couldn't be begun.

### [`CChunkFile::FindFirstChunkWithID`]

Starts a search of the open chunk for the chunks whose name has the number iName, and returns the first.
FindFirstChunkWithName calls it once it has the number.

- Returns: the chunk's place in the index, or [`CHUNK_FILE_NOT_FOUND`] if there is none or the open chunk holds no
  chunks.

### [`CChunkFile::GetNumChunksWithID`]

How many chunks in the open chunk have the name numbered iName.  Nothing calls it.

### [`CChunkFile::ReadChunkNames`]

Seeks to where the header says the names are, reads the map from there, and sets miLastName to the highest number
in it.

- Returns: false if the map couldn't be read, as when the header has no names position.

### [`CChunkFile::WriteChunkNames`]

Records the file's position in the header as where the names are, and writes the map there.

- Returns: false if the map couldn't be written.

### [`CChunkFile::WriteChunkEnd(chunkName)`]

Ends the open chunk, whose name has the number iChunkName.  It is protected: the public WriteChunkEnd calls it for a
named chunk, and WriteClose for the file's own chunk, with [`CFN_Chunk`].

1. It works out the chunk's size from the file's position, and sets the name, the size, the hash (with hashes) and,
   if the chunk holds chunks, the index position, which is the file's position.
2. It adds the chunk's entry to the index of the chunk that holds it, if one does.
3. It seeks back and writes the header over the one WriteChunkBegin wrote, seeks to the end of the file, and writes
   the chunk's index there if it has one.
4. It frees the index, pops the chunk, and, with hashes, goes on with the hash of the chunk that holds it.

- Returns: false if no chunk was open, or the entry couldn't be added or the header or the index written; after
  one of those the chunk is still on the stack.

### [`CChunkFile::WriteBasic`]

Writes uiSize bytes from pvSource to the file.

- Returns: false unless all of them were written.

### [`CChunkFile::GetTailChunkNameIndex`]

Returns the name number of the entry at place iChunkNum in the open chunk's index.

- Returns: 0 ([`CFN_Error`]) if the open chunk has no such entry.

### [`CChunkFile::KillChunkStack`]

Frees the index of every chunk on the stack, then the stack and the names.  WriteClose, ReadClose and a WriteOpen
that fails call it.
