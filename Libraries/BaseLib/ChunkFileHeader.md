## [`SChunkFileHeader`]

The header at the start of a chunk file, written as it is in memory.  It is the first 40 bytes of the file a
[`CChunkFile`] writes: what kind of chunk file this is, where its names are, a hash of the names, and a magic number
that says the file is a chunk file at all.  The file's own chunk, which holds every other chunk, starts straight
after it.

[`CChunkFile::WriteOpen`] fills one in (WriteInit) and writes it, with no names yet.  [`CChunkFile::WriteClose`]
writes it again, over the first, once the names are written and their place is known.  [`CChunkFile::ReadOpen`] reads
it back and checks the magic number.

The headers ([`CChunkHeader`] too) and the chunk index ([`SChunkIndex`]) are written with one write of the struct's
bytes, not field by field.  So their padding is explicit fields: every compiler then lays them out the same, as 64
bit builds and Visual Studio always did, the W65C816's compiler too, and a file written on one target is read on
another.  The integers are in the target's own byte order.

### [`SChunkFileHeader::miUserID`]

A number the file's writer chose that says what kind of chunk file this is: what [`CChunkFile::WriteOpen`] was given
(0 if nothing), and what [`CChunkFile::GetUserID`] returns once the file is read.

### [`SChunkFileHeader::muiPadding`]

Four bytes that keep miChunkNamesPos at a multiple of eight on every compiler.  WriteInit leaves them 0xEEEEEEEE.

### [`SChunkFileHeader::miChunkNamesPos`]

Where in the file the names are: the map from each chunk name to its number, which follows the file's own chunk.
WriteInit sets it to -1, [`CChunkFile::WriteChunkNames`] sets it as the file is closed, and
[`CChunkFile::ReadChunkNames`] seeks to it.  A file that was never closed has -1 here and can't be read.

### [`SChunkFileHeader::macMD5Hash`]

The MD5 hash of the names as they are in the file, 16 bytes, if the file was written with hashes
([`CChunkFile::InitHashed`]); zeros if not.  [`CChunkFile::WriteClose`] sets it.  Nothing reads it or checks it.

### [`SChunkFileHeader::muiMagic`]

[`CHUNK_HEADER_MAGIC`], which WriteInit sets.  [`CChunkFile::ReadOpen`] fails on a file that has anything else here.

### [`SChunkFileHeader::muiEndPadding`]

Four bytes that make the struct a multiple of eight bytes long on every compiler.  WriteInit leaves them
0xEEEEEEEE.

### [`SChunkFileHeader::WriteInit`]

Fills the header in for a new file: every byte 0xEE first, so the padding is the same in every file, then the user
ID iUserID, no names yet (-1), a hash of zeros and the magic number.

## [`CChunkHeader`]

The header before a chunk's data in a chunk file, written as it is in memory.  It is 48 bytes: the number of the
chunk's name, how many bytes of data follow, where the chunk's index is, a hash of its data and the magic number.
Its layout is explicit for the reason [`SChunkFileHeader`]'s is.

A [`CChunkFile`] keeps one for each chunk it has open, in the chunk's [`CChunkStackElement`].  When writing,
[`CChunkFile::WriteChunkBegin`] writes it as WriteInit leaves it, to hold its place, and
[`CChunkFile::WriteChunkEnd`] seeks back and writes it again with the name, size, index position and hash, which are
only known then.  When reading, [`CChunkFile::ReadChunkBegin`] reads it and checks the magic number.

### [`CChunkHeader::miName`]

The number of the chunk's name in the file's map of names ([`chunkName`], 32 bits).  WriteInit sets it to all ones,
and [`CChunkFile::WriteChunkEnd`] to the name the chunk is ended with.  The file's own chunk keeps all ones
([`CFN_Chunk`]): it has no name.

### [`CChunkHeader::muiPadding`]

Four bytes that keep miChunkSize at a multiple of eight on every compiler.  WriteInit leaves them 0xEEEEEEEE.

### [`CChunkHeader::miChunkSize`]

How many bytes of data the chunk has, from the end of this header to where the chunk was ended.  The chunks written
inside it are counted, with their headers and their indexes; its own index, which is written after it, isn't.
WriteInit sets it to 0 and [`CChunkFile::WriteChunkEnd`] to the size; [`CChunkFile::ChunkSize`] returns it.

### [`CChunkHeader::miChunkIndexPos`]

Where in the file the chunk's index is, or -1 for a chunk that holds no chunks.  The index is written straight after
the chunk's data, so [`CChunkFile::WriteChunkEnd`] sets this to where the data ends.  Reading takes a value other
than -1 to mean the chunk holds chunks, and reads the index from there.

### [`CChunkHeader::macMD5Hash`]

The MD5 hash, 16 bytes, of the bytes written straight into the chunk, those of the chunks inside it left out, if the
file was written with hashes; zeros if not.  [`CChunkFile::WriteChunkEnd`] sets it and [`CChunkFile::GetMD5Hash`]
returns it for the open chunk.  Reading doesn't check it.

### [`CChunkHeader::muiMagic`]

[`CHUNK_HEADER_MAGIC`], which WriteInit sets.  Beginning to read a chunk fails if its header has anything else here.

### [`CChunkHeader::muiEndPadding`]

Four bytes that make the class a multiple of eight bytes long on every compiler.  WriteInit leaves them 0xEEEEEEEE.

### [`CChunkHeader::WriteInit`]

Fills the header in for a chunk that has just been begun: every byte 0xEE first, then no index (-1), a size of 0, a
name of all ones, a hash of zeros and the magic number.
