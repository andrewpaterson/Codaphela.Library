## [`SIndexedFileDataDescriptor`]

The part of a record's descriptor kept on disk: its size and where it is.  The Codabase's descriptor tree keeps a
[`CIndexedDataDescriptor`] for each record in memory.  When it writes a node to its files,
[`CIndexedDescriptorsFile::IndexTreeWriteData`] fills one of these from it and writes that: the rest of the descriptor
says where the record is in the data cache, which means nothing after a restart.

It is 24 bytes, and the same bytes, on every build, in the byte order of the machine.  Its fields are of fixed width,
and the padding a 64 bit build would put between them is named, because the W65C816 aligns a member to 2 bytes at
most and would leave it out.  A static_assert keeps the size.

### [`SIndexedFileDataDescriptor::uiDataSize`]

The record's size in bytes as it is in its data file, or 0 for a record that has never been written to one.  It is
32 bits, so a record on disk is under 4GB.

### [`SIndexedFileDataDescriptor::uiPadding1`]

Written as 0, and not looked at when it is read.

### [`SIndexedFileDataDescriptor::ulliFilePos`]

The record's byte offset in its data file.

### [`SIndexedFileDataDescriptor::uiFile`]

The number of the record's data file: its place in the list of them ([`CIndexedFiles`]).  All ones means the record is
in no file yet.

### [`SIndexedFileDataDescriptor::uiPadding2`]

Written as 0, and not looked at when it is read.

## [`CIndexedDataDescriptor`]

A record's size, its slot in a data file and where it is in the data cache.  The Codabase's record store
([`CIndexedData`]) keeps one for each record, by [`OIndex`], in its descriptor tree, and reads it before every read
or write of the record.  A record can be in a data file, in the data cache, or in both; a record just added with
write-through off is in the cache alone until it is flushed or evicted.

The two halves change apart from each other:

- The file half (muiFileDataSize and mcFileIndex) is what is kept on disk, as a [`SIndexedFileDataDescriptor`].  It
  is set when the record is written to a data file
  ([`CIndexedFilesEvicting`] makes a new descriptor with it).  The record's size picks its file, since each data
  file holds slots of one size.
- The cache half is set when the record's bytes are put in the data cache (Cache) and cleared when they are evicted
  or invalidated (ClearCache).  It is a pointer into the cache, good only while the record stays there.

The size in the cache and the size on disk can differ: a record changed to another size in the cache has its new
size there and its old one on disk until it is written.  GetDataSize gives the record's present size.

Every Init zero-fills the whole descriptor first, because the tree copies descriptors as blocks of bytes and their
padding must not differ.  It has no Kill: it owns nothing.

Its own size depends on the build, as it holds a pointer: 40 bytes on a 64 bit PC, 32 on a 32 bit one and 24 on the
W65C816.  So no file has it as it is: what is kept on disk is a [`SIndexedFileDataDescriptor`] (GetFileDescriptor).

### [`CIndexedDataDescriptor::muiFileDataSize`]

The record's size on disk in bytes, or 0 if it is in no file.

### [`CIndexedDataDescriptor::mcFileIndex`]

Where the record is on disk: the number of its data file and its byte offset in it ([`CFilePosIndex`]).

### [`CIndexedDataDescriptor::mpvCache`]

The record's bytes in the data cache, or NULL if the record isn't cached.

### [`CIndexedDataDescriptor::muiCacheDataSize`]

The size in bytes of the record in the cache, or 0 if it isn't cached.

### [`CIndexedDataDescriptor::Init`]

Initialises the descriptor, zero-filled first.  There are four forms:

- Init(uiDataSize, pcFilePosIndex): a record in a file and not in the cache.
- Init(uiDataSize, pvCache): a record in the cache and in no file.
- Init(uiFileDataSize, pcFilePosIndex, uiCacheDataSize, pvCache): both halves at once.  The size on disk is kept
  only if pcFilePosIndex names a file, and the size in the cache only if pvCache isn't NULL; otherwise each is 0.
- Init(psFileDescriptor): the file half as it was read from disk, and not in the cache.

- `pcFilePosIndex`: the record's data file and byte offset; it is copied.
- `pvCache`: the record's bytes in the data cache.

### [`CIndexedDataDescriptor::GetFileDataSize`]

Returns the record's size on disk, 0 if it is in no file.

### [`CIndexedDataDescriptor::GetCacheDataSize`]

Returns the record's size in the cache, 0 if it isn't cached.

### [`CIndexedDataDescriptor::GetDataSize`]

Returns the record's present size: its size in the cache if it is cached, else its size on disk, else 0.

### [`CIndexedDataDescriptor::Cache`]

Sets the cache half: the record's bytes are at pvCache and are uiDataSize long.

### [`CIndexedDataDescriptor::ClearCache`]

Clears the cache half: the record is no longer cached.  It doesn't touch the cache.

### [`CIndexedDataDescriptor::HasFile`]

Whether the record is in a data file.

### [`CIndexedDataDescriptor::IsCached`]

Whether the record is in the data cache.

### [`CIndexedDataDescriptor::GetCache`]

Returns the record's bytes in the data cache, or NULL.

### [`CIndexedDataDescriptor::GetFileIndex`]

Returns the number of the record's data file.  Nothing calls it.

### [`CIndexedDataDescriptor::GetFileDataIndex`]

Returns where the record is on disk as a file number and a slot number ([`CFileDataIndex`]): the byte offset divided
by the size on disk.  [`CIndexedFilesEvicting`] reads and writes the record's slot by it.

- Returns: the file and slot; one that names no file if the record is in no file, or, logged, if the offset isn't a
  whole number of slots.

### [`CIndexedDataDescriptor::GetFilePosIndex`]

Returns the record's data file and byte offset, as a pointer into the descriptor.

### [`CIndexedDataDescriptor::GetFileDescriptor`]

Fills psFileDescriptor with the file half, in the form it is written to disk, its padding 0.

### [`CIndexedDataDescriptor::Update`]

Copies pcNew into this descriptor and says whether anything kept on disk changed.  [`CIndexedMap::SetDescriptor`]
uses the answer to know whether its descriptors need writing again.

- Returns: true if the file number, the byte offset or the size on disk differed; a change to the cache half alone
  returns false.
