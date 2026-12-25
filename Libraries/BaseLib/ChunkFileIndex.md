## [`SChunkIndex`]

One entry of a chunk's index: a chunk inside it, with its name, size and place.  A chunk that holds chunks is
followed in the file by its index, an array of these ([`CChunkIndexArray`]) in the order the chunks were written.
[`CChunkFile::WriteChunkEnd`] adds an entry to the containing chunk's index as each chunk ends, and
[`CChunkFile::ReadChunkBegin`] finds a chunk through its entry.

It is 24 bytes and is written as it is in memory, with its padding an explicit field, for the reason
[`SChunkFileHeader`] gives.  The array is a large one ([`CArrayLargeTemplate`]): a chunk can hold more chunks than
64KB of entries, about 2,700, which is all an ordinary array holds on the W65C816.

### [`SChunkIndex::miName`]

The number of the chunk's name in the file's map of names.  Several entries of one index can have the same name.

### [`SChunkIndex::muiPadding`]

Four bytes that keep miChunkSize at a multiple of eight on every compiler.  Init leaves them 0xEEEEEEEE.

### [`SChunkIndex::miChunkSize`]

How many bytes of data the chunk has, as its header says ([`CChunkHeader::miChunkSize`]).  Nothing reads it from the
index: a reader takes the size from the chunk's header.

### [`SChunkIndex::miChunkDataPos`]

Where in the file the chunk's data starts: just after its header.  [`CChunkFile::ReadChunkBegin`] steps back a
header's size from here to read the chunk's header.

### [`SChunkIndex::Init`]

Sets the entry's three values, and its padding to 0xEEEEEEEE, so the padding is the same in every file.

- `iChunkDataPos`: where in the file the chunk's data starts.
- `iName`: the number of the chunk's name.
- `iChunkSize`: how many bytes of data the chunk has.

## [`SChunkNamePosition`]

A chunk's name and its place in the index, sorted to find chunks by name.  [`CChunkIndex`] keeps an array of these
beside its entries, one for each entry, sorted by name and then by place.  It is only ever in memory: the file has
the index in the order the chunks were written.

### [`SChunkNamePosition::miName`]

The number of the chunk's name, copied from its entry ([`SChunkIndex::miName`]).

### [`SChunkNamePosition::muiPosition`]

Which entry of the index the chunk is: its place in [`CChunkIndex::mcChunkIndices`], counted from 0.

## [`CChunkIndex`]

A chunk's index of the chunks inside it, which finds them by name.  Each chunk a [`CChunkFile`] has open has one, in
its [`CChunkStackElement`].  It holds the entries ([`SChunkIndex`]), in the order the chunks were written, and can
say which entries have a given name.

The chunk file works on the entries directly (mcChunkIndices is public): it adds one as each chunk ends, writes the
array after the chunk's data, reads it back when the chunk is begun for reading, and takes an entry by its place.
This class's own part is the search by name.  Names are numbers here ([`chunkName`]); [`CChunkFile`] turns a name's
text into its number first.

The first search makes a copy of the names with their places, sorted by name and then place (macNames), and every
search is a binary search of the copy.  So finding one name among many chunks doesn't read every entry.  The copy is
made again by the next search that finds the index has a different number of entries, which is enough because
entries are only ever added.

The entries with one name are walked with FindFirstChunkWithName and then FindNextChunkWithName until it returns
[`CHUNK_FILE_NOT_FOUND`]; they come in the order they are in the index.  The index keeps one walk at a time.

### [`CChunkIndex::macNames`]

The sorted copy: each entry's name and place ([`SChunkNamePosition`]), by name and then place.  It is empty until the
first search.  SortNames fills it, and Kill frees it.

### [`CChunkIndex::miSearchName`]

The name the walk in progress is for.  FindFirstChunkWithName sets it and FindNextChunkWithName compares with it.

### [`CChunkIndex::muiNextName`]

Where in macNames the walk in progress looks next.  FindFirstChunkWithName sets it to the first entry with the name,
and FindNextChunkWithName moves it on by one for each entry it returns.

### [`CChunkIndex::mcChunkIndices`]

The entries, in the order the chunks were written, which is the order they are in the file.  A chunk's place in it
is the number [`CChunkFile::ReadChunkBegin`] takes.  [`CChunkFile`] adds to it, and reads and writes it as a whole.

### [`CChunkIndex::ReadInit`]

Initialises the index with no entries and no walk in progress.  [`CChunkFile`] calls it for a chunk begun for
reading, before it reads the entries from the file.

### [`CChunkIndex::WriteInit`]

Initialises the index exactly as ReadInit does, for a chunk begun for writing ([`CChunkStackElement::Init`]).

### [`CChunkIndex::Kill`]

Frees the entries and the sorted copy.

### [`CChunkIndex::FindFirstChunkWithName`]

Starts a walk of the entries named iName, and returns the first.

- `iName`: the number of the name.
- Returns: the place in the index of the first entry with the name, or [`CHUNK_FILE_NOT_FOUND`] if there is none.

### [`CChunkIndex::FindNextChunkWithName`]

Returns the next entry of the walk FindFirstChunkWithName started.  The walk goes on over the sorted copy as it was
when the walk started: an entry added since isn't found until a new walk.

- Returns: the place in the index of the next entry with the name; [`CHUNK_FILE_NOT_FOUND`] when there are no more,
  or if no walk was started.

### [`CChunkIndex::GetNumChunksWithName`]

Counts the entries named iName, by a binary search for the first and a count from there.  Only
the tests call it.

### [`CChunkIndex::SortNames`]

Makes the sorted copy, unless it already has as many elements as there are entries: it empties macNames, adds each
entry's name and place, and sorts them by name and then place.  With no memory for them it logs an error and leaves
the copy empty: that search finds nothing, and the next one tries again.

### [`CChunkIndex::FindFirstName`]

Makes sure the copy is sorted (SortNames), then finds by binary search where in macNames the first entry named iName
is, or would be if there were one.

- Returns: a place in macNames, which is its count of elements when every name there is lower than iName.
