## [`SIndexTreeDebugNode`]

A node's header read raw from an index tree file, for debug printing.  [`CIndexTreeFile::DebugKey`] prints each
node on the path of a key, from memory or, after reading it, from its file.

When [`CIndexTreeFile::Read`] can't make a node from the bytes in its file, the tree's DebugNode prints those bytes
instead through this struct: InitFromBuffer reads the fields of the node's header out of the record (as
[`CIndexTreeNodeFile::WriteToBuffer`] wrote them), and Print writes them on one line.  DebugKey also prints one made
with InitBroken for each byte of the key past a node that couldn't be read or isn't there.

It reads only the header: neither the node's data nor its children's places in the file.

### [`SIndexTreeDebugNode::uiIndexInFile`]

Where the record is in its index file, in records: the index the tree read it from.  MAX_UINT32 for a broken node.

### [`SIndexTreeDebugNode::uiFileIndex`]

Which of the tree's index files the record is in.  MAX_UINT32 for a broken node.

### [`SIndexTreeDebugNode::bEmpty`]

Whether every byte of the record past the first 4 is [`INDEX_FILE_EMPTY_CHAR`], as [`CIndexedFile::Delete`] leaves a
record it deletes.  The other fields, but for the record's place and size, are then 0.

### [`SIndexTreeDebugNode::uiDataSize`]

The size of the node's data in memory, as the record keeps it.  In the Codabase's tree of descriptors it is 40 on
every build ([`CIndexedDescriptorsFile::IndexTreeSourceSizeToFile`]).

### [`SIndexTreeDebugNode::iFileNodeSize`]

The size of the record read: the size of every record in its index file.

### [`SIndexTreeDebugNode::uiFirstIndex`]

The node's first child index, from the record.

### [`SIndexTreeDebugNode::uiLastIndex`]

The node's last child index, from the record, included in its range.

### [`SIndexTreeDebugNode::uiIndexInParent`]

The byte of the key that leads to the node from its parent.  InitFromBuffer reads it from the record, but
[`CIndexTreeFile::DebugNode`] then sets it to the index the parent reached the node by, so a record that disagrees
with its parent prints its parent's value, not its own.

### [`SIndexTreeDebugNode::sFlags`]

The node's flags from the record ([`INDEX_TREE_NODE_FLAG_DATA`], [`INDEX_TREE_NODE_FLAG_NODES_EMPTY`]); the flags
kept only in memory are never written.

### [`SIndexTreeDebugNode::InitFromBuffer`]

Zeroes the struct, keeps where the record came from and its size, then reads the node's header out of the record.  If
every byte of the record past the first 4 is [`INDEX_FILE_EMPTY_CHAR`] it marks the node empty and reads nothing.  If
the size the record starts with isn't iBufferSize, it logs an error and reads nothing more.

- `pvBuffer`: the record as read from the index file.
- `uiFileIndex`: which index file it was read from.
- `uiIndexInFile`: where in that file.
- Returns: -1 for an empty record or one whose size is wrong; otherwise where the children's places start, past the
  header and the data.  [`CIndexTreeFile::PrintNodeFileIndexes`] reads them from there.

### [`SIndexTreeDebugNode::InitBroken`]

Zeroes the struct and marks it as a node with no place in a file, reached from its parent by uiIndexInParent.

### [`SIndexTreeDebugNode::Print`]

Appends the fields to sz on one line, with no new line: each field's name and its value in brackets, the numbers in
decimal and the flags as two hexadecimal digits, `#!text FileNumber[3], IndexInFile[12], ..., Flags[44]`.

### [`SIndexTreeDebugNode::Dump`]

Prints the fields on one line through [`CChars::Dump`].  Nothing calls it: it is for a debugger.
