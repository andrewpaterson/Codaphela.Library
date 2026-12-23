## [`SIndexedFileDataDescriptor`]

The part of a record's descriptor kept on disk: its size and where it is.  It is the first field of a
[`CIndexedDataDescriptor`], so the bytes of the one are the start of the other.  The Codabase's descriptor tree
keeps a whole [`CIndexedDataDescriptor`] for each record in memory, and
[`CIndexedDescriptorsFile::IndexTreeDataSize`] tells the tree to write only this many of its bytes to the tree's
files: the rest says where the record is in the data cache, which means nothing after a restart.

### [`SIndexedFileDataDescriptor::muiDataSize`]

The record's size in bytes as it is in its data file, or 0 for a record that has never been written to one.  It is
32 bits, so a record on disk is under 4GB.

### [`SIndexedFileDataDescriptor::mcFileIndex`]

Where the record is on disk: the number of its data file and its byte offset in it ([`CFilePosIndex`]).  A file
number of all ones means the record is in no file yet.

## [`CIndexedDataDescriptor`]

A record's size, its slot in a data file and where it is in the data cache.  The Codabase's record store
([`CIndexedData`]) keeps one for each record, by [`OIndex`], in its descriptor tree, and reads it before every read
or write of the record.  A record can be in a data file, in the data cache, or in both; a record just added with
write-through off is in the cache alone until it is flushed or evicted.

The two halves change apart from each other:

- The file half ([`SIndexedFileDataDescriptor`]) is set when the record is written to a data file
  ([`CIndexedFilesEvicting`] makes a new descriptor with it).  The record's size picks its file, since each data
  file holds slots of one size.
- The cache half is set when the record's bytes are put in the data cache (Cache) and cleared when they are evicted
  or invalidated (ClearCache).  It is a pointer into the cache, good only while the record stays there.

The size in the cache and the size on disk can differ: a record changed to another size in the cache has its new
size there and its old one on disk until it is written.  GetDataSize gives the record's present size.

Every Init zero-fills the whole descriptor first, because the tree copies descriptors as blocks of bytes and their
padding must not differ.  It has no Kill: it owns nothing.

### [`CIndexedDataDescriptor::msFileDescriptor`]

The file half: the record's size on disk and where it is.

### [`CIndexedDataDescriptor::mpvCache`]

The record's bytes in the data cache, or NULL if the record isn't cached.

### [`CIndexedDataDescriptor::muiCacheDataSize`]

The size in bytes of the record in the cache, or 0 if it isn't cached.

### [`CIndexedDataDescriptor::Init`]

Initialises the descriptor, zero-filled first.  There are three forms:

- Init(uiDataSize, pcFilePosIndex): a record in a file and not in the cache.
- Init(uiDataSize, pvCache): a record in the cache and in no file.
- Init(uiFileDataSize, pcFilePosIndex, uiCacheDataSize, pvCache): both halves at once.  The size on disk is kept
  only if pcFilePosIndex names a file, and the size in the cache only if pvCache isn't NULL; otherwise each is 0.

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

### [`CIndexedDataDescriptor::SetIndexes`]

Sets the record's data file and byte offset.  It doesn't change the size on disk.  Nothing calls it.

### [`CIndexedDataDescriptor::GetFileIndex`]

Returns the number of the record's data file.  Nothing calls it.

### [`CIndexedDataDescriptor::GetPositionInFile`]

Returns the record's byte offset in its data file.  Nothing calls it.

### [`CIndexedDataDescriptor::GetFileDataIndex`]

Returns where the record is on disk as a file number and a slot number ([`CFileDataIndex`]): the byte offset divided
by the size on disk.  [`CIndexedFilesEvicting`] reads and writes the record's slot by it.

- Returns: the file and slot; one that names no file if the record is in no file, or, logged, if the offset isn't a
  whole number of slots.

### [`CIndexedDataDescriptor::GetFilePosIndex`]

Returns the record's data file and byte offset, as a pointer into the descriptor.

### [`CIndexedDataDescriptor::Update`]

Copies pcNew into this descriptor and says whether anything kept on disk changed.  [`CIndexedMap::SetDescriptor`]
uses the answer to know whether its descriptors need writing again.

- Returns: true if the file number, the byte offset or the size on disk differed; a change to the cache half alone
  returns false.
