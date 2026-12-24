## [`CIndexTreeFileDataCallback`]

Converts a node's data between its form in memory and its form in the file.  A [`CIndexTreeFile`] holds the data of
each key in its node in memory, and writes it into the node's record in an index file.  The two need not be the same
bytes or the same size: the callback the tree is given at Init says how many bytes the data takes in the file and
copies it each way.  [`CIndexTreeNodeFile`] calls it as it sizes, writes and reads a node:

- [`CIndexTreeNodeFile::CalculateDataBufferSize`] asks IndexTreeDataSize how big the file form is.  It is part of
  the record's size, and [`CIndexTreeFile::Write`] puts a record in the index file kept for records of its size.
- [`CIndexTreeNodeFile::WriteToBuffer`] has IndexTreeWriteData copy the data into the record.
- [`CIndexTreeNodeFile::InitFromBuffer`] has IndexTreeReadData copy it back out.

The record keeps both sizes, so a node read back has its memory size again.  Where the memory size depends on the
build, as a struct's with a pointer in it does, the callback gives the size to write in the record
(IndexTreeSourceSizeToFile) and turns the one read back into this build's (IndexTreeSourceSizeFromFile).  Then a tree
one build wrote reads in another.

[`CIndexTreeFileDefaultDataCallback`] writes the data unchanged.  The forms of [`CIndexTreeFile::Init`] without a
callback parameter use it, and so does [`CIndexTreeEvicting::Init`] given NULL.  CIndexTreeFile::Init given NULL
keeps NULL and calls through it as it reads or writes the root, so it crashes.

The Codabase's two trees use their own.  [`CIndexedDescriptorsFile`] keeps a [`CIndexedDataDescriptor`] in memory
and writes only its [`SIndexedFileDataDescriptor`] part, and [`CNamedIndexes`] writes an [`OIndex`].  Each writes a
fixed size for any data and none for none.

Both copying functions return a bool.  A read that fails fails the node's ([`CIndexTreeNodeFile::InitFromBuffer`]).  No
caller looks at a write's: the record is written with what the callback left in it.

### [`CIndexTreeFileDataCallback::IndexTreeDataSize`]

Returns how many bytes data of uiSourceSize bytes in memory takes in the file.  It must return 0 for 0, as the
callbacks in BaseLib do: a node with no data then has none in its record.

- `uiSourceSize`: the data's size in memory, 0 for a node with no data.

### [`CIndexTreeFileDataCallback::IndexTreeWriteData`]

Copies a node's data from memory into its record, in its file form.

- `pvDataBuffer`: where the data goes in the record, iFileSize bytes.
- `pvSource`: the node's data in memory.
- `iFileSize`: the size IndexTreeDataSize returned for uiSourceSize.
- `uiSourceSize`: the data's size in memory.
- Returns: whether it was copied.  No caller reads it.

### [`CIndexTreeFileDataCallback::IndexTreeReadData`]

Copies a node's data from its record into memory, in its memory form.

- `pvDest`: the node's data in memory, uiDestSize bytes.
- `pvDataBuffer`: the data in the record.
- `uiDestSize`: the data's size in memory, as IndexTreeSourceSizeFromFile gave it.
- `iFileSize`: the data's size in the record.
- Returns: false if it couldn't be, and the node isn't read.

### [`CIndexTreeFileDataCallback::IndexTreeSourceSizeToFile`]

Returns the number a node's record is to keep as its data's size in memory.  This class returns uiSourceSize, the
size it is; [`CIndexedDescriptorsFile::IndexTreeSourceSizeToFile`] returns 40 on every build.  It must return 0 for 0.

- `uiSourceSize`: the data's size in memory, 0 for a node with no data.

### [`CIndexTreeFileDataCallback::IndexTreeSourceSizeFromFile`]

Returns the size in this build's memory of the data of a node whose record keeps uiWrittenSize.
[`CIndexTreeFile::AllocateNodeFromBuffer`] allocates the node with room for it.  This class returns uiWrittenSize.  It
must return 0 for 0.

- `uiWrittenSize`: the number in the record, as IndexTreeSourceSizeToFile of the build that wrote it returned it.
