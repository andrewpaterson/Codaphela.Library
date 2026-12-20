## [`CIndexTreeFileDataCallback`]

Converts a node's data between its form in memory and its form in the file.  A [`CIndexTreeFile`] holds the data of
each key in its node in memory, and writes it into the node's record in an index file.  The two need not be the same
bytes or the same size: the callback the tree is given at Init says how many bytes the data takes in the file and
copies it each way.  [`CIndexTreeNodeFile`] calls it as it sizes, writes and reads a node:

- [`CIndexTreeNodeFile::CalculateDataBufferSize`] asks IndexTreeDataSize how big the file form is.  It is part of
  the record's size, and [`CIndexTreeFile::Write`] puts a record in the index file kept for records of its size.
- [`CIndexTreeNodeFile::WriteToBuffer`] has IndexTreeWriteData copy the data into the record.
- [`CIndexTreeNodeFile::InitFromBuffer`] has IndexTreeReadData copy it back out.

The record keeps both sizes, so a node read back has its memory size again.

[`CIndexTreeFileDefaultDataCallback`] writes the data unchanged.  The forms of [`CIndexTreeFile::Init`] without a
callback parameter use it, and so does [`CIndexTreeEvicting::Init`] given NULL.  CIndexTreeFile::Init given NULL
keeps NULL and calls through it as it reads or writes the root, so it crashes.

The Codabase's two trees use their own.  [`CIndexedDescriptorsFile`] keeps a [`CIndexedDataDescriptor`] in memory
and writes only its [`SIndexedFileDataDescriptor`] part, and [`CNamedIndexes`] writes an [`OIndex`].  Each writes a
fixed size for any data and none for none, and reads by zeroing the memory form and copying the file form into its
start.

Both copying functions return a bool, which no caller reads: a callback that fails leaves the record or the node's
data as it was, and the write or read goes on.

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
- `uiDestSize`: the data's size in memory, as the record keeps it.
- `iFileSize`: the data's size in the record.
- Returns: whether it was copied.  No caller reads it.
