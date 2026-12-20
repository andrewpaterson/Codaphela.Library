## [`CIndexTreeFileDefaultDataCallback`]

The data callback that writes a node's data to the file unchanged.  A key's data takes the same bytes in its node's
record as in memory.  There is one, the global [`gcIndexTreeFileDefaultCallback`], which holds nothing and so is
shared by every tree that uses it: the forms of [`CIndexTreeFile::Init`] without a callback parameter, and
[`CIndexTreeEvicting::Init`] given NULL for one.  [`CIndexTreeFileDataCallback`] says when a tree calls it.

### [`CIndexTreeFileDefaultDataCallback::IndexTreeDataSize`]

Returns uiSourceSize: the data takes as many bytes in the file as in memory.

### [`CIndexTreeFileDefaultDataCallback::IndexTreeWriteData`]

Copies the data into the record unchanged, if the two sizes are equal.

- Returns: false, copying nothing, if they differ.  They never do, since IndexTreeDataSize makes them equal.

### [`CIndexTreeFileDefaultDataCallback::IndexTreeReadData`]

Copies the data out of the record unchanged, if the two sizes are equal.

- Returns: false, copying nothing, if they differ.  They differ only if the record was written by another callback;
  [`CIndexTreeNodeFile::InitFromBuffer`] doesn't read the result, so the node's data is then left as it was.
