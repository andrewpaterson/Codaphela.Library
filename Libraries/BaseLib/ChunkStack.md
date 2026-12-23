## [`CChunkStackElement`]

A chunk a CChunkFile has open: its header, its index and its hash so far.  A [`CChunkFile`] keeps the chunks it has
begun and not ended in a stack ([`CChunkStack`], an array of these): the file's own chunk at the bottom, and each
chunk begun inside the one below it.  The top of the stack is the open chunk, which the chunk file's reads, writes
and searches act on.

When writing, [`CChunkFile::WriteChunkBegin`] pushes one and calls Init, and [`CChunkFile::WriteChunkEnd`] fills in
its header, writes the header and the index, and pops it.  When reading, [`CChunkFile::ReadChunkBegin`] pushes one,
reads the header and the index from the file into it without calling Init, and [`CChunkFile::ReadChunkEnd`] pops it.
Whoever pops one kills its index first; nothing else in it owns memory.

### [`CChunkStackElement::sHeader`]

The chunk's header ([`CChunkHeader`]).  When writing it is as [`CChunkHeader::WriteInit`] left it until the chunk
ends; when reading it is what was read from the file.

### [`CChunkStackElement::iChunkHeaderPos`]

Where in the file the chunk's header starts.  The chunk's data starts [`CChunkHeader`]'s size after it.  Writing
seeks back to it to write the finished header.

### [`CChunkStackElement::iChunkEndPos`]

When reading, where in the file the chunk ends: after its data, and after its index if it has one.
[`CChunkFile::ReadChunkEnd`] seeks to it.  Writing doesn't use it.

### [`CChunkStackElement::bContainsChunks`]

Whether the chunk holds chunks, and so has an index.  When writing it is set when the first chunk is begun inside
this one; when reading it is whether the header gives an index position.  The chunk file's searches and counts look
in the index only when it is set.

### [`CChunkStackElement::cChunkIndex`]

The chunk's index: an entry for each chunk inside it ([`CChunkIndex`]).  When writing, each chunk that ends inside
this one adds its entry, and the index is written after this chunk's data when it ends.  When reading, it is read
from the file as the chunk is begun.

### [`CChunkStackElement::sMD5Context`]

When writing with hashes, the state of this chunk's hash while a chunk inside it is being written:
[`CChunkFile::WriteChunkBegin`] saves it here before it starts the inner chunk's hash, and
[`CChunkFile::WriteChunkEnd`] puts it back.  It is how a chunk's hash leaves out the chunks inside it.  Reading
doesn't use it.

### [`CChunkStackElement::Init`]

Initialises the element for a chunk being written whose header starts at iFilePos: every byte 0xEE first, then an
empty index, no chunks inside it, and a header as [`CChunkHeader::WriteInit`] makes it.
